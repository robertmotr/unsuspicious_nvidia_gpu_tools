/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2006-2021 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#include "core/core.h"
#include "gpu/gpu.h"
#include "os/os.h"
#include "gpu/mem_sys/mem_sys.h"
#include "gpu/mem_sys/kern_mem_sys.h"
#include "gpu/vbios/bios.h"
#include "memdesc.h"
#include "objseq.h"

#include "gpu/devinit/devinit.h"
#include "gpu/mem_sys/mem_sys_partition.h"
#include "fermi/fermi_clk.h"
#include "fermi/fermi_fb.h"

#include "kepler/gk104/dev_fb.h"
#include "kepler/gk104/dev_fbpa.h"
#include "kepler/gk104/dev_fbpa_addendum.h"
#include "kepler/gk104/dev_fbpa_off.h"
#include "kepler/gk104/dev_master.h"
#include "kepler/gk104/dev_top.h"
#include "kepler/gk104/hwproject.h"

//
// From the GF100 manual pri_fbpa.ref:
// NV_PFB_FBPA_FBIO_SPARE[28] - USE_EXTENDED_QUSE
// Extended quse mode. If this mode is enabled quse will be extended
// and become less timing critical w/ regard to the strobe edges. (Bug #509926)
//
#ifndef NV_PFB_FBPA_FBIO_SPARE_EXTENDED_QUSE_MODE
#define NV_PFB_FBPA_FBIO_SPARE_EXTENDED_QUSE_MODE            28:28 /* RWIVF */
#endif
#ifndef NV_PFB_FBPA_FBIO_SPARE_EXTENDED_QUSE_MODE_OFF
#define NV_PFB_FBPA_FBIO_SPARE_EXTENDED_QUSE_MODE_OFF   0x00000000 /* RWI-V */
#endif
#ifndef NV_PFB_FBPA_FBIO_SPARE_EXTENDED_QUSE_MODE_ON
#define NV_PFB_FBPA_FBIO_SPARE_EXTENDED_QUSE_MODE_ON    0x00000001 /* RW--V */
#endif

// Remove this once the field values are defined in dev_trim.ref.
#ifndef NV_PTRIM_SYS_FBIO_CFG_CFG10_RCVR_SEL_LEGACY_SCHMITT
#define NV_PTRIM_SYS_FBIO_CFG_CFG10_RCVR_SEL_LEGACY_SCHMITT       NV_PFB_FBPA_FBIO_CFG10_RCVR_SEL_LEGACY_SCHMITT
#endif

#ifndef NV_PTRIM_SYS_FBIO_CFG_CFG10_RCVR_SEL_LEGACY_RX
#define NV_PTRIM_SYS_FBIO_CFG_CFG10_RCVR_SEL_LEGACY_RX            NV_PFB_FBPA_FBIO_CFG10_RCVR_SEL_LEGACY_RX
#endif

//
// Value that adds one to each lane in the quse delay and
// the barrell shift per channel respectively.
// CAUTION: This assumes a specific register field layout.
// If the format of these registers change, these macros need to be changed.
//
#ifndef NV_PFB_FBPA_FBIO_QUSE_DLY_VAL_ALL
#define NV_PFB_FBPA_FBIO_QUSE_DLY_VAL_ALL(x)        (   \
    DRF_NUM(_PFB_FBPA, _FBIO_QUSE_DLY, _LANE0, x)   |   \
    DRF_NUM(_PFB_FBPA, _FBIO_QUSE_DLY, _LANE1, x)   |   \
    DRF_NUM(_PFB_FBPA, _FBIO_QUSE_DLY, _LANE2, x)   |   \
    DRF_NUM(_PFB_FBPA, _FBIO_QUSE_DLY, _LANE3, x)   |   \
    DRF_NUM(_PFB_FBPA, _FBIO_QUSE_DLY, _LANE4, x)   |   \
    DRF_NUM(_PFB_FBPA, _FBIO_QUSE_DLY, _LANE5, x)   |   \
    DRF_NUM(_PFB_FBPA, _FBIO_QUSE_DLY, _LANE6, x)   |   \
    DRF_NUM(_PFB_FBPA, _FBIO_QUSE_DLY, _LANE7, x)   )
#endif
#ifdef NV_PFB_FBPA_FBIO_QUSE_DLY_LANE8
#error Macro NV_PFB_FBPA_FBIO_QUSE_DLY_VAL_ALL was defined assuming only 8 lanes.
#endif

#ifndef NV_PFB_FBPA_FBIO_BRLSHFT_QUSE_VAL_ALL
#define NV_PFB_FBPA_FBIO_BRLSHFT_QUSE_VAL_ALL(x)    (   \
    DRF_NUM(_PFB_FBPA, _FBIO_BRLSHFT, _QUSE0, x)    |   \
    DRF_NUM(_PFB_FBPA, _FBIO_BRLSHFT, _QUSE1, x)    )
#endif
#ifdef NV_PFB_FBPA_FBIO_BRLSHFT_QUSE2
#error Macro NV_PFB_FBPA_FBIO_BRLSHFT_QUSE_VAL_ALL was defined assuming only 2 fields.
#endif

//
// Various constants from David Bachman's latest nv40 mojo calculator
// (NV40_DDR3_mojo_samsung_rev1[1].2.xls).
//
#define R2W_TURN  2
#define W2R_TURN  2  // W2R bus turnaround clks.

//
// These fields are specific to Fermi chips.
//
#ifndef NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_REG_VAUXP_LVL
#define NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_REG_VAUXP_LVL              2:0  /* RWIVF */
#define NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_REG_VAUXP_LVL_INIT  0x00000000  /* RWI-V */
#define NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_REG_VAUXP_LVL_PROD  0x00000004  /* RW--V */
#endif

#ifndef NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_REG_VCLAMP_LVL
#define NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_REG_VCLAMP_LVL             5:3  /* RWIVF */
#define NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_REG_VCLAMP_LVL_INIT 0x00000000  /* RWI-V */
#define NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_REG_VCLAMP_LVL_PROD 0x00000004  /* RW--V */
#endif

#ifndef NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_REG_VAUXC_LVL
#define NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_REG_VAUXC_LVL              8:6  /* RWIVF */
#define NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_REG_VAUXC_LVL_INIT  0x00000000  /* RWI-V */
#define NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_REG_VAUXC_LVL_PROD  0x00000004  /* RW--V */
#endif

#ifndef NV_PFB_NISO_CFG0_CONFIG5_VDDP_MODE
#define NV_PFB_NISO_CFG0_CONFIG5_VDDP_MODE                           25:24  /* RWIVF */
#define NV_PFB_NISO_CFG0_CONFIG5_VDDP_MODE_INIT                 0x00000003  /* RWI-V */
#define NV_PFB_NISO_CFG0_CONFIG5_VDDP_MODE_PROD                 0x00000000  /* RW--V */
#endif

#ifndef NV_PFB_NISO_CFG0_CONFIG5_PU40_MODE_COMP
#define NV_PFB_NISO_CFG0_CONFIG5_PU40_MODE_COMP                      26:26  /* RWIVF */
#define NV_PFB_NISO_CFG0_CONFIG5_PU40_MODE_COMP_INIT            0x00000001  /* RWI-V */
#define NV_PFB_NISO_CFG0_CONFIG5_PU40_MODE_COMP_PROD            0x00000001  /* RW--V */
#endif

#ifndef NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_E_PWRD
#define NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_E_PWRD                   27:27  /* RWIVF */
#define NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_E_PWRD_INIT         0x00000001  /* RWI-V */
#define NV_PFB_NISO_CFG0_CFG_VTTGEN_VAUXGEN_E_PWRD_PROD         0x00000000  /* RW--V */
#endif

//
// We must preserve the 0 bits in the mask when applying the OFIFO timing
// WAR for bug 608259.  See bug 708643.
//
#define NV_PFB_FBPA_SPARE_OFIFO_TIMING_VAL                   0x00000090
#define NV_PFB_FBPA_SPARE_OFIFO_TIMING_MASK                  0x000000ff

#ifdef NOT_USED
static const NvU64 ssopatternlist_48[] = {0x555555555555ULL, 0x249249249249ULL,
                                          0x6DB6DB6DB6DBULL, 0x333333333333ULL,
                                          0xAAAAAAAAAAAAULL, 0x924924924924ULL,
                                          0xDB6DB6DB6DB6ULL, 0xCCCCCCCCCCCCULL};
#endif

//
// Maximum freq for OneSource MCLK frequencies.
// We assume CML on GDDR5 anytime we're above this frequency for MCLK.
// TODO: Eliminate the need for this constant inside FB. (clocks only)
//
#define MCLK_ONE_SOURCE_MAX_FREQ_KHZ      500000

//
// statics
//
static void _memsysGetCurrentClBl(POBJGPU pGpu, MemorySystem *pMemorySystem, NvU32 *pCL, NvU32 *pBL, NvU32 partGroupId);
static NV_STATUS _memsysGetDramPartitionProperties(NvU32 cfg0, NvU32 cfg1, PFBDRAMPROPERTIES pFbDramProperties);
static NvU32 memsysMakeMaskValue(NvU32 mask, NvU32 value);
static NvU32 memsysGetCasLatencyMaskSddr4(NvU32 inputCasLatency);
static NvU32 memsysGetCWLatencyMaskSddr4(NvU32 inputCWLatency);

