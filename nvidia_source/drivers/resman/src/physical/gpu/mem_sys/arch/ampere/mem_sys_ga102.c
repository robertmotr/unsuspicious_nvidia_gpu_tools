/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2018-2022 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#include "core/core.h"
#include "gpu/gpu.h"
#include "gpu/mem_sys/mem_sys.h"

#include "physical/gpu/gr/graphics.h"

#include "physical/gpu/hshub/hshub.h"
#include "physical/gpu/nvlink/phys_nvlink.h"
#include "objfuse.h"

#include "nvRmReg.h"
#include "fuseutil.h"

#include "fermi/fermi_fb.h"

#include "ampere/ga102/dev_hshub_SW.h"
#include "ampere/ga102/dev_fb.h"
#include "ampere/ga102/dev_ltc.h"
#include "ampere/ga102/dev_fuse.h"
#include "ampere/ga102/dev_fuse_off.h"
#include "ampere/ga102/dev_fbpa.h"
#include "ampere/ga102/dev_fbfalcon_pri.h"
#include "ampere/ga102/dev_pri_ringmaster.h"
#include "ampere/ga102/hwproject.h"
#include "ampere/ga102/dev_gc6_island_addendum.h"
#include "ampere/ga102/dev_gc6_island.h"

#include "mmu/mmucmn.h"

#ifdef USE_AMAPLIB
#include "amap_v1.h"
#endif

/*!
 * Size of the ZBC color table after GA10X
 * (The max entry index of CROP ZBC Color table is 30)
 */
#define SIZEOF_ZBC_COLOR_TABLE_GA10X        31

/*!
 * @brief Override the sysmem atomics for GA102 using registry keys.
 *
 * A new feature that enables the GPU to perform fully coherent atomics to
 * CPU addresses. Normally, atomics to PCI-E addresses have the GPU L2 as
 * the point of coherence [coherent w.r.t to other GPUs but not the CPU].
 *
 * Config 0: L2
 * Config 1: Power9
 * Config 2: Xavier/RMW
 * Config 3: ATOMIC_RMW
 * Config 4: ATOMIC_READ
 *
 * Ncoh Config 0: L2
 * Ncoh Config 1: SYS_COH
 *
 * @returns NV_OK if atomic are overriden by regkeys.
 *          NV_ERR_NOT_SUPPORTED if registry is not present / not supported
 *          platform.
 *          Otherwise an error-specific value.
 */
