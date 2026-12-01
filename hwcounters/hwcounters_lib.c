// How to call this, and how the GPU counts: hwcounters.h.
//
// The file follows one count from start to finish:
//   1. the signal guide     NVIDIA's list of signals, and choosing some of them
//   2. the profiler         the driver object that gives us register access and a record buffer
//   3. the registers        pointing counters at signals, and starting the pulse
//   4. collecting           copying the records out of the GPU's buffer
//   5. the end              stopping, and sorting the records into snapshots
//
// Findings marked "4080:" are from the lab RTX 4080, driver 580.178.04, as an ordinary user.
#include "hwcounters.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <nvmisc.h>                             // DRF_DEF, DRF_NUM, DRF_SHIFTMASK
#include <nvos.h>                               // NV_MEMORY_ALLOCATION_PARAMS
#include <class/cl003e.h>                       // NV01_MEMORY_SYSTEM
#include <class/clb2cc.h>                       // MAXWELL_PROFILER_DEVICE
#include <ctrl/ctrlb0cc.h>                      // NVB0CC_CTRL_CMD_*, the profiler object's commands
#include <ctrl/ctrl2080/ctrl2080fb.h>           // NV2080_CTRL_CMD_FB_GET_INFO_V2
#include <ctrl/ctrl2080/ctrl2080mc.h>           // NV2080_CTRL_CMD_MC_GET_ARCH_INFO
#include <ctrl/ctrl2080/ctrl2080tmr.h>          // NV2080_CTRL_CMD_TIMER_SET_GR_TICK_FREQ

// The register manual. AD103's (RTX 4080) copies of these two differ only in the include guard.
#include "ada/ad102/dev_perf.h"                 // NV_PERF_PMMFBP_* (perfmons), NV_PERF_PMASYS_* (the PMA)
#include "ada/ad102/dev_graphics_nobundle.h"    // NV_PGRAPH_PRI_FE_PERFMON

#include "rm_client.h"

#define COUNTERS_PER_PERFMON 12         // in counting mode C, see startCounting()
#define MAX_SETS             12         // an FBP has 12 perfmons
#define MAX_FBPS             32         // the driver's FBP mask is 32 bits wide
#define MAX_PERFMONS         72         // 12 on each FBP; an RTX 4090 has 6 FBPs
#define NAME_LENGTH          128        // the guide's longest signal name is 84 characters
#define RECORD_BYTES         32

// Every perfmon stamps its records with a number of our choice. 0x7FF is the PMA's own.
// integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/tegra/dev/sochwpm/hwpmrecordformat.h:318 - "Other perfmons should not be programmed to use this ID"
#define FIRST_PERFMON_ID     0x101
#define PMA_RECORD_ID        0x7FF

// One signal of the guide. A counter is one too: one bit of a signal, as a signal of width 1.
typedef struct
{
    char  name[NAME_LENGTH];    // "fbpa0.fbpa02pm_fb_act_cmd_pc0_to_dram_count_subp0"
    char  perfmon[32];          // "fbpa0": the perfmon whose bus it arrives on
    NvU32 uWidth;               // in bits
    NvU32 uBusBit;              // the bus wire its lowest bit arrives on; the other bits follow
    NvU32 uSelectOffset;        // the block's select register (FBP 0's copy; FBP n's is n * uSelectStride further)
    NvU32 uSelectValue;         // what the bits under uSelectMask must hold for the signal to be on the bus
    NvU32 uSelectMask;          // 0: the signal is always on the bus
    NvU32 uSelectStride;
    bool  bHasGroup;
    NvU32 uGroup;               // the number its group has in the select register
} signal_t;

// One PERFMON:WHAT. Every chosen FBP's copy of the perfmon counts it.
typedef struct
{
    char     text[NAME_LENGTH];     // as it was written, for the report (a long one is cut off)
    char     perfmon[32];
    NvU32    uPerfmonIndex;         // the perfmon's number among the 12 of an FBP
    NvU32    uPerfmonStride;        // from one FBP's perfmon registers to the next FBP's
    NvU32    uZeroBusBit;           // the bus wire that is always 0
    NvU32    uPulseBusBit;          // the bus wire that carries the PMA's pulse
    bool     bWholeGroup;           // "fbpa0:0x39" and not "fbpa0:NAME,NAME"
    NvU32    uGroup;
    NvU32    uCounterCount;
    signal_t counters[COUNTERS_PER_PERFMON];
} signal_set_t;

// The count that is running. Perfmon p (its records carry FIRST_PERFMON_ID + p) counts
// sets[p / uFbpCount] on FBP fbps[p % uFbpCount].
static bool          bCounting;
static signal_set_t  sets[MAX_SETS];
static NvU32         uSetCount;
static NvU32         fbps[MAX_FBPS];
static NvU32         uFbpCount;

static rm_client_t   rmClient;
static NvHandle      hProfiler;
static NvU32         uPmaChannel;       // which of the PMA's streams the driver gave us
static NvU32         uPeriod;           // PMA clock cycles between two pulses
static rm_mapping_t  ring;              // the buffer the GPU writes records into
static rm_mapping_t  bytesAvailable;    // where the PMA reports how many bytes it has written
static NvU64         uRingPosition;     // where the next unread byte is in the ring
static NvU64         uBytesToRelease;   // copied out, not yet reported to the PMA as free
static bool          bOverflowed;       // the ring filled up and records were lost

static NvU8         *pRecords;          // every record collected so far
static NvU64         uRecordBytes;
static NvU64         uRecordCapacity;


// ---- 1. the signal guide ------------------------------------------------------------------------
//
// NVIDIA's profilers ship with a text file, the "PM programming guide", that lists every signal:
//
//     PERFMON(domainame/chiplet/index/chipletoffset/...):--/fbpa0/perfmon_fbp/1/16384/...
//     SIGNAL(name/width/domain/instancetype):--/fbpa0.fbpa02pm_fb_act_cmd_pc0_to_dram_count_subp0/1/fbpa0/fbp/
//     ROUTE(index/registers):--/0/2/
//     DESTINATION(lsb_bitposition/...):--/30/0/8/
//     REGWRITE(field/addr/val/mask/chipletoffset/...):--/NV_PFB_FBPA_PA0_PM_ENABLE/9437440/1/1/16384/...
//     REGWRITE(field/addr/val/mask/chipletoffset/...):--/NV_PFB_FBPA_PA0_PM_SELECT/9437440/912/4080/16384/...
//
// Read as: fbpa0 is perfmon 1 of every FBP, and FBPs are 16384 (0x4000) apart. The signal is one bit
// wide and arrives on wire 30 of fbpa0's bus, once the register at 9437440 (0x900100) holds 1 under
// mask 1 (output on) and 912 (0x390) under mask 4080 (0xFF0): group 0x39. FBP 2's copy of that
// register is at 0x900100 + 2 * 0x4000. A signal can have more ROUTEs; only the first is used.
//
// nvidia_source/tools/pmlsplitter/chips/ad103/pm_programming_guide.memory_domains.txt - the guide,
// cut down to the memory system's perfmons. The copy in ../ad102/ (RTX 4090) is identical.

static FILE *openGuide(void)
{
    const char *pPath = getenv("HWCOUNTERS_GUIDE");     // for a machine where the file is somewhere else

    if (pPath == NULL) {
        pPath = HWCOUNTERS_GUIDE_FILE;                   // set by the Makefile
    }
    FILE *pGuide = fopen(pPath, "r");
    if (pGuide == NULL) {
        fprintf(stderr, "hwcounters: cannot open the signal guide %s (HWCOUNTERS_GUIDE=path overrides it)\n", pPath);
    }
    return pGuide;
}