//
// This function fills in the timing structure for the given Mclk.
//
// NOTE:  Some of the fields in the TIMING? registers do not change with
//        clock speed so therefore they are not changed here.
//
NV_STATUS
memsysCalcPFBTiming_GK104
(
    POBJGPU             pGpu,
    MemorySystem       *pMemorySystem,
    void               *pHalTiming,
    NvU32               MClk,
    NvU32               updateCurrFbSettings
)
{
    PFBHALTIMING_FERMI  pTiming         = (PFBHALTIMING_FERMI) pHalTiming;
    PFBRAMSETTINGS      pRamSettings    = NULL;
    NvU32               data32          = 0;

    // ??? temporary - add to PFBHALTIMING_FERMI
    NvBool              bIsCML          = (MClk > MCLK_ONE_SOURCE_MAX_FREQ_KHZ) &&
                                          (IS_MEMORY_GDDR5_VARIANT(pMemorySystem->RamType)  ||
                                           IS_MEMORY_HBM_VARIANT(pMemorySystem->RamType));
    NvU32               partGroupId;
    NvU32               defaultPartId = pMemorySystem->memoryPartitionInfo.defaultPartitionGroupId;

#ifdef NV_VERIF_FEATURES
    if (!IS_MEMORY_GDDR5_VARIANT(pMemorySystem->RamType)                       &&
        !IS_MEMORY_HBM_VARIANT(pMemorySystem->RamType)                         &&
         (pMemorySystem->RamType != NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR3)        &&
         (pMemorySystem->RamType != NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR3_BGA136) &&
         (pMemorySystem->RamType != NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR3_BGA144) &&
         (pMemorySystem->RamType != NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR4)) {
        NV_PRINTF(LEVEL_WARNING,
                  "CML clock logic here does not support RAM type 0x%08x.\n",
                  pMemorySystem->RamType);
    }
#endif
    // Fill in the partGroupId in case of non-mixed density or in case the
    // partGroupId passed is not valid to "default"
    if (pMemorySystem->memoryPartitionInfo.numMemPartInfoEntries == 1 ||
        pTiming->partGroupId >= pMemorySystem->memoryPartitionInfo.numMemPartInfoEntries)
    {
        partGroupId = defaultPartId;
    }
    else
    {
        partGroupId = pTiming->partGroupId;
    }

    // Update the Current settings for the default Partition or Skinny Partition
    if (updateCurrFbSettings == NV_TRUE)
    {
        if (partGroupId == defaultPartId)
        {
            pMemorySystem->pCurrentFbRamSettings = NULL;
        }
        else
        {
            pMemorySystem->pCurrentFbRamSettingsSkinnyPartition = NULL;
        }
    }

    pTiming->fbSettingFlags = pMemorySystem->fbSettingFlags;
    pTiming->fbSettingTypeFlags = pMemorySystem->fbSettingTypeFlags;

    // Save off MRS before any of the error exits.
    pTiming->mrs = memsysReadPerPartitionReg_HAL(pGpu, pMemorySystem, FB_FBPA_BC(pMemorySystem, _GENERIC_MRS), partGroupId);

    if (IS_MEMORY_GDDR5_VARIANT(pMemorySystem->RamType) ||
        IS_MEMORY_HBM_VARIANT(pMemorySystem->RamType))
    {
        pTiming->emrsInit = memsysReadPerPartitionReg_HAL(pGpu, pMemorySystem, FB_FBPA_BC(pMemorySystem, _GENERIC_MRS1), partGroupId);
    }
    else
    {
        pTiming->emrsInit = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _GENERIC_EMRS);
    }

    // Get timing table using mclk from perf table bucket
    pRamSettings = memsysGetRamTimingTable_HAL(pMemorySystem, MClk, partGroupId);
    if (pRamSettings == NULL)
    {
        return NV_ERR_MISSING_TABLE_ENTRY;
    }

    // Strap-specific memory flags.
    pTiming->flags                = pRamSettings->flags;
    pTiming->flags2               = pRamSettings->flags2;
    pTiming->clockScriptBefore    = pRamSettings->clockScriptBefore;
    pTiming->clockScriptAfter     = pRamSettings->clockScriptAfter;

    NV_ASSERT_OR_RETURN(!IS_MEMORY_GDDR5X(pMemorySystem->RamType) ||
        FLD_TEST_DRF(_FBRAMSETTING, _FLAGS2, _ADR_TRAINING, _DISABLE, pRamSettings->flags2), NV_ERR_INVALID_FLAGS);

    pTiming->OB_BRLSHFT  = pRamSettings->OB_BRLSHFT;
    pTiming->IB_BRLSHFT  = pRamSettings->IB_BRLSHFT;
    pTiming->ClockDelay  = pRamSettings->ClockDelay;
    pTiming->VREFDInternalLower = pRamSettings->VREFDInternalLower;
    pTiming->VREFDInternalUpper = pRamSettings->VREFDInternalUpper;

    pTiming->QUSE_DDLL = pRamSettings->QUSE_DDLL; // (Bug 876127)

    pTiming->rxDfe = pRamSettings->rxDfe;

    if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_QUSE_DLY)
    {
        pTiming->QUSE_DLY = pRamSettings->QUSE_DLY;
    }

    if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_VDDP_MODE)
    {
        pTiming->VDDP_MODE = pRamSettings->VDDP_MODE;
    }

    //
    // RCVR CTRL determines the current consumed by the FB
    // A high value of current is required for running FB at high speeds.
    // Set to 0 for P0 and 0xA for lower p-states. Bug 680440.
    //
    if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_RCV_CTRL)
    {
        pTiming->RCV_CTRL = pRamSettings->RCV_CTRL;
    }

    //
    // Determines the receiver select settings.
    // Do not wrap in NV_FBRAMSETTING_CHANGE_RCV_SEL condition since we use these
    // in asserts apart from changing the settings themselves.
    //
    pTiming->RCVSEL_DQ_WDQS = pRamSettings->RCVSEL_DQ_WDQS;
    pTiming->RCVSEL_RDQS    = pRamSettings->RCVSEL_RDQS;

    pTiming->extendedQuse   = pRamSettings->extendedQuse;

    // determines which set of shadow registers to use
    if (memsysAreFbpaShadowRegistersAvailable(pMemorySystem))
    {
        pTiming->shadowRegIdx = pRamSettings->shadowRegIdx;
    }

    //
    // If we need to use Trimmer/interpolator/ddll for this freq range as
    // the delay device for read/write gddr5 trainings
    //
    pTiming->trainingDelayDevice = pRamSettings->trainingDelayDevice;

    if (updateCurrFbSettings == NV_TRUE)
    {
        if (partGroupId == defaultPartId)
        {
            pMemorySystem->pCurrentFbRamSettings = pRamSettings;
        }
        else
        {
            pMemorySystem->pCurrentFbRamSettingsSkinnyPartition = pRamSettings;
        }
    }

    // If nothing is changing, bail now.
    if (pMemorySystem->fbSettingFlags == 0)
    {
        NV_PRINTF(LEVEL_INFO,
                  "pMemorySystem->fbSettingFlags == 0. No changes needed. Exiting.\n");
        return NV_OK;
    }

    if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_CAS_WR_CDLR)
    {
        NvU32      oldCl = 0, bl = 0;

        // Get the current CAS latency and burst length.
        _memsysGetCurrentClBl(pGpu, pMemorySystem, &oldCl, &bl, partGroupId);

        // CL and WR are extracted from the BIOS
        pTiming->mrs_BL         = bl;
        pTiming->mrs_CL         = pRamSettings->CAS;
        pTiming->mrs_WR         = pRamSettings->tWR;
    }

    if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_TOL)
    {
        pTiming->TOL_NUM_INST_BANKS  = pRamSettings->TOL_NUM_INST_BANKS;
        pTiming->TOL_RMW_LIMIT       = pRamSettings->TOL_RMW_LIMIT;
        pTiming->TOL_QUANTA_1_BANK   = pRamSettings->TOL_QUANTA_1_BANK;
        pTiming->TOL_QUANTA_2_BANK   = pRamSettings->TOL_QUANTA_2_BANK;
        pTiming->TOL_QUANTA_3_BANK   = pRamSettings->TOL_QUANTA_3_BANK;
        pTiming->TOL_QUANTA_GT3_BANK = pRamSettings->TOL_QUANTA_GT3_BANK;
    }

    pTiming->VClamp  = pRamSettings->VClamp;
    pTiming->VAUXP   = pRamSettings->VAUXP;
    pTiming->LVAUXC  = pRamSettings->LVAUXC;
    pTiming->tCKE    = pRamSettings->tCKE;
    pTiming->tKO     = pRamSettings->tKO;
    pTiming->tR2P    = pRamSettings->tR2P;

    pTiming->txEnEarly    = pRamSettings->txEnEarly;
    pTiming->txEnSetupStr = pRamSettings->txEnSetupStr;
    pTiming->txEnSetupDq  = pRamSettings->txEnSetupDq;

    //
    // Figure and save values to be written to the _CONFIGx and _TIMINGx registers.
    //

    //
    // RMW fpr TIMING1
    // For 40nm chips (Fermi except GF117), this value is ignored on GDDR5.
    // This is an old WAR for bad values in the VBIOS tables.
    // For GF117 and after, memsysSetPFBTiming_GK104 sometimes ignores this WAR.
    // Prior to September 2015, there was a NV_PRINTF to issue a warning, but
    // since the value actually written by memsysSetPFBTiming_GK104 may differ,
    // the warning created confusion.  Warning was removed with bug 1684582.
    //
    data32 = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _TIMING1);
    if ((pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR3) ||
        (pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR4))
    {
        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _TIMING1, _R2P, pRamSettings->tR2P, data32);
    }
    pTiming->Timing1 = data32;

    //
    // Pre GF117 chips should take the below path as for GF117+ chips the timing register values
    // and the config register values come from VBIOS memtweak table
    //
    if (!pMemorySystem->bUsingVbiosMemclock11AndAboveTables)
    {

        pTiming->mrs5_RAS = pRamSettings->tRAS;

        // RMW for CONFIG0
        pTiming->Config0BefFreq = data32 = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _CONFIG0);
        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG0, _RC,  pRamSettings->tRC,  data32);
        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG0, _RFC, pRamSettings->tRFC, data32);
        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG0, _RAS, pRamSettings->tRAS, data32);
        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG0, _RP,  pRamSettings->tRP,  data32);
        pTiming->Config0 = data32;

        // Set RFC to the safer (larger) value before changing frequency
        if (pRamSettings->tRFC > DRF_VAL(_PFB_FBPA, _CONFIG0, _RFC, pTiming->Config0BefFreq))
        {
            pTiming->Config0BefFreq = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG0, _RFC,
                                        pRamSettings->tRFC,
                                        pTiming->Config0BefFreq);
        }

        // RMW for CONFIG1
        data32 = memsysReadPerPartitionReg_HAL(pGpu, pMemorySystem, FB_FBPA_BC(pMemorySystem, _CONFIG1), partGroupId);

        //
        // SDDR3 and SDDR2 - Everything supported except GDDR5
        // We have to lie to the GPU about CAS when DLL is off.  Bug 665471.
        //
        if (!IS_MEMORY_GDDR5_VARIANT(pMemorySystem->RamType)              &&
            !IS_MEMORY_HBM_VARIANT(pMemorySystem->RamType)                &&
             (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_DLL) &&
             FLD_TEST_DRF(_FBRAMSETTING, _FLAGS, _DLL, _OFF, pTiming->flags))
        {
            data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG1, _CL, pRamSettings->CAS - 1, data32);
        }
        else
        {
            data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG1, _CL, pRamSettings->CAS, data32);
        }

        // Get WL from the memory settings table or from NV_PFB_FBPA_CONFIG1.
        if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_CWL)
        {
            pTiming->mrs_WL = pRamSettings->CWL;
            data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG1, _WL, pRamSettings->CWL, data32);
        }
        else
        {
            // CWL (CAS Write Latency) is constant in GDDRx memory and set by devinit.
            pTiming->mrs_WL = DRF_VAL(_PFB_FBPA, _CONFIG1, _WL, data32);
        }

        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG1, _RD_RCD, pRamSettings->tRDRCD, data32);
        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG1, _WR_RCD, pRamSettings->tWRRCD, data32);
        pTiming->Config1 = data32;

        // RMW for CONFIG2
        data32 = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _CONFIG2);
        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG2, _RPRE, (bIsCML ? 0 : 1),  data32); // We need to add this to VBIOS
        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG2, _WPRE, (bIsCML ? 0 : 1), data32);
        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG2, _CDLR, pRamSettings->tCDLR, data32);
        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG2, _WR,   pRamSettings->tWR,  data32);
        pTiming->Config2 = data32;

        // RMW for CONFIG3
        data32 = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _CONFIG3);
        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG3, _PDEX, pRamSettings->tPDEX,  data32);
        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG3, _PDEN2PDEX, pRamSettings->tCKE, data32);
        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG3, _FAW, pRamSettings->tFAW, data32);
        pTiming->Config3 = data32;

        // RMW for CONFIG4
        data32 = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _CONFIG4);
        data32 = FLD_SET_DRF_NUM(_PFB_FBPA, _CONFIG4, _RRD, pRamSettings->tRRD, data32);
        pTiming->Config4 = data32;

        // RMW for CONFIG5
        pTiming->Config5 = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _CONFIG5);

        // RMW for CONFIG6
        pTiming->Config6 = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _CONFIG6);
    }
    else
    {
        //
        // FBPA_CONFIGx register values are obtained directly from the memtweak table.
        // directly update these values. This new vbios format is available from GF117+
        // chips
        //
        pTiming->Config0 = pRamSettings->CONFIG0;
        pTiming->Config1 = pRamSettings->CONFIG1;
        pTiming->Config2 = pRamSettings->CONFIG2;
        pTiming->Config3 = pRamSettings->CONFIG3;

        if (bIsCML)
        {
            memsysCalcPFBTimingForBankGrouping_HAL(pGpu,
                                                   pMemorySystem,
                                                   partGroupId,
                                                   MClk,
                                                  &pTiming->Config3);
        }

        //
        // SDDR4 - Calculate CCDS & CCDL timing.
        //
        if (pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR4)
        {
            memsysCalcCCDSTiming_HAL(pGpu, pMemorySystem, pTiming, MClk);
        }

        pTiming->Config4 = pRamSettings->CONFIG4;
        pTiming->Config5 = pRamSettings->CONFIG5;
        pTiming->Config6 = pRamSettings->CONFIG6;
        pTiming->Config7 = pRamSettings->CONFIG7;
        pTiming->Config8 = pRamSettings->CONFIG8;
        pTiming->Config9 = pRamSettings->CONFIG9;
        pTiming->Timing10= pRamSettings->TIMING10;

        pTiming->mrs_WL   = pRamSettings->CWL;
        pTiming->mrs5_RAS = pRamSettings->tRAS;

        pTiming->CK_VAUXC       = pRamSettings->CK_VAUXC;
        pTiming->CLKDIST_VAUXC  = pRamSettings->CLKDIST_VAUXC;
        pTiming->WCK_VAUXC      = pRamSettings->WCK_VAUXC;
        pTiming->CDB_VAUXC      = pRamSettings->CDB_VAUXC;
        pTiming->bCKPWRD        = pRamSettings->bCKPWRD;
        pTiming->bWCKPWRD       = pRamSettings->bWCKPWRD;
        pTiming->bCLKDISTPWRD   = pRamSettings->bCLKDISTPWRD;
        pTiming->bCDBPWRD       = pRamSettings->bCDBPWRD;

        //
        // Make sure the MRS values programmed are the same as the values extracted from
        // the memtweak table FBPA_CONFIGx registers.
        //
        NV_ASSERT(pTiming->mrs_WL   == DRF_VAL(_PFB_FBPA, _CONFIG1, _WL,  pRamSettings->CONFIG1));
        NV_ASSERT(pTiming->mrs5_RAS == DRF_VAL(_PFB_FBPA, _CONFIG0, _RAS, pRamSettings->CONFIG0));
    }

    //
    // Timing12 register doesn't come from VBIOS but there are multiple
    // fields coming from VBIOS and programmed at different places.
    // Hence caching the register value.
    //
    pTiming->Timing12 = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _TIMING12);

    //
    // The printf's are needed to ensure that VBIOS is giving us the right values.
    // They can be removed after verifying VBIOS, although keeping them around would help.
    // The actual values written by memsysSetPFBTiming_GK104 may differ (bug 1684582).
    //
    NV_PRINTF(LEVEL_INFO,
              "NV_PFB_FBPA_TIMING1 value to be set: 0x%08x (potentially)\n",
              pTiming->Timing1);
    NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_CONFIG0 value to be set: 0x%08x\n",
              pTiming->Config0);
    NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_CONFIG1 value to be set: 0x%08x\n",
              pTiming->Config1);
    NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_CONFIG2 value to be set: 0x%08x\n",
              pTiming->Config2);
    NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_CONFIG3 value to be set: 0x%08x\n",
              pTiming->Config3);
    NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_CONFIG4 value to be set: 0x%08x\n",
              pTiming->Config4);
    NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_CONFIG5 value to be set: 0x%08x\n",
              pTiming->Config5);
    NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_CONFIG6 value to be set: 0x%08x\n",
              pTiming->Config6);

    if (pMemorySystem->bUsingVbiosMemclock11AndAboveTables)
    {
        //
        // Print these only for memclock 1.1 and above tables as these will not be
        // present for the older vbios memclock tables
        //
        NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_CONFIG7 value to be set: 0x%08x\n",
                  pTiming->Config7);
        NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_CONFIG8 value to be set: 0x%08x\n",
                  pTiming->Config8);
        NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_CONFIG9 value to be set: 0x%08x\n",
                  pTiming->Config9);
        NV_PRINTF(LEVEL_INFO,
                  "NV_PFB_FBPA_TIMING10 value to be set: 0x%08x (potentially)\n",
                  pTiming->Timing10);
    }
    return NV_OK;
}

/*!
 *  @brief Calculate the register settings needed to disable / enable DRAM bank
 *         grouping, assuming bank grouping has been enabled by VBIOS.
 *
 *  @param[in]     partGroupId       Targeted memory partition (related to mixed-density)
 *  @param[in]     mclkFreqKHZTarget Desired MCLK frequency.
 *  @param[in/out] pConfig3          Pointer to register value getting constructed for
 *                                   NV_PFB_FBPA_CONFIG3.
 */
