/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2014-2022 by NVIDIA Corporation.  All rights reserved.  All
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
#include "objtmr.h"
#include "objfuse.h"
#include "gpu/vbios/bit.h"
#include "gpu/inforom/inforom.h"

#include "physical/gpu/gr/graphics.h"

#include "fermi/fermi_fb.h"
#include "pascal/pascal_fb.h"

#include "gpu/mem_sys/mem_sys_partition.h"

#include "pascal/gp100/dev_graphics_nobundle.h"
#include "pascal/gp100/dev_fbpa.h"
#include "pascal/gp100/dev_fbpa_off.h"
#include "pascal/gp100/dev_fbpa_addendum.h"
#include "pascal/gp100/dev_ltc.h"
#include "pascal/gp100/hwproject.h"

#ifdef USE_AMAPLIB
#include "amap_v1.h"
#endif

#define NUM_GALOIS_BANK_SWIZZLE_BITS 17
#define NUM_GALOIS_PSEUDO_CHANNEL_SWIZZLE_BITS 25

//
// - Pascal_thru_Turing design supports an SEC / DED ECC code arranged
//   as a 4 burst 64/8 data_ecc pattern.
// - In preAmpere HBM designs,  if you want a DED then you have to
//   insert both double bit errors in 64bit of data.
// - In preAmpere GDDR* designs, any two bits would do to create a
//   DED in 256bit of data
// - So, using arbitrary kill pointer offset value of 4.
//
#define ECC_WRITE_KILL_PTR_OFFSET 4

/*!
 * ECC pre-initialization routine. (Done before SLI link)
 *
 * @param[in]     pGpu          OBJGPU pointer
 * @param[in]     pMemorySystem MemorySystem pointer
 *
 * @returns NV_OK on success, NV_ERR_GENERIC on failure
 */
NV_STATUS
memsysEccPreInit_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    Graphics *pGr = GPU_GET_GR(pGpu);
    NvBool bIsOverrideTrue = NV_FALSE;
    NvBool bIsEnabled = NV_FALSE;

    // SW WAR - FECS_OVERRIDE registers can't be read when PGRAPH is in reset
    if(pMemorySystem->bBug1618435CapsFeatureOverride)
    {
        NV_ASSERT_OK_OR_RETURN(grSetEnable_HAL(pGpu, pGr, NV_TRUE));
    }

    //check the LTC ECC feature override register
    memsysCheckLtcEccFeatureOverride_HAL(pGpu, pMemorySystem, &bIsOverrideTrue, &bIsEnabled);

    //check for LTC
    if(bIsOverrideTrue)
    {
        NV_PRINTF(LEVEL_ERROR, "FECS override applied to FB LTC ECC\n");

        pMemorySystem->bEccLtcFecsOverrideOn = NV_TRUE;

        // take the feature override value
        if(bIsEnabled)
        {
            pMemorySystem->bEccLtcFecsOverrideOn = NV_TRUE;
        }
    }

    //check the DRAM ECC feature override register
    memsysCheckDramEccFeatureOverride_HAL(pGpu, pMemorySystem, &bIsOverrideTrue, &bIsEnabled);

    // check for DRAM
    if(bIsOverrideTrue)
    {
        NV_PRINTF(LEVEL_ERROR, "FECS override applied to FB DRAM ECC\n");

        pMemorySystem->bEccLtcFecsOverrideOn = NV_TRUE;

        // take the feature override value
        if(bIsEnabled)
        {
            pMemorySystem->bEccLtcFecsOverrideEnabled = NV_TRUE;
        }
    }

    // SW WAR - FECS_OVERRIDE registers can't be read when PGRAPH is in reset
    if(pMemorySystem->bBug1618435CapsFeatureOverride)
    {
        NV_ASSERT_OK_OR_RETURN(grSetEnable_HAL(pGpu, pGr, NV_FALSE));
    }

    return memsysEccPreInit_GK104(pGpu, pMemorySystem);
}

/*!
 * ECC initialization routine
 *
 * @param[in]     pGpu          OBJGPU pointer
 * @param[in]     pMemorySystem MemorySystem pointer
 *
 * @returns NV_OK on success, NV_ERR_GENERIC on failure
 */
NV_STATUS
memsysEccInit_GP100
(
    POBJGPU pGpu,
    MemorySystem *pMemorySystem
)
{
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);

    // Enable AERR interrupt on HBM interface
    if (!(pGpu->getProperty(pGpu, PDB_PROP_GPU_BROKEN_FB)))
    {
        memsysSetAERRIntr_HAL(pGpu, pMemorySystem, NV_TRUE);
    }

    if (pMemorySystem->bEccLtcEnabled ||
        (pMemorySystem->bEccLtcFecsOverrideOn && pMemorySystem->bEccLtcFecsOverrideEnabled))
    {
        pPrivate->ltcEccStatus.enabled = NV_TRUE;
        pPrivate->ltcEccStatus.scrubComplete = NV_TRUE;
        pPrivate->ltcEccStatus.supported = pMemorySystem->getProperty(pMemorySystem, PDB_PROP_MEMSYS_ECC_LTC_CAPABLE);
    }

    if (!pMemorySystem->bEccFbpaEnabled||
        (pMemorySystem->bEccLtcFecsOverrideOn && !pMemorySystem->bEccLtcFecsOverrideEnabled))
    {
        return NV_OK;
    }

    pPrivate->fbpaEccStatus.enabled = NV_TRUE;
    pPrivate->fbpaEccStatus.supported =
        pMemorySystem->getProperty(pMemorySystem, PDB_PROP_MEMSYS_ECC_FBPA_CAPABLE);

    memsysEccClearExceptions_HAL(pGpu, pMemorySystem);
    // enable FB ecc interrupts
    memsysEccIntrControl_HAL(pGpu, pMemorySystem, NV_TRUE, NV_TRUE);

    return NV_OK;
}

NV_STATUS
memsysEccConfigureAmap_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    NV_STATUS              status   = NV_OK;
#ifdef USE_AMAPLIB
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    ConfParamsV1           confParams;
    FBDRAMPROPERTIES       dramDualRankProperties;

    portMemSet(&confParams, 0, sizeof(ConfParamsV1));
    status = memsysGetAmapConfParams(pGpu, pMemorySystem, (void *)&confParams);

    if (NV_OK == status)
    {
        NvU32 numFSSlices = memsysCalculateNumFSSlices_HAL(pGpu, pMemorySystem);
        // call amap library to setup a new configuration to use
        pPrivate->pAmapConf = configNewAmapV1(&confParams);

        // invoke AMAP dual rank config
        if (IS_MEMORY_HBM_VARIANT(pMemorySystem->RamType) &&
            !pGpu->getProperty(pGpu, PDB_PROP_GPU_BROKEN_FB))
        {
            memsysGetDramDualRankProperties_HAL(pGpu, pMemorySystem, &dramDualRankProperties);

            configAmapDualRanksV1(pPrivate->pAmapConf,
                dramDualRankProperties.bDualRankEnable,
                dramDualRankProperties.numBanksPerRank);
        }

        if (memsysIsBalancedConfigEnabled_HAL(pGpu, pMemorySystem))
        {
            configAmapBalancedLTCFS(pPrivate->pAmapConf, NV_TRUE);
        }
        configAmapSlicesFSV1(pPrivate->pAmapConf, numFSSlices);
        
    }