// Reads the next signal with its first route. Returns false at the end of the file.
static bool readSignal(FILE *pGuide, signal_t *pSignal)
{
    char  line[1024];
    char  field[NAME_LENGTH];
    NvU32 uNumber, uValue, uMask;
    bool  bFound      = false;
    bool  bFirstRoute = false;
    long  lineStart   = ftell(pGuide);

    memset(pSignal, 0, sizeof(*pSignal));
    while (fgets(line, sizeof(line), pGuide) != NULL) {
        if (strncmp(line, "SIGNAL(", 7) == 0) {
            if (bFound) {
                fseek(pGuide, lineStart, SEEK_SET);     // the next signal starts here: leave it for the next call
                return true;
            }
            bFound = sscanf(line, "SIGNAL(%*[^)]):--/%127[^/]/%u/%31[^/]/", pSignal->name, &pSignal->uWidth,
                            pSignal->perfmon) == 3;
        } else if (sscanf(line, "ROUTE(%*[^)]):--/%u/", &uNumber) == 1) {
            bFirstRoute = (uNumber == 0);
        } else if (bFirstRoute && sscanf(line, "DESTINATION(%*[^)]):--/%u/", &uNumber) == 1) {
            pSignal->uBusBit = uNumber;
        } else if (bFirstRoute && sscanf(line, "REGWRITE(%*[^)]):--/%127[^/]/%u/%u/%u/%u/", field,
                                         &pSignal->uSelectOffset, &uValue, &uMask, &pSignal->uSelectStride) == 5) {
            // In this guide all REGWRITEs of a route are fields of one register, so they are merged.
            pSignal->uSelectValue |= uValue & uMask;
            pSignal->uSelectMask  |= uMask;

            // The group number is what the field whose name ends in _SELECT is set to: 0x390 under mask 0xFF0 is 0x39.
            size_t length = strlen(field);
            if (!pSignal->bHasGroup && uMask != 0 && length >= 7 && strcmp(field + length - 7, "_SELECT") == 0) {
                pSignal->bHasGroup = true;
                pSignal->uGroup    = (uValue & uMask) >> __builtin_ctz(uMask);
            }
        }
        lineStart = ftell(pGuide);
    }
    return bFound;
}

int hwcountersList(
    const char *pText                       // in, NULL for all signals
)
{
    signal_t signal;
    FILE    *pGuide = openGuide();

    if (pGuide == NULL) {
        return -1;
    }
    printf("%-72s %4s  %s\n", "signal", "bits", "count it with");
    while (readSignal(pGuide, &signal)) {
        if (pText != NULL && strstr(signal.name, pText) == NULL) {
            continue;
        }
        if (signal.bHasGroup) {
            printf("%-72s %4u  %s:0x%x\n", signal.name, signal.uWidth, signal.perfmon, signal.uGroup);
        } else {
            printf("%-72s %4u  %s:%s\n", signal.name, signal.uWidth, signal.perfmon, strchr(signal.name, '.') + 1);
        }
    }
    fclose(pGuide);
    return 0;
}

// Bit uBit of a signal as a signal of its own, because a counter watches one bus wire.
static signal_t bitOfSignal(const signal_t *pSignal, NvU32 uBit)
{
    signal_t bit = *pSignal;

    bit.uBusBit += uBit;
    bit.uWidth   = 1;
    if (pSignal->uWidth > 1) {
        snprintf(bit.name, sizeof(bit.name), "%.100s[%u]", pSignal->name, uBit);
    }
    return bit;
}

// Fills sets[] from a string like "fbpa0:0x39 ltc0s2:NAME,NAME[3]".
static bool chooseSignals(const char *pSignals)
{
    char     text[4096];
    char     line[1024];
    char     name[32];
    char     chiplet[32];
    char    *pTextsLeft;
    char    *pNamesLeft;
    NvU32    uIndex, uStride;
    NvU32    bitsInGroup[MAX_SETS] = { 0 };
    signal_t signal;

    memset(sets, 0, sizeof(sets));
    uSetCount = 0;
    snprintf(text, sizeof(text), "%s", pSignals);

    // What was asked for. A counter asked for by name holds the name, and in uBusBit the bit of
    // the signal that is wanted, until the guide's entry is found; uWidth stays 0 until then.
    for (char *pText = strtok_r(text, " ", &pTextsLeft); pText != NULL; pText = strtok_r(NULL, " ", &pTextsLeft)) {
        char *pColon = strchr(pText, ':');

        if (uSetCount == MAX_SETS || pColon == NULL || pColon == pText || pColon[1] == '\0') {
            fprintf(stderr, "hwcounters: %s: write PERFMON:GROUP (fbpa0:0x39) or PERFMON:NAME,NAME,..., at most %d of them\n",
                    pText, MAX_SETS);
            return false;
        }
        signal_set_t *pSet = &sets[uSetCount++];

        snprintf(pSet->text, sizeof(pSet->text), "%s", pText);
        snprintf(pSet->perfmon, sizeof(pSet->perfmon), "%.*s", (int)(pColon - pText), pText);
        pSet->uZeroBusBit  = NV_U32_MAX;
        pSet->uPulseBusBit = NV_U32_MAX;

        if (strncmp(pColon + 1, "0x", 2) == 0) {
            pSet->bWholeGroup = true;
            pSet->uGroup      = (NvU32)strtoul(pColon + 1, NULL, 16);
            continue;
        }
        for (char *pName = strtok_r(pColon + 1, ",", &pNamesLeft); pName != NULL; pName = strtok_r(NULL, ",", &pNamesLeft)) {
            if (pSet->uCounterCount == COUNTERS_PER_PERFMON) {
                fprintf(stderr, "hwcounters: %s: a perfmon has %d counters\n", pSet->text, COUNTERS_PER_PERFMON);
                return false;
            }
            signal_t *pCounter = &pSet->counters[pSet->uCounterCount++];
            char     *pBracket = strchr(pName, '[');

            if (pBracket != NULL) {
                pCounter->uBusBit = (NvU32)strtoul(pBracket + 1, NULL, 10);
                *pBracket         = '\0';
            }
            if (strcmp(pName, "zero") == 0) {
                pName = "false";                        // the guide's name for the always-0 wire
            }
            snprintf(pCounter->name, sizeof(pCounter->name), "%.*s.%s", (int)(pColon - pText), pText, pName);
        }
    }

    FILE *pGuide = openGuide();
    if (pGuide == NULL) {
        return false;
    }

    // The PERFMON lines: where each perfmon's registers are. Only an FBP's perfmons can be used here.
    while (fgets(line, sizeof(line), pGuide) != NULL) {
        if (sscanf(line, "PERFMON(%*[^)]):--/%31[^/]/%31[^/]/%u/%u/", name, chiplet, &uIndex, &uStride) != 4) {
            continue;
        }
        for (NvU32 s = 0; s < uSetCount; s++) {
            if (strcmp(sets[s].perfmon, name) == 0 && strcmp(chiplet, "perfmon_fbp") == 0) {
                sets[s].uPerfmonIndex  = uIndex;
                sets[s].uPerfmonStride = uStride;
            }
        }
    }
    rewind(pGuide);

    // The signals.
    while (readSignal(pGuide, &signal)) {
        for (NvU32 s = 0; s < uSetCount; s++) {
            signal_set_t *pSet = &sets[s];

            if (strcmp(signal.perfmon, pSet->perfmon) != 0) {
                continue;
            }
            const char *pShortName = strchr(signal.name, '.') + 1;      // without "fbpa0."

            if (strcmp(pShortName, "false") == 0) {
                pSet->uZeroBusBit = signal.uBusBit;
            }
            if (strcmp(pShortName, "perf_trigger") == 0) {
                pSet->uPulseBusBit = signal.uBusBit;
            }

            // A whole group: every bit of every signal of it, kept in bus order, the first twelve only.
            if (pSet->bWholeGroup && signal.bHasGroup && signal.uGroup == pSet->uGroup) {
                for (NvU32 uBit = 0; uBit < signal.uWidth; uBit++) {
                    NvU32 uPosition = pSet->uCounterCount;

                    bitsInGroup[s]++;
                    while (uPosition > 0 && pSet->counters[uPosition - 1].uBusBit > signal.uBusBit + uBit) {
                        uPosition--;
                    }
                    if (uPosition == COUNTERS_PER_PERFMON) {
                        continue;
                    }
                    if (pSet->uCounterCount == COUNTERS_PER_PERFMON) {
                        pSet->uCounterCount--;          // the last one makes room
                    }
                    memmove(&pSet->counters[uPosition + 1], &pSet->counters[uPosition],
                            (pSet->uCounterCount - uPosition) * sizeof(signal_t));
                    pSet->counters[uPosition] = bitOfSignal(&signal, uBit);
                    pSet->uCounterCount++;
                }
            }

            // By name: is this the signal a counter is still waiting for?
            for (NvU32 c = 0; c < pSet->uCounterCount; c++) {
                signal_t *pCounter = &pSet->counters[c];

                if (pCounter->uWidth != 0 || strcmp(pCounter->name, signal.name) != 0) {
                    continue;
                }
                if (pCounter->uBusBit >= signal.uWidth) {
                    fprintf(stderr, "hwcounters: %s is %u bits wide, so it has no bit %u\n", signal.name, signal.uWidth,
                            pCounter->uBusBit);
                    fclose(pGuide);
                    return false;
                }
                *pCounter = bitOfSignal(&signal, pCounter->uBusBit);
            }
        }
    }
    fclose(pGuide);

    // Was everything found, and can each set's signals be on the bus together?
    for (NvU32 s = 0; s < uSetCount; s++) {
        signal_set_t *pSet = &sets[s];

        if (pSet->uPerfmonStride == 0 || pSet->uZeroBusBit == NV_U32_MAX || pSet->uPulseBusBit == NV_U32_MAX) {
            fprintf(stderr, "hwcounters: the signal guide has no FBP perfmon %s\n", pSet->perfmon);
            return false;
        }
        if (pSet->uCounterCount == 0) {
            fprintf(stderr, "hwcounters: %s counts nothing; `hwcounters list %s.` shows the perfmon's signals and groups\n",
                    pSet->text, pSet->perfmon);
            return false;
        }
        if (bitsInGroup[s] > COUNTERS_PER_PERFMON) {
            fprintf(stderr, "note: %s has %u signal bits; the first %d are counted\n", pSet->text, bitsInGroup[s],
                    COUNTERS_PER_PERFMON);
        }
        for (NvU32 c = 0; c < pSet->uCounterCount; c++) {
            const signal_t *pCounter = &pSet->counters[c];

            if (pCounter->uWidth == 0) {
                fprintf(stderr, "hwcounters: the guide has no signal %s; see `hwcounters list`\n", pCounter->name);
                return false;
            }
            for (NvU32 earlier = 0; earlier < c; earlier++) {
                const signal_t *pEarlier   = &pSet->counters[earlier];
                NvU32           uBothMasks = pCounter->uSelectMask & pEarlier->uSelectMask;

                if (pCounter->uSelectOffset == pEarlier->uSelectOffset &&
                    ((pCounter->uSelectValue ^ pEarlier->uSelectValue) & uBothMasks) != 0) {
                    fprintf(stderr, "hwcounters: %s is in another group than %s; one perfmon counts one group at a time\n",
                            pCounter->name, pEarlier->name);
                    return false;
                }
            }
        }
    }
    if (uSetCount == 0) {
        fprintf(stderr, "hwcounters: nothing to count; give at least one PERFMON:WHAT\n");
        return false;
    }
    return true;
}