NV_STATUS
memsysRegistryOverrideSysmemAtomics_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
#ifdef NV_VERIF_FEATURES
    NvU32 data32, i;
    NvU32 config = 0;
    NvU32 config2 = 0;
    struct {
      NvU32 mmuCap, hsmmuCap, fbhubMode, hshubMode;
    } configs[5] = {
          // CONFIG_L2
          {
            NV_PFB_PRI_MMU_CTRL_ATOMIC_CAPABILITY_MODE_L2,
            NV_PFB_HSMMU0_PRI_MMU_CTRL_ATOMIC_CAPABILITY_MODE_L2,
            NV_PFB_FBHUB_NUM_ACTIVE_LTCS_HUB_SYS_ATOMIC_MODE_USE_READ,
            NV_PFB_HSHUB_NUM_ACTIVE_LTCS_HUB_SYS_ATOMIC_MODE_USE_READ
          },

          // CONFIG_POWER
          {
            NV_PFB_PRI_MMU_CTRL_ATOMIC_CAPABILITY_MODE_POWER,
            NV_PFB_HSMMU0_PRI_MMU_CTRL_ATOMIC_CAPABILITY_MODE_POWER,
            NV_PFB_FBHUB_NUM_ACTIVE_LTCS_HUB_SYS_ATOMIC_MODE_USE_RMW,
            NV_PFB_HSHUB_NUM_ACTIVE_LTCS_HUB_SYS_ATOMIC_MODE_USE_RMW
          },

          // CONFIG_XAVIER
          {
            NV_PFB_PRI_MMU_CTRL_ATOMIC_CAPABILITY_MODE_RMW,
            NV_PFB_HSMMU0_PRI_MMU_CTRL_ATOMIC_CAPABILITY_MODE_RMW,
            NV_PFB_FBHUB_NUM_ACTIVE_LTCS_HUB_SYS_ATOMIC_MODE_USE_RMW,
            NV_PFB_HSHUB_NUM_ACTIVE_LTCS_HUB_SYS_ATOMIC_MODE_USE_RMW
          },

          // CONFIG_RMW
          {
            NV_PFB_PRI_MMU_CTRL_ATOMIC_CAPABILITY_MODE_ATOMIC,
            NV_PFB_HSMMU0_PRI_MMU_CTRL_ATOMIC_CAPABILITY_MODE_ATOMIC,
            NV_PFB_FBHUB_NUM_ACTIVE_LTCS_HUB_SYS_ATOMIC_MODE_USE_RMW,
            NV_PFB_HSHUB_NUM_ACTIVE_LTCS_HUB_SYS_ATOMIC_MODE_USE_RMW
          },

          // CONFIG_READ
          {
            NV_PFB_PRI_MMU_CTRL_ATOMIC_CAPABILITY_MODE_ATOMIC,
            NV_PFB_HSMMU0_PRI_MMU_CTRL_ATOMIC_CAPABILITY_MODE_ATOMIC,
            NV_PFB_FBHUB_NUM_ACTIVE_LTCS_HUB_SYS_ATOMIC_MODE_USE_READ,
            NV_PFB_HSHUB_NUM_ACTIVE_LTCS_HUB_SYS_ATOMIC_MODE_USE_READ
          },
    };

    struct
    {
        NvU32 mmuCap;
    } ncohConfigs[2] = {
          // CONFIG_L2
          {
              NV_PFB_PRI_MMU_CTRL_ATOMIC_CAPABILITY_SYS_NCOH_MODE_L2,
          },

          // CONFIG_SYS_COH
          {
              NV_PFB_PRI_MMU_CTRL_ATOMIC_CAPABILITY_SYS_NCOH_MODE_FOLLOW_SYS_COH,
          },
    };

    config = pMemorySystem->sysmemSelectAtomicsConfig;
    config2 = pMemorySystem->sysmemSelectAtomicsConfigNcoh;

    if ((config == NV_REG_STR_RM_SYSMEM_SELECT_ATOMICS_CONFIG_DEFAULT) &&
        (config2 == NV_REG_STR_RM_SYSMEM_SELECT_ATOMICS_CONFIG_NCOH_DEFAULT))
        return NV_ERR_NOT_SUPPORTED;

    if ((config >= sizeof(configs)/sizeof(*configs)) &&
        (config != NV_REG_STR_RM_SYSMEM_SELECT_ATOMICS_CONFIG_DEFAULT))
    {
        NV_ASSERT_FAILED("SYSMEM atomics configuration invalid");
        return NV_ERR_INVALID_ARGUMENT;
    }

    if ((config2 >= sizeof(ncohConfigs)/sizeof(*ncohConfigs)) &&
        (config2 != NV_REG_STR_RM_SYSMEM_SELECT_ATOMICS_CONFIG_NCOH_DEFAULT))
    {
        NV_ASSERT_FAILED("SYSMEM NCOH atomics configuration invalid");
        return NV_ERR_INVALID_ARGUMENT;
    }

    data32 = GPU_REG_RD32(pGpu, NV_PFB_PRI_MMU_CTRL);
    if (config != NV_REG_STR_RM_SYSMEM_SELECT_ATOMICS_CONFIG_DEFAULT)
    {
        data32 = FLD_SET_DRF_NUM(_PFB, _PRI_MMU_CTRL, _ATOMIC_CAPABILITY_MODE,  configs[config].mmuCap, data32);
    }
    if (config2 != NV_REG_STR_RM_SYSMEM_SELECT_ATOMICS_CONFIG_NCOH_DEFAULT)
    {
        data32 = FLD_SET_DRF_NUM(_PFB, _PRI_MMU_CTRL, _ATOMIC_CAPABILITY_SYS_NCOH_MODE, ncohConfigs[config2].mmuCap, data32);
    }
    GPU_REG_WR32(pGpu, NV_PFB_PRI_MMU_CTRL, data32);

    data32 = GPU_REG_RD32(pGpu, NV_PFB_HSMMU0_PRI_MMU_CTRL);
    if (config != NV_REG_STR_RM_SYSMEM_SELECT_ATOMICS_CONFIG_DEFAULT)
    {
        data32 = FLD_SET_DRF_NUM(_PFB_HSMMU0, _PRI_MMU_CTRL, _ATOMIC_CAPABILITY_MODE,  configs[config].hsmmuCap, data32);
    }
    GPU_REG_WR32(pGpu, NV_PFB_HSMMU0_PRI_MMU_CTRL, data32);

    if (config != NV_REG_STR_RM_SYSMEM_SELECT_ATOMICS_CONFIG_DEFAULT)
    {
        data32 = GPU_REG_RD32(pGpu, NV_PFB_FBHUB_NUM_ACTIVE_LTCS);
        data32 = FLD_SET_DRF_NUM(_PFB_FBHUB, _NUM_ACTIVE_LTCS, _HUB_SYS_ATOMIC_MODE,  configs[config].fbhubMode, data32);
        GPU_REG_WR32(pGpu, NV_PFB_FBHUB_NUM_ACTIVE_LTCS, data32);

        Hshub *pHshub = GPU_GET_HSHUB(pGpu, 0);
        for (i = 0; i < hshubGetNumUnits_HAL(pGpu, pHshub); i++)
        {
            Hshub *pCurrHshub = GPU_GET_HSHUB(pGpu, i);
            if ((pCurrHshub != NULL) && (!pCurrHshub->bNvlinkCap))
            {
                //
                // If the HSHUB does not support NVLINK functionality,
                // ignore and continue to the next HSHUB.
                //
                continue;
            }
            data32 = GPU_REG_RD32(pGpu, NV_PFB_HSHUB_NUM_ACTIVE_LTCS(i));
            data32 = FLD_SET_DRF_NUM(_PFB_HSHUB, _NUM_ACTIVE_LTCS, _HUB_SYS_ATOMIC_MODE,  configs[config].hshubMode, data32);
            GPU_REG_WR32(pGpu, NV_PFB_HSHUB_NUM_ACTIVE_LTCS(i), data32);
        }
    }

    return NV_OK;