#endif
    return status;
}

NV_STATUS
memsysEccFreeAmap_GP100(POBJGPU pGpu, MemorySystem *pMemorySystem)
{
#ifdef USE_AMAPLIB
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);

    if (pPrivate->pAmapConf)
    {
        freeAmapConfV1(pPrivate->pAmapConf);
        pPrivate->pAmapConf = NULL;
    }
#endif

    return NV_OK;
}

/*!
 * AERR Enable/disable
 *
 * @param[in]     aerrEnable NvBool enable flag
 *
 * @returns NV_OK on success, NV_ERR_GENERIC on failure
 */

NV_STATUS
memsysSetAERRIntr_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvBool        aerrEnable
)
{
    NvU32   aerrControl;

    // if FB is not enabled, return
    if (pGpu->getProperty(pGpu, PDB_PROP_GPU_BROKEN_FB))
    {
        return NV_OK;
    }

    //
    // AERR is a feature of HBM. This HAL may be invoked for all chips that are HBM-capable.
    // However, an HBM-capable chip may not have HBM connected. Ergo, it neceessary to check
    // if HBM is actually connected. Early bail if HBM not connected.
    //
    if (!IS_MEMORY_HBM_VARIANT(pMemorySystem->RamType))
    {
        return NV_OK;
    }

    //
    // AERR is the parity check of the HBM command/address interface.
    // There is one AERR output pin per channel.  HBM device accepts a parity
    // input from the memory controller per the respective Row or Column
    // command truth table, compares it with the data received on the respective
    // R[5:0] or C[7:0] inputs for that cycle, and indicates on the AERR pin
    // whether a parity error has occurred.
    //

    aerrControl = ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _AERR);

    // Enable AERR handling if requested AND feature is enabled
    if ((aerrEnable == NV_TRUE) &&
        !pMemorySystem->bAerrForceDisable)
    {
        aerrControl = FLD_SET_DRF(_PFB_FBPA, _AERR, _INTR_ENABLE, _ON, aerrControl);

        // Reset AERR error counters
        aerrControl = FLD_SET_DRF(_PFB_FBPA, _AERR, _RESET_COUNT_SUBP0, _ENABLE, aerrControl);
        aerrControl = FLD_SET_DRF(_PFB_FBPA, _AERR, _RESET_COUNT_SUBP1, _ENABLE, aerrControl);
        ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _AERR, aerrControl);

        aerrControl = FLD_SET_DRF(_PFB_FBPA, _AERR, _RESET_COUNT_SUBP0, _DISABLE, aerrControl);
        aerrControl = FLD_SET_DRF(_PFB_FBPA, _AERR, _RESET_COUNT_SUBP1, _DISABLE, aerrControl);
    }
    else
    {
        aerrControl = FLD_SET_DRF(_PFB_FBPA, _AERR, _INTR_ENABLE, _OFF, aerrControl);
    }
    ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _AERR, aerrControl);

    return NV_OK;
}

/*!
 * @brief ECC single & double bit error interrupt enable/disable
 *
 * Enable & disable single and/or double bit error interrupts
 *
 * @param[in]   singleBitErrorIntr   NV_TRUE to enable single bit error interrupts, NV_FALSE to disable
 * @param[in]   doubleBitErrorIntr   NV_TRUE to enable double bit error interrupts, NV_FALSE to disable
 *
 * @retval      NV_OK       always
 */

NV_STATUS
memsysEccIntrControl_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvBool        singleBitErrorIntr,
    NvBool        doubleBitErrorIntr
)
{
    NvU32   fbpaEccCtrl;

    fbpaEccCtrl = (ENG_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, _ECC_INTR_CTRL));
    if (singleBitErrorIntr == NV_TRUE)
    {
        fbpaEccCtrl = FLD_SET_DRF(_PFB_FBPA, _ECC_INTR_CTRL, _SEC_INTR_EN, _ENABLED, fbpaEccCtrl);
    }
    else
    {
        fbpaEccCtrl = FLD_SET_DRF(_PFB_FBPA, _ECC_INTR_CTRL, _SEC_INTR_EN, _DISABLED, fbpaEccCtrl);
    }
    if (doubleBitErrorIntr == NV_TRUE)
    {
        fbpaEccCtrl = FLD_SET_DRF(_PFB_FBPA, _ECC_INTR_CTRL, _DED_INTR_EN, _ENABLED, fbpaEccCtrl);
    }
    else
    {
        fbpaEccCtrl = FLD_SET_DRF(_PFB_FBPA, _ECC_INTR_CTRL, _DED_INTR_EN, _DISABLED, fbpaEccCtrl);
    }
    ENG_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, _ECC_INTR_CTRL, fbpaEccCtrl);

    return NV_OK;
}

/*!
 *
 * Used to disable single bit error interrupts if the reporting
 * threshold is reached.  Prevents interrupt storms.
 *
 * SEC: Single Error Correctable
 *
 * @param[in]   fbpaIndexPhys   FBPA index
 *
 */

void
memsysDisableEccSecIntrControl_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         fbpaIndexPhys
)
{
    NvU32   fbpaEccCtrl =
        ENG_IDX_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, fbpaIndexPhys, _ECC_INTR_CTRL);

    fbpaEccCtrl = FLD_SET_DRF(_PFB_FBPA, _ECC_INTR_CTRL,
            _SEC_INTR_EN, _DISABLED, fbpaEccCtrl);

    ENG_IDX_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, fbpaEccCtrl, _ECC_INTR_CTRL, fbpaIndexPhys);
}

/*!
 * Get ECC specific properties for each CHIP
 *
 * @param[in]   pFbDramProperties Pointer to FB properties struct
 *
 */
void
memsysGetDramEccProperties_GP100
(
    POBJGPU            pGpu,
    MemorySystem      *pMemorySystem,
    PFBDRAMPROPERTIES  pFbDramProperties
)
{
    if (IS_MEMORY_HBM_VARIANT(pMemorySystem->RamType))
    {
        // HBM doesn't require 1/16th of memory for ECC
        pFbDramProperties->ltc_lines_per_page = NV_PFB_FBPA_ECC_LTC_LINES_PER_PAGE;
        pFbDramProperties->ecc_lines_per_page = NV_PFB_FBPA_ECC_LTC_LINES_PER_PAGE;      // 16
    }
    else
    {
        pFbDramProperties->ltc_lines_per_page = NV_PFB_FBPA_ECC_LTC_LINES_PER_PAGE;
        pFbDramProperties->ecc_lines_per_page = NV_PFB_FBPA_ECC_ECC_LINES_PER_PAGE;
    }
}

/*!
 * Read ECC address and parse RBC address
 *
 * @param[in]     pGpu            OBJGPU pointer
 * @param[in]     pMemorySystem   MemorySystem pointer
 * @param[in]     subPartitionNum FBPA SubPartition
 * @param[in]     fbpaIndexPhys   FBPA physical index
 * @param[in]     bIsSbe          True if its SBE, else false for DBE.
 * @param[out]    *fbpaEccAddr    NV_PFB_FBPA_0_ECC_ADDR
 * @param[out]    *fbpaEccAddrExt NV_PFB_FBPA_0_ECC_ADDR_EXT
 * @param[out]    *fbpaEccAddrExt2 NV_PFB_FBPA_0_ECC_ADDR_EXT2
 * @param[out]    *eccRow         RBC row
 * @param[out]    *eccCol         RBC column
 * @param[out]    *eccExtCol      RBC external column
 * @param[out]    *eccBank        RBC bank
 * @param[out]    *eccExtBank     RBC extbank
 * @param[out]    *eccPseudoChannel RBC PseudoChannel
 * @returns NV_OK on success, NV_ERR_GENERIC on failure
 */