// ---- 2. the profiler ----------------------------------------------------------------------------
//
// A program cannot touch the GPU's registers, and the GPU can only write to memory the driver has
// shown it. The driver's PROFILER object, which NVIDIA's own profiler (Nsight Compute) is built on,
// gives both.

// The steps are the ones of NVIDIA's driver test:
// integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/tests/profilerv2/fixtures/profilerv2testfixture.cpp:146 - SetupPmaBuffer (the two buffers), then SetupProfilerObject (:178: reserve, attach, bind)
static bool openProfiler(NvU64 uRingBytes)
{
    // All zero: profile the whole GPU, not one program's GPU context.
    NVB2CC_ALLOC_PARAMETERS                profilerParams = { 0 };
    NVB0CC_CTRL_RESERVE_HWPM_LEGACY_PARAMS reserveParams  = { 0 };
    NVB0CC_CTRL_ALLOC_PMA_STREAM_PARAMS    streamParams   = { 0 };

    // System memory ("PCI" is the driver's word for it), CPU-cached, as in NVIDIA's test. The driver
    // refuses an allocation whose owner is 0 ("Owner not valid"); any other value will do.
    NV_MEMORY_ALLOCATION_PARAMS ringParams = {
        .owner = 0x68776374,    // "hwct"
        .type  = NVOS32_TYPE_IMAGE,
        .size  = uRingBytes,
        .attr  = DRF_DEF(OS32, _ATTR, _LOCATION, _PCI) |
                 DRF_DEF(OS32, _ATTR, _PHYSICALITY, _NONCONTIGUOUS) |
                 DRF_DEF(OS32, _ATTR, _COHERENCY, _CACHED) |
                 DRF_DEF(OS32, _ATTR, _PAGE_SIZE, _4KB),
    };
    NV_MEMORY_ALLOCATION_PARAMS bytesAvailableParams = ringParams;
    NvHandle                    hRingMemory           = 0;
    NvHandle                    hBytesAvailableMemory = 0;

    // open-gpu-kernel-modules/src/nvidia/src/kernel/gpu/hwpm/profiler_v2/kern_profiler_v2.c:50 - _isProfilingPermitted: root, or anyone when RmProfilingAdminOnly is 0
    const char *pStep  = "create a profiler object (users other than root need RmProfilingAdminOnly: 0 in /proc/driver/nvidia/params)";
    hProfiler          = 0;
    NV_STATUS   status = rm_alloc(&rmClient, rmClient.hSubdevice, &hProfiler, MAXWELL_PROFILER_DEVICE,
                                  &profilerParams, sizeof(profilerParams));

    if (status == NV_OK) {
        pStep  = "reserve the performance monitor (only one profiler can hold it: is Nsight Compute or another hwcounters running?)";
        status = rm_control(&rmClient, hProfiler, NVB0CC_CTRL_CMD_RESERVE_HWPM_LEGACY, &reserveParams, sizeof(reserveParams));
    }
    if (status == NV_OK) {
        pStep  = "allocate the record buffer";
        status = rm_alloc(&rmClient, rmClient.hDevice, &hRingMemory, NV01_MEMORY_SYSTEM, &ringParams, sizeof(ringParams));
    }
    if (status == NV_OK) {
        pStep  = "map the record buffer";
        status = rm_map_memory(&rmClient, hRingMemory, uRingBytes, true, &ring);
    }
    if (status == NV_OK) {
        // A second, tiny buffer, where the PMA reports how many bytes it has written. It has to be read-only for us:
        // open-gpu-kernel-modules/src/nvidia/src/kernel/gpu/hwpm/profiler_v2/kern_profiler_v2_ctrl.c:671 - "Client must pass a RO buffer handle for available bytes buffer"
        pStep  = "allocate the byte-count buffer";
        bytesAvailableParams.size  = NVB0CC_PMA_BYTES_AVAILABLE_SIZE;
        bytesAvailableParams.attr2 = DRF_DEF(OS32, _ATTR2, _PROTECTION_USER, _READ_ONLY);
        status = rm_alloc(&rmClient, rmClient.hDevice, &hBytesAvailableMemory, NV01_MEMORY_SYSTEM,
                          &bytesAvailableParams, sizeof(bytesAvailableParams));
    }
    if (status == NV_OK) {
        pStep  = "map the byte-count buffer";
        status = rm_map_memory(&rmClient, hBytesAvailableMemory, NVB0CC_PMA_BYTES_AVAILABLE_SIZE, false, &bytesAvailable);
    }
    if (status == NV_OK) {
        // The driver maps the record buffer into the PMA's own address space and tells the PMA where it is.
        pStep  = "attach the buffers to the PMA";
        streamParams.hMemPmaBuffer         = hRingMemory;
        streamParams.pmaBufferSize         = uRingBytes;
        streamParams.hMemPmaBytesAvailable = hBytesAvailableMemory;
        status = rm_control(&rmClient, hProfiler, NVB0CC_CTRL_CMD_ALLOC_PMA_STREAM, &streamParams, sizeof(streamParams));
        uPmaChannel = streamParams.pmaChannelIdx;
    }
    if (status == NV_OK) {
        // Bind powers the perfmons up and sets every perfmon and PMA register to 0:
        // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/hwpm/arch/ampere/hwpm_ga100.c:891 - hwpmInitPmmRegisters_GA100 (the previous GPU generation)
        // 4080: junk written to 20 registers of a perfmon and 11 of the PMA read back as 0 after the
        // next bind. That is why startCounting() clears no counts and switches no unused feature off.
        pStep  = "bind the performance monitor";
        status = rm_control(&rmClient, hProfiler, NVB0CC_CTRL_CMD_BIND_PM_RESOURCES, NULL, 0);
    }
    if (status != NV_OK) {
        fprintf(stderr, "hwcounters: could not %s: %s\n", pStep, nvstatusToString(status));
        return false;
    }
    return true;
}