#endif

    // Override not supported in non-verif environment.
    return NV_ERR_NOT_SUPPORTED;
}

/*!
 * @brief Get the size of an RRRB block
 *
 * @returns the size of an RRRB block, in bytes.
 */
NvU32
memsysGetBytesPerRrrbBlock_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    NvU32   bytesPerRrrbBlock;

    if (IS_FMODEL(pGpu))
    {
        //
        // Bug 923812: GK208 and later fmodels don't support the
        // NV_PFB_NISO_ISO_DEPTH_RRRB register, so for fmodel we will hardcode
        // the value.
        //
        bytesPerRrrbBlock = 32;
    }
    else if (GPU_FLD_IDX_TEST_DRF_DEF(pGpu, _PFB_HSHUB, _IG_ISO_DEPTH_RRRB, _ENTRY_SIZE, _32B, 0))
    {
        bytesPerRrrbBlock = 32;
    }
    else
    {
        bytesPerRrrbBlock = 64;
    }
    return bytesPerRrrbBlock;
}

/*
 * @brief This function sets up the MMU/HSMMU debug page size
 * Default will be the big page size and there are regkey
 * overrides for settings/testing other available sizes
 *
 * @param[in]  dummyPageSize     page size to set
 *
 * @return 'NV_OK' if region ID is valid
 */
void
memsysSetMmuDebugCtrlPageSize_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         dummyPageSize
)
{
    NvU32 data;

    //
    // GP100 uses the same basic setup as GM200, but
    // needs to have a few more copies of the settings
    // moved into HSMMU (HSHUB).
    //

    memsysSetMmuDebugCtrlPageSize_GM200(pGpu, pMemorySystem, dummyPageSize);

    data = GPU_REG_RD32(pGpu, NV_PFB_PRI_MMU_DEBUG_CTRL);
    GPU_REG_WR32(pGpu, NV_PFB_HSMMU0_PRI_MMU_DEBUG_CTRL, data);
}

/*!
 * @brief Programs MMU debug buffer registers to MMU/HSMMU
 */
NV_STATUS
memsysWriteDebugBufferRegs_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    NvU32 data;

    data = GPU_REG_RD32(pGpu, NV_PFB_PRI_MMU_DEBUG_WR);
    GPU_REG_WR32(pGpu, NV_PFB_HSMMU0_PRI_MMU_DEBUG_WR, data);

    data = GPU_REG_RD32(pGpu, NV_PFB_PRI_MMU_DEBUG_RD);
    GPU_REG_WR32(pGpu, NV_PFB_HSMMU0_PRI_MMU_DEBUG_RD, data);

    return NV_OK;
}

/**
 * @brief Copy FBHub MMU regs over to HSHub MMU regs
 */
NV_STATUS
memsysUpdateHshubMMURegs_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    NvU32 data;
    NV_STATUS status = NV_OK;
    //
    // HW expects that SW copies the value of these FBHUB registers over
    // into HSHUB since they are supposed to have the exact same fields
    //
    data = GPU_REG_RD32(pGpu, NV_PFB_PRI_MMU_CTRL);
    GPU_REG_WR32(pGpu, NV_PFB_HSMMU0_PRI_MMU_CTRL, data);

    data = GPU_REG_RD32(pGpu, NV_PFB_PRI_MMU_DEBUG_CTRL);
    GPU_REG_WR32(pGpu, NV_PFB_HSMMU0_PRI_MMU_DEBUG_CTRL, data);

    status = memsysWriteDebugBufferRegs_HAL(pGpu, pMemorySystem);

    return status;
}

/*!
 * @brief Return Litter type for use in AmapLib Configuration Parameters
 */
NvU32
memsysGetAmapConfLitter_GA102
(
    MemorySystem *pMemorySystem
)
{
    NvU32 Litter = 0;

#ifdef USE_AMAPLIB
    Litter = LITTER_GALIT2;
#endif

    return Litter;
}

/*
 * @brief Check if VPR setup is possible from RM
 *
 * @return NV_TRUE if possible, NV_FALSE otherwise
 */
NvBool
memsysIsVPRSetupPossibleFromRM_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    //
    // VPR registers are priv protected.
    // If PRIV SEC is enabled, we can't setup VPR from RM.
    // To fix this, we need to move VPR setup to secure code OR
    // use HULK to lower the priv level for VPR registers.
    // Skipping FMODEL since it doesn't have fuses to check.
    //

    return ((!IS_FMODEL(pGpu)) && (gpuIsPrivSecEnabled_HAL(pGpu)) &&
            (FLD_TEST_DRF(_PFB, _PRI_MMU_VPR_CFG_PRIV_LEVEL_MASK, _WRITE_PROTECTION_LEVEL0, _DISABLE,
                          GPU_REG_RD32(pGpu, NV_PFB_PRI_MMU_VPR_MODE__PRIV_LEVEL_MASK))));
}