NV_STATUS
memsysEccReadAddrRBC_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         subPartitionNum,
    NvU32         fbpaIndexPhys,
    NvBool        bIsSbe,
    NvU32        *fbpaEccAddr,
    NvU32        *fbpaEccAddrExt,
    NvU32        *fbpaEccAddrExt2,
    NvU32        *eccRow,
    NvU32        *eccCol,
    NvU32        *eccExtCol,
    NvU32        *eccBank,
    NvU32        *eccExtBank,
    NvU32        *eccPseudoChannel
)
{
    FB_ECC_ERROR_TYPE eccErrorType;

    eccErrorType = (bIsSbe == NV_TRUE) ?
                   FB_ECC_ERROR_TYPE_SEC :
                   FB_ECC_ERROR_TYPE_DED;

    //
    // ECC SCRUBBING SUPPORT
    // 1) For this particular partition/subpartition read the appropriate nv_pfb_fbpa_ecc_addr,
    //    nv_pfb_fbpa_ecc_addr_ext registers
    // 2) Parse out the row, column and bank addresses
    //
    NV_ASSERT_OK_OR_RETURN(memsysEccGetAddress_HAL(pGpu, pMemorySystem, fbpaIndexPhys, subPartitionNum,
                                                   eccErrorType, fbpaEccAddr, fbpaEccAddrExt, fbpaEccAddrExt2));

    *eccRow         = DRF_VAL(_PFB_FBPA, _ECC_ADDR, _ROW, *fbpaEccAddr);
    *eccCol         = DRF_VAL(_PFB_FBPA, _ECC_ADDR, _COL, *fbpaEccAddr);
    *eccExtCol      = DRF_VAL(_PFB_FBPA, _ECC_ADDR_EXT, _COL, *fbpaEccAddrExt);
    *eccBank        = DRF_VAL(_PFB_FBPA, _ECC_ADDR, _BANK, *fbpaEccAddr);
    *eccExtBank     = DRF_VAL(_PFB_FBPA, _ECC_ADDR_EXT, _EXTBANK, *fbpaEccAddrExt);
    *eccPseudoChannel = DRF_VAL(_PFB_FBPA, _ECC_ADDR_EXT, _PSEUDO_CHANNEL, *fbpaEccAddrExt);

    NV_PRINTF(LEVEL_ERROR, "Row 0x%x\n" " Bank 0x%x\n" " Col 0x%x\n"
              " ExtCol 0x%x\n" " ExtBank 0x%x\n" " PseudoChannel 0x%x\n",
              *eccRow, *eccBank, *eccCol, *eccExtCol, *eccExtBank,
              *eccPseudoChannel);

    return NV_OK;
}

/*!
 * Get the row bank col and extbank for this chip
 *
 * @param[in]     row             Row
 * @param[in]     bank            Bank
 * @param[in]     col             Column
 * @param[in]     extcol          External Column
 * @param[in]     extbank         SubPartition
 * @param[in]     pseudoChannel   Pseudo channel
 * @param[in]     stackId         StackId
 * @param[in]     rbcaddr         The rbcaddress to parse
 * @param[in]     rbcextaddr      The rbcextaddress to parse
 * @param[in]     rbcextaddr2     The rbcextaddress2 to parse
 *
 * @returns NV_STATUS
 */
void
memsysParseRBCVals_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32        *row,
    NvU32        *bank,
    NvU32        *col,
    NvU32        *extcol,
    NvU32        *extbank,
    NvU32        *pseudoChannel,
    NvU32        *stackId,
    NvU32         rbcaddr,
    NvU32         rbcextaddr,
    NvU32         rbcextaddr2
)
{
    *row     = DRF_VAL(_PFB_FBPA, _ECC_ADDR, _ROW,  rbcaddr);
    *bank    = DRF_VAL(_PFB_FBPA, _ECC_ADDR, _BANK, rbcaddr);
    *col     = DRF_VAL(_PFB_FBPA, _ECC_ADDR, _COL,  rbcaddr);
    *extcol  = DRF_VAL(_PFB_FBPA, _ECC_ADDR_EXT, _COL, rbcextaddr);
    *extbank = DRF_VAL(_PFB_FBPA, _ECC_ADDR_EXT, _EXTBANK, rbcextaddr);
    *pseudoChannel = DRF_VAL(_PFB_FBPA, _ECC_ADDR_EXT, _PSEUDO_CHANNEL, rbcextaddr);

    if (stackId != NULL)
        *stackId = 0;

    return;
}

/*!
 * Creates rbcAddress and rbcAddressExt given values
 *
 * @param[in]     row             Row
 * @param[in]     bank            Bank
 * @param[in]     col             Column
 * @param[in]     extcol          External Column
 * @param[in]     extbank         SubPartition
 * @param[in]     rank            Rank
 * @param[in]     pseudoChannel   Pseudo channel
 * @param[out]    rbcaddr         The rbcaddress
 * @param[out]    rbcextaddr      The rbcextaddress
 * @param[out]    rbcextaddr2     The rbcextaddress 2
 *
 * @returns NV_STATUS
 */
NV_STATUS
memsysMapRBCValsToRBCAddr_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         row,
    NvU32         bank,
    NvU32         col,
    NvU32         extcol,
    NvU32         extbank,
    NvU32         rank,
    NvU32         pseudoChannel,
    NvU32        *rbcaddr,
    NvU32        *rbcextaddr,
    NvU32        *rbcextaddr2
)
{
    NvU32 addr = 0;
    NvU32 addrExt = 0;

    addr = FLD_SET_DRF_NUM(_PFB_FBPA, _ECC_ADDR, _ROW, row, addr);
    addr = FLD_SET_DRF_NUM(_PFB_FBPA, _ECC_ADDR, _BANK, bank, addr);
    addr = FLD_SET_DRF_NUM(_PFB_FBPA, _ECC_ADDR, _COL, col, addr);
    addrExt = FLD_SET_DRF_NUM(_PFB_FBPA, _ECC_ADDR_EXT, _COL, extcol, addrExt);
    addrExt = FLD_SET_DRF_NUM(_PFB_FBPA, _ECC_ADDR_EXT, _EXTBANK, extbank, addrExt);
    addrExt = FLD_SET_DRF_NUM(_PFB_FBPA, _ECC_ADDR_EXT, _PSEUDO_CHANNEL, pseudoChannel, addrExt);

    *rbcaddr = addr;
    *rbcextaddr = addrExt;

    if (rbcextaddr2 != NULL)
        *rbcextaddr2 = 0;

    return NV_OK;
}

/*!
 * Reverse Mapping of Row Bank Column address to
 * Crossbar address.
 *
 * @param[in]  eccRow          Row Address
 * @param[in]  eccCol          Column Address
 * @param[in]  eccExtCol       External Column Address
 * @param[in]  eccBank         Bank Address
 * @param[in]  eccExtBank      Extended Bank
 * @param[in]  eccPseudoChannel Pseudo-channel (HBM only)
 * @param[in]  fbpaEccAddr     Fault Register(RBC address)
 * @param[in]  fbpaEccAddrExt  Fault Register Extension
 * @param[in]  fbpaEccAddrExt2 Fault Register Extension 2
 * @param[in]  subPartition    FB Subpartition
 * @param[in]  partition       FB Partition
 * @param[in]  pXbarAddr        The struct with converted address
 * @returns NV_OK on success, NV_ERR_GENERIC on failure
 */