// Freeing the client is all the clean-up the driver needs: it unbinds, detaches the buffers and
// releases the reservation by itself.
// integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/hwpm/profiler_v2/profiler_v2.c:1776 - profilerBaseDestructState_PHYSICAL
// 4080: after a count was abandoned by just closing the driver's files, the next one started normally.
static void closeProfiler(void)
{
    if (ring.address != NULL) {
        rm_unmap_memory(&rmClient, &ring);
    }
    if (bytesAvailable.address != NULL) {
        rm_unmap_memory(&rmClient, &bytesAvailable);
    }
    rm_client_close(&rmClient);
}


// ---- 3. the registers ---------------------------------------------------------------------------
//
// The profiler object writes registers for us, up to 124 in one call. A write has a mask:
// new value = (old & ~mask) | value. So a field can be set without reading the register first.
// open-gpu-kernel-modules/src/common/sdk/nvidia/inc/ctrl/ctrlb0cc/ctrlb0ccprofiler.h:277 - NVB0CC_REGOPS_MAX_COUNT
// 4080: once bound, this call takes every register used below. The driver's ordinary register
// call (NV2080_CTRL_CMD_GPU_EXEC_REG_OPS) refuses fbpa0s0's and fbpa0s1's select registers. One call
// with 124 writes takes 0.2 ms, about as long as a call with one.

static NVB0CC_CTRL_EXEC_REG_OPS_PARAMS regOps;      // the writes that wait to be sent
static bool                            bWritesFailed;

static void sendWrites(void)
{
    if (regOps.regOpCount == 0) {
        return;
    }
    // Either all of them are carried out, or none.
    regOps.mode = NVB0CC_REGOPS_MODE_ALL_OR_NONE;

    NV_STATUS status = rm_control(&rmClient, hProfiler, NVB0CC_CTRL_CMD_EXEC_REG_OPS, &regOps, sizeof(regOps));
    if (status != NV_OK) {
        fprintf(stderr, "hwcounters: the driver refused %u register writes: %s\n", regOps.regOpCount, nvstatusToString(status));
        bWritesFailed = true;
    }
    memset(&regOps, 0, sizeof(regOps));
}

static void queueWrite(NvU32 uOffset, NvU32 uValue, NvU32 uMask)
{
    NVB0CC_GPU_REG_OP *pRegOp = &regOps.regOps[regOps.regOpCount++];

    pRegOp->regOp         = NV2080_CTRL_GPU_REG_OP_WRITE_32;
    pRegOp->regType       = NV2080_CTRL_GPU_REG_OP_TYPE_GLOBAL;
    pRegOp->regOffset     = uOffset;
    pRegOp->regValueLo    = uValue;
    pRegOp->regAndNMaskLo = uMask;

    if (regOps.regOpCount == NVB0CC_REGOPS_MAX_COUNT) {
        sendWrites();
    }
}