void
memsysCalcPFBTimingForBankGrouping_GK104
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         partGroupId,
    NvU32         mclkFreqKHzTarget,
    NvU32        *pConfig3
)
{
    NvU32 mclkFreqKHzForBGEnable =
        pMemorySystem->memoryTypeInfo.current[partGroupId].MClkBGEnableFreqMHz * 1000;

    if (mclkFreqKHzForBGEnable)
    {
        if (mclkFreqKHzTarget <= mclkFreqKHzForBGEnable)
        {
            //
            // Disable Bank Grouping if MClk freq is less than the cutoff freq
            // by setting _CCDS / _CCDL to the same value _CCDS_MAX
            //
            *pConfig3 = FLD_SET_DRF(_PFB_FBPA,
                                    _CONFIG3,
                                    _CCDS,
                                    _MAX,
                                    *pConfig3);

            *pConfig3 = FLD_SET_DRF_NUM(_PFB_FBPA,
                                        _CONFIG3,
                                        _CCDL,
                                        NV_PFB_FBPA_CONFIG3_CCDS_MAX,
                                        *pConfig3);
        }
        else
        {
            //
            // Enable BG - check that _CCDL/_CCDS entries in memtweak
            // table are different
            //
            if (DRF_VAL(_PFB_FBPA, _CONFIG3, _CCDS, *pConfig3) ==
                DRF_VAL(_PFB_FBPA, _CONFIG3, _CCDL, *pConfig3))
            {
                NV_PRINTF(LEVEL_ERROR,
                          "Bank Grouping will not be enabled as CONFIG3_CCDS/_CCDL are set to "
                          "same value %d in VBIOS - please fix the VBIOS!\n",
                          DRF_VAL(_PFB_FBPA, _CONFIG3, _CCDS, *pConfig3));
                DBG_BREAKPOINT();
            }
        }
    }
}

/*!
 * @brief Read EMRS BA
 *
 * @param[in]       partGroupId  Partition ID, if relevant
 * @param[in/out]  *pEmrsInit    EMRS BA
 * @param[in/out]  *pEmrs2Init   EMRS2 BA
 *
 * @returns void
 */
void
memsysReadEmrsBa_GK104
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         partGroupId,
    NvU32        *pEmrsInit,
    NvU32        *pEmrs2Init
)
{
    NV_ASSERT(pEmrsInit);
    NV_ASSERT(pEmrs2Init);

    if ((pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR5) ||
        (pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_HBM1) ||
        (pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_HBM2))
    {
        *pEmrsInit = memsysReadPerPartitionReg_HAL(pGpu, pMemorySystem, FB_FBPA_BC(pMemorySystem, _GENERIC_MRS1), partGroupId) |
            DRF_DEF(_PFB_FBPA, _GENERIC_MRS1, _BA, _MRS);
        *pEmrs2Init = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _GENERIC_MRS2) |
            DRF_DEF(_PFB_FBPA, _GENERIC_MRS2, _BA, _MRS);
    }
    else
    {
        // Read in EMRS.  Make sure the EMRS bit is set, just for good measure.
        *pEmrsInit = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _GENERIC_EMRS) |
            DRF_DEF(_PFB_FBPA, _GENERIC_EMRS, _BA, _EMRS);
        *pEmrs2Init = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _GENERIC_EMRS2) |
            DRF_DEF(_PFB_FBPA, _GENERIC_EMRS2, _BA, _EMRS2);
    }
}