NV_STATUS
memsysReverseMapRBCToXBar_GP100
(
    POBJGPU              pGpu,
    MemorySystem        *pMemorySystem,
    NvU32                eccRow,
    NvU32                eccBank,
    NvU32                eccCol,
    NvU32                eccExtCol,
    NvU32                eccExtBank,
    NvU32                eccPseudoChannel,
    NvU32                fbpaEccAddr,
    NvU32                fbpaEccAddrExt,
    NvU32                fbpaEccAddrExt2,
    NvU32                subPartition,
    NvU32                partition,
    NvBool               ecc,
    PFBXBARADDRESS_FERMI pXbarAddr
)
{
#ifdef USE_AMAPLIB
    FBDRAMPROPERTIES       dramProperties = {0};
    MEMORY_SYSTEM_PRIVATE *pPrivate       = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    XbarParamsV1           xbarParams;
    MemParamsV1            memParams;
    EccAddrParamsV1        eccAddrParamsInput;
    EccPaParamsV1          eccPaParamsOutput;
    NvU32                  logicalLTCPartition;
    NvU32                  logicalSubPartition;
    NvBool                 bIsLTCFloorswept;
    NvBool                 bIsHalfFBPAEnabledForFBPA;

    NV_ASSERT_OK_OR_RETURN(
        memsysGetLTCForFBPA_HAL(pGpu,
                                pMemorySystem,
                                partition,
                                subPartition,
                               &logicalLTCPartition,
                               &bIsLTCFloorswept));
    bIsHalfFBPAEnabledForFBPA = memsysIsHalfFBPAEnabledForFBPA_HAL(pGpu, pMemorySystem, partition);
    if (bIsHalfFBPAEnabledForFBPA)
    {
        //
        // On Half-FBPA configurations, physical subpartition 1 is the only
        // enabled subpartition for the given FBPA partition.
        //
        NV_ASSERT(subPartition == 1);
        logicalSubPartition = 0;
    }
    else
    {
        logicalSubPartition = subPartition;
    }

    // Only EccAddrParamsV2 uses fbpaEccAddrExt2
    eccAddrParamsInput.ECC_ADDR                    = fbpaEccAddr;
    eccAddrParamsInput.ECC_ADDR_EXT                = fbpaEccAddrExt;
    eccAddrParamsInput.extBank                     = eccExtBank;
    eccAddrParamsInput.subPartition                = logicalSubPartition;
    eccAddrParamsInput.partition                   = logicalLTCPartition;

    NV_ASSERT_OK_OR_RETURN(memsysGetDramProperties_HAL(pGpu, pMemorySystem, &dramProperties));
    memParams.pteKind  = memsysEccGetDefaultKindForAmapLib_HAL(pGpu, pMemorySystem);
    memParams.pageSize = PAGESIZE_64K;
    memParams.aperture = APERTURE_LOCAL;
    memParams.remoteSwizid = 0;

    mapEccAddrToPaV1(pPrivate->pAmapConf,
                    &memParams,
                    &eccAddrParamsInput,
                    &eccPaParamsOutput);
    mapPaToXbarV1(pPrivate->pAmapConf,
                 &memParams,
                  eccPaParamsOutput.pa,
                 &xbarParams);

    pXbarAddr->xbarPadr        = (NvU32) xbarParams.padr;
    pXbarAddr->ltcSliceNumber  = xbarParams.slice;
    pXbarAddr->ltcPartitionNum = xbarParams.partition;
    pXbarAddr->l2Offset        = xbarParams.l2SectorMask;

    NV_PRINTF(LEVEL_INFO,
              "Ecc Address(packed) 0x%x, Ecc External Address(packed) 0x%x\n",
              eccAddrParamsInput.ECC_ADDR, eccAddrParamsInput.ECC_ADDR_EXT);
    NV_PRINTF(LEVEL_INFO, "Physical Partition 0x%x, SubPartition 0x%x\n",
              partition, subPartition);

     NV_PRINTF(LEVEL_INFO, "Logical Partition 0x%x, SubPartition 0x%x\n",
               eccAddrParamsInput.partition, eccAddrParamsInput.subPartition);

    NV_PRINTF(LEVEL_INFO, "AMAPLIB Output\n" "\tPhysical Address 0x%llx\n",
              (NvU64)eccPaParamsOutput.pa);

    NV_PRINTF(LEVEL_INFO, "AMAPLIB Output (XBAR)\n"
              "\tPhysical Address 0x%llx\n" "\tSlice 0x%x\n"
              "\tPartition (LTC) 0x%x\n" "\tSectorMask 0x%x\n",
              (NvU64)xbarParams.padr, xbarParams.slice, xbarParams.partition,
              xbarParams.l2SectorMask);
#endif
    return NV_OK;
}

NV_STATUS
memsysReverseMapXbarToPA_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         eccCol,
    NvU32         subPartition,
    NvU64         xbrAddr,
    NvU32         partition,
    NvU32         slice,
    NvU32         l2Offset,
    NvU32         numberPartitions,
    NvU64        *pPAddr
)
{
#ifdef USE_AMAPLIB
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    FBDRAMPROPERTIES       dramProperties = {0};
    MemParamsV1            memParams;
    NvU64                  pAddr;
    XbarParamsV1           xbarParams = { xbrAddr, partition, slice, l2Offset };

    NV_ASSERT_OK_OR_RETURN(memsysGetDramProperties_HAL(pGpu, pMemorySystem, &dramProperties));
    memParams.pteKind = memsysEccGetDefaultKindForAmapLib_HAL(pGpu, pMemorySystem);
    memParams.pageSize = PAGESIZE_64K;
    memParams.aperture = APERTURE_LOCAL;
    memParams.remoteSwizid = 0;

    mapXbarToPaV1(pPrivate->pAmapConf, &memParams, &xbarParams, (uint64_t*) &pAddr);

    NV_PRINTF(LEVEL_ERROR,
              "XBAR Addr 0x%llx XBAR Partition 0x%x XBAR Slice 0x%x XBAR L2SectorMask 0x%x\n",
              (NvU64)xbarParams.padr, xbarParams.partition, xbarParams.slice,
              xbarParams.l2SectorMask);

    NV_PRINTF(LEVEL_ERROR, "AMAPLIB Output\n" "\tPhysical Address 0x%llx\n",
              pAddr);

    *pPAddr = pAddr;
#endif
    return NV_OK;
}

/*!
 * Reverse mapping of from a Row/Bank/Column address to a physical
 * address.
 *
 * @param[in]     pGpu                   OBJGPU pointer
 * @param[in]     pMemorySystem          MemorySystem pointer
 * @param[in]     rbcAddress             Row/Bank/Column Address
 * @param[in]     rbcAddressExt          Extended RBC Address
 * @param[in]     rbcAddressExt2         Extended RBC Address 2
 * @param[in]     partition              Partition
 * @param[in]     subPartition           SubPartition
 * @param[out]    eccPhysicalAddress
 * @param[out]    nonEccPhysicalAddress  Pointer to output buffer
 *
 * @returns NV_STATUS
 */