// Points the counters at the signals, sets the PMA up, and starts the pulse.
//
// A perfmon's registers exist once per perfmon, at the same distance in every FBP:
//     NV_PERF_PMMFBP_TRIG0_SEL(i) = 0x00200040 + i * 0x200       i = the perfmon's number in its FBP
//     + fbp * 0x4000                                             (the guide's "chipletoffset")
static bool startCounting(void)
{
    memset(&regOps, 0, sizeof(regOps));
    bWritesFailed = false;

    for (NvU32 p = 0; p < uSetCount * uFbpCount; p++) {
        const signal_set_t *pSet       = &sets[p / uFbpCount];
        NvU32               uFbp       = fbps[p % uFbpCount];
        NvU32               i          = pSet->uPerfmonIndex;
        NvU32               uFbpOffset = uFbp * pSet->uPerfmonStride;

        // Put the signals' group on the block's bus, as the guide's REGWRITE lines say. The signals
        // of one group all ask for the same write; repeating it does no harm.
        for (NvU32 c = 0; c < pSet->uCounterCount; c++) {
            const signal_t *pCounter = &pSet->counters[c];

            if (pCounter->uSelectMask != 0) {
                queueWrite(pCounter->uSelectOffset + uFbp * pCounter->uSelectStride, pCounter->uSelectValue,
                           pCounter->uSelectMask);
            }
        }

        // Mode C: twelve 16-bit counters, each adds 1 in every clock cycle in which its bus wire is 1.
        // Three registers choose the wires, four 8-bit bus wire numbers each (SEL0 in bits 7:0 ... SEL3
        // in 31:24): TRIG0_SEL for counters 0-3, TRIG1_SEL for 4-7, EVENT_SEL for 8-11. A counter that
        // is not needed watches the always-0 wire.
        // integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/tegra/dev/sochwpm/t234hwpmctrl.cpp:284 - NVIDIA's mode C set-up for the Orin chip, which has the same perfmons
        NvU32 selectors[3] = { 0, 0, 0 };

        for (NvU32 c = 0; c < COUNTERS_PER_PERFMON; c++) {
            NvU32 uBusBit = (c < pSet->uCounterCount) ? pSet->counters[c].uBusBit : pSet->uZeroBusBit;

            selectors[c / 4] |= uBusBit << (8 * (c % 4));
        }
        queueWrite(NV_PERF_PMMFBP_TRIG0_SEL(i) + uFbpOffset, selectors[0], NV_U32_MAX);
        queueWrite(NV_PERF_PMMFBP_TRIG1_SEL(i) + uFbpOffset, selectors[1], NV_U32_MAX);
        queueWrite(NV_PERF_PMMFBP_EVENT_SEL(i) + uFbpOffset, selectors[2], NV_U32_MAX);

        // The first counter of each register (0, 4, 8) counts through a 16-entry truth table: the four
        // chosen wires are read as a number, SEL3 highest, and the counter adds 1 if that entry is 1.
        // 0xAAAA has the odd entries set: "SEL0's wire is 1", so these three count like the others.
        queueWrite(NV_PERF_PMMFBP_TRIG0_OP(i) + uFbpOffset, 0xAAAA, NV_U32_MAX);
        queueWrite(NV_PERF_PMMFBP_TRIG1_OP(i) + uFbpOffset, 0xAAAA, NV_U32_MAX);
        queueWrite(NV_PERF_PMMFBP_EVENT_OP(i) + uFbpOffset, 0xAAAA, NV_U32_MAX);

        // When to send a record and start again from 0: another truth table. SEL3 watches the pulse
        // wire and 0xFF00 has entries 8-15 set: "SEL3's wire is 1", so on every pulse.
        queueWrite(NV_PERF_PMMFBP_SAMPLE_SEL(i) + uFbpOffset,
                   DRF_NUM(_PERF, _PMMFBP_SAMPLE_SEL, _SEL0, pSet->uZeroBusBit) |
                   DRF_NUM(_PERF, _PMMFBP_SAMPLE_SEL, _SEL1, pSet->uZeroBusBit) |
                   DRF_NUM(_PERF, _PMMFBP_SAMPLE_SEL, _SEL2, pSet->uZeroBusBit) |
                   DRF_NUM(_PERF, _PMMFBP_SAMPLE_SEL, _SEL3, pSet->uPulseBusBit), NV_U32_MAX);
        queueWrite(NV_PERF_PMMFBP_SAMPLE_OP(i) + uFbpOffset, 0xFF00, NV_U32_MAX);

        // The pulse is also what starts the perfmon.
        queueWrite(NV_PERF_PMMFBP_ENGINE_SEL(i) + uFbpOffset,
                   DRF_NUM(_PERF, _PMMFBP_ENGINE_SEL, _START, pSet->uPulseBusBit), NV_U32_MAX);

        // What the records carry: our number for this perfmon, and (TRIGRCV_IN_MODEC) how many pulses
        // it has received so far. The pulse number is how writeSnapshots() matches records to snapshots.
        queueWrite(NV_PERF_PMMFBP_PERFMONID(i) + uFbpOffset,
                   DRF_NUM(_PERF, _PMMFBP_PERFMONID, _VAL, FIRST_PERFMON_ID + p), NV_U32_MAX);
        queueWrite(NV_PERF_PMMFBP_CONTROLB(i) + uFbpOffset,
                   DRF_DEF(_PERF, _PMMFBP_CONTROLB, _TRIGRCV_IN_MODEC, _ENABLE), NV_U32_MAX);

        // CONTROL last, so that the perfmon starts with everything else in place. CTXSW_MODE_DISABLED:
        // count whatever the GPU is doing, not one program. Every other field is 0, the plain setting.
        queueWrite(NV_PERF_PMMFBP_CONTROL(i) + uFbpOffset,
                   DRF_DEF(_PERF, _PMMFBP_CONTROL, _MODE, _C) |
                   DRF_DEF(_PERF, _PMMFBP_CONTROL, _CTXSW_MODE, _DISABLED), NV_U32_MAX);
    }

    // The PMA ("perfmon aggregator", one per GPU), set up as NVIDIA's own tool does for this generation:
    // integdev_gpu_drv/integ/gpu_drv/stage_rel/tools/pmlsplitter/src/ga100/ga100ChipManager.cpp:715 - GA100ChipManager::SetUpPMAControl
    //
    // Its own records are to be made on its own pulse; bind leaves another trigger selected.
    queueWrite(NV_PERF_PMASYS_CHANNEL_CONFIG_SECURE(uPmaChannel),
               DRF_DEF(_PERF, _PMASYS_CHANNEL_CONFIG_SECURE, _PMA_RECORD_TRIGGER_SELECT, _PMA),
               DRF_SHIFTMASK(NV_PERF_PMASYS_CHANNEL_CONFIG_SECURE_PMA_RECORD_TRIGGER_SELECT));

    // The pulse reaches every perfmon of every FBP. The manual names no values; NVIDIA writes all ones:
    // integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/gpu/perfmon/tu10xpm.cpp:228 - TU10xGpuPerfmon::SetupFbpExperiment
    queueWrite(NV_PERF_PMASYS_FBP_TRIGGER_START_MASK, NV_U32_MAX, NV_U32_MAX);
    queueWrite(NV_PERF_PMASYS_FBP_TRIGGER_START_MASKB, NV_U32_MAX, NV_U32_MAX);
    queueWrite(NV_PERF_PMASYS_FBP_TRIGGER_STOP_MASK, NV_U32_MAX, NV_U32_MAX);
    queueWrite(NV_PERF_PMASYS_FBP_TRIGGER_STOP_MASKB, NV_U32_MAX, NV_U32_MAX);
    queueWrite(NV_PERF_PMASYS_FBP_TRIGGER_CONFIG_MIXED_MODE, NV_U32_MAX, NV_U32_MAX);
    queueWrite(NV_PERF_PMASYS_FBP_TRIGGER_CONFIG_MIXED_MODEB, NV_U32_MAX, NV_U32_MAX);

    // No switching with the running program.
    queueWrite(NV_PERF_PMASYS_CTXSW_CONFIG_SECURE(uPmaChannel),
               DRF_DEF(_PERF, _PMASYS_CTXSW_CONFIG_SECURE, _PMACTXSW_MODE, _DISABLE) |
               DRF_DEF(_PERF, _PMASYS_CTXSW_CONFIG_SECURE, _FE2ALL_CTXSW_FREEZE, _DISABLE), NV_U32_MAX);

    // The graphics front end has to let performance-monitor signals through, as in NVIDIA's L2 cache test:
    // integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/gpu/perfmon/gm10xpm.cpp:496
    queueWrite(NV_PGRAPH_PRI_FE_PERFMON, DRF_DEF(_PGRAPH, _PRI_FE_PERFMON, _ENABLE, _ENABLE),
               DRF_SHIFTMASK(NV_PGRAPH_PRI_FE_PERFMON_ENABLE));

    // Stream the records to memory, with the "buffer overflowed" flag cleared.
    queueWrite(NV_PERF_PMASYS_CHANNEL_CONTROL_USER(uPmaChannel),
               DRF_DEF(_PERF, _PMASYS_CHANNEL_CONTROL_USER, _STREAM, _ENABLE) |
               DRF_DEF(_PERF, _PMASYS_CHANNEL_CONTROL_USER, _MEMBUF_CLEAR_STATUS, _DOIT), NV_U32_MAX);

    // The pulse, last: every uPeriod cycles of the PMA's own clock (INTERNAL), all the time and not
    // only between a start and a stop trigger (FREERUN), and with a PMA record for each (RECORD_STREAM).
    // 4080: that clock runs at 1.6 GHz on an idle GPU and 2.1 GHz while a kernel runs, so take times
    // from the snapshots and not from the period.
    queueWrite(NV_PERF_PMASYS_PULSE_TIMEBASESET, DRF_NUM(_PERF, _PMASYS_PULSE_TIMEBASESET, _VALUE, uPeriod), NV_U32_MAX);
    queueWrite(NV_PERF_PMASYS_TRIGGER_CONFIG_USER(uPmaChannel),
               DRF_DEF(_PERF, _PMASYS_TRIGGER_CONFIG_USER, _PMA_PULSE, _ENABLE) |
               DRF_DEF(_PERF, _PMASYS_TRIGGER_CONFIG_USER, _PMA_PULSE_WINDOW, _FREERUN) |
               DRF_DEF(_PERF, _PMASYS_TRIGGER_CONFIG_USER, _PMA_PULSE_SOURCE, _INTERNAL) |
               DRF_DEF(_PERF, _PMASYS_TRIGGER_CONFIG_USER, _PMA_PULSE_CNTR, _ONE) |
               DRF_DEF(_PERF, _PMASYS_TRIGGER_CONFIG_USER, _RECORD_STREAM, _ENABLE), NV_U32_MAX);
    sendWrites();
    return !bWritesFailed;
}