//
// The fields in MRS and EMRS are diffferent for different types of memory,
// but are the same across all GPUs.
//
NV_STATUS
memsysCalcMRS_EMRS_GK104
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    void         *pHalTiming
)
{
    PFBHALTIMING_FERMI   pTiming = (PFBHALTIMING_FERMI) pHalTiming;
    NvU32   DllMask = 0, DrvStrMask = 0, RamTermMask = 0, RonMask = 0, QimondaAppMask = 0;
    NvU32   AddrTermMask = 0, AddrTerm = 0;
    NvU32   DrvStrValue = 0;
    NvU32   BLValue = 0;
    NvU32   tWrAdjusted = 0;
    NvU32   CwlMask = 0, CwlValue = 0;
    NvU32   partGroupId = pTiming->partGroupId;
    NvU32   defaultPartId = pMemorySystem->memoryPartitionInfo.defaultPartitionGroupId;
    PFBRAMSETTINGS       pRamSettings = NULL;

    if (partGroupId == defaultPartId)
    {
        pRamSettings = pMemorySystem->pCurrentFbRamSettings;
    }
    else
    {
        pRamSettings = pMemorySystem->pCurrentFbRamSettingsSkinnyPartition;
    }

    memsysReadEmrsBa_HAL(pGpu, pMemorySystem, partGroupId, &pTiming->emrsInit, &pTiming->emrs2Init);

    //
    // Copy EMRS and EMRS2 to the other vars.
    // Bug 1013142: If adding to the list below, please update GDDR5 STEP 17 in clkfg117.c
    //
    pTiming->emrsBefFreq = pTiming->emrsBefFreq2 =
        pTiming->emrsBefTiming0 = pTiming->emrsBefTiming =
        pTiming->emrsAftTiming = pTiming->emrsInit;

    // Copy MRS2 to the other vars.
    pTiming->emrs2BefFreq = pTiming->emrs2BefTiming =
        pTiming->emrs2AftTiming = pTiming->emrs2Init;

    // See if external bank of memory exists RE: BUG 212928
    pTiming->bExtMemBankExists = ENG_TEST_DRF_DEF(pGpu, pMemorySystem, _PFB_FBPA,
                                                  _CFG0, _EXTBANK, _1);

    // If nothing is changing, bail now.
    if (pMemorySystem->fbSettingFlags == 0)
        return NV_OK;

    switch (pMemorySystem->RamType)
    {
        case NV2080_CTRL_FB_INFO_RAM_TYPE_DDR1:
            DllMask     = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(0));
            DrvStrMask  = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(1) | NVBIT(6));
            RamTermMask = 0;

            if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_CAS_WR_CDLR)
            {
                pTiming->mrs &=
                   ~(DRF_SHIFTMASK(NV_PFB_MRS_DDR1_BL) |
                     DRF_SHIFTMASK(NV_PFB_MRS_DDR1_CL));

                pTiming->mrs |=
                    (DRF_NUM(_PFB, _MRS, _DDR1_BL, pTiming->mrs_BL) |
                     DRF_NUM(_PFB, _MRS, _DDR1_CL, pTiming->mrs_CL));
            }
            break;

        case NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR2:
            DllMask     = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(0));
            DrvStrMask  = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(1));
            RamTermMask = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(2) | NVBIT(6));

            if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_CAS_WR_CDLR)
            {
                pTiming->mrs &=
                   ~(DRF_SHIFTMASK(NV_PFB_MRS_DDR2_BL) |
                     DRF_SHIFTMASK(NV_PFB_MRS_DDR2_CL) |
                     DRF_SHIFTMASK(NV_PFB_MRS_DDR2_WR));

                pTiming->mrs |=
                    (DRF_NUM(_PFB, _MRS, _DDR2_BL, pTiming->mrs_BL) |
                     DRF_NUM(_PFB, _MRS, _DDR2_CL, pTiming->mrs_CL) |
                     DRF_NUM(_PFB, _MRS, _DDR2_WR, pTiming->mrs_WR-1));
            }
            break;

        case NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR4:
            // Get RTT_PARK for SDDR4
            //RttParkMask = DRF_NUM(_PFB_FBPA, _GENERIC_MRS5, _ADR, NVBIT(8) | NVBIT(7) | NVBIT(6));

            //
            // MRS6 is already read & modified in memsysCalcPFBTiming()
            // Read rest of the MR registers as we may change
            // EMRS3 - Geardown Mode while running geardown sequence
            // MRS5 - RTT_PARK later
            //
            pTiming->emrs3 = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _GENERIC_EMRS3);

            // Read MRS5 & keep it same. We may need to change it in future, so keeping placeholder
            pTiming->mrs5 = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _GENERIC_MRS5);

        case NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR3:
            DllMask     = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(0));

            // SDDR4 has A8, A9 & A10 as RTT_NOM while SDDR3 has A9, A6 & A2
            if (pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR4)
            {
                RamTermMask = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(10) | NVBIT(9) | NVBIT(8));
            }
            else
            {
                RamTermMask = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(9) | NVBIT(6) | NVBIT(2));
            }

            if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_CAS_WR_CDLR)
            {
                if (pTiming->mrs_BL == 3)
                    BLValue = 0;  // Burst length 8.
                else
                    BLValue = 2;  // Burst length 4.

                  // For SDDR4 we have more WR values which we need to check
                if (pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR4)
                {
                    if (pTiming->mrs_WR > 20)
                    {
                        tWrAdjusted = 11;   // 24 & reserved. Marking it one less as we need 6 in bit[11:9]
                    }
                    else if (pTiming->mrs_WR > 18)
                    {
                        tWrAdjusted = 10;   // 19, 20
                    }
                    else if (pTiming->mrs_WR > 16)
                    {
                        tWrAdjusted = 9;   // 17, 18
                    }
                    else if (pTiming->mrs_WR > 14)
                    {
                        tWrAdjusted = 8;   // 15, 16
                    }
                    else if (pTiming->mrs_WR > 12)
                    {
                        tWrAdjusted = 7;   // 13, 14
                    }
                    else if (pTiming->mrs_WR > 10 )
                    {
                        tWrAdjusted = 6;   // 11, 12
                    }
                    else if (pTiming->mrs_WR == 10)
                    {
                        tWrAdjusted = 5;   // 18
                    }
                }
                else
                {


                    if (pTiming->mrs_WR > 15)
                        tWrAdjusted = 0;   // 16
                    else if (pTiming->mrs_WR > 13)
                        tWrAdjusted = 7;   // 14
                    else if (pTiming->mrs_WR > 10)
                        tWrAdjusted = 6;   // 12
                    else if (pTiming->mrs_WR > 8)
                        tWrAdjusted = 5;   // 10
                    else
                        tWrAdjusted = pTiming->mrs_WR - 4;
                }

                pTiming->mrs &=
                   ~(DRF_SHIFTMASK(NV_PFB_MRS_DDR3_BL)  |
                     DRF_SHIFTMASK(NV_PFB_MRS_DDR3_CL1) |
                     DRF_SHIFTMASK(NV_PFB_MRS_DDR3_CL2) |
                     DRF_SHIFTMASK(NV_PFB_MRS_DDR3_WR));

                //
                // SDDR4 has different CAS Latency table
                // See also memsysGetCasLatencyMaskSddr4 for more details
                //
                if (pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR4)
                {
                    NvU32 casLatencyVal = 0;
                    casLatencyVal = memsysGetCasLatencyMaskSddr4(pTiming->mrs_CL);
                    pTiming->mrs |=
                        (DRF_NUM(_PFB, _MRS, _DDR3_BL,  BLValue) |
                         DRF_NUM(_PFB, _MRS, _DDR3_CL1, casLatencyVal >> 1) |
                         DRF_NUM(_PFB, _MRS, _DDR3_CL2, casLatencyVal) |
                         DRF_NUM(_PFB, _MRS, _DDR3_WR,  (tWrAdjusted - 5)));
                }
                else
                {
                    pTiming->mrs |=
                        (DRF_NUM(_PFB, _MRS, _DDR3_BL,  BLValue) |
                         DRF_NUM(_PFB, _MRS, _DDR3_CL1, pTiming->mrs_CL - 4) |
                         DRF_NUM(_PFB, _MRS, _DDR3_CL2, (pTiming->mrs_CL - 4) >> 3) |
                         DRF_NUM(_PFB, _MRS, _DDR3_WR,  tWrAdjusted));
                }

                // The value written to the CWL (CAS Write Latency) field in
                // the memory register five less than the actual value per spec.
                if (pRamSettings &&
                   (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_CWL))
                {
                    //
                    // SDDR4 has different CW Latency table
                    // See also memsysGetCWLatencyMaskSddr4 for more details
                    //
                    if (pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR4)
                    {
                        CwlValue = memsysGetCWLatencyMaskSddr4(pRamSettings->CWL);
                        pTiming->emrs2BefTiming = FLD_SET_DRF_NUM(_PFB, _EMRS2_SDDR4, _CWL,
                                                                  CwlValue, pTiming->emrs2BefTiming);
                        pTiming->emrs2AftTiming = FLD_SET_DRF_NUM(_PFB, _EMRS2_SDDR4, _CWL,
                                                                  CwlValue, pTiming->emrs2AftTiming);
                    }
                    else
                    {
                        CwlMask  = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS2, _ADR, NVBIT(5) | NVBIT(4) | NVBIT(3));
                        CwlValue = memsysMakeMaskValue(CwlMask, pRamSettings->CWL - 5);
                        pTiming->emrs2BefTiming = (pTiming->emrs2BefTiming & ~CwlMask) | CwlValue;
                        pTiming->emrs2AftTiming = (pTiming->emrs2AftTiming & ~CwlMask) | CwlValue;
                    }
                }
            }

            break;

        case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR3_BGA136:
            RonMask = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(9));
            AddrTermMask = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS2, _ADR, NVBIT(7));
            QimondaAppMask = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS2, _ADR, NVBIT(0));
            // Fall through

        case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR3_BGA144:
        {
            NvU32 tWrMask, tWrValue;

            DllMask     = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(6));
            DrvStrMask  = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(0) | NVBIT(1));
            RamTermMask = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(2) | NVBIT(3));

            if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_CAS_WR_CDLR)
            {
                if (pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR3_BGA144)
                {
                    pTiming->mrs =
                        (DRF_NUM(_PFB, _MRS, _GDDR3_BGA144_BL, pTiming->mrs_BL) |
                         DRF_NUM(_PFB, _MRS, _GDDR3_BGA144_CL, pTiming->mrs_CL) |
                         DRF_NUM(_PFB, _MRS, _GDDR3_BGA144_WL, pTiming->mrs_WL));

                    if (pTiming->mrs_WR >= 9)
                        tWrAdjusted = 7;
                    else
                        tWrAdjusted = (pTiming->mrs_WR - 3) & 0x07;
                }
                else if (pMemorySystem->fbSettingTypeFlags & NV_FBRAMSETTING_TYPE_QIMONDA_GDDR3)
                {
                    // Qimonda 16Mx32 GDDR3 HYB18H512321BF (bug 363492).
                    pTiming->mrs =
                        (DRF_NUM(_PFB, _MRS, _GDDR3_BGA144_BL, pTiming->mrs_BL) |
                         DRF_NUM(_PFB, _MRS, _GDDR3_BGA144_CL, pTiming->mrs_CL ) |
                         DRF_NUM(_PFB, _MRS, _GDDR3_BGA144_WL, pTiming->mrs_WL));

                    tWrAdjusted = (pTiming->mrs_WR - 3) & 0x07;

                    if (pTiming->mrs_CL > 14 || pTiming->mrs_WR > 11)
                    {
                        pTiming->emrs2BefTiming |= QimondaAppMask;
                        pTiming->emrs2AftTiming |= QimondaAppMask;
                    }
                    else
                    {
                        pTiming->emrs2BefTiming &= ~QimondaAppMask;
                        pTiming->emrs2AftTiming &= ~QimondaAppMask;
                    }
                }
                else if (pMemorySystem->fbSettingTypeFlags & NV_FBRAMSETTING_TYPE_HYNIX_GDDR3)
                {
                    // Hynix GDDR3 (bug 412645).
                    pTiming->mrs =
                        (DRF_NUM(_PFB, _MRS, _GDDR3_BGA136_BL, pTiming->mrs_BL) |
                         DRF_NUM(_PFB, _MRS, _GDDR3_BGA136_WL, pTiming->mrs_WL));

                    if (pTiming->mrs_CL > 11)
                    {
                        pTiming->mrs |= DRF_NUM(_PFB_FBPA, _MRS, _GDDR3_BGA136_CL1, pTiming->mrs_CL - 12) |
                                        DRF_NUM(_PFB_FBPA, _MRS, _GDDR3_BGA136_CL2, 1);
                    }
                    else
                        pTiming->mrs |= DRF_NUM(_PFB_FBPA, _MRS, _GDDR3_BGA136_CL1, pTiming->mrs_CL & 0x07);

                    if (pTiming->mrs_WR > 12)
                        tWrAdjusted = 1;
                    else if (pTiming->mrs_WR > 10)
                        tWrAdjusted = 0;
                    else
                        tWrAdjusted = (pTiming->mrs_WR - 3) & 0x07;
                }
                else
                {
                    pTiming->mrs =
                        (DRF_NUM(_PFB, _MRS, _GDDR3_BGA136_BL, pTiming->mrs_BL) |
                         DRF_NUM(_PFB, _MRS, _GDDR3_BGA136_WL, pTiming->mrs_WL));

                    if (pTiming->mrs_CL > 11)
                    {
                        pTiming->mrs |= DRF_NUM(_PFB_FBPA, _MRS, _GDDR3_BGA136_CL1, pTiming->mrs_CL - 12) |
                                        DRF_NUM(_PFB_FBPA, _MRS, _GDDR3_BGA136_CL2, 1);
                    }
                    else
                        pTiming->mrs |= DRF_NUM(_PFB_FBPA, _MRS, _GDDR3_BGA136_CL1, pTiming->mrs_CL & 0x07);

                    if (pTiming->mrs_WR > 13)  // 14 maps to 15.
                        tWrAdjusted = 3;
                    else if (pTiming->mrs_WR > 11)  // 12 maps to 13.
                        tWrAdjusted = 1;
                    else
                        tWrAdjusted = (pTiming->mrs_WR - 3) & 0x07;
                }

                tWrMask = NVBIT(7) | NVBIT(5) | NVBIT(4);
                tWrValue = memsysMakeMaskValue(tWrMask, tWrAdjusted);

                pTiming->emrsBefTiming = (pTiming->emrsBefTiming & ~tWrMask) | tWrValue;
                pTiming->emrsAftTiming = (pTiming->emrsAftTiming & ~tWrMask) | tWrValue;
            }
            break;
        }

        case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR4:
        {
            DrvStrMask  = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(0) | NVBIT(1));
            RamTermMask = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(2) | NVBIT(3));
            DllMask     = DRF_NUM(_PFB_FBPA, _GENERIC_EMRS, _ADR, NVBIT(7));

            if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_CAS_WR_CDLR)
            {
                pTiming->mrs = DRF_NUM(_PFB, _MRS, _GDDR4_WL, pTiming->mrs_WL);

                // CAS latency is 7 - 22.
                NV_ASSERT(pTiming->mrs_CL > 6 && pTiming->mrs_CL < 23);
                pTiming->mrs |= DRF_NUM(_PFB_FBPA, _MRS, _GDDR4_CL, pTiming->mrs_CL & 0x0f);

                // tWR latency is 6 to 20, step 2.
                NV_ASSERT(pTiming->mrs_WR > 5 && pTiming->mrs_WR < 21);
                pTiming->mrs |= DRF_NUM(_PFB_FBPA, _MRS, _GDDR4_WR, ((pTiming->mrs_WR / 2) & 0x07));
            }
            break;
        }

        case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR5:
        case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR5X:
        case NV2080_CTRL_FB_INFO_RAM_TYPE_HBM1:
        case NV2080_CTRL_FB_INFO_RAM_TYPE_HBM2:
        {
            DrvStrMask   = DRF_NUM(_PFB_FBPA, _GENERIC_MRS1, _ADR, NVBIT(0) | NVBIT(1));
            RamTermMask  = DRF_NUM(_PFB_FBPA, _GENERIC_MRS1, _ADR, NVBIT(2) | NVBIT(3));
            AddrTermMask = DRF_NUM(_PFB_FBPA, _GENERIC_MRS1, _ADR, NVBIT(4) | NVBIT(5));
            DllMask      = DRF_NUM(_PFB_FBPA, _GENERIC_MRS1, _ADR, NVBIT(7));

            if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_CAS_WR_CDLR)
            {
                pTiming->mrs = DRF_NUM(_PFB, _MRS, _GDDR5_WL, pTiming->mrs_WL);

                //
                // See \\netapp-hq\memory\GDDR5\Samsung\1Gb\nVIDIA_K4G10325FG_Rev1.0_May.11.pdf
                // for details on the MRS8 extensions to CL and WR.
                //

                // CL range is 5 to 20 (up to 31 if MRS8 CL_EHF is supported).
                NV_ASSERT(pTiming->mrs_CL >= 5 && pTiming->mrs_CL <= 31);
                pTiming->mrs |= DRF_NUM(_PFB, _MRS, _GDDR5_CL, pTiming->mrs_CL - 5);

                // WR range is 4 to 19 (up to 50 if MRS8 WR_EHF is supported).
                if (IS_MEMORY_GDDR5X(pMemorySystem->RamType))
                {
                    // Should not be odd number above 20
                    NV_ASSERT(pTiming->mrs_WR >= 4 && pTiming->mrs_WR <= 50);
                    NV_ASSERT((pTiming->mrs_WR <= 20) || ((pTiming->mrs_WR & 1) == 0));
                    if (pTiming->mrs_WR <= 20)
                    {
                        pTiming->mrs |= DRF_NUM(_PFB, _MRS, _GDDR5_WR, pTiming->mrs_WR - 4);
                    }
                    else
                    {
                        pTiming->mrs |= DRF_NUM(_PFB, _MRS, _GDDR5_WR, ((pTiming->mrs_WR - 20) / 2) + 16);
                    }
                }
                // WR range is 4 to 19 (up to 35 if MRS8 WR_EHF is supported).
                else
                {
                    NV_ASSERT(pTiming->mrs_WR >= 4 && pTiming->mrs_WR <= 35);
                    pTiming->mrs |= DRF_NUM(_PFB, _MRS, _GDDR5_WR, pTiming->mrs_WR - 4);
                }
            }
            break;
        }

        default:
            NV_ASSERT(0);
            return NV_ERR_GENERIC;
    }

    // Calculate settings to enable/disable the Memory DLL/PLL.
    NV_ASSERT_OK_OR_RETURN(
        memsysCalcMRS_EMRS_MemoryDllPll_HAL(pGpu, pMemorySystem, pTiming, DllMask));

    if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_DRVSTR)
    {
            DrvStrValue = memsysMakeMaskValue(DrvStrMask, pRamSettings->driveStr);

        // Samsung DDR3 likes the EMRS write last.
        if (pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_DDR1)
            pTiming->emrsBefTiming = (pTiming->emrsBefTiming & ~DrvStrMask) | DrvStrValue;
        pTiming->emrsAftTiming     = (pTiming->emrsAftTiming & ~DrvStrMask) | DrvStrValue;
    }

    if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_RON)
    {
        if (FLD_TEST_DRF(_FBRAMSETTING, _FLAGS, _RON, _ON, pTiming->flags))
        {
            pTiming->emrsBefTiming |= RonMask;
            pTiming->emrsAftTiming |= RonMask;
        }
        else
        {
            pTiming->emrsAftTiming &= ~RonMask;
        }
    }

    // Command and address termination on Hynix.
    if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_ADDR_TERM)
    {
        AddrTerm = memsysMakeMaskValue(AddrTermMask, pRamSettings->addrTerm);

        if (IS_MEMORY_GDDR5_VARIANT(pMemorySystem->RamType)  ||
            IS_MEMORY_HBM_VARIANT(pMemorySystem->RamType))
        {
            if (pRamSettings->addrTerm == 0x3)
            {
                // for ADDR/CMD, 0x3 is the disable termination setting
                pTiming->emrsAftTiming  = (pTiming->emrsAftTiming  & ~AddrTermMask) | AddrTerm;
            }
            else
            {
                // all other values are some flavor of enabling ADDR/CMD termination
                pTiming->emrsBefFreq    = (pTiming->emrsBefFreq    & ~AddrTermMask) | AddrTerm;
                pTiming->emrsBefFreq2   = (pTiming->emrsBefFreq2   & ~AddrTermMask) | AddrTerm;
                pTiming->emrsBefTiming0 = (pTiming->emrsBefTiming0 & ~AddrTermMask) | AddrTerm;
                pTiming->emrsBefTiming  = (pTiming->emrsBefTiming  & ~AddrTermMask) | AddrTerm;
                pTiming->emrsAftTiming  = (pTiming->emrsAftTiming  & ~AddrTermMask) | AddrTerm;
            }
        }
    }

    if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_RAM_TERM)
    {
        pTiming->ramTerm = memsysMakeMaskValue(RamTermMask, pRamSettings->dataTerm);

        if (pTiming->ramTerm != 0)
        {
            pTiming->emrsBefFreq   = (pTiming->emrsBefFreq   & ~RamTermMask) | pTiming->ramTerm;
            pTiming->emrsBefFreq2   = (pTiming->emrsBefFreq2   & ~RamTermMask) | pTiming->ramTerm;
            pTiming->emrsBefTiming0 = (pTiming->emrsBefTiming0 & ~RamTermMask) | pTiming->ramTerm;
            pTiming->emrsBefTiming = (pTiming->emrsBefTiming & ~RamTermMask) | pTiming->ramTerm;
            pTiming->emrsAftTiming = (pTiming->emrsAftTiming & ~RamTermMask) | pTiming->ramTerm;
        }
        else
        {
            pTiming->emrsAftTiming &= ~RamTermMask;
        }

    // Swap the termination change sequence for SDDR3 DLL procedure
    if ((pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR3) ||
        (pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR4))
    {
        pTiming->emrsBefFreq    &= ~RamTermMask;
        pTiming->emrsBefFreq2   &= ~RamTermMask;
        pTiming->emrsBefTiming0 &= ~RamTermMask;
        pTiming->emrsBefTiming  &= ~RamTermMask;
    }

    // Command and address termination on Hynix.
    if (pMemorySystem->fbSettingTypeFlags & NV_FBRAMSETTING_TYPE_HYNIX_ADDR_TERM)
    {
        // Force a write by zapping the init value.
        pTiming->emrs2Init = 0;

        if (pTiming->ramTerm == 0)
        {
            pTiming->emrs2BefFreq = 0;
            pTiming->emrs2BefTiming = 0;
            pTiming->emrs2AftTiming |= AddrTermMask;
        }
        else
        {
            pTiming->emrs2BefTiming &= ~AddrTermMask;
            pTiming->emrs2BefFreq   &= ~AddrTermMask;
            pTiming->emrs2AftTiming &= ~AddrTermMask;
        }
    }
    }

    return NV_OK;
}

// Helper function that maps a value into a mask.
//
// Example (numbers are in binary)
//
//   value:  101
//           |||
//          ++|++
//          | | |
//    mask: 1010100
//          | | |
//  result: 1000100
//
static NvU32
memsysMakeMaskValue
(
    NvU32 mask,
    NvU32 value
)
{
    NvU32 result = 0;
    NvU32 i;

    for (i = 1; mask && i; i <<= 1)
    {
        if (mask & i)
        {
            if (value & 1)
                result |= i;

            value >>= 1;
            mask &= ~i;
        }
    }

    return result;
}

/*!
 *  @Get CAS Latency Bit mask value for Bit[6:4]
 *  & Bit[2:2] of MR0(GENERIC_MRS) for SDDR4
 *  Applicable only for Post-Kepler.
 *
 *  @param[in]   pGpu   GPU object
 *  @param[in]   pFb    FB object
 *  @param[in]   NvU32  inputCasLatency
 *
 *  @returns value for Bit[A6, A5, A4, A2] for MR0
 *
 */
static NvU32
memsysGetCasLatencyMaskSddr4
(
    NvU32 inputCasLatency
)
{
    // Input latency 9-16 is continous & we return (inputLatency-9)
    if (inputCasLatency >= NV_PFB_MR0_SDDR4_CAS_9 &&
        inputCasLatency <= NV_PFB_MR0_SDDR4_CAS_16)
    {
        return (inputCasLatency - NV_PFB_MR0_SDDR4_CAS_9);
    }
    else if (inputCasLatency > NV_PFB_MR0_SDDR4_CAS_16 &&
             inputCasLatency < NV_PFB_MR0_SDDR4_CAS_RESERVED) // Beyond 9 it's discontinous
    {
        if (inputCasLatency == NV_PFB_MR0_SDDR4_CAS_18)
            return 8;

        if (inputCasLatency == NV_PFB_MR0_SDDR4_CAS_20)
            return 9;

        if (inputCasLatency == NV_PFB_MR0_SDDR4_CAS_22)
            return 10;

        if (inputCasLatency == NV_PFB_MR0_SDDR4_CAS_24)
            return 11;
    }

    // This is used for Reserved CAS.
    NV_PRINTF(LEVEL_ERROR,
              "Reserved Value for CAS Input latency provided, "
              "setting MASK to 0x1100\n");
    return 12;
}