NV_STATUS
memsysReverseMapRBCToPA_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         rbcAddress,
    NvU32         rbcAddressExt,
    NvU32         rbcAddressExt2,
    NvU32         partition,
    NvU32         subPartition,
    NvU64        *pEccPhysicalAddress,
    NvU64        *pNonEccPhysicalAddress
)
{
#ifdef USE_AMAPLIB
    FBDRAMPROPERTIES       dramProperties = {0};
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    ConfParamsV1           confParams;
    MemParamsV1            memParams;
    EccAddrParamsV1        eccAddrParamsInput;
    EccPaParamsV1          eccPaParamsOutput;
    EccPaParamsV1          nonEccPaParamsOutput;
    NvU32                  eccRow, eccBank, eccCol, eccExtCol, eccExtBank, eccPseudoChannel;
    NvU32                  logicalLTCPartition;
    NvU32                  logicalSubPartition;
    NvBool                 bIsLTCFloorswept;
    NvBool                 bIsHalfFBPAEnabledForFBPA;
    NvBool                 bOriginalEccConfig;
    NvBool                 bSetAmapEccConfig;
    NV_STATUS              status;

    NV_ASSERT_OK_OR_RETURN(
        memsysGetLTCForFBPA_HAL(pGpu,
                                pMemorySystem,
                                partition,
                                subPartition,
                               &logicalLTCPartition,
                               &bIsLTCFloorswept));
    bIsHalfFBPAEnabledForFBPA = memsysIsHalfFBPAEnabledForFBPA_HAL(pGpu, pMemorySystem, partition);
    if (bIsHalfFBPAEnabledForFBPA)
    {
        //
        // On Half-FBPA configurations, physical subpartition 1 is the only
        // enabled subpartition for the given FBPA partition.
        //
        NV_ASSERT(subPartition == 1);
        logicalSubPartition = 0;
    }
    else
    {
        logicalSubPartition = subPartition;
    }

    memsysParseRBCVals_HAL(pGpu,
                           pMemorySystem,
                          &eccRow,
                          &eccBank,
                          &eccCol,
                          &eccExtCol,
                          &eccExtBank,
                          &eccPseudoChannel,
                          NULL,
                           rbcAddress,
                           rbcAddressExt,
                           rbcAddressExt2);

    eccAddrParamsInput.ECC_ADDR = rbcAddress;
    eccAddrParamsInput.ECC_ADDR_EXT = rbcAddressExt;
    eccAddrParamsInput.extBank                     = eccExtBank;
    eccAddrParamsInput.subPartition                = logicalSubPartition;
    eccAddrParamsInput.partition                   = logicalLTCPartition;

    NV_ASSERT_OK_OR_RETURN(memsysGetDramProperties_HAL(pGpu, pMemorySystem, &dramProperties));
    memParams.pteKind  = memsysEccGetDefaultKindForAmapLib_HAL(pGpu, pMemorySystem);
    memParams.pageSize = PAGESIZE_64K;
    memParams.aperture = APERTURE_LOCAL;
    memParams.remoteSwizid = 0;

    portMemSet(&confParams, 0, sizeof(ConfParamsV1));
    status = memsysGetAmapConfParams(pGpu, pMemorySystem, (void *)&confParams);
    if (status != NV_OK)
    {
        return status;
    }

    bSetAmapEccConfig = (!IS_MEMORY_HBM_VARIANT(pMemorySystem->RamType));
    if (bSetAmapEccConfig)
    {
        bOriginalEccConfig = confParams.isECCOn;
        configAmapEccOnV1(pPrivate->pAmapConf, NV_TRUE);
    }
    mapEccAddrToPaV1(pPrivate->pAmapConf,
                    &memParams,
                    &eccAddrParamsInput,
                    &eccPaParamsOutput);

    if (bSetAmapEccConfig)
    {
        configAmapEccOnV1(pPrivate->pAmapConf, NV_FALSE);
    }
    mapEccAddrToPaV1(pPrivate->pAmapConf,
                    &memParams,
                    &eccAddrParamsInput,
                    &nonEccPaParamsOutput);

    if (bSetAmapEccConfig)
    {
        configAmapEccOnV1(pPrivate->pAmapConf, bOriginalEccConfig);
    }

    *pEccPhysicalAddress    = eccPaParamsOutput.pa;
    *pNonEccPhysicalAddress = nonEccPaParamsOutput.pa;

    NV_PRINTF(LEVEL_INFO, "Physical Partition 0x%x, SubPartition 0x%x\n",
              partition, subPartition);

    NV_PRINTF(LEVEL_INFO, "Logical Partition 0x%x, SubPartition 0x%x\n",
              eccAddrParamsInput.partition, eccAddrParamsInput.subPartition);

    NV_PRINTF(LEVEL_INFO, "AMAPLIB Output\n" "\tPhysical Address 0x%llx\n",
              (NvU64)eccPaParamsOutput.pa);
#endif
    return NV_OK;
}