int hwcountersBegin(
    const char                 *pSignals,   // in
    const hwcounters_options_t *pOptions    // in, may be NULL
)
{
    hwcounters_options_t                          options     = { 0 };
    NV2080_CTRL_MC_GET_ARCH_INFO_PARAMS           archInfo    = { 0 };
    NV2080_CTRL_FB_GET_INFO_V2_PARAMS             fbInfo      = { 0 };
    NV2080_CTRL_CMD_TIMER_SET_GR_TICK_FREQ_PARAMS tickParams  = { .bSetMaxFreq = NV_TRUE };

    if (bCounting) {
        fprintf(stderr, "hwcounters: already counting; call hwcountersEnd() first\n");
        return -1;
    }
    if (pOptions != NULL) {
        options = *pOptions;
    }
    if (options.uPeriod == 0) {
        options.uPeriod = 1024;
    }
    if (options.uBufferMiB == 0) {
        options.uBufferMiB = 256;
    }

    if (!chooseSignals(pSignals)) {
        return -1;
    }
    if (rm_client_open(&rmClient, 0) != NV_OK) {        // 0 = GPU 0
        return -1;
    }

    // Which chip is it, and which FBPs does the card have?
    fbInfo.fbInfoListSize      = 1;
    fbInfo.fbInfoList[0].index = NV2080_CTRL_FB_INFO_INDEX_FBP_MASK;

    NV_STATUS archStatus = rm_control(&rmClient, rmClient.hSubdevice, NV2080_CTRL_CMD_MC_GET_ARCH_INFO,
                                      &archInfo, sizeof(archInfo));
    NV_STATUS fbStatus   = rm_control(&rmClient, rmClient.hSubdevice, NV2080_CTRL_CMD_FB_GET_INFO_V2,
                                      &fbInfo, sizeof(fbInfo));
    bool      bRtx4090   = (archInfo.implementation == NV2080_CTRL_MC_ARCH_INFO_IMPLEMENTATION_AD102);
    bool      bRtx4080   = (archInfo.implementation == NV2080_CTRL_MC_ARCH_INFO_IMPLEMENTATION_AD103);

    if (archStatus != NV_OK || fbStatus != NV_OK ||
        archInfo.architecture != NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_AD100 || (!bRtx4090 && !bRtx4080)) {
        fprintf(stderr, "hwcounters: GPU 0 is not an RTX 4090 (AD102) or RTX 4080 (AD103)\n");
        rm_client_close(&rmClient);
        return -1;
    }
    NvU32 uFbpMask = fbInfo.fbInfoList[0].data;

    if (options.uFbpMask != 0) {
        uFbpMask &= options.uFbpMask;
    }
    uFbpCount = 0;
    for (NvU32 uFbp = 0; uFbp < MAX_FBPS; uFbp++) {
        if ((uFbpMask >> uFbp) & 1) {
            fbps[uFbpCount++] = uFbp;
        }
    }
    if (uFbpCount == 0 || uSetCount * uFbpCount > MAX_PERFMONS) {
        fprintf(stderr, "hwcounters: %u perfmons (%u on each of %u FBPs); 1 to %d can count. The card's FBP mask is 0x%x\n",
                uSetCount * uFbpCount, uSetCount, uFbpCount, MAX_PERFMONS, fbInfo.fbInfoList[0].data);
        rm_client_close(&rmClient);
        return -1;
    }

    memset(&ring, 0, sizeof(ring));
    memset(&bytesAvailable, 0, sizeof(bytesAvailable));
    uRingPosition   = 0;
    uBytesToRelease = 0;
    bOverflowed     = false;
    uRecordBytes    = 0;

    // A kernel's %globaltimer is the graphics engine's copy of the GPU's clock. This asks for the copy
    // to be refreshed as fast as possible; the request ends with our client.
    // 4080: %globaltimer moves in steps of 1024 ns normally, 32 ns while a count runs, and 1024 ns
    // again after hwcountersEnd().
    // open-gpu-kernel-modules/src/common/sdk/nvidia/inc/ctrl/ctrl2080/ctrl2080tmr.h:223 - NV2080_CTRL_CMD_TIMER_SET_GR_TICK_FREQ
    rm_control(&rmClient, rmClient.hSubdevice, NV2080_CTRL_CMD_TIMER_SET_GR_TICK_FREQ, &tickParams, sizeof(tickParams));

    uPeriod = (NvU32)options.uPeriod;
    if (!openProfiler(options.uBufferMiB << 20) || !startCounting()) {
        closeProfiler();
        return -1;
    }

    // The first pulse only marks the start (see writeSnapshots()). Wait until it has been sent, so
    // that everything the caller does from here on is counted. A cycle of the PMA's clock lasts at
    // most 0.63 ns (1.6 GHz); this waits 2 ns per cycle.
    // 4080: without this wait and the one in hwcountersEnd(), a 5 ms kernel counted with a period of
    // 1,000,000 cycles (0.5 ms) showed 17622 of its 20000 reads.
    usleep(uPeriod / 500 + 1);

    // Starting a count stirs the GPU's memory up for a moment: let that pass before the caller goes on.
    // 4080: a kernel that reads one place, started right after this function, had reads and writes on
    // OTHER places in its first 0.2 ms in 27 of 160 counts. Started 5 ms later: in 2 of 144.
    usleep(5000);
    bCounting = true;
    return 0;
}


// ---- 4. collecting ------------------------------------------------------------------------------
//
// The record buffer is a ring: at its end the PMA continues at its start, over records we have told
// it we are done with. One command asks the PMA how many new bytes there are, and hands back the
// bytes copied out last time. The PMA answers by writing the count into the byte-count buffer, so
// the driver first stores a marker there and we wait for the marker to be replaced.
// open-gpu-kernel-modules/src/common/sdk/nvidia/inc/ctrl/ctrlb0cc/ctrlb0ccprofiler.h:225 - NVB0CC_CTRL_PMA_STREAM_UPDATE_GET_PUT_PARAMS
int hwcountersCollect(void)
{
    NVB0CC_CTRL_PMA_STREAM_UPDATE_GET_PUT_PARAMS params = {
        .bytesConsumed         = uBytesToRelease,
        .bUpdateAvailableBytes = NV_TRUE,
        .bWait                 = NV_FALSE,      // the driver would wait inside the GPU's firmware; we wait here
        .pmaChannelIdx         = uPmaChannel,
    };
    const volatile NvU32 *pBytesAvailable = bytesAvailable.address;

    if (!bCounting) {
        fprintf(stderr, "hwcounters: not counting; call hwcountersBegin() first\n");
        return -1;
    }
    NV_STATUS status = rm_control(&rmClient, hProfiler, NVB0CC_CTRL_CMD_PMA_STREAM_UPDATE_GET_PUT, &params, sizeof(params));
    if (status != NV_OK) {
        fprintf(stderr, "hwcounters: asking the PMA for its byte count failed: %s\n", nvstatusToString(status));
        return -1;
    }
    uBytesToRelease = 0;
    for (int tries = 0; *pBytesAvailable == NVB0CC_AVAILABLE_BYTES_DEFAULT_VALUE; tries++) {
        if (tries == 2000) {                    // 0.2 s; the answer normally takes microseconds
            fprintf(stderr, "hwcounters: the PMA did not report its byte count\n");
            return -1;
        }
        usleep(100);
    }
    NvU64 uNewBytes = *pBytesAvailable;

    if (params.bOverflowStatus) {
        bOverflowed = true;
    }
    if (uRecordBytes + uNewBytes > uRecordCapacity) {
        NvU64 uBiggerCapacity = 2 * (uRecordBytes + uNewBytes);
        NvU8 *pBigger         = realloc(pRecords, uBiggerCapacity);

        if (pBigger == NULL) {
            fprintf(stderr, "hwcounters: out of memory for %llu MiB of records\n", (unsigned long long)(uBiggerCapacity >> 20));
            return -1;
        }
        pRecords        = pBigger;
        uRecordCapacity = uBiggerCapacity;
    }

    // The new bytes start at uRingPosition and may continue at the start of the ring.
    NvU64 uUntilRingEnd = ring.length - uRingPosition;
    NvU64 uFirstPart    = (uNewBytes < uUntilRingEnd) ? uNewBytes : uUntilRingEnd;

    memcpy(pRecords + uRecordBytes, (const NvU8 *)ring.address + uRingPosition, uFirstPart);
    memcpy(pRecords + uRecordBytes + uFirstPart, ring.address, uNewBytes - uFirstPart);
    uRecordBytes   += uNewBytes;
    uRingPosition   = (uRingPosition + uNewBytes) % ring.length;
    uBytesToRelease = uNewBytes;
    return 0;
}


// ---- 5. the end ---------------------------------------------------------------------------------
//
// The two kinds of record. The id tells them apart.
// integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/tegra/dev/sochwpm/hwpmrecordformat.h:147 - struct ModeCRecordRaw, with a bit diagram below it
// integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/tegra/dev/sochwpm/hwpmrecordformat.h:320 - struct PmaRecordRaw

// What a perfmon sends on every pulse.
typedef struct
{
    NvU16 uCyclesLow;       // the perfmon's own count of clock cycles, bits 15:0
    NvU8  uCyclesHigh;      // bits 23:16
    NvU8  uPulsesLow;       // pulses received so far, bits 7:0
    NvU8  uPulsesHigh;      // bits 15:8
    NvU8  uIdLow;           // our number for the perfmon, bits 7:0
    NvU16 uFlags;           // bits 11:9: the id's bits 10:8. Bit 12: records before this one were dropped
    NvU16 counts[COUNTERS_PER_PERFMON];     // counted since this perfmon's previous record
} perfmon_record_t;