/*!
 *  @Get CW Latency Bit mask value for Bit[5:3]
 *  of EMRS2 for SDDR4.
 *  Applicable only for Post-Kepler.
 *
 *  @param[in]   pGpu   GPU object
 *  @param[in]   pFb    FB object
 *  @param[in]   NvU32  inputCasLatency
 *
 *  @returns Value for BIT[A6, A5, A4, A2] for MR0
 *
 */
static NvU32
memsysGetCWLatencyMaskSddr4
(
    NvU32 inputCWLatency
)
{
    // Input latency 9-12 is continous & we return (inputLatency-9)
    if (inputCWLatency >= NV_PFB_EMRS2_SDDR4_CWL_9 &&
        inputCWLatency <= NV_PFB_EMRS2_SDDR4_CWL_12)
    {
        return (inputCWLatency - NV_PFB_EMRS2_SDDR4_CWL_9);
    }
    else if (inputCWLatency >= NV_PFB_EMRS2_SDDR4_CWL_14 &&
             inputCWLatency < NV_PFB_EMRS2_SDDR4_CWL_RESERVED)
    {
        if (inputCWLatency == NV_PFB_EMRS2_SDDR4_CWL_14)
            return 4;

        if (inputCWLatency == NV_PFB_EMRS2_SDDR4_CWL_16)
            return 5;

        if (inputCWLatency == NV_PFB_EMRS2_SDDR4_CWL_18)
            return 6;
    }

    // This is used for Reserved CWL.
    NV_PRINTF(LEVEL_ERROR,
              "Reserved Value for CW Input latency provided, "
              "setting MASK to 0x111\n");
    return 7;
}

//
// Get the current CAS latency and burst length
//
static void
_memsysGetCurrentClBl(POBJGPU pGpu, MemorySystem *pMemorySystem, NvU32 *pCL, NvU32 *pBL, NvU32 partGroupId)
{
    NvU32 mrs = memsysReadPerPartitionReg_HAL(pGpu, pMemorySystem, FB_FBPA_BC(pMemorySystem, _GENERIC_MRS), partGroupId);
    NvU32 bl = 0;
    NvU32 cl = 0;
    NvU32 tempCl = 0;

    switch (pMemorySystem->RamType)
    {
        case NV2080_CTRL_FB_INFO_RAM_TYPE_DDR1:
        case NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR2:
        case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR3_BGA144:
            cl = DRF_VAL(_PFB, _MRS, _DDR1_CL, mrs);
            bl = DRF_VAL(_PFB, _MRS, _DDR1_BL, mrs);
            break;

        case NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR3:
            cl = DRF_VAL(_PFB, _MRS, _DDR3_CL1, mrs) + 4 +
                  (DRF_VAL(_PFB, _MRS, _DDR3_CL2, mrs) << 3);

            if (DRF_VAL(_PFB, _MRS, _DDR3_BL, mrs) == 0)
                bl = 3;   // Burst length 8.
            else
                bl = 2;   // Burst length 4.
            break;

        case NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR4:
            tempCl = ((DRF_VAL(_PFB, _MRS, _DDR3_CL1, mrs) << 1) |
                      (DRF_VAL(_PFB, _MRS, _DDR3_CL2, mrs)));

            if (tempCl <= 7)
            {
               cl = tempCl + NV_PFB_MR0_SDDR4_CAS_9;
            }
            else if (tempCl == 8)
            {
                cl = NV_PFB_MR0_SDDR4_CAS_18;
            }
            else if (tempCl == 9)
            {
                cl = NV_PFB_MR0_SDDR4_CAS_20;
            }
            else if (tempCl == 10)
            {
                cl = NV_PFB_MR0_SDDR4_CAS_22;
            }
            else if (tempCl == 11)
            {
                cl = NV_PFB_MR0_SDDR4_CAS_24;
            }
            else
            {
                cl = NV_PFB_MR0_SDDR4_CAS_RESERVED;
            }

            if (DRF_VAL(_PFB, _MRS, _DDR3_BL, mrs) == 0)
                bl = 3;   // Burst length 8.
            else
                bl = 2;   // Burst length 4.
            break;

        case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR3_BGA136:
            if (pMemorySystem->fbSettingTypeFlags & NV_FBRAMSETTING_TYPE_QIMONDA_GDDR3)
            {
                cl = DRF_VAL(_PFB, _MRS, _GDDR3_BGA144_CL, mrs);
                if (ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _GENERIC_EMRS2) & NVBIT(0))
                {
                    // High speed application
                    if (cl < 2)
                        cl += 16;
                    else
                        cl += 8;
                }
                else
                {
                    // Mid speed application
                    if (cl < 7)
                        cl += 8;
                }

                bl = DRF_VAL(_PFB, _MRS, _GDDR3_BGA144_BL, mrs);
            }
            else
            {
                cl = DRF_VAL(_PFB, _MRS, _GDDR3_BGA136_CL1, mrs);

                if (DRF_VAL(_PFB, _MRS, _GDDR3_BGA136_CL2, mrs) == 1)
                    cl += 12;
                else if (cl < 4)
                    cl += 8;

                bl = DRF_VAL(_PFB, _MRS, _GDDR3_BGA136_BL, mrs);
            }
            break;

        case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR4:
            cl = DRF_VAL(_PFB, _MRS, _GDDR4_CL, mrs);
            if (cl < 7)
                cl += 16;

            bl = 3;  // For GDDR4, burst length is always 8 (2^3).
            break;

        case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR5:
        case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR5X:
        case NV2080_CTRL_FB_INFO_RAM_TYPE_HBM1:
        case NV2080_CTRL_FB_INFO_RAM_TYPE_HBM2:
            cl = DRF_VAL(_PFB, _MRS, _GDDR5_CL, mrs) + 5;
            bl = 3;  // For GDDR5, burst length is always 8 (2^3).
            break;

        default:
            if (!pGpu->getProperty(pGpu, PDB_PROP_GPU_BROKEN_FB))
            {
                DBG_BREAKPOINT();
                NV_ASSERT(0);
            }
            cl = DRF_VAL(_PFB, _MRS, _DDR1_CL, mrs);
            bl = DRF_VAL(_PFB, _MRS, _DDR1_BL, mrs);
            break;
    }

    *pCL = cl;
    *pBL = bl;
}

/*!
 * @brief Sets FBPA registers to optimize perf or latency
 *
 * For low mclk, we set various FBPA registers to a particular configuration
 * (as specified in bug 619826 and bug 633135), to optimize latency and make
 * the mode possible from an IMP standpoint.  For high mclk, the mode will be
 * possible anyway, so we set the FBPA registers to optimize performance.
 *
 * @param[in]  mclk     Target mclk frequency, in KHz
 *
 * @returns NV_STATUS
 */
NV_STATUS
memsysSetFbpaConfig_GK104
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         mclk
)
{
    PFBRAMSETTINGS  pRamSettings = NULL;
    NvU32           regValue;

    // Get timing table using mclk from perf table bucket
    pRamSettings = memsysGetRamTimingTable_HAL(pMemorySystem, mclk, pMemorySystem->memoryPartitionInfo.defaultPartitionGroupId);
    if (pRamSettings == NULL)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "We don't have VBIOS RAM Timing Table data. Exiting.\n");
        return NV_ERR_MISSING_TABLE_ENTRY;
    }

    // Update NV_PFB_FBPA_ACT_ARB_CFG2 fields.
    if (pMemorySystem->fbSettingFlags &
        (NV_FBRAMSETTING_CHANGE_MAX_READS | NV_FBRAMSETTING_CHANGE_MAX_WRITES))
    {
        regValue = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _ACT_ARB_CFG2);
        if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_MAX_READS)
        {
            regValue = FLD_SET_DRF_NUM(_PFB_FBPA, _ACT_ARB_CFG2, _MAX_READS_IN_FLIGHT,
                                       pRamSettings->maxReads, regValue);
        }
        if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_MAX_WRITES)
        {
            regValue = FLD_SET_DRF_NUM(_PFB_FBPA, _ACT_ARB_CFG2, _MAX_WRITES_IN_FLIGHT,
                                       pRamSettings->maxWrites, regValue);
        }

//      NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_ACT_ARB_CFG2=0x%08x\n", regValue);
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _ACT_ARB_CFG2, regValue);
    }

    if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_READ_BANK_HIT)
    {
        regValue = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _READ_BANKQ_CFG);
        if (FLD_TEST_DRF(_FBRAMSETTING, _FLAGS2, _READ_BANK_HIT, _ENABLE,
                         pRamSettings->flags2))
        {
            regValue = FLD_SET_DRF(_PFB_FBPA, _READ_BANKQ_CFG, _BANK_HIT, _ENABLED,
                                   regValue);
        }
        else
        {
            regValue = FLD_SET_DRF(_PFB_FBPA, _READ_BANKQ_CFG, _BANK_HIT, _DISABLED,
                                   regValue);
        }

//      NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_READ_BANKQ_CFG=0x%08x\n", regValue);
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _READ_BANKQ_CFG, regValue);
    }

    if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_WRITE_BANK_HIT)
    {
        regValue = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _WRITE_BANKQ_CFG);
        if (FLD_TEST_DRF(_FBRAMSETTING, _FLAGS2, _WRITE_BANK_HIT, _ENABLE, pRamSettings->flags2))
        {
            regValue = FLD_SET_DRF(_PFB_FBPA, _WRITE_BANKQ_CFG, _BANK_HIT, _ENABLED,
                                   regValue);
        }
        else
        {
            regValue = FLD_SET_DRF(_PFB_FBPA, _WRITE_BANKQ_CFG, _BANK_HIT, _DISABLED,
                                   regValue);
        }

//      NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_WRITE_BANKQ_CFG=0x%08x\n", regValue);
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _WRITE_BANKQ_CFG, regValue);
    }

    if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_MAX_READ_CHAIN)
    {
        regValue = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _READ_FT_CFG);
        regValue = FLD_SET_DRF_NUM(_PFB_FBPA, _READ_FT_CFG, _MAX_CHAIN,
                                   pRamSettings->maxReadChain, regValue);
//      NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_READ_FT_CFG=0x%08x\n", regValue);
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _READ_FT_CFG, regValue);
    }

    if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_EVICT_ON_CLEAN)
    {
        regValue = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _WRITE_FT_CFG);
        if (FLD_TEST_DRF(_FBRAMSETTING, _FLAGS2, _EVICT_ON_CLEAN, _ENABLE,
                         pRamSettings->flags2))
        {
            regValue = FLD_SET_DRF(_PFB_FBPA, _WRITE_FT_CFG, _EVICT_ON_CLEAN, _ENABLED,
                                   regValue);
        }
        else
        {
            regValue = FLD_SET_DRF(_PFB_FBPA, _WRITE_FT_CFG, _EVICT_ON_CLEAN, _DISABLED,
                                   regValue);
        }

//      NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_WRITE_FT_CFG=0x%08x\n", regValue);
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _WRITE_FT_CFG, regValue);
    }

    // Update NV_PFB_FBPA_DIR_ARB_CFG0 fields.
    if (pMemorySystem->fbSettingFlags &
        (NV_FBRAMSETTING_CHANGE_READ_LIMIT |
         NV_FBRAMSETTING_CHANGE_WRITE_LIMIT |
         NV_FBRAMSETTING_CHANGE_READ_LATENCY |
         NV_FBRAMSETTING_CHANGE_WRITE_LATENCY))
    {
        regValue = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _DIR_ARB_CFG0);
        if (pMemorySystem->fbSettingFlags &  NV_FBRAMSETTING_CHANGE_READ_LIMIT)
        {
            regValue = FLD_SET_DRF_NUM(_PFB_FBPA, _DIR_ARB_CFG0, _READ_LIMIT,
                                       pRamSettings->readIntervalLimit, regValue);
        }
        if (pMemorySystem->fbSettingFlags &  NV_FBRAMSETTING_CHANGE_WRITE_LIMIT)
        {
            regValue = FLD_SET_DRF_NUM(_PFB_FBPA, _DIR_ARB_CFG0, _WRITE_LIMIT,
                                       pRamSettings->writeIntervalLimit, regValue);
        }

        if (pMemorySystem->fbSettingFlags &  NV_FBRAMSETTING_CHANGE_READ_LATENCY)
        {
            regValue = FLD_SET_DRF_NUM(_PFB_FBPA, _DIR_ARB_CFG0, _READ_LATENCY_OFFSET,
                                       pRamSettings->readLatencyOffset, regValue);
        }
        if (pMemorySystem->fbSettingFlags &  NV_FBRAMSETTING_CHANGE_WRITE_LATENCY)
        {
            regValue = FLD_SET_DRF_NUM(_PFB_FBPA, _DIR_ARB_CFG0, _WRITE_LATENCY_OFFSET,
                                       pRamSettings->writeLatencyOffset, regValue);
        }

        // NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_DIR_ARB_CFG0=0x%08x\n", regValue);
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _DIR_ARB_CFG0, regValue);
    }

    // Update NV_PFB_FBPA_DIR_ARB_CFG1 fields.
    if (pMemorySystem->fbSettingFlags &
        (NV_FBRAMSETTING_CHANGE_COMPLETE_SNAP_WR |
         NV_FBRAMSETTING_CHANGE_VC1_BLOCKS_SPSM |
         NV_FBRAMSETTING_CHANGE_MIN_READ_INT |
         NV_FBRAMSETTING_CHANGE_MIN_WRITE_INT))
    {
        regValue = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _DIR_ARB_CFG1);
        if (pMemorySystem->fbSettingFlags &  NV_FBRAMSETTING_CHANGE_COMPLETE_SNAP_WR)
        {
            if (FLD_TEST_DRF(_FBRAMSETTING, _FLAGS2, _COMPLETE_SNAP_WR, _ENABLE,
                             pRamSettings->flags2))
            {
                regValue = FLD_SET_DRF(_PFB_FBPA, _DIR_ARB_CFG1, _COMPLETE_SNAP_WR, _ENABLED,
                                       regValue);
            }
            else
            {
                regValue = FLD_SET_DRF(_PFB_FBPA, _DIR_ARB_CFG1, _COMPLETE_SNAP_WR, _DISABLED,
                                       regValue);
            }
        }
        if (pMemorySystem->fbSettingFlags &  NV_FBRAMSETTING_CHANGE_VC1_BLOCKS_SPSM)
        {
            if (FLD_TEST_DRF(_FBRAMSETTING, _FLAGS2, _VC1_BLOCKS_SPSM, _ENABLE,
                             pRamSettings->flags2))
            {
                regValue = FLD_SET_DRF(_PFB_FBPA, _DIR_ARB_CFG1, _VC1_BLOCKS_SPSM, _ENABLED,
                                       regValue);
            }
            else
            {
                regValue = FLD_SET_DRF(_PFB_FBPA, _DIR_ARB_CFG1, _VC1_BLOCKS_SPSM, _DISABLED,
                                       regValue);
            }
        }
        if (pMemorySystem->fbSettingFlags &  NV_FBRAMSETTING_CHANGE_MIN_READ_INT)
        {
            regValue = FLD_SET_DRF_NUM(_PFB_FBPA, _DIR_ARB_CFG1, _MIN_READ_INT_PER_TURN,
                                       pRamSettings->minReadIntPerTurn, regValue);
        }
        if (pMemorySystem->fbSettingFlags &  NV_FBRAMSETTING_CHANGE_MIN_WRITE_INT)
        {
            regValue = FLD_SET_DRF_NUM(_PFB_FBPA, _DIR_ARB_CFG1, _MIN_WRITE_INT_PER_TURN,
                                       pRamSettings->minWriteIntPerTurn, regValue);
        }