/*!
 * @brief Read the enabled LTCs for the given FBP from the floorsweeping fuse
 *
 * @param[in] fbpIdx    FBP to get active LTCs for.
 *
 * @returns             Mask of active LTCs in the given FBP.
 */
NvU32
memsysCheckFuseLTCMaskForFBP_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU8          fbpIdx
)
{
    POBJFUSE pFuse   = GPU_GET_FUSE(pGpu);
    NvU32 activeLTCMask;

    //
    // NV_FUSE_STATUS_OPT_LTC_FBP takes into account both the fuse settings
    // from NV_FUSE_OPT_LTC_DISABLE and the overrides from
    // NV_FUSE_CTRL_OPT_LTC_FBP.
    //
    fuseRead_HAL(pGpu, pFuse,
                 ENG_REG_FUSE(pFuse, _FUSE, _STATUS_OPT_LTC_FBP(fbpIdx)),
                 &activeLTCMask);
    activeLTCMask = DRF_VAL(_FUSE, _STATUS_OPT_LTC_FBP, _DATA, activeLTCMask);

    // The value is flipped since the value of an "enabled" LTC is 0.
    return ~activeLTCMask;
}

/*!
 * @brief Initialize the translation table from HW DDR modes to SW RAM types.
 *
 * @returns void.
 */
void
memsysInitTableRamTypeFromDDRMode_GA102
(
    OBJGPU       *pGpu,
    MemorySystem *pMemorySystem
)
{
    // If the table is already initialized, just return.
    if (pMemorySystem->bRamTypeFromDDRModeInitialized)
    {
        return;
    }

    // Call the parent function for standard initialization.
    memsysInitTableRamTypeFromDDRMode_TU102(pGpu, pMemorySystem);

    pMemorySystem->tableRamTypeFromDDRMode[NV_PFB_FBPA_FBIO_BROADCAST_DDR_MODE_GDDR6X] =
        NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR6X;
}

/**
* @brief Get the number of PEERs
*/
NvU32
memsysGetNumPeers_GA102
(
   POBJGPU       pGpu,
   MemorySystem *pMemorySystem
)
{
    return (NvU32)(NV_PFB_HSHUB_PEER_CONFIG0__SIZE_2);
}

/*!
 * @brief Gets the active LTC count.
 *
 * @return      The active LTC count.
 */
NvU32
memsysGetActiveLTCCount_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    //
    // Starting with GM20X, there may not be a 1:1 correspondence of LTCs and
    // FBPs. Thus, use the new _L2 (LTC) enumeration register to determine
    // the number of LTCs (as opposed to the FBP enumeration register).
    //
    NvU32 numActiveLTCs = GPU_REG_RD_DRF(pGpu,
                                         _PPRIV,
                                         _MASTER_RING_ENUMERATE_RESULTS_L2,
                                         _COUNT);
    NV_ASSERT(numActiveLTCs > 0);
    return numActiveLTCs;
}

/**
 * @brief  Programs the FBHUB registers that indicate
 *         which HSHUB instance does the CPU/GPU target
 */
NV_STATUS
memsysUpdateFbHshubConfigRegs_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         peerMask
)
{
    Nvlink     *pNvlink = GPU_GET_NVLINK(pGpu);
    Hshub      *pHshub  = GPU_GET_HSHUB(pGpu, 0);
    NV_STATUS  status   = NV_OK;
    NvU32      numPeers = memsysGetNumPeers_HAL(pGpu, pMemorySystem);
    NvU8       linkId, hshubId;
    NvU32      encodingVal, reg, peerId, singlePeerMask;

    // Program FBHUB PEER register
    FOR_EACH_INDEX_IN_MASK(32, peerId, peerMask)
    {
        NV_ASSERT_OR_RETURN((peerId < numPeers), NV_ERR_INVALID_ARGUMENT);

        if ((memsysIsNvlinkPeer_HAL(pGpu, pMemorySystem, peerId)) == NV_FALSE)
        {
            // Peer(s) is connected through PCIE
            singlePeerMask = NVBIT32(peerId);
            NV_ASSERT_OK_OR_RETURN(hshubProgramPciePeerConnConfigRegs_HAL(pGpu, pHshub, singlePeerMask));
            continue;
        }

        // Here onwards, we have Nvlink-specific functionality
        if (pNvlink == NULL)
        {
            NV_ASSERT(0);
            return NV_ERR_INVALID_POINTER;
        }
        NvU32  peerLinkMask = pNvlink->nvLinkHshubPeerConfig0[peerId];
        NvU32  connectedHshMask = 0;

        reg = GPU_REG_RD32(pGpu, NV_PFB_FBHUB_PEER_HSHUB_CONNECTION_CFG);
        FOR_EACH_INDEX_IN_MASK(32, linkId, peerLinkMask)
        {
            status = hshubGetHshubForLinkId_HAL(pGpu, pHshub, linkId, &hshubId);
            connectedHshMask |= NVBIT32(hshubId);
        }
        FOR_EACH_INDEX_IN_MASK_END;

        encodingVal = hshubGetPeerConnectionCfgEncoding_HAL(pGpu, pHshub, peerId, connectedHshMask);

        reg = FLD_IDX_SET_DRF_NUM(_PFB_FBHUB, _PEER_HSHUB_CONNECTION_CFG, _PEER, peerId, encodingVal, reg);

        GPU_REG_WR32(pGpu, NV_PFB_FBHUB_PEER_HSHUB_CONNECTION_CFG, reg);
    }
    FOR_EACH_INDEX_IN_MASK_END;

    return status;
}