// What the PMA adds on every pulse.
typedef struct
{
    NvU8  unused[5];
    NvU8  uIdLow;           // with the bits in uFlags: 0x7FF
    NvU16 uFlags;
    NvU32 unusedTriggerCounts[2];
    NvU32 uPulses;          // pulses sent so far
    NvU32 unusedBookmark;
    NvU64 uTime;            // the GPU's clock in nanoseconds ("PTIMER"), the clock of %globaltimer
} pma_record_t;

_Static_assert(sizeof(perfmon_record_t) == RECORD_BYTES, "perfmon record layout");
_Static_assert(sizeof(pma_record_t) == RECORD_BYTES, "PMA record layout");

// The clock counts in steps of 32 ns, and NVIDIA's reader keeps bits 60:5:
// integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/tegra/dev/sochwpm/hwpmrecordformat.h:384 - PmaRecordSoc::GetPtimer
#define TIME_BITS 0x1FFFFFFFFFFFFFE0ULL

// One perfmon in one snapshot.
typedef struct
{
    NvU32 bArrived;         // 0: its record for this pulse is missing
    NvU32 uCycles;          // clock cycles since its previous record
    NvU32 counts[COUNTERS_PER_PERFMON];
} sample_t;

// Sorts the records into snapshots, prints the totals and writes the CSV file.
//
// One pulse makes one record in every perfmon and one in the PMA, but they do not arrive side by
// side: records of neighbouring pulses interleave, and some go missing. The pulse number ties them
// together. Both counts start at 0 with bind, so the PMA's record with pulses = k and the perfmons'
// records with pulses = k are one snapshot. The first pulse only marks the start: what the counters
// held before it was counted while they were being set up.
//
// 4080, in no source: when one of its 16-bit counters reaches 0xF000, a perfmon sends an extra record
// by itself and starts all its counters from 0. Such a "spill" record carries the pulse number of the
// perfmon's previous record; its counts belong to the next pulse.
// 4080: a perfmon that cannot send (the PMA is busy) keeps counting, and its next record holds all the
// intervals it missed. But a counter stops at 0xFFFF: after a gap of 0.9 ms the always-1 wire's
// count read 65535 for 1.4 million cycles. Such counts are reported as "at their limit".
static bool writeSnapshots(const char *pCsvPath)
{
    const NvU32 uPerfmonCount = uSetCount * uFbpCount;
    const NvU64 uRecordCount  = uRecordBytes / RECORD_BYTES;
    NvU64       uFirstPulse   = 0;
    NvU64       uLastPulse    = 0;

    // What each perfmon's previous record said, and the spilled counts that wait for its next pulse.
    NvU64 pulsesReceived[MAX_PERFMONS]                = { 0 };
    NvU32 lastCycles[MAX_PERFMONS]                    = { 0 };
    NvU32 spilled[MAX_PERFMONS][COUNTERS_PER_PERFMON] = { 0 };
    NvU64 totals[MAX_PERFMONS][COUNTERS_PER_PERFMON]  = { 0 };
    NvU64 totalCycles[MAX_PERFMONS]                   = { 0 };
    NvU64 uDroppedFlags                               = 0;
    NvU64 uUnknownRecords                             = 0;
    NvU64 uCountsAtLimit                              = 0;

    // Which pulses do the PMA's records cover?
    for (NvU64 r = 0; r < uRecordCount; r++) {
        const pma_record_t *pPma = (const pma_record_t *)(pRecords + r * RECORD_BYTES);
        NvU32               uId  = pPma->uIdLow | ((NvU32)(pPma->uFlags & 0x0E00) >> 1);

        if (uId != PMA_RECORD_ID || pPma->uPulses == 0) {
            continue;
        }
        if (uFirstPulse == 0 || pPma->uPulses < uFirstPulse) {
            uFirstPulse = pPma->uPulses;
        }
        if (pPma->uPulses > uLastPulse) {
            uLastPulse = pPma->uPulses;
        }
    }
    if (uLastPulse == uFirstPulse) {
        fprintf(stderr, "hwcounters: fewer than two pulses were recorded\n");
        return false;
    }

    // Pulse uFirstPulse is the starting point; every later one closes a snapshot.
    const NvU64 uSnapshotCount = uLastPulse - uFirstPulse;
    NvU64       uStartTime     = 0;
    NvU64      *pTimes         = calloc(uSnapshotCount, sizeof(NvU64));     // 0: the PMA's record is missing
    sample_t   *pSamples       = calloc(uSnapshotCount * uPerfmonCount, sizeof(sample_t));

    if (pTimes == NULL || pSamples == NULL) {
        fprintf(stderr, "hwcounters: out of memory for %llu snapshots\n", (unsigned long long)uSnapshotCount);
        free(pTimes);
        free(pSamples);
        return false;
    }

    // Put every record where its pulse number says.
    for (NvU64 r = 0; r < uRecordCount; r++) {
        const perfmon_record_t *pRecord = (const perfmon_record_t *)(pRecords + r * RECORD_BYTES);
        const pma_record_t     *pPma    = (const pma_record_t *)pRecord;
        NvU32                   uId     = pRecord->uIdLow | ((NvU32)(pRecord->uFlags & 0x0E00) >> 1);

        if (uId == PMA_RECORD_ID) {
            if (pPma->uPulses == uFirstPulse) {
                uStartTime = pPma->uTime & TIME_BITS;
            } else if (pPma->uPulses > uFirstPulse && pPma->uPulses <= uLastPulse) {
                pTimes[pPma->uPulses - uFirstPulse - 1] = pPma->uTime & TIME_BITS;
                uDroppedFlags += (pPma->uFlags >> 12) & 1;
            }
            continue;
        }
        if (uId < FIRST_PERFMON_ID || uId >= FIRST_PERFMON_ID + uPerfmonCount) {
            uUnknownRecords++;
            continue;
        }
        NvU32 p        = uId - FIRST_PERFMON_ID;
        NvU32 uPulses  = pRecord->uPulsesLow | ((NvU32)pRecord->uPulsesHigh << 8);
        NvU32 uCycles  = pRecord->uCyclesLow | ((NvU32)pRecord->uCyclesHigh << 16);

        // The record holds the lowest 16 bits of the pulse number. How far they moved since the
        // perfmon's previous record gives the full number.
        NvU64 uPulsesSinceLast = (uPulses - pulsesReceived[p]) & 0xFFFF;
        NvU64 uPulse           = pulsesReceived[p] + uPulsesSinceLast;

        if (uPulsesSinceLast == 0) {                    // a spill record
            for (NvU32 c = 0; c < COUNTERS_PER_PERFMON; c++) {
                spilled[p][c] += pRecord->counts[c];
            }
            continue;
        }
        if (uPulse > uFirstPulse && uPulse <= uLastPulse) {
            sample_t *pSample = &pSamples[(uPulse - uFirstPulse - 1) * uPerfmonCount + p];

            pSample->bArrived = 1;
            pSample->uCycles  = (uCycles - lastCycles[p]) & 0xFFFFFF;
            totalCycles[p]   += pSample->uCycles;
            for (NvU32 c = 0; c < COUNTERS_PER_PERFMON; c++) {
                pSample->counts[c] = pRecord->counts[c] + spilled[p][c];
                totals[p][c]      += pSample->counts[c];
                uCountsAtLimit    += (pRecord->counts[c] == 0xFFFF);
            }
        }
        pulsesReceived[p] = uPulse;
        lastCycles[p]     = uCycles;
        memset(spilled[p], 0, sizeof(spilled[p]));
    }

    // The CSV file. A time or a record that is missing leaves its columns empty.
    FILE *pCsv        = (pCsvPath != NULL) ? fopen(pCsvPath, "w") : NULL;
    NvU64 uIncomplete = 0;
    NvU64 uEndTime    = 0;
    NvU64 uPrevious   = uStartTime;

    if (pCsvPath != NULL && pCsv == NULL) {
        perror(pCsvPath);
    }
    if (pCsv != NULL) {
        fprintf(pCsv, "snapshot,gpu_time_ns,interval_ns,complete");
        for (NvU32 p = 0; p < uPerfmonCount; p++) {
            const signal_set_t *pSet = &sets[p / uFbpCount];

            fprintf(pCsv, ",fbp%u:%s.cycles", fbps[p % uFbpCount], pSet->perfmon);
            for (NvU32 c = 0; c < pSet->uCounterCount; c++) {
                fprintf(pCsv, ",fbp%u:%s", fbps[p % uFbpCount], pSet->counters[c].name);
            }
        }
        fprintf(pCsv, "\n");
    }
    for (NvU64 s = 0; s < uSnapshotCount; s++) {
        const sample_t *pSnapshot = &pSamples[s * uPerfmonCount];
        bool            bComplete = (pTimes[s] != 0);

        for (NvU32 p = 0; p < uPerfmonCount; p++) {
            bComplete = bComplete && pSnapshot[p].bArrived;
        }
        if (!bComplete) {
            uIncomplete++;
        }
        if (pTimes[s] != 0) {
            uEndTime = pTimes[s];
        }
        if (pCsv == NULL) {
            continue;
        }

        fprintf(pCsv, "%llu,", (unsigned long long)(s + 1));
        if (pTimes[s] != 0) {
            fprintf(pCsv, "%llu", (unsigned long long)pTimes[s]);
        }
        fprintf(pCsv, ",");
        if (pTimes[s] != 0 && uPrevious != 0) {
            fprintf(pCsv, "%llu", (unsigned long long)(pTimes[s] - uPrevious));
        }
        fprintf(pCsv, ",%d", bComplete ? 1 : 0);
        uPrevious = pTimes[s];

        for (NvU32 p = 0; p < uPerfmonCount; p++) {
            NvU32 uCounterCount = sets[p / uFbpCount].uCounterCount;

            if (pSnapshot[p].bArrived) {
                fprintf(pCsv, ",%u", pSnapshot[p].uCycles);
            } else {
                fprintf(pCsv, ",");
            }
            for (NvU32 c = 0; c < uCounterCount; c++) {
                if (pSnapshot[p].bArrived) {
                    fprintf(pCsv, ",%u", pSnapshot[p].counts[c]);
                } else {
                    fprintf(pCsv, ",");
                }
            }
        }
        fprintf(pCsv, "\n");
    }
    if (pCsv != NULL) {
        fclose(pCsv);
    }
    free(pTimes);
    free(pSamples);

    // The totals, on stderr: for every PERFMON:WHAT one line per signal and one column per FBP.
    double seconds = (uStartTime != 0 && uEndTime > uStartTime) ? (double)(uEndTime - uStartTime) / 1e9 : 0.0;

    fprintf(stderr, "%llu snapshots over %.3f ms, %.0f ns apart on average; %llu incomplete\n",
            (unsigned long long)uSnapshotCount, seconds * 1e3, seconds * 1e9 / (double)uSnapshotCount,
            (unsigned long long)uIncomplete);
    if (bOverflowed) {
        fprintf(stderr, "WARNING: the buffer filled up and records were lost; use a longer period, fewer perfmons,\n"
                        "         a larger buffer, or call hwcountersCollect() more often\n");
    }
    if (uDroppedFlags != 0 || uUnknownRecords != 0) {
        fprintf(stderr, "WARNING: the PMA flagged dropped records %llu times; %llu records had an unknown id\n",
                (unsigned long long)uDroppedFlags, (unsigned long long)uUnknownRecords);
    }
    if (uCountsAtLimit != 0) {
        fprintf(stderr, "WARNING: %llu counts were at their limit of 65535 after a gap in the records; the true counts are higher\n",
                (unsigned long long)uCountsAtLimit);
    }
    for (NvU32 s = 0; s < uSetCount; s++) {
        fprintf(stderr, "\n%s   total\n  %-60s", sets[s].text, "signal");
        for (NvU32 f = 0; f < uFbpCount; f++) {
            fprintf(stderr, "      FBP %u", fbps[f]);
        }
        fprintf(stderr, "\n  %-60s", "clock cycles");
        for (NvU32 f = 0; f < uFbpCount; f++) {
            fprintf(stderr, " %10llu", (unsigned long long)totalCycles[s * uFbpCount + f]);
        }
        for (NvU32 c = 0; c < sets[s].uCounterCount; c++) {
            fprintf(stderr, "\n  %-60s", sets[s].counters[c].name);
            for (NvU32 f = 0; f < uFbpCount; f++) {
                fprintf(stderr, " %10llu", (unsigned long long)totals[s * uFbpCount + f][c]);
            }
        }
        fprintf(stderr, "\n");
    }
    return pCsvPath == NULL || pCsv != NULL;
}

