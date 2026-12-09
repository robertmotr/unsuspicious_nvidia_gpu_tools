#include <cstdio>
#include <cstring>

#include "amap.h"

// NVIDIA's two libraries, compiled from nvidia_source/drivers/common/{amaplib,dram_hal}
#include "amap_v1.h"
#include "hal_v1.h"

#include "ada/ad102/hwproject.h" // AD102's chip constants: NV_SCAL_LITTER_NUM_LTC_PER_FBP

extern "C" {
#include <nvmisc.h>                         // nvPopCount64
#include <ctrl/ctrl2080/ctrl2080fb.h>       // NV2080_CTRL_CMD_FB_GET_INFO_V2
#include <ctrl/ctrl2080/ctrl2080mc.h>       // NV2080_CTRL_CMD_MC_GET_ARCH_INFO
#include "rm_client.h"
}

using namespace AMAPLIB_HW;

// integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/gpu/framebuf/gpufb.cpp:734 - a GDDR6/GDDR6X burst is 32 bytes per pseudo channel
// integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/gpu/framebuf/gpufb.cpp:318 - and MODS counts it in beats of 2 bytes
#define BYTES_PER_BURST 32
#define BYTES_PER_BEAT  2

// Asks the driver, as an ordinary user, how the memory of GPU 0 is laid out.
static int queryConf(
    amap_conf_t    *pAmapConf               // out
)
{
    rm_client_t                         rmClient;
    NV2080_CTRL_MC_GET_ARCH_INFO_PARAMS archInfo;
    NV2080_CTRL_FB_GET_INFO_V2_PARAMS   fbInfo;

    if (rm_client_open(&rmClient, 0 /* GPU 0 */ ) != NV_OK) 
    {
        return -1;
    }

    memset(&archInfo, 0, sizeof(archInfo));
    NV_STATUS archStatus = rm_control(&rmClient, rmClient.hSubdevice, NV2080_CTRL_CMD_MC_GET_ARCH_INFO,
                                      &archInfo, sizeof(archInfo));

    memset(&fbInfo, 0, sizeof(fbInfo));
    fbInfo.fbInfoListSize      = 10;
    fbInfo.fbInfoList[0].index = NV2080_CTRL_FB_INFO_INDEX_LTC_COUNT;
    fbInfo.fbInfoList[1].index = NV2080_CTRL_FB_INFO_INDEX_LTC_MASK;
    fbInfo.fbInfoList[2].index = NV2080_CTRL_FB_INFO_INDEX_LTS_COUNT;
    fbInfo.fbInfoList[3].index = NV2080_CTRL_FB_INFO_INDEX_FBP_COUNT;
    fbInfo.fbInfoList[4].index = NV2080_CTRL_FB_INFO_INDEX_FBP_MASK;
    fbInfo.fbInfoList[5].index = NV2080_CTRL_FB_INFO_INDEX_PARTITION_COUNT;     // the driver calls FBPAs "partitions" here
    fbInfo.fbInfoList[6].index = NV2080_CTRL_FB_INFO_INDEX_PARTITION_MASK;
    fbInfo.fbInfoList[7].index = NV2080_CTRL_FB_INFO_INDEX_DRAM_PAGE_STRIDE;
    fbInfo.fbInfoList[8].index = NV2080_CTRL_FB_INFO_INDEX_RAM_TYPE;
    fbInfo.fbInfoList[9].index = NV2080_CTRL_FB_INFO_INDEX_RAM_SIZE;
    NV_STATUS fbStatus = rm_control(&rmClient, rmClient.hSubdevice, NV2080_CTRL_CMD_FB_GET_INFO_V2,
                                    &fbInfo, sizeof(fbInfo));

    rm_client_close(&rmClient);

    if (archStatus != NV_OK) {
        fprintf(stderr, "amap: the driver did not say which chip this is: %s\n", nvstatusToString(archStatus));
        return -1;
    }
    if (fbStatus != NV_OK) {
        fprintf(stderr, "amap: the driver did not describe the memory: %s\n", nvstatusToString(fbStatus));
        return -1;
    }

    if (archInfo.architecture != NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_AD100) {
        fprintf(stderr, "amap: GPU 0 is not an Ada (RTX 40xx) chip (architecture 0x%x)\n", archInfo.architecture);
        return -1;
    }

    // same order as the questions above
    uint64_t uLtcCount       = fbInfo.fbInfoList[0].data;
    uint64_t uLtcMask        = fbInfo.fbInfoList[1].data;
    uint64_t uLtsCount       = fbInfo.fbInfoList[2].data;
    uint64_t uFbpCount       = fbInfo.fbInfoList[3].data;
    uint64_t uFbpMask        = fbInfo.fbInfoList[4].data;
    uint64_t uFbpaCount      = fbInfo.fbInfoList[5].data;
    uint64_t uFbpaMask       = fbInfo.fbInfoList[6].data;
    uint64_t uDramPageStride = fbInfo.fbInfoList[7].data;
    uint64_t uRamType        = fbInfo.fbInfoList[8].data;
    uint64_t uRamSizeKb      = fbInfo.fbInfoList[9].data;

    // both are divided by below
    if (uLtcCount == 0 || uFbpaCount == 0) {
        fprintf(stderr, "amap: the driver reports no memory on GPU 0\n");
        return -1;
    }

    memset(pAmapConf, 0, sizeof(*pAmapConf));

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/mem_sys/mem_sys.c:163 - RM gives amaplib the active LTC count
    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/kernel/gpu/mem_sys/kern_mem_sys_ctrl.c:482 - LTC_COUNT is that same count
    pAmapConf->uNumPartitions = uLtcCount;

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/mem_sys/mem_sys.c:164 - RM gives amaplib the slices per LTC
    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/mem_sys/arch/fermi/mem_sys_gf100.c:5516 - LTS_COUNT = LTCs * slices per LTC
    pAmapConf->uNumL2Slices = uLtsCount / uLtcCount;

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/mem_sys/arch/fermi/mem_sys_partition_gf100.c:1754 - RM: from register NV_PFB_FBPA_CFG1, field BANK
    // ROOT ONLY. 4080: the driver refuses to read NV_PFB_FBPA_CFG1 (0x009A0204) for an ordinary user, and the query that should say it is a stub:
    // open-gpu-kernel-modules/src/nvidia/src/kernel/gpu/mem_sys/kern_mem_sys_ctrl.c:652 - BANK_COUNT always answers 1
    // With root: rm_read_register(&rmClient, NV_PFB_FBPA_CFG1, &cfg1); banks = 1 << (DRF_VAL(_PFB_FBPA, _CFG1, _BANK, cfg1) + 2).
    // 16 is what the GDDR6 standard gives every chip size (JESD250D, table 19, "Number Banks").
    pAmapConf->uNumBanks = 16;

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/mem_sys/arch/fermi/mem_sys_partition_gf100.c:1813 - RM: 4 << COL, a field of NV_PFB_FBPA_CFG1 (root only)
    // ^^^^ this would settle if its actually 2kb or 4kb but we need root
    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/mem_sys/arch/fermi/mem_sys_partition_gf100.c:1672 - DRAM_PAGE_STRIDE = (8 << COL) * FBPAs: the same COL, no root
    pAmapConf->uDramPageSize = uDramPageStride / uFbpaCount / 2;

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/mem_sys/mem_sys.c:197 - RM: 2 for GDDR5X, GDDR6 and GDDR6X
    pAmapConf->uNumPseudoChannels = 2;

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/mem_sys/mem_sys.c:184 - RM: true when the chip has 2 FBPAs per FBP
    // RM reads that from register NV_PTOP_SCAL_NUM_FBPA_PER_FBP (0x00022458), root only (4080: refused). The two counts say the same.
    pAmapConf->bTwoFBPAsPerFB = (uFbpaCount == 2 * uFbpCount);

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/mem_sys/mem_sys.c:179 - RM: whether DRAM ECC is running
    // Hardcoded off (the 4080 answers 0 when asked, NV2080_CTRL_FB_INFO_FBPA_ECC_ENABLED).
    pAmapConf->bEccOn = 0;

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/mem_sys/arch/pascal/mem_sys_ecc_gp102.c:251 - RM: "balanced" when every FBP has exactly one LTC
    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/kernel/gpu/mem_sys/kern_mem_sys_ctrl.c:577 - LTC_MASK holds NV_SCAL_LITTER_NUM_LTC_PER_FBP bits per FBP
    // (RM also wants a fuse, NV_FUSE_CTRL_OPT_HALF_FBPA, to be clear. Fuses are root only; a 4080 or 4090 has 2 LTCs per FBP anyway.)
    pAmapConf->bBalancedLtc = 1;
    for (uint64_t uFbp = 0; (uFbpMask >> uFbp) != 0; uFbp++) {
        uint64_t bFbpExists     = (uFbpMask >> uFbp) & 1;
        uint64_t uLtcsOfThisFbp = (uLtcMask >> (uFbp * NV_SCAL_LITTER_NUM_LTC_PER_FBP)) &
                                  ((1 << NV_SCAL_LITTER_NUM_LTC_PER_FBP) - 1);

        if (bFbpExists && nvPopCount64(uLtcsOfThisFbp) != 1) {
            pAmapConf->bBalancedLtc = 0;
        }
    }

    pAmapConf->uLtcMask      = uLtcMask;
    pAmapConf->uFbpaMask     = uFbpaMask;
    pAmapConf->uRamType      = uRamType;
    pAmapConf->uRamSizeBytes = uRamSizeKb * 1024;
    return 0;
}