/*!
 * @brief Set the L2 Zero Bandwidth Clear color values.
 *
 * @param[in]   zbcIndex    The ZBC index to set.
 * @param[in]   values      Array of ZBC color values to set.
 * @param[in]   size        Size of the array.
 */
void
memsysSetZBCClearColorValues_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         zbcIndex,
    NvU32         values[],
    NvU8          size
)
{
    NvU32 netlist, i;

    //
    // TODO: Remove WAR after NET6 is deprecated
    // http://nvbugs/2661139
    //
    if (GPU_CHECK_NETLIST_VERSION(HAL_IMPL_GA102, 6))
    {
        memsysSetZBCClearColorValues_GM107(pGpu, pMemorySystem, zbcIndex, values, size);
        return;
    }

    NV_ASSERT_OR_RETURN_VOID(zbcIndex < memsysGetZBCColorTableSize_HAL(pGpu, pMemorySystem));
    NV_ASSERT_OR_RETURN_VOID(size <= NV_PLTCG_LTCS_LTSS_DSTG_ZBC_COLOR_CLEAR_VALUE__SIZE_1);

    // Programing L2 registers
    GPU_FLD_WR_DRF_NUM(pGpu, _PLTCG, _LTCS_LTSS_DSTG_ZBC_INDEX, _ADDRESS, zbcIndex);
    for (i = 0; i < size; i++)
    {
        GPU_REG_WR32(
            pGpu, NV_PLTCG_LTCS_LTSS_DSTG_ZBC_COLOR_CLEAR_VALUE(i), values[i]);
    }

    // Programming CROP registers
    grSetCROPZBCColorClearValues_HAL(pGpu, GPU_GET_GR(pGpu), zbcIndex, values, size);
}

/*!
 * @brief Set the L2 Zero Bandwidth Clear depth value.
 *
 * @param[in]   zbcIndex    The ZBC index to set.
 * @param[in]   value       The ZBC depth value to set.
 */
void
memsysSetZBCClearDepthValue_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         zbcIndex,
    NvU32         value
)
{
    NvU32 netlist;

    //
    // TODO: Remove WAR after NET6 is deprecated
    // http://nvbugs/2661139
    //
    if (GPU_CHECK_NETLIST_VERSION(HAL_IMPL_GA102, 6))
    {
        memsysSetZBCClearDepthValue_GM107(pGpu, pMemorySystem, zbcIndex, value);
        return;
    }

    NV_ASSERT_OR_RETURN_VOID(zbcIndex < SIZEOF_ZBC_CLEAR_TABLE);

    GPU_FLD_WR_DRF_NUM(pGpu, _PLTCG, _LTCS_LTSS_DSTG_ZBC_INDEX, _ADDRESS, zbcIndex);
    GPU_REG_WR32(pGpu, NV_PLTCG_LTCS_LTSS_DSTG_ZBC_DEPTH_CLEAR_VALUE, value);
}

/*!
 * @brief Set the L2 Zero Bandwidth Clear stencil value.
 *
 * @param[in]   zbcIndex    The ZBC index to set.
 * @param[in]   value       The ZBC stencil value to set.
 */
void
memsysSetZBCClearStencilValue_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         zbcIndex,
    NvU32         value
)
{
    NvU32 netlist;

    //
    // TODO: Remove WAR after NET6 is deprecated
    // http://nvbugs/2661139
    //
    if (GPU_CHECK_NETLIST_VERSION(HAL_IMPL_GA102, 6))
    {
        memsysSetZBCClearStencilValue_GP102(pGpu, pMemorySystem, zbcIndex, value);
        return;
    }

    NV_ASSERT_OR_RETURN_VOID(zbcIndex < SIZEOF_ZBC_CLEAR_TABLE);

    GPU_FLD_WR_DRF_NUM(pGpu, _PLTCG, _LTCS_LTSS_DSTG_ZBC_INDEX, _ADDRESS, zbcIndex);
    GPU_REG_WR32(pGpu, NV_PLTCG_LTCS_LTSS_DSTG_ZBC_STENCIL_CLEAR_VALUE, value);
}