int hwcountersEnd(
    const char *pCsvPath                    // in, NULL for no file
)
{
    if (!bCounting) {
        fprintf(stderr, "hwcounters: not counting; call hwcountersBegin() first\n");
        return -1;
    }

    // What was counted since the last pulse is only sent with the next one: wait for it.
    usleep(uPeriod / 500 + 1);

    // Stop the pulse and switch the perfmons off, then have the PMA write out the records it holds
    // back to write several at once. The perfmons go off before the last records are collected,
    // because a perfmon sends spill records even without the pulse.
    queueWrite(NV_PERF_PMASYS_TRIGGER_CONFIG_USER(uPmaChannel),
               DRF_DEF(_PERF, _PMASYS_TRIGGER_CONFIG_USER, _PMA_PULSE, _DISABLE) |
               DRF_DEF(_PERF, _PMASYS_TRIGGER_CONFIG_USER, _RECORD_STREAM, _ENABLE), NV_U32_MAX);
    for (NvU32 p = 0; p < uSetCount * uFbpCount; p++) {
        const signal_set_t *pSet = &sets[p / uFbpCount];

        queueWrite(NV_PERF_PMMFBP_CONTROL(pSet->uPerfmonIndex) + fbps[p % uFbpCount] * pSet->uPerfmonStride,
                   DRF_DEF(_PERF, _PMMFBP_CONTROL, _MODE, _DISABLE), NV_U32_MAX);
    }
    queueWrite(NV_PERF_PMASYS_CHANNEL_CONTROL_USER(uPmaChannel),
               DRF_DEF(_PERF, _PMASYS_CHANNEL_CONTROL_USER, _STREAM, _ENABLE) |
               DRF_DEF(_PERF, _PMASYS_CHANNEL_CONTROL_USER, _FLUSH_COALESCE_FIFO, _DOIT), NV_U32_MAX);
    sendWrites();
    usleep(1000);                                       // the flush reaches memory much sooner than this

    // Collect until nothing new arrives.
    for (int i = 0; i < 20; i++) {
        NvU64 uBytesBefore = uRecordBytes;

        if (hwcountersCollect() != 0 || uRecordBytes == uBytesBefore) {
            break;
        }
    }

    // The driver puts the perfmons and the PMA back by itself, but not what lies outside them.
    // 4080: the blocks' select registers and FE_PERFMON kept their values into the next count; all
    // other registers written here read 0 again. So those two are switched off, as NVIDIA's test does:
    // integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/gpu/perfmon/gm10xpm.cpp:589
    for (NvU32 p = 0; p < uSetCount * uFbpCount; p++) {
        const signal_set_t *pSet = &sets[p / uFbpCount];

        for (NvU32 c = 0; c < pSet->uCounterCount; c++) {
            const signal_t *pCounter = &pSet->counters[c];

            if (pCounter->uSelectMask != 0) {
                queueWrite(pCounter->uSelectOffset + fbps[p % uFbpCount] * pCounter->uSelectStride, 0,
                           pCounter->uSelectMask);
            }
        }
    }
    queueWrite(NV_PGRAPH_PRI_FE_PERFMON, DRF_DEF(_PGRAPH, _PRI_FE_PERFMON, _ENABLE, _DISABLE),
               DRF_SHIFTMASK(NV_PGRAPH_PRI_FE_PERFMON_ENABLE));
    sendWrites();
    closeProfiler();
    bCounting = false;

    bool bWritten = writeSnapshots(pCsvPath);

    free(pRecords);
    pRecords        = NULL;
    uRecordCapacity = 0;
    return bWritten ? 0 : -1;
}