//      NV_PRINTF(LEVEL_INFO, "NV_PFB_FBPA_DIR_ARB_CFG1=0x%08x\n", regValue);
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _DIR_ARB_CFG1, regValue);
    }

    return NV_OK;
}

//
// busDramPageStride
// export SuperBlock size to drivers
//
NvU32
memsysDramPageStride_GK104(POBJGPU pGpu, MemorySystem *pMemorySystem)
{
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    NvU32                  cols;

    if (pGpu->getProperty(pGpu, PDB_PROP_GPU_BROKEN_FB))
    {
        return 0;
    }

    cols = ENG_RD_DRF(pGpu, pMemorySystem, _PFB_FBPA, _CFG1, _COL);
    return  (1 << (cols+3))*(pPrivate->fbpas);
}

NV_STATUS
memsysGetFBPACount_GK104(POBJGPU pGpu, MemorySystem *pMemorySystem, NvU32 *pFbpas)
{
    if (pFbpas)
    {
        if (!pMemorySystem->bPartitionCountInitialized)
        {
            memsysInitPartitionCount_HAL(pGpu, pMemorySystem);
        }

        *pFbpas = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem)->fbpas;
    }
    else
        return NV_ERR_INVALID_ARGUMENT;

    return NV_OK;
}

/*!
 * @brief Returns the DRAM properties from the broadcast state
 *
 * @param[out] pFbDramProperties     PFBDRAMPROPERTIES pointer
 * @returns NV_STATUS.
 *
 */
NV_STATUS
memsysGetDramProperties_GK104
(
    POBJGPU            pGpu,
    MemorySystem      *pMemorySystem,
    PFBDRAMPROPERTIES  pFbDramProperties
)
{
    NvU32  cfg0;
    NvU32  cfg1;

    if ((pGpu->getProperty(pGpu, PDB_PROP_GPU_BROKEN_FB)))
    {
        return NV_OK;
    }

    cfg0 = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _CFG0);
    cfg1 = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _CFG1);
    return _memsysGetDramPartitionProperties(cfg0, cfg1, pFbDramProperties);
}

/*!
 * @brief Returns the DRAM properties from the broadcast state
 *
 * @param[in]  fbPartition           physical fbPartition
 * @param[out] pFbDramProperties     PFBDRAMPROPERTIES pointer
 * @returns NV_STATUS.
 *
 */
NV_STATUS
memsysGetDramPartitionProperties_GK104
(
    POBJGPU            pGpu,
    MemorySystem      *pMemorySystem,
    PFBDRAMPROPERTIES  pFbDramProperties,
    NvU32              fbPartition
)
{
    NvU32 cfg0       = ENG_IDX_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, fbPartition,  _CFG0);
    NvU32 cfg1       = ENG_IDX_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, fbPartition,  _CFG1);

    memsysGetDramEccProperties_HAL(pGpu, pMemorySystem, pFbDramProperties);
    return _memsysGetDramPartitionProperties(cfg0, cfg1, pFbDramProperties);
}


static NV_STATUS _memsysGetDramPartitionProperties
(
    NvU32              cfg0,
    NvU32              cfg1,
    PFBDRAMPROPERTIES  pFbDramProperties
)
{

    switch ( DRF_VAL(_PFB_FBPA, _CFG1, _BANK, cfg1) )
    {
        case NV_PFB_FBPA_CFG1_BANK_2:
            pFbDramProperties->internalBankBits = 2;
            pFbDramProperties->numDramBanks = 4;
            break;

        case NV_PFB_FBPA_CFG1_BANK_3:
            pFbDramProperties->internalBankBits = 3;
            pFbDramProperties->numDramBanks = 8;
            break;

        case NV_PFB_FBPA_CFG1_BANK_4:
            pFbDramProperties->internalBankBits = 4;
            pFbDramProperties->numDramBanks = 16;
            break;

        default:
            NV_PRINTF(LEVEL_ERROR,
                      "unknown number of internal bank bits! (%x)\n",
                      DRF_VAL(_PFB_FBPA, _CFG1, _BANK, cfg1));
            return NV_ERR_INVALID_STATE;
    }

    switch ( DRF_VAL(_PFB_FBPA, _CFG0, _EXTBANK, cfg0) )
    {
        case NV_PFB_FBPA_CFG0_EXTBANK_0:
            pFbDramProperties->externalBankBits = 0;
            pFbDramProperties->numExtBanks = 1;
            break;

        case NV_PFB_FBPA_CFG0_EXTBANK_1:
            pFbDramProperties->externalBankBits = 1;
            pFbDramProperties->numExtBanks = 2;
            break;

        default:
            NV_PRINTF(LEVEL_ERROR,
                      "unknown number of external bank bits! (%x)\n",
                      DRF_VAL(_PFB_FBPA, _CFG0, _EXTBANK, cfg0));
            return NV_ERR_INVALID_STATE;
    }

    switch ( DRF_VAL(_PFB_FBPA, _CFG0, _BURST_LENGTH, cfg0) )
    {
        case NV_PFB_FBPA_CFG0_BURST_LENGTH_4:
            pFbDramProperties->burstLength = 4;
            break;

        case NV_PFB_FBPA_CFG0_BURST_LENGTH_8:
            pFbDramProperties->burstLength = 8;
            break;

        default:
            NV_PRINTF(LEVEL_ERROR, "unknown burst length!(%x)\n",
                      DRF_VAL(_PFB_FBPA, _CFG0, _BURST_LENGTH, cfg0));
            return NV_ERR_INVALID_STATE;
    }

    switch ( DRF_VAL(_PFB_FBPA, _CFG1, _COL, cfg1) )
    {
        case NV_PFB_FBPA_CFG1_COL_8:
            pFbDramProperties->dramPageSize = 1024;
            pFbDramProperties->numColBits = 10;
            pFbDramProperties->colBitsAboveBit8 = 0;
            break;

        case NV_PFB_FBPA_CFG1_COL_9:
            pFbDramProperties->dramPageSize = 2048;
            pFbDramProperties->numColBits = 11;
            pFbDramProperties->colBitsAboveBit8 = 1;
            break;

        case NV_PFB_FBPA_CFG1_COL_10:
            pFbDramProperties->dramPageSize = 4096;
            pFbDramProperties->numColBits = 12;
            pFbDramProperties->colBitsAboveBit8 = 2;
            break;

        case NV_PFB_FBPA_CFG1_COL_11:
            pFbDramProperties->dramPageSize = 8192;
            pFbDramProperties->numColBits = 13;
            pFbDramProperties->colBitsAboveBit8 = 3;
            break;

        case NV_PFB_FBPA_CFG1_COL_12:
            pFbDramProperties->dramPageSize = 16384;
            pFbDramProperties->numColBits = 14;
            pFbDramProperties->colBitsAboveBit8 = 4;
            break;

        case NV_PFB_FBPA_CFG1_COL_13:
            pFbDramProperties->dramPageSize = 32768;
            pFbDramProperties->numColBits = 15;
            pFbDramProperties->colBitsAboveBit8 = 5;
            break;

        case NV_PFB_FBPA_CFG1_COL_14:
            pFbDramProperties->dramPageSize = 65536;
            pFbDramProperties->numColBits = 16;
            pFbDramProperties->colBitsAboveBit8 = 6;
            break;

        case NV_PFB_FBPA_CFG1_COL_15:
            pFbDramProperties->dramPageSize = 131072;
            pFbDramProperties->numColBits = 17;
            pFbDramProperties->colBitsAboveBit8 = 7;
            break;

        default:
            NV_PRINTF(LEVEL_ERROR, "unknown Page SIze! (%x)\n",
                      DRF_VAL(_PFB_FBPA, _CFG1, _COL, cfg1));
            return NV_ERR_INVALID_STATE;

    }



    pFbDramProperties->columnBits = DRF_VAL(_PFB_FBPA, _CFG1, _COL, cfg1);
    pFbDramProperties->rowBits    = DRF_VAL(_PFB_FBPA, _CFG1, _ROWA, cfg1)+8;

    pFbDramProperties->bankSwizzlePattern = 0;
    pFbDramProperties->bankSizeShift      = 0;
    pFbDramProperties->altBankSwizEnabled = NV_FALSE;

    return NV_OK;
}
/*!
 * @brief Handle FB interrupt
 *
 * This routine handles the FB interrupt NV_PMC_INTR_FBPA.
 *
 * @returns interrupt register status.
 */
NvV32
memsysServiceFBPA_GK104(POBJGPU pGpu, MemorySystem *pMemorySystem)
{
    NvV32  intr;
    NvU32  fbpaIndexPhys;
    NvV32  fbpaIndexVirt = 0;

    intr = GPU_REG_RD32(pGpu, NV_PMC_INTR_FBPA);

    if (!API_GPU_ATTACHED_SANITY_CHECK(pGpu))
    {
        NV_PRINTF(LEVEL_ERROR, "GPU is detached, bailing!\n");
        return 0;
    }

    //
    // Loop through all active FBPAs
    // In speaking with FB HW, there is a 1:1 mapping of FBIOs to FBPAs
    // which is why gpuGetActiveFBIOs_HAL() is ued
    //
    FOR_EACH_INDEX_IN_MASK(32, fbpaIndexPhys, gpuGetActiveFBIOs_HAL(pGpu))
    {
        if (intr & DRF_IDX_DEF(_PMC, _INTR_FBPA, _PART, fbpaIndexVirt, _PENDING))
        {
            memsysEdcServicePartition_HAL(pGpu, pMemorySystem, fbpaIndexVirt, fbpaIndexPhys);
            memsysEccServicePartition_HAL(pGpu, pMemorySystem, fbpaIndexVirt, fbpaIndexPhys);
        }
        fbpaIndexVirt++;
    }
    FOR_EACH_INDEX_IN_MASK_END;

    // get the new interrupt register status
    intr = GPU_REG_RD32(pGpu, NV_PMC_INTR_FBPA);

    if (!API_GPU_ATTACHED_SANITY_CHECK(pGpu))
    {
        NV_PRINTF(LEVEL_ERROR, "GPU is detached, bailing!\n");
        return 0;
    }

    return intr;
}