/*!
 * @brief Returns a mask with enabled LTS bits set to 1, and
 *        disabled LTS bits set to 0 for the given FBP
 *
 * @param[in]   fbpIdx      Frame Buffer Partition Index
 */
NvU32
memsysGetActiveLTSsForFBP_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU8          fbpIdx
)
{
    NvU32   i;
    NvU32   mask;
    NvU32   numLTCPerFBP;
    NvU32   numLTSPerLTC;
    NvU32   ltsMask = 0;
    NvU32   val, data32;
    NvU32   logicalId = 0;
    NvU64   fbpEnMask = memsysGetActiveFBPs_HAL(pGpu, pMemorySystem);
    NvU32   activeLTCMask;

    NV_CHECK_OR_RETURN(LEVEL_INFO, ((fbpEnMask & NVBIT64(fbpIdx)) != 0), 0);

    numLTCPerFBP = memsysGetLTCPerFBPCount_HAL(pGpu, pMemorySystem);
    numLTSPerLTC = NV_SCAL_LITTER_NUM_SLICES_PER_LTC;
    NV_ASSERT_OR_RETURN(((numLTSPerLTC * numLTCPerFBP) < 32), 0);
    val = memsysGetActiveFBPs_HAL(pGpu, pMemorySystem);

    for (i = 0; i < fbpIdx; i++)
    {
        if (NVBIT(i) & val)
        {
            activeLTCMask = memsysGetActiveLTCsForFBP_HAL(pGpu, pMemorySystem, i);
            logicalId += nvPopCount32(activeLTCMask);
        }
    }

    activeLTCMask = memsysGetActiveLTCsForFBP_HAL(pGpu, pMemorySystem, fbpIdx);
    for (i = 0; i < numLTCPerFBP; i++)
    {
        if (activeLTCMask & NVBIT(i))
        {
            data32 = GPU_REG_RD32(pGpu, NV_PLTCG_LTC0_MISC_LTC_CFG + (logicalId * NV_LTC_PRI_STRIDE));
            mask   = DRF_VAL(_PLTCG, _LTC0_MISC_LTC_CFG, _FS_SLICE_DISABLE, data32);
            mask = (~mask & (NVBIT32(numLTSPerLTC) - 1));

            logicalId++;
        }
        else
        {
            mask = 0;
        }

        ltsMask = ltsMask | ((mask) << (i * numLTSPerLTC));
    }

    return ltsMask;
}

/*!
 * @brief Returns size of ZBC color table
 *
 * @return NvU32 Size of ZBC color table
 */
NvU32
memsysGetZBCColorTableSize_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    return SIZEOF_ZBC_COLOR_TABLE_GA10X;
}

/*!
 * @brief Clear the ZBC Color table.
 *
 * @param[in]   bInit   whether called after RM init or not
 *
 * @returns NV_STATUS
 */
NV_STATUS
memsysFlushZBCColorTable_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvBool        bInit
)
{
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    Graphics *pGr = GPU_GET_GR(pGpu);
    NvU32 zbcIndex;
    NvU32 zbcEnd;
    NvU32 zeroes[NV_PLTCG_LTCS_LTSS_DSTG_ZBC_COLOR_CLEAR_VALUE__SIZE_1] = {0};
    NvU32 netlist;

    // Inherit GP100's implementation ...
    NV_CHECK_OK_OR_RETURN(LEVEL_INFO, memsysFlushZBCColorTable_GP100(pGpu, pMemorySystem, bInit));

    //
    // TODO: Remove WAR after NET10 is deprecated
    //
    if (GPU_CHECK_NETLIST_VERSION(HAL_IMPL_GA102, 10))
    {
        return NV_OK;
    }

    //
    // ... plus, write to CROP's copy of the table
    //
    // If init, then flush non-default entries to end of complete table,
    // else flush only used, non-default entries.
    //
    zbcEnd = bInit ? (memsysGetZBCColorTableSize_HAL(pGpu, pMemorySystem) - 1) : pPrivate->maxIndexUsedColor;
    for (zbcIndex = pPrivate->maxIndexDefaultColor + 1; zbcIndex <= zbcEnd; zbcIndex++)
    {
        grSetCROPZBCColorClearValues_HAL(pGpu, pGr, zbcIndex, zeroes,
                                         NV_PLTCG_LTCS_LTSS_DSTG_ZBC_COLOR_CLEAR_VALUE__SIZE_1);
    }

    return NV_OK;
}

/*!
 * @brief Program the ZBC registers (R,G,B,A as well as FORMAT)
 *
 * @param[in]   index  index of the ZBC register
 * @param[in]   pColor value to be programmed
 *
 * @returns NV_STATUS
 */