NV_STATUS
memsysForwardMapPAToRBC_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NV208F_CTRL_CMD_FB_ECC_GET_FORWARD_MAP_ADDRESS_PARAMS *pParams
)
{
#ifdef USE_AMAPLIB
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    FBDRAMPROPERTIES       dramProperties = {0};
    MemParamsV1            memParams;
    EccPaParamsV1          eccPaParamsInput;
    EccErrInjectParamsV1   eccErrInjectParamsOutput;
    EccAddrParamsV1        eccAddrParamsOutput;
    NvU64                  pAddr = pParams->pAddr;
    NvU32                  logicalLTCPartition;
    NvU32                  logicalSubPartition;
    NvU32                  physicalFBPAPartition;
    NvU32                  physicalSubPartition;

    NV_ASSERT_OK_OR_RETURN(memsysGetDramProperties_HAL(pGpu, pMemorySystem, &dramProperties));

    memParams.pteKind = memsysEccGetDefaultKindForAmapLib_HAL(pGpu, pMemorySystem);
    memParams.pageSize = PAGESIZE_64K;
    memParams.aperture = APERTURE_LOCAL;
    memParams.remoteSwizid = 0;

    eccPaParamsInput.pa                      = pAddr;
    eccPaParamsInput.EccErrInjection4BOffset = 0;

    mapPaToEccErrInjectV1(pPrivate->pAmapConf,
                         &memParams,
                         &eccPaParamsInput,
                         &eccErrInjectParamsOutput);

    logicalSubPartition = eccErrInjectParamsOutput.subPartition;
    logicalLTCPartition = eccErrInjectParamsOutput.partition;

    NV_ASSERT_OK_OR_RETURN(
        memsysGetPhysicalFBPAForLogicalLTC_HAL(pGpu,
                                               pMemorySystem,
                                               logicalLTCPartition,
                                               logicalSubPartition,
                                               &physicalFBPAPartition,
                                               &physicalSubPartition));

    eccErrInjectParamsOutput.subPartition = physicalSubPartition;
    eccErrInjectParamsOutput.partition    = physicalFBPAPartition;

    mapPaToEccAddrV1(pPrivate->pAmapConf,
                     &memParams,
                     &eccPaParamsInput,
                     &eccAddrParamsOutput);

    pParams->writeKillPtr0  = eccErrInjectParamsOutput.ECC_CONTROL_WRITE_KILL_PTR0;
    pParams->injectionAddr  = eccErrInjectParamsOutput.ECC_ERR_INJECTION_ADDR;
    pParams->partition      = eccErrInjectParamsOutput.partition;
    pParams->sublocation    = eccErrInjectParamsOutput.subPartition;
    pParams->row            = DRF_VAL(_PFB_FBPA, _ECC_ERR_INJECTION_ADDR, _ROW, eccErrInjectParamsOutput.ECC_ERR_INJECTION_ADDR);
    pParams->bank           = DRF_VAL(_PFB_FBPA, _ECC_ERR_INJECTION_ADDR, _BANK, eccErrInjectParamsOutput.ECC_ERR_INJECTION_ADDR);
    pParams->col            = DRF_VAL(_PFB_FBPA, _ECC_ERR_INJECTION_ADDR, _COL, eccErrInjectParamsOutput.ECC_ERR_INJECTION_ADDR);
    pParams->extBank        = DRF_VAL(_PFB_FBPA, _ECC_ERR_INJECTION_ADDR, _EXTBANK, eccErrInjectParamsOutput.ECC_ERR_INJECTION_ADDR);
    pParams->rbcAddress     = eccAddrParamsOutput.ECC_ADDR;
    pParams->rbcAddressExt  = eccAddrParamsOutput.ECC_ADDR_EXT;
    pParams->injectionAddrExt = 0;
    pParams->rbcAddressExt2 = 0;
    pParams->rank           = 0;
    pParams->eccCol         = DRF_VAL(_PFB_FBPA, _ECC_ADDR, _COL, eccAddrParamsOutput.ECC_ADDR);

    NV_PRINTF(LEVEL_INFO, "Physical Address 0x%llx\n",
              (NvU64)eccPaParamsInput.pa);

    NV_PRINTF(LEVEL_INFO, "AMAPLIB Output (Injection Register Format)\n"
              "\tWriteKillPtr0: 0x%x\n" "\tInjetionAddr : 0x%x\n",
              eccErrInjectParamsOutput.ECC_CONTROL_WRITE_KILL_PTR0,
              eccErrInjectParamsOutput.ECC_ERR_INJECTION_ADDR);

    NV_PRINTF(LEVEL_INFO, "AMAPLIB Output (Other Info)\n"
              "\tLogical Subpartition 0x%x\n"
              "\tLogical Partition (LTC) 0x%x\n"
              "\tPhysical Subpartition 0x%x\n"
              "\tPhysical Partition (FBPA) 0x%x\n", logicalSubPartition,
              logicalLTCPartition, eccErrInjectParamsOutput.subPartition,
              eccErrInjectParamsOutput.partition);
#endif
    return NV_OK;
}

/*!
 * Get the logical LTC corresponding to the FBPA physical partition index
 *
 * @param[in]   fbpaIndex          physical FBPA partiton index
 * @param[in]   subPartitionNum    corresponds to which LTC within the FBP
 * @param[out]  pLtc               the ltc number
 * @param[out]  pbInLTCFloorswept  indicates whether the given FBPA has a floorswept
 * @returns NV_OK on success, NV_ERR_GENERIC on failure
 */
NV_STATUS
memsysGetLTCForFBPA_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         fbpaIndex,
    NvU32         subPartitionNum,
    NvU32        *pLtc,
    NvBool       *pbIsLTCFloorswept
)
{
    NvU32 ltc;
    NvU32 fbpaActive;

    // fbpa physical partition number within 8 bits
    NV_ASSERT(fbpaIndex <= NV_U8_MAX);

    NV_ASSERT(memsysGetFBPAPerFBPCount_HAL(pGpu, pMemorySystem) == 2);

    //++ Assert if we aren't running one-to-one FBPA to LTC

    // Get mask of active FBPA/FBIOs
    fbpaActive = gpuGetActiveFBIOs_HAL(pGpu);
    // Strip off FBPAs above the one we are interested in
    fbpaActive &= (1 << fbpaIndex)-1;
    // Count active FBPAs to get virtual LTC count
    NUMSETBITS_32(fbpaActive);
    ltc = fbpaActive;

    // GP100 has a one-to-one FBPA to LTC correspondence
    *pLtc = ltc;
    *pbIsLTCFloorswept = NV_FALSE;

    return NV_OK;
}

NV_STATUS
memsysGetPhysicalFBPAForLogicalLTC_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         logicalLTCIndex,
    NvU32         logicalSubPIndex,
    NvU32        *pPhysicalFBPAIndex,
    NvU32        *pPhysicalSubPIndex
)
{
   *pPhysicalFBPAIndex = logicalLTCIndex;
   *pPhysicalSubPIndex = logicalSubPIndex;
    return NV_OK;
}

/*!
 * @brief Checks which ECCs are enabled.
 *
 * @param[out]  pIsFbpaEccEnabled   Returns whether FBPA ECC is enabled.
 * @param[out]  pIsLtcEccEnabled    Returns whether LTC  ECC is enabled.
 */
void
memsysCheckEccEnablement_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvBool       *pIsFbpaEccEnabled,
    NvBool       *pIsLtcEccEnabled,
    NvBool       *pIsFbpaEccSidebandEn
)
{
    NV_ASSERT(pIsFbpaEccEnabled && pIsLtcEccEnabled && pIsFbpaEccSidebandEn);

    if (!(pGpu->getProperty(pGpu, PDB_PROP_GPU_BROKEN_FB)))
    {
        *pIsFbpaEccEnabled =
            ENG_TEST_DRF_DEF(pGpu, pMemorySystem, _PFB_FBPA, _ECC_CONTROL, _MASTER_EN, _ENABLED);
        *pIsFbpaEccSidebandEn =
            ENG_TEST_DRF_DEF(pGpu, pMemorySystem, _PFB_FBPA, _ECC_CONTROL, _SIDEBAND_EN, _ENABLED);
    }

    *pIsLtcEccEnabled =
        GPU_FLD_TEST_DRF_DEF(pGpu, _PLTCG, _LTCS_LTSS_DSTG_CFG0, _ECC, _ENABLED);
}

/*!
 * @brief  Returns the LTC ECC feature override
 *
 * @param[out] pBIsOverrideTrue     Return status of ECC Override True
 * @param[out] pBIsEnabled          Return status of ECC Enabled
 *
 * @return void
 */
void
memsysCheckLtcEccFeatureOverride_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvBool       *pBIsOverrideTrue,
    NvBool       *pBIsEnabled
)
{
    NvU32 fuse;

    fuse = GPU_REG_RD32(pGpu, NV_PGRAPH_PRI_FECS_FEATURE_OVERRIDE_ECC);

    *pBIsOverrideTrue = FLD_TEST_DRF(_PGRAPH_PRI, _FECS_FEATURE_OVERRIDE_ECC,
                                     _LTC_OVERRIDE, _TRUE, fuse);
    *pBIsEnabled = FLD_TEST_DRF(_PGRAPH_PRI, _FECS_FEATURE_OVERRIDE_ECC,
                                        _LTC, _ENABLED, fuse);
}

/*!
 * @brief  Returns the DRAM ECC feature override
 *
 * @param[out] pBIsOverrideTrue     Return status of ECC Override True
 * @param[out] pBIsEnabled          Return status of ECC Enabled
 *
 * @return void
 */