NV_STATUS
memsysCreateLTPatternInfoBuffer_GK104
(
    POBJGPU         pGpu,
    MemorySystem   *pMemorySystem,
    LTPATTERN_TYPE  ltPatternType,
    GDDR3LT_TYPE    ltType,
    NvU32           numBitsPerPackedTrPattern,
    NvU32           numTrPatternMask,
    NvU32           vbiosTrBufferSize,
    NvU8            *pVbiosTrBuffer
)
{
    MEMORY_SYSTEM_PRIVATE      *pPrivate;
    PFBLINKTRAININGINFOBLOCK    pFbLTInfo;
    PFBLTBUFFERINFO             pFbLTBufferInfo;
    NV_STATUS                   status;
    NvU32                       numTrPatterns;

    numTrPatterns = DRF_VAL(_MEM_TRAINING, _PATTERN, _COUNT, numTrPatternMask);

    pPrivate        = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    pFbLTInfo       = &pPrivate->fbLinkTrainingInfo;

    NV_PRINTF(LEVEL_INFO,
              "ltType=%u ltPatternType=%u numBitsPerPackedTrPattern=%u "
              "numTrPatterns=%u vbiosTrBufferSize=%u\n", (unsigned)ltType,
              (unsigned)ltPatternType, (unsigned)numBitsPerPackedTrPattern,
              (unsigned)numTrPatterns, (unsigned)vbiosTrBufferSize);

    if ((ltType != gddr3LT_rd       &&
         ltType != gddr3LT_wr       &&
         ltType != gddr3LT_vref     &&
         ltType != gddr3LT_vrefQ    &&
         ltType != sddr3LT_quse     &&
         ltType != gddr5LT_dbird    &&
         ltType != gddr5LT_dbiwr    &&
         ltType != gddr5LT_edcrd    &&
         ltType != gddr5LT_edcwr    &&
         ltType != gddr5LT_addr     &&
         ltType != sddr3LT_hwWrTr   &&
         ltType != sddr3LT_hwQuseTr)
     || (ltPatternType != ltPatternType_16bit           &&
         ltPatternType != ltPatternType_48bit           &&
         ltPatternType != ltPatternType_patternTable    &&
         ltPatternType != ltPatternType_patternTableIndex)
     || !pVbiosTrBuffer)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "Invalid argument: ltType=%u ltPatternType=%u pVbiosTrBuffer=0x%p\n",
                  (unsigned)ltType, (unsigned)ltPatternType, pVbiosTrBuffer);
        return NV_ERR_INVALID_ARGUMENT;
    }

    if (numTrPatterns == 0)
        return NV_OK;

    if (pFbLTInfo->numLTBuffers >= MAX_FB_LT_PATTERNINFO_BUFFERS)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "%d pattern sets! Cannot allocate more than %d number of pattern set\n",
                  pFbLTInfo->numLTBuffers, MAX_FB_LT_PATTERNINFO_BUFFERS);
        return NV_ERR_GENERIC;
    }

    pFbLTBufferInfo   = &pFbLTInfo->gddrLTBufferInfo[pFbLTInfo->numLTBuffers];

    // Determine the size of the link training bufffer based on the type
    if ((ltPatternType == ltPatternType_patternTable) || (ltPatternType == ltPatternType_patternTableIndex))
        pFbLTBufferInfo->trainingBufferSize = numTrPatterns * sizeof(NvU32);
    else
        pFbLTBufferInfo->trainingBufferSize = numTrPatterns * sizeof(NvU16);

    // Allocate the buffer
    pFbLTBufferInfo->trainingBuffer = portMemAllocNonPaged(pFbLTBufferInfo->trainingBufferSize);
    if (pFbLTBufferInfo->trainingBuffer == NULL)
    {
        status =  NV_ERR_NO_MEMORY;
        NV_PRINTF(LEVEL_ERROR,
                  "portMemAllocNonPaged failed: NV_STATUS=%0x04x size=%u numTrPatterns=%u\n",
                  (unsigned)status,
                  (unsigned)pFbLTBufferInfo->trainingBufferSize,
                  (unsigned)numTrPatterns);
        goto ltBufferalloc_Failed;
    }

    if (ltPatternType == ltPatternType_patternTableIndex)
        status = fbExtractLinkTrainingPatterns_PatternIndex(pVbiosTrBuffer,
                                                           (NvU32 *)pFbLTBufferInfo->trainingBuffer,
                                                           vbiosTrBufferSize,
                                                           numBitsPerPackedTrPattern,
                                                           numTrPatternMask);

    else if (ltPatternType == ltPatternType_patternTable)
        status = fbExtractLinkTrainingPatterns_PatternCopy(pVbiosTrBuffer,
                                                          (NvU32 *)pFbLTBufferInfo->trainingBuffer,
                                                          vbiosTrBufferSize,
                                                          numBitsPerPackedTrPattern,
                                                          numTrPatternMask);

    else
        status = fbExtractLinkTrainingPatterns_SSOVictimSeed(pVbiosTrBuffer,
                                                             pFbLTBufferInfo->trainingBuffer,
                                                             vbiosTrBufferSize,
                                                             numBitsPerPackedTrPattern,
                                                             numTrPatternMask);

    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "fbExtractLinkTrainingPatterns_xxx failed: NV_STATUS=%0x04x ltPatternType=%u\n",
                  (unsigned)status, (unsigned)ltPatternType);
        portMemFree(pFbLTBufferInfo->trainingBuffer);
        goto ltBufferalloc_Failed;
    }


    pFbLTBufferInfo->ltType                 = ltType;
    pFbLTBufferInfo->numTrainingPatterns    = numTrPatterns;
    pFbLTBufferInfo->numTimesLoadPatterns   = (ltPatternType == ltPatternType_48bit)? 1 :
                                                        pFbLTBufferInfo->numTrainingPatterns;
    pFbLTBufferInfo->patternType            = ltPatternType;
    pFbLTInfo->numLTBuffers++;

    if (sddr3LT_hwWrTr == ltType)
    {
        pMemorySystem->writeTrainingState = writeTrainingState_PatternFound;
    }

    if (sddr3LT_hwQuseTr == ltType)
    {
        pMemorySystem->quseTrainingState = quseTrainingState_PatternFound;
    }

    return NV_OK;

ltBufferalloc_Failed:
    pFbLTBufferInfo->trainingBufferSize     = 0;
    pFbLTBufferInfo->numTrainingPatterns    = 0;
    pFbLTBufferInfo->numTimesLoadPatterns   = 0;
    pFbLTBufferInfo->trainingBuffer         = NULL;
    pFbLTBufferInfo->ltType                 = gddr3LT_supported;
    pFbLTBufferInfo->patternType            = ltPatternType_unsupported;
    return status;
}

/*!
 * @brief Calculates the size of buffer required for link-training
 *
 * This differs from GT21x in that Fermi doesn't have channels.
 * The details of these calculations are provided for GT21x in bug 460716.
 *
 * @param[out]  pLTBufferSize   Required size of the link training buffer in bytes
 * @param[out]  pLTBufferAlign  Required alignment of the link training buffer in bytes
 */
NV_STATUS
memsysGetLinkTrainingBufferSize_GK104
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32        *pLTBufferSize,
    NvU32        *pLTBufferAlign
)
{
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    FBDRAMPROPERTIES       fbDramProperties;
    NV_STATUS              status;
    NvU32                  msb_column_bit_pos;
    NvU32                  per_partition_size_for_training;

    // GDDR3 is not supported in Fermi.
    NV_ASSERT((pMemorySystem->RamType != NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR3_BGA144) &&
              (pMemorySystem->RamType != NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR3_BGA136));

    // Reserve the memory only if SDDR3 LinkTraining is required and enabled
    if ((pMemorySystem->RamType != NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR3) ||
        (pMemorySystem->initialLinkTrainingState == initialLinkTrainingState_Disabled))
    {
        NV_PRINTF(LEVEL_INFO,
                  "No link training buffer is required.  Link training is %s.  Memory "
                  "type is 0x%04x.\n",
                  (pMemorySystem->initialLinkTrainingState == initialLinkTrainingState_Disabled ? "disabled" : "enabled"),
                  pMemorySystem->RamType);
        *pLTBufferSize  = 0;
        *pLTBufferAlign = 0;
        return NV_ERR_GENERIC;
    }

    status = memsysGetDramProperties_HAL(pGpu, pMemorySystem, &fbDramProperties);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "Failed to obtain dram properties; disabling link training\n");
        pMemorySystem->initialLinkTrainingState = initialLinkTrainingState_Disabled;
        return status;
    }

    // Determine msb bit position of column bits within per-channel RBC address
    msb_column_bit_pos = 1 + fbDramProperties.columnBits + 0;

    // Assume two byets per partition
    per_partition_size_for_training = (1<<(msb_column_bit_pos + 1));

    // Multiply times total number of partitions
    *pLTBufferSize  = per_partition_size_for_training * pPrivate->fbpas;

    // 64Kb alignment
    *pLTBufferAlign = 64 * 1024;

    NV_PRINTF(LEVEL_ERROR, "Allocated 0x%0x bytes for link-training\n",
              *pLTBufferSize);

    return NV_OK;
}

void
memsysRegisterGddr5PmuEventHandler_GK104
(
    POBJGPU pGpu,
    MemorySystem *pMemorySystem
)
{
    Pmu     *pPmu  = GPU_GET_PMU(pGpu);
    Perf    *pPerf = GPU_GET_PERF(pGpu);

    NV_CHECK_OR_RETURN_VOID(LEVEL_INFO, pPmu != NULL);

    //
    // Track PMU's INIT and DEINIT events to defer any MCLK changes when the PMU
    // is not bootstrapped.
    //
    if (!pMemorySystem->bMemsysGddr5PmuEventHandle)
    {
        pMemorySystem->bMemsysGddr5PmuEventHandle = NV_TRUE;

        // Defer MCLK changes until PMU init and _fbRunGddr5LinkTraining_GT212.
        perfChangeSeqClientLock(pGpu, pPerf,
            NV2080_CTRL_PERF_CHANGE_SEQ_LOCK_CLIENT_MCLK_GDDR5_INIT, NV_TRUE);
    }
}

/*!
 * @brief Poll for completion of nonlegacy link training
 *
 * @param[in]   pGpu    The graphics processor object
 * @param[in]   thisFb  The framebuffer object
 */
#ifdef NV_PFB_FBPA_TRAINING_STATUS_SUBP2_STATUS
#error memsysBuildLinkTrainingPollForCompletionSeq assumes only two subpartitions.
#endif

NV_STATUS
memsysBuildLinkTrainingPollForCompletionSeq_GK104
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    PSEQSCRIPT    pSeqScript,
    NvU32         timeoutUs
)
{
    NvU32        i0;                            // partition
    NvU32        activeFBIOs = gpuGetActiveFBIOs_HAL(pGpu);
    NvU32        numSubpartitions;

    memsysGetNumOfChnPerPartition_HAL(pGpu, pMemorySystem, &numSubpartitions);

    // Wait for each partition to complete
    for (i0 = 0; i0 < MAX_NUM_PARTITIONS; i0++)
    {
        if (NVBIT(i0) & activeFBIOs)
        {
            if (numSubpartitions == SINGLE_SUB_PARTITION)
            {
                seqScriptInsert_POLL(pSeqScript,
                    FB_FBPA_UC(pMemorySystem, _TRAINING_STATUS, i0),
                    DRF_SHIFTMASK(NV_PFB_FBPA_TRAINING_STATUS_SUBP1_STATUS),
                    DRF_DEF(_PFB_FBPA, _TRAINING_STATUS, _SUBP1_STATUS, _FINISHED),
                    timeoutUs);
            }
            else
            {
                seqScriptInsert_POLL(pSeqScript,
                    FB_FBPA_UC(pMemorySystem, _TRAINING_STATUS, i0),
                    DRF_SHIFTMASK(NV_PFB_FBPA_TRAINING_STATUS_SUBP0_STATUS)         |
                    DRF_SHIFTMASK(NV_PFB_FBPA_TRAINING_STATUS_SUBP1_STATUS),
                    DRF_DEF(_PFB_FBPA, _TRAINING_STATUS, _SUBP0_STATUS, _FINISHED)  |
                    DRF_DEF(_PFB_FBPA, _TRAINING_STATUS, _SUBP1_STATUS, _FINISHED),
                    timeoutUs);
            }
        }
    }

    return NV_OK;
}

NV_STATUS
memsysDestroyLinkTrainingBuffer_GK104
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    MEMORY_SYSTEM_PRIVATE      *pPrivate;
    PFBLINKTRAININGINFOBLOCK    pFbLTInfo;
    PFBLTBUFFERINFO             pFbLTBufferInfo;
    NvU32                       i;

    pPrivate              = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    pFbLTInfo             = &pPrivate->fbLinkTrainingInfo;

    for (i = 0; i < pFbLTInfo->numLTBuffers; i++)
    {
        pFbLTBufferInfo = &pFbLTInfo->gddrLTBufferInfo[i];
        if (pFbLTBufferInfo->trainingBuffer)
        {
            pFbLTBufferInfo->trainingBufferSize = 0;
            portMemFree(pFbLTBufferInfo->trainingBuffer);
        }
    }

    pMemorySystem->initialLinkTrainingState = initialLinkTrainingState_Unknown;
    return NV_OK;
}

/*!
 * @brief Query FB calibration lock fail values, reset if asked to do so
 *
 * @param[out]    pGCLF             NV2080_CTRL_FB_GET_CALIBRATION_LOCK_FAILED_PARAMS
 *
 * @returns NV_OK
 */
NV_STATUS
memsysGetCalibrationLockFailed_GK104
(
    POBJGPU                                            pGpu,
    MemorySystem                                      *pMemorySystem,
    NV2080_CTRL_FB_GET_CALIBRATION_LOCK_FAILED_PARAMS *pGCLF
)
{
    NvU32 calRb3 = GPU_REG_RD32(pGpu, NV_PFB_FBIO_CALMASTER_RB3);
    NvU32 calRb4 = GPU_REG_RD32(pGpu, NV_PFB_FBIO_CALMASTER_RB4);
    NvU32 calRb5 = GPU_REG_RD32(pGpu, NV_PFB_FBIO_CALMASTER_RB5);

    pGCLF->driveStrengthRiseCount = DRF_VAL(_PFB, _FBIO_CALMASTER_RB3, _RISE_FAIL_CNT, calRb3);
    pGCLF->driveStrengthFallCount = DRF_VAL(_PFB, _FBIO_CALMASTER_RB3, _FALL_FAIL_CNT, calRb3);
    pGCLF->driveStrengthTermCount = DRF_VAL(_PFB, _FBIO_CALMASTER_RB4, _TERM_FAIL_CNT, calRb4);
    pGCLF->slewStrengthRiseCount = DRF_VAL(_PFB, _FBIO_CALMASTER_RB5, _RISE_FAIL_CNT, calRb5);
    pGCLF->slewStrengthFallCount = DRF_VAL(_PFB, _FBIO_CALMASTER_RB5, _FALL_FAIL_CNT, calRb5);

    if (pGCLF->driveStrengthRiseCount != 0 ||
        pGCLF->driveStrengthFallCount != 0 ||
        pGCLF->driveStrengthTermCount != 0 ||
        pGCLF->slewStrengthRiseCount  != 0 ||
        pGCLF->slewStrengthFallCount  != 0)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "Calibration Lock Failed.  Drive strength: rising %d falling %d term %d"
                  "  Slew strength: rising %d falling %d.\n",
                  pGCLF->driveStrengthRiseCount,
                  pGCLF->driveStrengthFallCount,
                  pGCLF->driveStrengthTermCount, pGCLF->slewStrengthRiseCount,
                  pGCLF->slewStrengthFallCount);
    }

    if (pGCLF->flags & NV2080_CTRL_CMD_FB_GET_CAL_FLAG_RESET)
    {
        calRb3 = FLD_SET_DRF(_PFB, _FBIO_CALMASTER_RB3, _RISE_FAIL_CNT, _RST, calRb3);
        calRb3 = FLD_SET_DRF(_PFB, _FBIO_CALMASTER_RB3, _FALL_FAIL_CNT, _RST, calRb3);
        GPU_REG_WR32(pGpu, NV_PFB_FBIO_CALMASTER_RB3, calRb3);

        calRb4 = FLD_SET_DRF(_PFB, _FBIO_CALMASTER_RB4, _TERM_FAIL_CNT, _RST, calRb4);
        GPU_REG_WR32(pGpu, NV_PFB_FBIO_CALMASTER_RB4, calRb4);

        calRb5 = FLD_SET_DRF(_PFB, _FBIO_CALMASTER_RB5, _RISE_FAIL_CNT, _RST, calRb5);
        calRb5 = FLD_SET_DRF(_PFB, _FBIO_CALMASTER_RB5, _FALL_FAIL_CNT, _RST, calRb5);
        GPU_REG_WR32(pGpu, NV_PFB_FBIO_CALMASTER_RB5, calRb5);
    }

    return NV_OK;
}