NV_STATUS
memsysAddZBCColor_GA102
(
    POBJGPU             pGpu,
    MemorySystem       *pMemorySystem,
    NvU32               index,
    NV_ZBC_CLEAR_VALUE *pColor
)
{
    NV_STATUS status;
    NvU32 netlist;

    // 0th entry is reserved so can't be a valid index
    NV_ASSERT_OR_RETURN((index > 0), NV_ERR_INVALID_ARGUMENT);

    // Inherit GP100's implementation ...
    status = memsysAddZBCColor_GP100(pGpu, pMemorySystem, index, pColor);

    if (status != NV_OK)
        return status;

    //
    // TODO: Remove WAR after NET10 is deprecated
    //
    if (GPU_CHECK_NETLIST_VERSION(HAL_IMPL_GA102, 10))
    {
        return status;
    }

    return status;
}

//
// This function is called at the init time to intialize the
// ZBC COLOR and DEPTH tables with some initial ZBC clear values as per Bug 321782
// Care should be taken to Enable the PGRAPH regs before writing to the DS Table.
// Here we take care of both boot-up and suspend-resume path intialization..
//
NV_STATUS
memsysInitZBCTable_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{

    NV_STATUS  status = NV_OK;
    NvU32      netlist;

    //
    // TODO: Remove WAR after NET10 & loweris deprecated
    //
    if (GPU_CHECK_NETLIST_VERSION(HAL_IMPL_GA102, 10))
    {
        pMemorySystem->bSkipDsTableProgramming = NV_FALSE;
    }

    status = memsysInitZBCTable_GK104(pGpu, pMemorySystem);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "memsysInitZBCTable_GK104 failed, status: %x\n", status);
    }

    return status;
}

/*!
 * @brief Checks if the HW Color entry has the entry to be added already.
 *        If so, increase its ref count.
 *
 * @param[in]  pGpu            pointer to OBJGPU
 * @param[in]  pMemorySystem   pointer to MemorySystem
 * @param[in]  pAddValueNew    Color entry to be checked
 *
 * @returns NvBool - whether entry is present or not
 */
NvBool
memsysZBCColorEntryExist_GA102
(
    POBJGPU             pGpu,
    MemorySystem       *pMemorySystem,
    NV_ZBC_CLEAR_VALUE *pAddValueNew
)
{
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    NvU32                  i;

    for (i = STARTOF_ZBC_CLEAR_TABLE; i <= pPrivate->maxIndexUsedColor; i++)
    {
        if ((pPrivate->pZbcColorClearTable[i].refCntColor > 0) &&
            (portMemCmp(pPrivate->pZbcColorClearTable[i].colorFB, pAddValueNew->value.colorFB, sizeof(pAddValueNew->value.colorFB)) == 0))
        {
            pPrivate->pZbcColorClearTable[i].refCntColor += 1;
            return NV_TRUE;
        }
    }
    return NV_FALSE;
}

/*!
 *  @brief Gets the temperature range of GDDR6/GDDR6X thermal sensor.
 *
 *  Gets the minimum and maximum possible temperatures of GDDR6/GDDR6X thermal sensor.
 *
 * @param[in]  provIdx      Provider index to get the temperature
 * @param[out] pNvTempMin   Min possible temperature
 * @param[out] pNvTempMax   Max possible temperature
 *
 * @return  NV_ERR_INVALID_ARGUMENT If NULL pointers are passed
 * @return  NV_ERR_INVALID_ARGUMENT Un-supported provider index
 * @return  NV_OK                   Otherwise
 */
NV_STATUS
memsysSensorGDDR6XCombinedTempRangeGet_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU8          provIdx,
    NvTemp       *pNvTempMin,
    NvTemp       *pNvTempMax
)
{
    NV_STATUS status = NV_OK;

    NV_ASSERT_OR_RETURN((pNvTempMin != NULL), NV_ERR_INVALID_ARGUMENT);
    NV_ASSERT_OR_RETURN((pNvTempMax != NULL), NV_ERR_INVALID_ARGUMENT);

    if (provIdx != NV2080_CTRL_THERMAL_THERM_DEVICE_GDDR6_X_COMBINED_PROV_MAX)
    {
        NV_PRINTF(LEVEL_ERROR, "Un-supported Provider Index %d!\n", provIdx);
        status = NV_ERR_INVALID_ARGUMENT;
        DBG_BREAKPOINT();
        goto memsysSensorGDDR6XCombinedTempRangeGet_GA102_exit;
    }

    *pNvTempMin = RM_PMU_NV_TEMP_EXTRACT_FROM_REG_DEF(
                    _PFBFALCON, _MEMORY_TEMPERATURE, _FIXED_POINT, _MIN);
    *pNvTempMax = RM_PMU_NV_TEMP_EXTRACT_FROM_REG_DEF(
                    _PFBFALCON, _MEMORY_TEMPERATURE, _FIXED_POINT, _MAX);

memsysSensorGDDR6XCombinedTempRangeGet_GA102_exit:
    return status;
}

/*!
 * @brief   Obtain the number of provider indices of GDDR6_X_COMBINED THERM_DEVICE.
 *
 * @return  Number of provider indices
 */
NvU8
memsysDeviceGDDR6XCombinedNumProvGet_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    return NV2080_CTRL_THERMAL_THERM_DEVICE_GDDR6_X_COMBINED_PROV__NUM_PROVS;
}