void
memsysCheckDramEccFeatureOverride_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvBool       *pBIsOverrideTrue,
    NvBool       *pBIsEnabled
)
{
    NvU32 fuse;

    fuse = GPU_REG_RD32(pGpu, NV_PGRAPH_PRI_FECS_FEATURE_OVERRIDE_ECC);

    *pBIsOverrideTrue = FLD_TEST_DRF(_PGRAPH_PRI, _FECS_FEATURE_OVERRIDE_ECC,
                                     _DRAM_OVERRIDE, _TRUE, fuse);
    *pBIsEnabled = FLD_TEST_DRF(_PGRAPH_PRI, _FECS_FEATURE_OVERRIDE_ECC,
                                _DRAM, _ENABLED, fuse);
}

/*!
 * @brief Returns true if there is a pending LTC SEC interrupt
 *
 * @param[in]   ltcIntr             Current LTC interrupt status
 *
 * @returns The state of the ECC SEC Interrupt
 */
NvBool
memsysCheckEccLtcSec_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         ltcIntr
)
{
    return FLD_TEST_DRF(_PLTCG_LTC0_LTS0, _INTR, _ECC_SEC_ERROR, _PENDING, ltcIntr);
}

/*!
 * @brief Returns true if there is a pending LTC DED interrupt
 *
 * @param[in]   ltcIntr             Current LTC interrupt status
 *
 * @returns The state of the ECC SEC Interrupt
 */
NvBool
memsysCheckEccLtcDed_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         ltcIntr
)
{
    return FLD_TEST_DRF(_PLTCG_LTC0_LTS0, _INTR, _ECC_DED_ERROR, _PENDING, ltcIntr);
}

/*!
 * Get the write kill pointer offset for ECC error injection
 *
 * @returns Write kill pointer offset
 */
NV_STATUS
memsysEccGetWriteKillOffset_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    return ECC_WRITE_KILL_PTR_OFFSET;
}

/*!
 * @brief Handle FB AERR interrupts
 *
 * Handle AERR interrupts
 *
 * @param[in]   fbpaIndexVirt   FBPA index
 * @param[in]   fbpaIndexPhys   FBPA index
 *
 * @retval      void
 */

void
memsysAERRServicePartition_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvV32         fbpaIndexVirt,
    NvU32         fbpaIndexPhys
)
{
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    POBJTMR                pTmr = GPU_GET_TIMER(pGpu);
    PFBSUBPARTITIONINFO_FERMI pSubPartitionInfo;
    NvU64                  delta;
    #define NV_PFB_FBPA_AERR_NUM_SUBPARTITIONS 2
    NvU32                  subp;
    NvU32                  fbpaAERR, fbpaAERRReset, fbpaAERRIntrEnable;
    NvU32                  fbpaAERRPending, fbpaAERRCount;
    NvBool                 disableAERRIntr = NV_FALSE;

    //
    // AERR is a feature of HBM. This HAL may be invoked for all chips that are HBM-capable.
    // However, an HBM-capable chip may not have HBM connected. Ergo, it neceessary to check
    // if HBM is actually connected. Early bail if HBM not connected.
    //
    if (!IS_MEMORY_HBM_VARIANT(pMemorySystem->RamType))
    {
        return;
    }

    // Check each channel for pending AERR
    fbpaAERR = ENG_IDX_RD_REG(pGpu, pMemorySystem, _PFB_FBPA, fbpaIndexPhys, _AERR);
    fbpaAERRReset = 0;
    fbpaAERRIntrEnable = DRF_NUM(_PFB_FBPA, _AERR, _INTR_ENABLE, fbpaAERR);

    for (subp = 0; subp < NV_PFB_FBPA_AERR_NUM_SUBPARTITIONS; subp++)
    {
        //  Get subpartition's AERR status, count, and reset
        if (subp==0)
        {
            fbpaAERRPending = FLD_TEST_DRF(_PFB_FBPA, _AERR, _INTR_SUBP0, _PENDING, fbpaAERR);
            fbpaAERRCount   = DRF_NUM(_PFB_FBPA, _AERR, _COUNT_SUBP0, fbpaAERR);

            if (fbpaAERRPending)
            {
                fbpaAERRReset = FLD_SET_DRF(_PFB_FBPA, _AERR, _INTR_SUBP0, _RESET, fbpaAERRReset);
                fbpaAERRReset = FLD_SET_DRF(_PFB_FBPA, _AERR, _RESET_COUNT_SUBP0, _ENABLE, fbpaAERRReset);
            }
        }
        else
        {
            fbpaAERRPending = FLD_TEST_DRF(_PFB_FBPA, _AERR, _INTR_SUBP1, _PENDING, fbpaAERR);
            fbpaAERRCount   = DRF_NUM(_PFB_FBPA, _AERR, _COUNT_SUBP1, fbpaAERR);

            if (fbpaAERRPending)
            {
                fbpaAERRReset = FLD_SET_DRF(_PFB_FBPA, _AERR, _INTR_SUBP1, _RESET, fbpaAERRReset);
                fbpaAERRReset = FLD_SET_DRF(_PFB_FBPA, _AERR, _RESET_COUNT_SUBP1, _ENABLE, fbpaAERRReset);
            }
        }

        // Record the AERR interrupt status
        if (fbpaAERRPending)
        {
            MODS_ARCH_ERROR_PRINTF("NV_PFB_FBPA_%d_AERR_INTR_SUBP%d_PENDING\n", fbpaIndexPhys, subp);
            NV_PRINTF(LEVEL_ERROR,
                      "NV_PFB_FBPA_%d_AERR_INTR_SUBP%d_PENDING\n",
                      fbpaIndexPhys, subp);

            pSubPartitionInfo = &pPrivate->pSubPartitionInfo[fbpaIndexVirt * NV_PFB_FBPA_AERR_NUM_SUBPARTITIONS + subp];

            pSubPartitionInfo->fbpaAERRCountCached += fbpaAERRCount;
            pSubPartitionInfo->fbpaAERRIntrSamples++;

            if (pSubPartitionInfo->fbpaAERRIntrSamplesTimeBase == 0)
            {
                tmrGetCurrentTime(pTmr, &pSubPartitionInfo->fbpaAERRIntrSamplesTimeBase);
            }
            else
            {
                tmrGetCurrentDiffTime(pTmr,
                        pSubPartitionInfo->fbpaAERRIntrSamplesTimeBase, &delta);

                if (delta >= FB_FBPA_INTR_SAMPLING_INTERVAL_NS)
                {
                    tmrGetCurrentTime(pTmr,
                            &pSubPartitionInfo->fbpaAERRIntrSamplesTimeBase);
                    pSubPartitionInfo->fbpaAERRIntrSamples = 1;
                }
                else if (pSubPartitionInfo->fbpaAERRIntrSamples == FB_FBPA_INTR_STORM_THRESHOLD)
                {
                    NV_PRINTF(LEVEL_ERROR,
                              "%u_AERR_INTR_SUBP%d_PENDING is possibly stuck; disabling\n",
                              fbpaIndexPhys, subp);
                    disableAERRIntr = NV_TRUE;
                }
            }
        }
    }

    if (disableAERRIntr)
    {
        fbpaAERRReset = FLD_SET_DRF(_PFB_FBPA, _AERR, _INTR_ENABLE, _OFF, fbpaAERRReset);
    }
    else
    {
        fbpaAERRReset = FLD_SET_DRF_NUM(_PFB_FBPA, _AERR, _INTR_ENABLE, fbpaAERRIntrEnable, fbpaAERRReset);
        // Reset subpartition counters
        ENG_IDX_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, fbpaIndexPhys, _AERR, fbpaAERRReset);

        // Enable subpartition counters
        fbpaAERRReset = FLD_SET_DRF(_PFB_FBPA, _AERR, _RESET_COUNT_SUBP0, _DISABLE, fbpaAERRReset);
        fbpaAERRReset = FLD_SET_DRF(_PFB_FBPA, _AERR, _RESET_COUNT_SUBP1, _DISABLE, fbpaAERRReset);
    }

    // Reset the handled AERR interrupts
    ENG_IDX_WR_REG(pGpu, pMemorySystem, _PFB_FBPA, fbpaIndexPhys, _AERR, fbpaAERRReset);
}