// Configures amaplib the way RM does.
// integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/mem_sys/arch/pascal/mem_sys_ecc_gp100.c:169 - memsysEccConfigureAmap_GP100
static void *createAmapLib(const amap_conf_t *pAmapConf)
{
    ConfParamsV1 conf;
    memset(&conf, 0, sizeof(conf));

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/sim/sim.pl (line 565)
    // adlit1 litter chosen

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/gpu/include/gpulist.h (lines 241-246)
    // seems like a GALIT2Framebuffer is created, suggests that litter is GALIT2

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/inc/physical/gpu/mem_sys/mem_sys.h (line 6140)
    // seems like ada selects for GALIT2 litter

    // overall its likely the litter is GALIT2
    conf.litter            = LITTER_GALIT2;
    conf.numPartitions     = pAmapConf->uNumPartitions;
    conf.numSlices         = pAmapConf->uNumL2Slices;
    conf.numBanks          = pAmapConf->uNumBanks;
    conf.dramPageSize      = pAmapConf->uDramPageSize;
    conf.numPseudoChannels = pAmapConf->uNumPseudoChannels;
    conf.b2PAsPerFb        = pAmapConf->bTwoFBPAsPerFB;
    conf.isECCOn           = pAmapConf->bEccOn;

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/inc/physical/gpu/mem_sys/mem_sys.h:6291 - 0 on every chip before Hopper
    conf.numExtBanks       = 0;

    // conf.numFBs and conf.numSlicesFS stay 0: RM does not set them either, and GALIT2 never reads them
    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/common/amaplib/src/galit2.cpp:291 - configAmap copies every field but those two
    conf.numFBs = 0;
    conf.numSlicesFS = 0;

    void *pAmapLib = configNewAmapV1(&conf);
    if (pAmapLib == NULL) {
        return NULL;
    }

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/mem_sys/arch/pascal/mem_sys_ecc_gp100.c:201 - RM turns balanced mode on afterwards
    if (pAmapConf->bBalancedLtc) {
        configAmapBalancedLTCFS(pAmapLib, true);
    }

    // RM's last step, configAmapSlicesFSV1 (mem_sys_ecc_gp100.c:205), is left out: it does nothing for GALIT2
    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/common/amaplib/src/amaplib_v1.cpp:6341

    return pAmapLib;
}