/*!
 * @brief Initialize LTC values not set by HW init.
 *
 * @returns None
 */
void
memsysLoadHwLtcProdVals_GA102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    //
    // Bug 2804353: Emulation study shows that turning this feature on might
    // hurt perf.
    //
    GPU_FLD_WR_DRF_DEF(pGpu, _PLTCG, _LTCS_LTSS_CBC_CFG_0, _PLC_128B_OPTIMIZATION, __PROD);

    //
    // Bug 2805650: Default setting will cause significant perf regression
    // compared to Turing.
    //
    GPU_FLD_WR_DRF_DEF(pGpu, _PLTCG, _LTCS_LTSS_TSTG_CFG_5, _DISCARD_TEX_ALL_DATA, __PROD);

    if (pGpu->getProperty(pGpu, PDB_PROP_GPU_PERF_TESTING_MODE_ENABLED))
    {
        GPU_FLD_WR_DRF_DEF(pGpu, _PLTCG, _LTCS_LTSS_TSTG_SET_MGMT_1, _PLC_EXCLUDE_CROP, _DISABLED);
    }
    else
    {
        // Bug 3099219: Disable PLC for ROP buffers
        GPU_FLD_WR_DRF_DEF(pGpu, _PLTCG, _LTCS_LTSS_TSTG_SET_MGMT_1, _PLC_EXCLUDE_CROP, __PROD);
    }
}

NvU32
memsysGetNumLtcs_GA102
(
    OBJGPU *pGpu,
    MemorySystem *pMemorySystem
)
{
    return memsysGetActiveLTCCount_HAL(pGpu, pMemorySystem);
}

/*!
 * @brief Checks if the EVICTED_CB Event is pending or not.
 *
 * @param[in]  pGpu            pointer to OBJGPU
 * @param[in]  pMemorySystem   pointer to MemorySystem
 *
 * @returns NV_TRUE -  if EVICTED_CB event is Pending
 *          NV_FALSE - Otherwise
 */
NvBool
memsysIsEvictedCbEventPending_GA102
(
    OBJGPU  *pGpu,
    MemorySystem *pMemorySystem
)
{
    NvU32 numActiveLTCs = memsysGetActiveLTCCount_HAL(pGpu, pMemorySystem);
    NvU32 idx;
    NvU32 ltcOffset;
    NvU32 regVal;

    // Loop Over all the LTC Slices
    for (idx = 0; idx < numActiveLTCs; idx++)
    {
        // get offset for this ltc
        ltcOffset = NV_LTC_PRI_STRIDE * idx;

        // Read the INTR register for each LTC
        regVal = GPU_REG_RD32(pGpu, NV_PLTCG_LTC0_LTSS_INTR  + ltcOffset);

        // If EVICTED_CB is pending for any LTC, send the response
        if (FLD_TEST_DRF(_PLTCG, _LTC0_LTSS_INTR, _EVICTED_CB, _PENDING, regVal))
        {
            return NV_TRUE;
        }
    }

    return NV_FALSE;
}

/*!
 * @brief Clear the EVICTED_CB Event
 *
 * @param[in]  pGpu            pointer to OBJGPU
 * @param[in]  pMemorySystem   pointer to MemorySystem
 *
 * @returns NV_TRUE -  if EVICTED_CB event is Pending
 *          NV_FALSE - Otherwise
 */
void
memsysEvictedCbEventClear_GA102
(
    OBJGPU       *pGpu,
    MemorySystem *pMemorySystem
)
{
    NvU32 ltcIntrStatusBitMask = 0xFFFF0000;
    NvU32 regVal               = 0;

    // TODO-pankumar: Add the manual defines for INTR_STATUS

    regVal = GPU_REG_RD32(pGpu, NV_PLTCG_LTCS_LTSS_INTR);

    //
    // Clear the Lower 16 Bits. We only want to clear the EVICTED_CB bit by writing 1 to it
    // Do not touch the Upper 16 bits, as these are the Interrupt Enable Bits.
    //
    regVal = regVal & ltcIntrStatusBitMask;

    // Clear the EVICTED_CB field only.
    regVal = FLD_SET_DRF(_PLTCG, _LTCS_LTSS_INTR, _EVICTED_CB, _RESET, regVal);

    // Use the Broadcast write to clear the pending bit for all the LTCs
    GPU_REG_WR32(pGpu, NV_PLTCG_LTCS_LTSS_INTR, regVal);
}

/*!
 * @brief Gets first global index of the slice in an LTC
 *
 * @return Returns the promised index
 */
NvU32
memsysGetFirstGlobalSliceIndex_GA102(POBJGPU pGpu, MemorySystem *pMemorySystem, NvU32 ltcIndex)
{
    NvU32 numLTSPerLTC = memsysGetLTSPerLTCCount_HAL(pGpu, pMemorySystem, ltcIndex);
    return (ltcIndex * numLTSPerLTC);
}