/**
 * @brief      Get bit position for SBE
 *
 * @details    Invoke AMAP library to get decoded bit position for SBE
 *             Due to AMAP limitation, detecting SBE source is not supported.
 *
 * @param[in]  pGpu              OBJGPU pointer
 * @param[in]  MemorySystem      MemorySystem pointer
 * @param[in]  eccRow            The ecc row
 * @param[in]  eccBank           The ecc bank
 * @param[in]  eccCol            The ecc col
 * @param[in]  eccExtCol         The ecc extent col
 * @param[in]  eccExtBank        The ecc extent bank
 * @param[in]  eccPseudoChannel  The ecc pseudo channel
 * @param[in]  fbpaEccAddr       The fbpa ecc address
 * @param[in]  fbpaEccAddrExt    The fbpa ecc address extent
 * @param[in]  fbpaEccAddrExt2   The fbpa ecc address extent 2
 * @param[in]  subPartition      The sub partition
 * @param[in]  partition         The partition
 * @param      pSbeBitPosition   The sbe bit position
 */
NV_STATUS
memsysEccGetSbeBitPosition_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         eccRow,
    NvU32         eccBank,
    NvU32         eccCol,
    NvU32         eccExtCol,
    NvU32         eccExtBank,
    NvU32         eccPseudoChannel,
    NvU32         fbpaEccAddr,
    NvU32         fbpaEccAddrExt,
    NvU32         fbpaEccAddrExt2,
    NvU32         subPartition,
    NvU32         partition,
    NvU32        *pSbeBitPosition
)
{
#ifdef USE_AMAPLIB
    FBDRAMPROPERTIES       dramProperties = {0};
    NvU32                  logicalLTCPartition;
    NvU32                  logicalSubPartition;
    NvBool                 bIsLTCFloorswept;
    NvBool                 bIsHalfFBPAEnabledForFBPA;
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    MemParamsV1            memParams;
    EccAddrParamsV1        eccAddrParamsInput;
    EccPaParamsV1          eccPaParamsOutput;

    NV_ASSERT_OK_OR_RETURN(
        memsysGetLTCForFBPA_HAL(pGpu,
                                pMemorySystem,
                                partition,
                                subPartition,
                               &logicalLTCPartition,
                               &bIsLTCFloorswept));
    bIsHalfFBPAEnabledForFBPA = memsysIsHalfFBPAEnabledForFBPA_HAL(pGpu, pMemorySystem, partition);
    if (bIsHalfFBPAEnabledForFBPA)
    {
        //
        // On Half-FBPA configurations, physical subpartition 1 is the only
        // enabled subpartition for the given FBPA partition.
        //
        NV_ASSERT(subPartition == 1);
        logicalSubPartition = 0;
    }
    else
    {
        logicalSubPartition = subPartition;
    }

    NV_ASSERT_OK_OR_RETURN(memsysGetDramProperties_HAL(pGpu, pMemorySystem, &dramProperties));
    memParams.pteKind  = memsysEccGetDefaultKindForAmapLib_HAL(pGpu, pMemorySystem);
    memParams.pageSize = PAGESIZE_64K;
    memParams.aperture = APERTURE_LOCAL;
    memParams.remoteSwizid = 0;

    eccAddrParamsInput.ECC_ADDR                    = fbpaEccAddr;
    eccAddrParamsInput.ECC_ADDR_EXT                = fbpaEccAddrExt;
    eccAddrParamsInput.extBank                     = eccExtBank;
    eccAddrParamsInput.subPartition                = logicalSubPartition;
    eccAddrParamsInput.partition                   = logicalLTCPartition;

    mapEccAddrToPaV1(pPrivate->pAmapConf,
                    &memParams,
                    &eccAddrParamsInput,
                    &eccPaParamsOutput);

    *pSbeBitPosition = eccPaParamsOutput.EccErrInjection4BOffset;

#endif
    return NV_OK;
}

/*!
 * @brief Returns the default PTE kind for AMAPlib.
 *
 * @returns The default PTE kind for AMAPlib.
 */
NvU32
memsysEccGetDefaultKindForAmapLib_GP100
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
#ifdef USE_AMAPLIB
    return PTE_KIND_PITCH;
#else
    return 0;
#endif
}

NV_STATUS
memsysDramEccInjectionSupported_GP100
(
    POBJGPU pGpu,
    MemorySystem *pMemorySystem,
    NV208F_CTRL_FB_ECC_INJECTION_SUPPORTED_PARAMS *pParams
)
{
    pParams->bCorrectableSupported = NV_TRUE;
    pParams->bUncorrectableSupported = NV_TRUE;

    return NV_OK;
}

NV_STATUS
memsysTogglePhysicalAddressEccOnOff_GP100
(
    OBJGPU *pGpu,
    MemorySystem *pMemorySystem,
    NV208F_CTRL_FB_TOGGLE_PHYSICAL_ADDRESS_ECC_ON_OFF_PARAMS *pParams
)
{
#ifdef USE_AMAPLIB
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    MemParamsV1            memParams;
    ConfParamsV1           confParams;
    DramParamsV1           dramParams;
    NvBool                 bDefaultConfig;
    NV_STATUS              status;

    memParams.pteKind  = memsysEccGetDefaultKindForAmapLib_HAL(pGpu, pMemorySystem);
    memParams.pageSize = PAGESIZE_64K;
    memParams.aperture = APERTURE_LOCAL;
    memParams.remoteSwizid = 0;

    portMemSet(&confParams, 0, sizeof(ConfParamsV1));
    status = memsysGetAmapConfParams(pGpu, pMemorySystem, (void *)&confParams);
    if (status != NV_OK)
    {
        return status;
    }

    bDefaultConfig = confParams.isECCOn;

    // Calculate DramParamsV1 with given ECC mode
    configAmapEccOnV1(pPrivate->pAmapConf, pParams->eccOn);
    mapPaToDramV1(pPrivate->pAmapConf,
                  &memParams,
                  pParams->inputAddress,
                  &dramParams);

    // Calculate Physical address with the other ECC mode
    configAmapEccOnV1(pPrivate->pAmapConf, !pParams->eccOn);
    mapDramToPaV1(pPrivate->pAmapConf,
                  &memParams,
                  &dramParams,
                  (uint64_t *)&pParams->outputAddress);

    // Restore default ECC config
    configAmapEccOnV1(pPrivate->pAmapConf, bDefaultConfig);
#endif
    return NV_OK;
}