/*!
 *  @@brief Writes TRAINING_CMD registers taking into account
 *          number of subpartitions per partition.
 *
 *  @param[in] trainingVal     value to write
 *
 *  @returns NV_OK
 *
 */
NV_STATUS
memsysSeqWriteTrainingCmdReg_GK104
(
   POBJGPU       pGpu,
   MemorySystem *pMemorySystem,
   PSEQSCRIPT    pSeqScript,
   NvU32         trainingVal
)
{
    NvU32  numSubpartitions, i;

    memsysGetNumOfChnPerPartition_HAL(pGpu, pMemorySystem, &numSubpartitions);

    NV_PRINTF(LEVEL_INFO, "trainingVal=0x%08x  numSubpartitions=%u\n",
              trainingVal, numSubpartitions);

    if (numSubpartitions == SINGLE_SUB_PARTITION)
    {
        seqScriptInsert_WRITE_REG(pSeqScript, FB_FBPA_BC(pMemorySystem, _TRAINING_CMD(1)), trainingVal);
    }
    else
    {
        for(i = 0; i < NV_PFB_FBPA_TRAINING_CMD__SIZE_1; i++)
        {
            seqScriptInsert_WRITE_REG(pSeqScript, FB_FBPA_BC(pMemorySystem, _TRAINING_CMD(i)), trainingVal);
        }
    }

    return NV_OK;
}

/*!
 *  @@brief Helper function to writes the per partition register value for
 *          the skinny partition
 *
 *  @param[in] pSeq            Sequencer object if open, else NULL implies a direct Reg write
 *  @param[in] addr            Addr of Generic Reg for which writes are required
 *  @param[in] data            Value to write
 *
 *  @returns nothing
 */
void
memsysWriteSkinnyPartitionReg_GK104
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    PSEQSCRIPT    pSeqScript,
    NvU32         addr,
    NvU32         data
)
{
    NvU32       activeFBIOs = gpuGetActiveFBIOs_HAL(pGpu);
    NvU32       skinnyPartIndex = (pMemorySystem->memoryPartitionInfo.defaultPartitionGroupId ? 0 : 1);
    NvU32       i = 0;

    for (i = 0; i < MAX_NUM_PARTITIONS; i++)
    {
        if (activeFBIOs & NVBIT(i))
        {
            if (pMemorySystem->memoryPartitionInfo.pMemPartInfoEntries[skinnyPartIndex].PartitionMask & NVBIT(i))
            {
                if (pSeqScript)
                {
                    seqScriptInsert_WRITE_REG(pSeqScript, FB_FBPA_UC_REG(pMemorySystem, i, addr), data);
                }
                else
                {
                    GPU_REG_WR32(pGpu, FB_FBPA_UC_REG(pMemorySystem, i, addr), data);
                }
            }
        }
    }
}

/*!
 *  @@brief Helper function to read a specified register for the first physical
 *           partition belonging to the skinny partition in case of Mixed Density
 *
 *  @param[in] addr            Addr of Generic Reg to be read
 *
 *  @returns The register value read for the first physical partition belonging
 *           to the Skinny Logical Partition
 */
NvU32
memsysReadPerPartitionReg_GK104
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         addr,
    NvU32         partIndex
)
{
    NvU32   activeFBIOs = gpuGetActiveFBIOs_HAL(pGpu);
    NvU32   i = 0;
    NvU32   regValue = 0;

    for (i = 0; i < MAX_NUM_PARTITIONS; i++)
    {
        if (activeFBIOs & NVBIT(i))
        {
            if (pMemorySystem->memoryPartitionInfo.pMemPartInfoEntries[partIndex].PartitionMask & NVBIT(i))
            {
                regValue = GPU_REG_RD32(pGpu, FB_FBPA_UC_REG(pMemorySystem, i, addr));
                break;
            }
        }
    }
    return regValue;
}

/*!
 * @brief Get the TESTCMD self refresh entry values for GDDR5
 *
 * @param[out]    pEntry1   TESTCMD value for ENTRY1
 * @param[out]    pEntry2   TESTCMD value for ENTRY2
 */
void
memsysGetSelfRefreshEntryValsGddr5_GK104
(
    POBJGPU pGpu,
    MemorySystem *pMemorySystem,
    NvU32 *pEntry1,
    NvU32 *pEntry2
)
{
    *pEntry1 = DRF_DEF(_PFB_FBPA, _TESTCMD, _CKE,  _DDR5_SELF_REF_ENTRY1) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _CS0,  _DDR5_SELF_REF_ENTRY1) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _CS1,  _DDR5_SELF_REF_ENTRY1) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _RAS,  _DDR5_SELF_REF_ENTRY1) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _CAS,  _DDR5_SELF_REF_ENTRY1) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _WE,   _DDR5_SELF_REF_ENTRY1) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _RES,  _DDR5_SELF_REF_ENTRY1) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _BANK, _DDR5_SELF_REF_ENTRY1) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _ADR,  _DDR5_SELF_REF_ENTRY1) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _HOLD, _DDR5_SELF_REF_ENTRY1) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _GO,   _DDR5_SELF_REF_ENTRY1);

    *pEntry2 = DRF_DEF(_PFB_FBPA, _TESTCMD, _CKE,  _DDR5_SELF_REF_ENTRY2) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _CS0,  _DDR5_SELF_REF_ENTRY2) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _CS1,  _DDR5_SELF_REF_ENTRY2) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _RAS,  _DDR5_SELF_REF_ENTRY2) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _CAS,  _DDR5_SELF_REF_ENTRY2) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _WE,   _DDR5_SELF_REF_ENTRY2) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _RES,  _DDR5_SELF_REF_ENTRY2) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _BANK, _DDR5_SELF_REF_ENTRY2) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _ADR,  _DDR5_SELF_REF_ENTRY2) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _HOLD, _DDR5_SELF_REF_ENTRY2) |
               DRF_DEF(_PFB_FBPA, _TESTCMD, _GO,   _DDR5_SELF_REF_ENTRY2);
}

/*!
 * @brief Enable DRAM self refresh.
 *
 * @param[in/out] pSeq      Sequencer object. If NULL, write registers immediately.
 */
void
memsysEnableSelfRefresh_GK104
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    POBJSEQ       pSeq
)
{
    PSEQSCRIPT pSeqScript = pMemorySystem->pSeqScript;
    NvU32 entry1;
    NvU32 entry2;

    switch (pMemorySystem->RamType)
    {
        case NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR3:
        case NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR4:
            memsysGetSelfRefreshEntryValsSddr3_HAL(pGpu, pMemorySystem, &entry1, &entry2);
            break;
        case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR5:
        case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR5X:
        case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR6:
        case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR6X:
        case NV2080_CTRL_FB_INFO_RAM_TYPE_HBM1:
        case NV2080_CTRL_FB_INFO_RAM_TYPE_HBM2:
            memsysGetSelfRefreshEntryValsGddr5_HAL(pGpu, pMemorySystem, &entry1, &entry2);
            break;
        default:
            NV_ASSERT_OR_RETURN_VOID(0);
    }

    if (pSeq)
    {
        // Issue precharge command to make sure all banks are closed.
        seqScriptInsert_WRITE_REG(pSeqScript, FB_FBPA_BC(pMemorySystem, _PRE), NV_PFB_FBPA_PRE_CMD_PRECHARGE_1);

        //
        // Disable DRAM auto refresh.  On GT21x this is just before _SELF_REF_CMD.
        // Since _SELF_REF_CMD is broken we have to use _TESTCMD, which does not
        // wait for pending transactions.  So we have to make sure all of the refreshes
        // are done.  Bug 665236.
        //
        seqScriptInsert_WRITE_REG(pSeqScript, FB_FBPA_BC(pMemorySystem, _REFCTRL), DRF_DEF(_PFB_FBPA, _REFCTRL, _VALID, _0));
        seqScriptInsert_WAIT_FLUSH(pSeqScript, MEMORY_COMMAND_DELAY);

        // Issue Autorefresh commands.
        // This gains us a bit of time ahead of the standard refresh counter.
        seqScriptInsert_WRITE_REG(pSeqScript, FB_FBPA_BC(pMemorySystem, _REF), NV_PFB_FBPA_REF_CMD_REFRESH_1);
        seqScriptInsert_WRITE_REG(pSeqScript, FB_FBPA_BC(pMemorySystem, _REF), NV_PFB_FBPA_REF_CMD_REFRESH_1);
        seqScriptInsert_WAIT_FLUSH(pSeqScript, MEMORY_COMMAND_DELAY);

        // Write NV_PFB_FBPA_TESTCMD to enable self-refresh.
        seqScriptInsert_WRITE_REG(pSeqScript, FB_FBPA_BC(pMemorySystem, _TESTCMD), entry1);
        seqScriptInsert_WRITE_REG(pSeqScript, FB_FBPA_BC(pMemorySystem, _TESTCMD), entry2);
    }
    else
    {
        // Issue precharge command to make sure all banks are closed.
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _PRE, NV_PFB_FBPA_PRE_CMD_PRECHARGE_1);

        //
        // Disable DRAM auto refresh.  On GT21x this is just before _SELF_REF_CMD.
        // Since _SELF_REF_CMD is broken we have to use _TESTCMD, which does not
        // wait for pending transactions.  So we have to make sure all of the refreshes
        // are done.  Bug 665236.
        //
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _REFCTRL, DRF_DEF(_PFB_FBPA, _REFCTRL, _VALID, _0));
        GPU_REG_RD32(pGpu, NV_PMC_BOOT_0);
        osDelayUs(MEMORY_COMMAND_DELAY);

        // Issue Autorefresh commands.
        // This gains us a bit of time ahead of the standard refresh counter.
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _REF, NV_PFB_FBPA_REF_CMD_REFRESH_1);
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _REF, NV_PFB_FBPA_REF_CMD_REFRESH_1);
        GPU_REG_RD32(pGpu, NV_PMC_BOOT_0);

        // use 1 dummy read to fbio register to introduce a delay of ~1 usec sim time.
        ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _FBIO_CFG1);

        // Write NV_PFB_FBPA_TESTCMD to enable self-refresh.
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _TESTCMD, entry1);
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _TESTCMD, entry2);
    }
}

/*!
 * @brief Return FBPA unicast/multicast address space stride
 *
 * @retval      FBPA address space stride
 */
NvU32
memsysStride_GK104
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    ct_assert(NV_PFB_FBPA_STRIDE == NV_FBPA_PRI_STRIDE);
    return  NV_PFB_FBPA_STRIDE;
}

/*!
 * @brief Calculate settings to enable/disable the Memory DLL/PLL.
 *
 * @param[in] pHalTiming    FB timing flags.
 * @param[in] DllMask       Mask to enable/disable the Memory DLL/PLL.
 */
NV_STATUS
memsysCalcMRS_EMRS_MemoryDllPll_GK104
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    void         *pHalTiming,
    NvU32         DllMask
)
{
    PFBHALTIMING_FERMI pTiming = (PFBHALTIMING_FERMI) pHalTiming;

    if (pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_DLL)
    {
        switch (pMemorySystem->RamType)
        {
            case NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR3:
            case NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR4:
                if (FLD_TEST_DRF(_FBRAMSETTING, _FLAGS, _DLL, _OFF, pTiming->flags))
                {
                    // Turn DLL off before frequency change on SDDR3
                    pTiming->emrsBefFreq2   |= DllMask;
                    pTiming->emrsBefTiming0 |= DllMask;
                    pTiming->emrsBefTiming  |= DllMask;
                    pTiming->emrsAftTiming  |= DllMask;
                }
                else
                {
                     // Turn DLL on before timing change on SDDR3
                    pTiming->emrsBefTiming0 &= ~DllMask;
                    pTiming->emrsBefTiming  &= ~DllMask;
                    pTiming->emrsAftTiming  &= ~DllMask;
                }
                break;

            case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR5:
            case NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR5X:
            case NV2080_CTRL_FB_INFO_RAM_TYPE_HBM1:
            case NV2080_CTRL_FB_INFO_RAM_TYPE_HBM2:
                // DLL / PLL bit is opposite on GDDR5
                if (FLD_TEST_DRF(_FBRAMSETTING, _FLAGS, _DLL, _OFF, pTiming->flags))
                {
                    pTiming->emrsBefTiming &= ~DllMask;
                    pTiming->emrsAftTiming &= ~DllMask;
                }
                else
                {
                    pTiming->emrsAftTiming |= DllMask;
                }
                break;

            default:
                if (FLD_TEST_DRF(_FBRAMSETTING, _FLAGS, _DLL, _OFF, pTiming->flags))
                {
                    pTiming->emrsBefTiming |= DllMask;
                    pTiming->emrsAftTiming |= DllMask;
                }
                else
                {
                    pTiming->emrsAftTiming &= ~DllMask;
                }
                break;
        }
    }

    return NV_OK;
}

/*!
 * @brief Load any needed initial RD/WR CRC settings.
 *
 * @return void
 */
void
memsysLoadRdWrCRC_GK104
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    // Write MRS4 to enable RD/WR CRC if EDC is enabled.
    if ((IS_MEMORY_GDDR5_VARIANT(pMemorySystem->RamType) ||
         IS_MEMORY_HBM_VARIANT(pMemorySystem->RamType))
            &&
        (pMemorySystem->bFbpaPresent)
            &&
        (pMemorySystem->fbSettingTypeFlags & NV_FBRAMSETTING_TYPE_GDDR5_EDC_ENABLED) != 0)
    {
        NvU32 mrs4 = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _GENERIC_MRS4);
        mrs4 = FLD_SET_DRF(_PFB_FBPA, _GENERIC_MRS4, _ADR_GDDR5_WRCRC,
                           _ENABLED, mrs4);
        mrs4 = FLD_SET_DRF(_PFB_FBPA, _GENERIC_MRS4, _ADR_GDDR5_RDCRC,
                           _ENABLED, mrs4);
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _GENERIC_MRS4, mrs4);
    }
}