// Configures dram_hal the way MODS does.
// integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/gpu/framebuf/amapv1fb.cpp:371 - AmapV1FrameBuffer::InitDramHal
static void *createDramHal(const amap_conf_t *pAmapConf)
{
    DramConfParamsV1 conf;
    memset(&conf, 0, sizeof(conf));

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/common/dram_hal/src/hal_v1.cpp:274 - both types run the same code
    conf.type              = DRAM_TYPE_GDDR6X;
    if (pAmapConf->uRamType == NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR6) {
        conf.type          = DRAM_TYPE_GDDR6;
    }
    conf.litter            = LITTER_GALIT2;
    conf.numPseudoChannels = pAmapConf->uNumPseudoChannels;

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/gpu/framebuf/amapv1fb.cpp:408 - MODS: beats in one burst
    conf.burstLength       = BYTES_PER_BURST / BYTES_PER_BEAT;

    conf.numRanks          = 1;         // GDDR has one rank; dram_hal asserts on anything else (gddr5x.cpp:148)
    conf.numBanksPerRank   = pAmapConf->uNumBanks;
    conf.fsLtcMask         = pAmapConf->uLtcMask;
    conf.fsFbioMask        = pAmapConf->uFbpaMask;
    conf.fsHalfFbpaEnMask  = 0;         // a fuse (root only); the GDDR code never reads it

    return configNewDramHalV1(&conf);
}

int amapDecodePhysicalAddr(
    uint64_t        uPhysicalAddress,       // in
    amap_conf_t    *pAmapConf,              // out
    amap_mapping_t *pPhysicalMapping        // out
)
{
    // The layout of a card cannot change while a program runs, so the driver is asked once.
    static amap_conf_t queriedConf;
    static bool        bQueried = false;

    if (!bQueried) {
        if (queryConf(&queriedConf) != 0) {
            return -1;
        }
        bQueried = true;
    }
    *pAmapConf = queriedConf;

    memset(pPhysicalMapping, 0, sizeof(*pPhysicalMapping));

    // Both handles are only the numbers of *pAmapConf in NVIDIA's own structs, so they are built
    // for each call instead of being kept: this function then needs no setup and no cleanup call.
    void *pAmapLib = createAmapLib(pAmapConf);
    void *pDramHal = createDramHal(pAmapConf);
    if (pAmapLib == NULL || pDramHal == NULL) {
        fprintf(stderr, "amap: out of memory\n");
        return -1;
    }

    MemParamsV1 mem;
    memset(&mem, 0, sizeof(mem));

    // open-gpu-kernel-modules/kernel-open/nvidia-uvm/uvm_turing_mmu.c:106 - every CUDA mapping gets kind GENERIC_MEMORY
    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/common/amaplib/src/amaplib_v1.cpp:8934 - only depth+stencil and sparse textures map to another kind
    mem.pteKind      = PTE_KIND_BLOCKLINEAR_GENERIC;

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/common/amaplib/src/galit2.cpp:1303 - every page size takes the same path, so this does not matter
    mem.pageSize     = PAGESIZE_64K;

    mem.aperture     = APERTURE_LOCAL;               // this will always be vidmem
    mem.remoteSwizid = 0;                            // no MIG enabled

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/gpu/framebuf/amapv1fb.cpp:666 - amaplib works in columns of 4 bytes; MODS rounds down and keeps the rest
    const uint64_t uColumnAddress = uPhysicalAddress & ~(uint64_t)3;
    const uint64_t uByteInColumn  = uPhysicalAddress & 3;

    // The calls below are the ones MODS makes to decode an address:
    // integdev_gpu_drv/integ/gpu_drv/stage_rel/diag/mods/gpu/framebuf/amapv1fb.cpp:657 - AmapV1FrameBuffer::DecodeAddress

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/common/amaplib/src/galit2.cpp:3102 - computeRBC16b: bank, row and column
    DramParamsV1 dram;
    memset(&dram, 0, sizeof(dram));
    mapPaToDramV1(pAmapLib, &mem, uColumnAddress, &dram);

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/common/amaplib/src/galit2.cpp:5848 - changes nothing for kind GENERIC; called because MODS does (amapv1fb.cpp:677)
    addFBRawInToDRAMV1(pAmapLib, &mem, &dram);

    pPhysicalMapping->uDramPartition     = dram.partition;
    pPhysicalMapping->uDramSubPartition  = dram.subPartition;
    pPhysicalMapping->uDramPseudoChannel = dram.pseudoChannel;
    pPhysicalMapping->uDramBank          = dram.bank;
    pPhysicalMapping->uDramRow           = dram.row;
    pPhysicalMapping->uDramColumn        = dram.column;

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/common/amaplib/src/galit2.cpp:2200 - commoncalcSlice4Local: slice and line number
    XbarParamsV1 xbar;
    memset(&xbar, 0, sizeof(xbar));
    mapPaToXbarV1(pAmapLib, &mem, uColumnAddress, &xbar);

    pPhysicalMapping->uLTCXbarSlice = xbar.slice;
    pPhysicalMapping->uLTCXbarPadr  = xbar.padr;
    pPhysicalMapping->uL2SectorMask = xbar.l2SectorMask;

    // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/common/dram_hal/src/gddr5x.cpp:146 - mapDramHal: hardware LTC = the n-th set bit of the LTC mask,
    // FBPA = that / 2, chip = that % 2, burst = column / 8. The bit offset picks the bit of the 4-byte column we ask the pin of.
    HwParamsV1 hw;
    memset(&hw, 0, sizeof(hw));
    getDramHalMappingV1(pDramHal, uByteInColumn * 8, &dram, &hw);

    pPhysicalMapping->uHwLtc          = hw.ltcId;
    pPhysicalMapping->uHwFbpa         = hw.fbioId;
    pPhysicalMapping->uHwSubPartition = hw.subp;
    pPhysicalMapping->uBurst          = hw.column;
    pPhysicalMapping->uBeat           = hw.beat;
    pPhysicalMapping->uPin            = hw.pin;

    freeDramConfV1(pDramHal);
    freeAmapConfV1(pAmapLib);
    return 0;
}
