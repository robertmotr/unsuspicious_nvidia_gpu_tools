/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2013-2022 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

/*!
 * @file
 * @brief  Collection of interfaces for perf profiling
 */

/* ------------------------ Includes --------------------------------------- */
#include "noprecomp.h"
#include "gpu/hwpm/hwpm.h"
#include "lib/ref_count.h"
#include "gpu/lpwr/lpwr.h"
#include "gpu/lpwr/cg/cg.h"
#include "physical/gpu/nvlink/phys_nvlink.h"
#include "physical/gpu/mc/mc.h"
#include "kernel/gpu/mig_mgr/kernel_mig_manager.h"
#include "objtmr.h"
#include "gpu/gpu.h"
#include "resserv/rs_client.h"
#include "vgpu/rpc.h"
#include "lib/base_utils.h"
#include "nvRmReg.h"
#include "fermi/gf100/dev_perf.h"

#if RMCFG_MODULE_ENABLED(GR)
#include "gpu/gr/graphics.h"
#include "physical/gpu/gr/graphics_manager.h"
#endif // RMCFG_MODULE_ENABLED(GR)

#if RMCFG_MODULE_ENABLED(THERM)
#include "gpu/therm/therm.h"
#endif // RMCFG_MODULE_ENABLED(THERM)

#include "ctrl/ctrl90cc.h"
#include "gpu/hwpm/profiler_v1.h"
#include "kernel/gpu/fifo/kernel_channel_group.h"
#include "gpu/bus/kern_bus.h"
#include "rmapi/rs_utils.h"

/* ------------------------ Macros ----------------------------------------- */
#define HWPM_PROFILER_INVALID_CG_OPERATION 0xFFFFFFFF

// Small hack to get IDLE_SLOWDOWN to work with some other macros
#define POWER_FEATURE_TYPE_IDLE_SLOWDOWN \
    POWER_FEATURE_TYPE_IDLE_PSTATE_CLOCK_SLOWDOWN

/* ------------------------ Static Function Prototypes --------------------- */
#if RMCFG_MODULE_ENABLED(REFCNT)
static RefcntStateChangeCallback _hwpmProfilerPowerFeatureStateChange;
static RefcntStateChangeCallback _hwpmProfilerPmaVaSpaceAllocStateChange;
static RefcntStateChangeCallback _hwpmProfilerHwpmSetupStateChange;
static RefcntStateChangeCallback _hwpmProfilerHwpmIbBindStateChange;
#endif

/* ------------------------ Static Const Data ------------------------------ */

/* ------------------------ Public Functions  ------------------------------ */

/*!
 * @brief Creates the reference counters for each supported power feature.
 *
 * @param[in] pGpu  - OBJGPU pointer
 * @param[in] pHwpm - OBJHWPM pointer
 *
 * @returns NV_OK if the reference counters are created successfully or the
 *              REFCNT engine is disabled
 *          NV_ERR_INVALID_STATE if one of the reference counters could not
 *              be loaded after creation
 *          Other errors from objCreate() and refcntConstruct()
 */
static NV_STATUS
_hwpmProfilerPowerFeatureRefcntInit
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm
)
{
    NV_STATUS  status  = NV_OK;
#if RMCFG_MODULE_ENABLED(REFCNT)

#define HWPM_PROFILER_CREATE_POWER_FEATURE_REFCNT(type, member)              \
do                                                                           \
{                                                                            \
    POBJREFCNT pRefcnt = NULL;                                               \
    status = objCreate(&pRefcnt, pHwpm, OBJREFCNT,                           \
                       staticCast(pHwpm, Dynamic),                           \
                       POWER_FEATURE_TYPE_##type,                            \
                       &_hwpmProfilerPowerFeatureStateChange,                \
                       NULL);                                                \
    if (status != NV_OK)                                                     \
    {                                                                        \
        return status;                                                       \
    }                                                                        \
                                                                             \
                                                                             \
    pHwpm->powerFeatureRefcnts.member = pRefcnt;                             \
}                                                                            \
while (0)

    HWPM_PROFILER_CREATE_POWER_FEATURE_REFCNT(ELCG, elcg);
    HWPM_PROFILER_CREATE_POWER_FEATURE_REFCNT(BLCG, blcg);
    HWPM_PROFILER_CREATE_POWER_FEATURE_REFCNT(SLCG, slcg);
    HWPM_PROFILER_CREATE_POWER_FEATURE_REFCNT(ELPG, elpg);
    HWPM_PROFILER_CREATE_POWER_FEATURE_REFCNT(IDLE_SLOWDOWN, idleSlowdown);
    HWPM_PROFILER_CREATE_POWER_FEATURE_REFCNT(VAT, vat);
    HWPM_PROFILER_CREATE_POWER_FEATURE_REFCNT(FLCG, hwpmFlcg);

#undef HWPM_PROFILER_CREATE_POWER_FEATURE_REFCNT
#endif

    return status;
}

/**
 * @brief Set the B0CC checking status which contains whitelist and reservation check.
 */
static void
hwpmInitProfilerRegkeyOverrides(POBJGPU pGpu, POBJHWPM pHwpm)
{
    NvU32     data32;
    if (NV_OK == osReadRegistryDword(pGpu, NV_REG_STR_RM_PROFILING_CHECK_BYPASS, &data32))
    {
        if (FLD_TEST_DRF(_REG_STR_RM, _PROFILING_CHECK_BYPASS, _ALLOWLIST, _TRUE, data32))
        {
            pHwpm->setProperty(pHwpm, PDB_PROP_HWPM_DYNAMIC_SKIP_ALLOWLIST_CHECK, NV_TRUE);
        }
        else
        {
            pHwpm->setProperty(pHwpm, PDB_PROP_HWPM_DYNAMIC_SKIP_ALLOWLIST_CHECK, NV_FALSE);
        }
        if (FLD_TEST_DRF(_REG_STR_RM, _PROFILING_CHECK_BYPASS, _RESERVATION, _TRUE, data32))
        {
            pHwpm->setProperty(pHwpm, PDB_PROP_HWPM_DYNAMIC_SKIP_RESERVATION_CHECK, NV_TRUE);
        }
        else
        {
            pHwpm->setProperty(pHwpm, PDB_PROP_HWPM_DYNAMIC_SKIP_RESERVATION_CHECK, NV_FALSE);
        }
    }
}

/*!
 * @brief Creates the refcount object for HWPM Pma VA space
 * for a given PMA Channel ID
 */
static NV_STATUS
_hwpmProfilerPmaVaSpaceRefcntInit
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvU32    pmaChIdx
)
{
    NV_STATUS  status  = NV_OK;
#if RMCFG_MODULE_ENABLED(REFCNT)
    POBJREFCNT pPmaVasRefcnt = NULL;
    status = objCreate(&pPmaVasRefcnt, pHwpm, OBJREFCNT,
                staticCast(pHwpm, Dynamic), pmaChIdx, &_hwpmProfilerPmaVaSpaceAllocStateChange, NULL);
    if (status != NV_OK)
    {
        return status;
    }

    pHwpm->streamoutState[pmaChIdx].pPmaVasRefcnt = pPmaVasRefcnt;
#endif

    return status;
}

#if RMCFG_MODULE_ENABLED(REFCNT)
static NV_STATUS
_hwpmProfilerPmaVaSpaceAllocStateChange
(
    POBJREFCNT   pRefcnt,
    Dynamic     *pDynamic,
    REFCNT_STATE oldState,
    REFCNT_STATE newState
)
{
    NV_STATUS status        = NV_OK;
    POBJHWPM  pHwpm         = dynamicCast(pDynamic, OBJHWPM);
    POBJGPU   pGpu          = NULL;
    NvBool    bCreateVaSpace =  NV_FALSE;
    NvU32     pmaChIdx       = INVALID_PMA_CHANNEL_IDX;

    if (pRefcnt == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    if (pHwpm == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    pGpu = HWPM_GET_GPU(pHwpm);
    if (pGpu == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    bCreateVaSpace = (newState == REFCNT_STATE_ENABLED);
    pmaChIdx = pRefcnt->tag;

    if (bCreateVaSpace)
    {
        status = hwpmStreamoutCreatePmaVaSpace(pGpu, pHwpm, pmaChIdx);
    }
    else
    {
        status = hwpmStreamoutFreePmaVaSpace(pGpu, pHwpm, pmaChIdx);
    }

    return status;
}
#endif // RMCFG_MODULE_ENABLED(REFCNT)

/*!
 * @brief Creates the refcount object for HWPM state setup.
 *
 */
static NV_STATUS
_hwpmProfilerHwpmStateSetupRefcntInit
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm
)
{
    NV_STATUS  status  = NV_OK;
#if RMCFG_MODULE_ENABLED(REFCNT)
    POBJREFCNT pHwpmStateSetupRefcnt = NULL;
    status = objCreate(&pHwpmStateSetupRefcnt, pHwpm, OBJREFCNT,
                staticCast(pHwpm, Dynamic), 0, &_hwpmProfilerHwpmSetupStateChange, NULL);
    if (status != NV_OK)
    {
        return status;
    }

    pHwpm->pHwpmStateSetupRefcnt = pHwpmStateSetupRefcnt;
#endif

    return status;
}

static NV_STATUS
_hwpmResetHwpmEngine(POBJGPU pGpu, POBJHWPM pHwpm)
{
    POBJTMR    pTmr      = GPU_GET_TIMER(pGpu);
    POBJMC     pMc       = GPU_GET_MC(pGpu);
    Lpwr      *pLpwr     = GPU_GET_LPWR(pGpu);
    Cg        *pCg       = LPWR_GET_CG_IFF(pLpwr);
    POBJREFCNT pSlcgRefcnt  = NULL;
    POBJREFCNT pFlcgRefcnt  = NULL;
    MC_ENGINE_BITVECTOR engines;
    NvU32      deviceBase;
    NV_STATUS  status;

    if (pHwpm == NULL)
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    NV_ASSERT_OR_RETURN(pMc != NULL, NV_ERR_NOT_SUPPORTED);

    bitVectorClrAll(&engines);
    bitVectorSet(&engines, MC_ENGINE_IDX_PERFMON);

    mcWriteEngineMaskState_HAL(pGpu, pMc, &engines, NV_FALSE);
    tmrDelay(pTmr, 1000);
    mcWriteEngineMaskState_HAL(pGpu, pMc, &engines, NV_TRUE);
    tmrDelay(pTmr, 1000);

    /*
     * Resetting HWPM would set SLCG and FLCG settings to prod,
     * This state change is bypass the ref count, sync up the SLCG and FLCG state explictly now.
     */
    status = hwpmGetDeviceBaseAddress_HAL(pGpu, pHwpm, &deviceBase);
    NV_ASSERT_OR_RETURN(((status == NV_OK) || (status == NV_ERR_NOT_SUPPORTED)),
                            status);

    if (status == NV_OK)
    {
        gpuLoadSlcgProdValues_HAL(pGpu, deviceBase);

        pSlcgRefcnt  = pHwpm->powerFeatureRefcnts.slcg;
        if ((pSlcgRefcnt != NULL) && (pSlcgRefcnt->count > 0))
        {
            if (pSlcgRefcnt->state == REFCNT_STATE_DISABLED)
            {
                gpuForceEngSlcgPowerFeatureState_HAL(pGpu, deviceBase, NV_RM_POWER_FEATURE_OFF);
            }
            else
            {
                gpuForceEngSlcgPowerFeatureState_HAL(pGpu, deviceBase, NV_RM_POWER_FEATURE_ON);
            }
        }
    }

    pFlcgRefcnt = pHwpm->powerFeatureRefcnts.hwpmFlcg;
    if ((pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_FLCG_SUPPORTED_BY_DEFAULT)) &&
        (pCg != NULL))
    {
        if ((pFlcgRefcnt != NULL) && (pFlcgRefcnt->count > 0))
        {
            if (pFlcgRefcnt->state == REFCNT_STATE_DISABLED)
            {
                cgPerfmonFlcgDisable(pGpu, pCg);
            }
            else
            {
                cgPerfmonFlcgEnable(pGpu, pCg);
            }
        }
    }

    return NV_OK;
}

#if RMCFG_MODULE_ENABLED(REFCNT)
static NV_STATUS
_hwpmProfilerHwpmSetupStateChange
(
    POBJREFCNT   pRefcnt,
    Dynamic     *pDynamic,
    REFCNT_STATE oldState,
    REFCNT_STATE newState
)
{
    NV_STATUS status        = NV_OK;
    POBJHWPM  pHwpm         = dynamicCast(pDynamic, OBJHWPM);
    POBJGPU   pGpu          = NULL;
    NvBool    hwpmEnable = (newState == REFCNT_STATE_ENABLED);
    NvBool    hsStreamingMode;

    if (pRefcnt == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    if (pHwpm == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    pGpu = HWPM_GET_GPU(pHwpm);
    if (pGpu == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    // HWPM reset shouldn't be allowed if multiple simultaneous profiler feature is supported.
    if (!pHwpm->getProperty(pHwpm,  PDB_PROP_HWPM_SIMULTANEOUS_MULTIPLE_PROFILER_SUPPORTED))
    {
        // Reset HWPM and recover the SLCG state
        status = _hwpmResetHwpmEngine(pGpu, pHwpm);
        if ((status != NV_OK) && (status != NV_ERR_NOT_SUPPORTED))
        {
             goto _hwpmProfilerHwpmSetupStateChange_EXIT;
        }
        // ignore the NV_ERR_NOT_SUPPORTED, overwrite status
        status = NV_OK;
    }

    /*
     * Disable PMA legacy mode if HWPM is enabled, and re-enable PMA legacy mode
     * if HWPM is disabled.
     */
    hwpmDisablePmaLegacyMode_HAL(pGpu, pHwpm, hwpmEnable);

    // Reset HS streaming mode to the h/w default.
    hsStreamingMode = pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_HS_MODE_ENABLED_BY_DEFAULT);
    hwpmEnableHighSpeedStreaming_HAL(pGpu, pHwpm, hsStreamingMode);

_hwpmProfilerHwpmSetupStateChange_EXIT:
    NV_PRINTF(LEVEL_INFO, "oldState:%u, newState:%u, status: 0x%08x\n",
        oldState, newState, status);
    return status;
}
#endif // RMCFG_MODULE_ENABLED(REFCNT)

/*!
 * @brief Creates the refcount object for HWPM IB bind
 * for a given PMA Channel ID
 */
static NV_STATUS
_hwpmProfilerHwpmIbBindRefcntInit
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvU32    pmaChIdx
)
{
    NV_STATUS  status  = NV_OK;
#if RMCFG_MODULE_ENABLED(REFCNT)
    POBJREFCNT pHwpmIbBindRefcnt = NULL;
    status = objCreate(&pHwpmIbBindRefcnt, pHwpm, OBJREFCNT,
                staticCast(pHwpm, Dynamic), pmaChIdx, &_hwpmProfilerHwpmIbBindStateChange, NULL);
    if (status != NV_OK)
    {
        return status;
    }

    pHwpm->streamoutState[pmaChIdx].pHwpmIbBindRefcnt = pHwpmIbBindRefcnt;
#endif

    return status;
}

#if RMCFG_MODULE_ENABLED(REFCNT)
static NV_STATUS
_hwpmProfilerHwpmIbBindStateChange
(
    POBJREFCNT   pRefcnt,
    Dynamic     *pDynamic,
    REFCNT_STATE oldState,
    REFCNT_STATE newState
)
{
    NV_STATUS status        = NV_OK;
    POBJHWPM  pHwpm         = dynamicCast(pDynamic, OBJHWPM);
    POBJGPU   pGpu          = NULL;
    NvBool    bBindHwpmIb =  NV_FALSE;
    NvU32     pmaChIdx       = INVALID_PMA_CHANNEL_IDX;

    if (pRefcnt == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    if (pHwpm == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    pGpu = HWPM_GET_GPU(pHwpm);
    if (pGpu == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    bBindHwpmIb = (newState == REFCNT_STATE_ENABLED);
    pmaChIdx = pRefcnt->tag;

    if (bBindHwpmIb)
    {
        if (pHwpm->streamoutState[pmaChIdx].hwpmIbBindState)
        {
            return NV_ERR_STATE_IN_USE;
        }

        status = hwpmPmaInstBlkBind_HAL(pGpu, pHwpm, pmaChIdx);
        if (status != NV_OK)
        {
            NV_PRINTF(LEVEL_ERROR,"Failed to bind PMA Instance Block for channel ID 0x%x. Error 0x%x\n", pmaChIdx, status);
            return status;
        }
        pHwpm->streamoutState[pmaChIdx].hwpmIbBindState = NV_TRUE;
    }
    else
    {
        if (!pHwpm->streamoutState[pmaChIdx].hwpmIbBindState)
        {
            return NV_ERR_INVALID_STATE;
        }

        pHwpm->streamoutState[pmaChIdx].hwpmIbBindState = NV_FALSE;
    }

    return status;
}
#endif // RMCFG_MODULE_ENABLED(REFCNT)

/*!
 * @brief State init functionality to be run in physical (GSP) RM.
 *
 * Temporary until open source split of OBJHWPM is completed.
 */
static NV_STATUS
_physicalHwpmStateInitUnlocked
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm
)
{
    NV_STATUS  status;

    status = _hwpmProfilerPowerFeatureRefcntInit(pGpu, pHwpm);
    if (status != NV_OK)
    {
        goto _physicalHwpmStateInitUnlocked_EXIT;
    }

    status = _hwpmProfilerHwpmStateSetupRefcntInit(pGpu, pHwpm);
    if (status != NV_OK)
    {
        goto _physicalHwpmStateInitUnlocked_EXIT;
    }

    pHwpm->pReservMgr = NULL;
    status = objCreate(&pHwpm->pReservMgr, pHwpm, OBJPMRESERVMGR);
    if (status != NV_OK)
    {
        goto _physicalHwpmStateInitUnlocked_EXIT;
    }

    status = pmReservMgrInit(pHwpm->pReservMgr, pGpu, pHwpm);
    if (status != NV_OK)
    {
        goto _physicalHwpmStateInitUnlocked_EXIT;
    }

_physicalHwpmStateInitUnlocked_EXIT:
    // clean up will be handled by caller if there's an error
    return status;
}

/*!
 * @brief State destroy functionality to be run in physical (GSP) RM.
 *
 * Temporary until open source split of OBJHWPM is completed.
 */
static void
_physicalHwpmStateDestroy
(
    POBJGPU pGpu,
    POBJHWPM pHwpm
)
{
    objDelete(pHwpm->powerFeatureRefcnts.elcg);
    pHwpm->powerFeatureRefcnts.elcg = NULL;

    objDelete(pHwpm->powerFeatureRefcnts.blcg);
    pHwpm->powerFeatureRefcnts.blcg = NULL;

    objDelete(pHwpm->powerFeatureRefcnts.slcg);
    pHwpm->powerFeatureRefcnts.slcg = NULL;

    objDelete(pHwpm->powerFeatureRefcnts.elpg);
    pHwpm->powerFeatureRefcnts.elpg = NULL;

    objDelete(pHwpm->powerFeatureRefcnts.idleSlowdown);
    pHwpm->powerFeatureRefcnts.idleSlowdown = NULL;

    objDelete(pHwpm->powerFeatureRefcnts.vat);
    pHwpm->powerFeatureRefcnts.vat = NULL;

    objDelete(pHwpm->pHwpmStateSetupRefcnt);
    pHwpm->pHwpmStateSetupRefcnt = NULL;

    objDelete(pHwpm->powerFeatureRefcnts.hwpmFlcg);
    pHwpm->powerFeatureRefcnts.hwpmFlcg = NULL;

    if (pHwpm->pReservMgr != NULL)
    {
        pmReservMgrDestroy(pHwpm->pReservMgr, pGpu, pHwpm);
        objDelete(pHwpm->pReservMgr);
        pHwpm->pReservMgr = NULL;
    }
}

/*!
 * @brief Initializes the profiler-specific state of OBJHWPM.
 *
 * Since this is initialization of client-level structures that won't be
 * touched yet, we can execute without the GPU locks.
 *
 * @param[in] pGpu  - OBJGPU pointer
 * @param[in] pHwpm - OBJHWPM pointer
 *
 * @returns NV_OK if the profiler-specific state is successfully initialized
 *          Other errors from _hwpmProfilerPowerFeatureRefcntInit()
 */
NV_STATUS
hwpmStateInitUnlocked_IMPL
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm
)
{
    NV_STATUS  status;
    NvU32      data32;
    NvU32      pmaChIdx;

    // Except full SRIOV, physical HWPM init and VA space creation is not required on vGPU guest.
    // These operations will happen on vGPU host
    if (IS_VIRTUAL(pGpu) && !IS_SRIOV_FULL_GUEST(pGpu))
    {
        status = hwpmGetMaxPmaChannels_HAL(pGpu, pHwpm, &pHwpm->maxPmaChannels);
        goto hwpmStateInitUnlocked_EXIT;
    }

    pHwpm->vaSpaceBase = PERF_VASPACE_BASE;

    // Override base so that the limit hits the highest 57b address
    if (osReadRegistryDword(pGpu, NV_REG_STR_RM_PMA_VAS_USE_57B_BASE, &data32) == NV_OK)
    {
        if (data32)
        {
            pHwpm->vaSpaceBase = (1ULL << 57) - PERF_VASPACE_SIZE + PERF_VASPACE_BASE;
        }
    }
    pHwpm->vaSpaceSize = PERF_VASPACE_SIZE - PERF_VASPACE_BASE;

    hwpmInitProfilerRegkeyOverrides(pGpu, pHwpm);

    portMemSet(&pHwpm->powerFeatureRefcnts, 0,
             sizeof(pHwpm->powerFeatureRefcnts));

    if (!IS_VIRTUAL(pGpu))
    {
        status = _physicalHwpmStateInitUnlocked(pGpu, pHwpm);
        if (status != NV_OK)
        {
            goto hwpmStateInitUnlocked_EXIT;
        }
    }

    status = hwpmGetMaxPmaChannels_HAL(pGpu, pHwpm, &pHwpm->maxPmaChannels);
    if (status != NV_OK)
    {
         goto hwpmStateInitUnlocked_EXIT;
    }

    pHwpm->streamoutState = portMemAllocNonPaged(
        sizeof(HWPM_STREAMOUT_STATE) * pHwpm->maxPmaChannels);
    if (pHwpm->streamoutState == NULL)
    {
        status = NV_ERR_NO_MEMORY;
        goto hwpmStateInitUnlocked_EXIT;
    }

    portMemSet(pHwpm->streamoutState, 0, (sizeof(HWPM_STREAMOUT_STATE) * pHwpm->maxPmaChannels));

    for (pmaChIdx = 0; pmaChIdx < pHwpm->maxPmaChannels; pmaChIdx++)
    {
        status = _hwpmProfilerPmaVaSpaceRefcntInit(pGpu, pHwpm, pmaChIdx);
        if (status != NV_OK)
        {
            NV_PRINTF(LEVEL_ERROR, "Initialization of VaSpace Refcnt objects failed!\n");
            goto hwpmStateInitUnlocked_EXIT;
        }

        status = _hwpmProfilerHwpmIbBindRefcntInit(pGpu, pHwpm, pmaChIdx);
        if (status != NV_OK)
        {
            NV_PRINTF(LEVEL_ERROR, "Initialization of IB bind Refcnt objects failed!\n");
            goto hwpmStateInitUnlocked_EXIT;
        }
    }

hwpmStateInitUnlocked_EXIT:
    if (status != NV_OK)
    {
        hwpmStateDestroy(pGpu, pHwpm);
    }
    return status;
}

/*!
 * @brief STATE_LOAD for HWPM engine.
 *
 * @param[in] pGpu  OBJGPU pointer
 * @param[in] pHwpm OBJHWPM pointer
 * @param[in] flags State transition flags
 *
 * @return 'NV_OK' if state-load was successful.
 */
NV_STATUS
hwpmStateLoad_IMPL
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvU32    flags
)
{
    Lpwr      *pLpwr = GPU_GET_LPWR(pGpu);
    Cg        *pCg   = LPWR_GET_CG_IFF(pLpwr);
    NV_STATUS  status;
    NvU32      deviceBase;

    status = hwpmGetDeviceBaseAddress_HAL(pGpu, pHwpm, &deviceBase);
    NV_ASSERT_OR_RETURN(((status == NV_OK) || (status == NV_ERR_NOT_SUPPORTED)),
                            status);
    if (status == NV_OK)
    {
        // Enable SLCG
        gpuLoadSlcgProdValues_HAL(pGpu, deviceBase);

        // Enable the FLCG if the given GPU Arch supports it.
        if ((pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_FLCG_SUPPORTED_BY_DEFAULT)) &&
            (pCg != NULL))
        {
            cgPerfmonFlcgEnable(pGpu, pCg);
        }
    }

    return status;
}

void
hwpmStateDestroy_IMPL
(
    POBJGPU pGpu,
    POBJHWPM pHwpm
)
{
    NvU32 pmaChIdx;

    if (!IS_VIRTUAL(pGpu))
    {
        _physicalHwpmStateDestroy(pGpu, pHwpm);
    }

    if (pHwpm->streamoutState != NULL)
    {
        for (pmaChIdx = 0; pmaChIdx < pHwpm->maxPmaChannels; pmaChIdx++)
        {
            objDelete(pHwpm->streamoutState[pmaChIdx].pPmaVasRefcnt);
            pHwpm->streamoutState[pmaChIdx].pPmaVasRefcnt = NULL;

            objDelete(pHwpm->streamoutState[pmaChIdx].pHwpmIbBindRefcnt);
            pHwpm->streamoutState[pmaChIdx].pHwpmIbBindRefcnt = NULL;
        }
        portMemFree(pHwpm->streamoutState);
        pHwpm->streamoutState = NULL;
    }
}

void
hwpmDestruct_IMPL(POBJHWPM pHwpm)
{
}

/*!
 * @brief Extract a single clock-gating operation from the control operation
 *        mask.
 *
 * @param[in]     currentMask     - Mask of the profiler's current requests
 * @param[in,out] pOpMask         - Mask of clock-gating operations to perform;
 *                                  upon return, the extracted operation will
 *                                  be removed from this mask, or this mask
 *                                  will be zeroed out if no operation is found
 * @param[out]    pCgType         - Clock-gating power feature type that the
 *                                  operation should apply to
 * @param[out]    pOp             - Operation to perform; will be one of
 *                                  NV90CC_CTRL_PROFILER_CG_CONTROL_DISABLE,
 *                                  NV90CC_CTRL_PROFILER_CG_CONTROL_ENABLE,
 *                                  NV90CC_CTRL_PROFILER_CG_CONTROL_RELEASE,
 *                                  or HWPM_PROFILER_INVALID_CG_OPERATION
 * @param[out]    pEngTag         - Identifier of the engine that the clock-
 *                                  gating policy change should apply to
 * @param[out]    pRollbackOp     - Operation to perform if this operation
 *                                  needs to be undone
 * @param[out]    pCurrentRequest - Profiler's current request for the clock-
 *                                  gating power feature; will be one of:
 *                                  NV90CC_CTRL_PROFILER_CG_CONTROL_IGNORE,
 *                                  NV90CC_CTRL_PROFILER_CG_CONTROL_DISABLE, or
 *                                  NV90CC_CTRL_PROFILER_CG_CONTROL_ENABLE
 * @param[out]    pNewRequest     - Request that should be recorded if the
 *                                  operation is successful; will be one of:
 *                                  NV90CC_CTRL_PROFILER_CG_CONTROL_IGNORE,
 *                                  NV90CC_CTRL_PROFILER_CG_CONTROL_DISABLE, or
 *                                  NV90CC_CTRL_PROFILER_CG_CONTROL_ENABLE
 *
 * @returns NV_OK if a clock-gating operation is successfully extracted
 *          NV_ERR_INVALID_ARGUMENT if no clock-gating operation is found in
 *              the pOpMask parameter
 */
static NV_INLINE NV_STATUS
_hwpmProfilerGetNextClockGatingOperation
(
    NvU32 currentMask,
    NvU32 *pOpMask,
    POWER_FEATURE_TYPE *pCgType,
    NvU32 *pOp,
    NvU32 *pEngTag,
    NvU32 *pRollbackOp,
    NvU32 *pCurrentRequest,
    NvU32 *pNewRequest
)
{
    NV_STATUS status = NV_OK;

#define HWPM_PROFILER_POWER_FEATURE_REQUESTED(powerFeature)                  \
    !FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _##powerFeature,     \
                  _IGNORE, *pOpMask)

#define HWPM_PROFILER_LOAD_CG_OPERATION(powerFeature, eng)                   \
do                                                                           \
{                                                                            \
        *pCgType         = POWER_FEATURE_TYPE_##powerFeature;                \
        *pEngTag         = ENG_##eng;                                        \
        *pOp             = DRF_VAL(90CC, _CTRL_PROFILER_CG_CONTROL_MASK,     \
                                   _##powerFeature, *pOpMask);               \
        *pOpMask = FLD_SET_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK,         \
                               _##powerFeature, _IGNORE, *pOpMask);          \
        *pCurrentRequest = DRF_VAL(90CC, _CTRL_PROFILER_CG_CONTROL_MASK,     \
                                   _##powerFeature, currentMask);            \
        *pRollbackOp     =                                                   \
            (*pCurrentRequest == NV90CC_CTRL_PROFILER_CG_CONTROL_IGNORE) ?   \
                DRF_DEF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK,                \
                        _##powerFeature, _RELEASE) :                         \
                DRF_NUM(90CC, _CTRL_PROFILER_CG_CONTROL_MASK,                \
                        _##powerFeature, *pCurrentRequest);                  \
        *pNewRequest     =                                                   \
            (*pOp != NV90CC_CTRL_PROFILER_CG_CONTROL_RELEASE) ? (*pOp) :     \
                NV90CC_CTRL_PROFILER_CG_CONTROL_IGNORE;                      \
}                                                                            \
while (0)

    if (HWPM_PROFILER_POWER_FEATURE_REQUESTED(ELCG))
        HWPM_PROFILER_LOAD_CG_OPERATION(ELCG, GR(0));
    else if (HWPM_PROFILER_POWER_FEATURE_REQUESTED(BLCG))
        HWPM_PROFILER_LOAD_CG_OPERATION(BLCG, GR(0));
    else if (HWPM_PROFILER_POWER_FEATURE_REQUESTED(SLCG))
        HWPM_PROFILER_LOAD_CG_OPERATION(SLCG, PERF);
    else if (HWPM_PROFILER_POWER_FEATURE_REQUESTED(ELPG))
        HWPM_PROFILER_LOAD_CG_OPERATION(ELPG, GR(0));
    else if (HWPM_PROFILER_POWER_FEATURE_REQUESTED(IDLE_SLOWDOWN))
        HWPM_PROFILER_LOAD_CG_OPERATION(IDLE_SLOWDOWN, INVALID);
    else if (HWPM_PROFILER_POWER_FEATURE_REQUESTED(VAT))
        HWPM_PROFILER_LOAD_CG_OPERATION(VAT, INVALID);
    else
    {
        //
        // There is no recognized clock-gating operation to be extracted.
        // Clear out the op mask to ensure that we don't try to keep looking.
        //
        *pOp     = HWPM_PROFILER_INVALID_CG_OPERATION;
        *pOpMask = 0;
        status   = NV_ERR_INVALID_ARGUMENT;
    }

#undef HWPM_PROFILER_LOAD_CG_OPERATION
#undef HWPM_PROFILER_POWER_FEATURE_REQUESTED

    return status;
}

/*!
 * @brief Verify the requested clock-gating operation is valid for the profiler
 *        and convert it to a target power feature state.
 *
 * @param[in]  op           - Requested clock-gating operation
 * @param[in]  current      - Profiler's current clock-gating request for the
 *                            power feature in question
 * @param[out] pTargetState - Power feature state to apply to perform the
 *                            requested clock-gating operation
 *
 * @returns NV_OK if the operation is allowed and could be converted to a
 *              target power feature state
 *          NV_ERR_INVALID_REQUEST if the operation is not allowed because it
 *              cannot follow the profiler's current clock-gating request
 *          NV_ERR_INVALID_ARGUMENT if the operation is not recognized
 */
static NV_INLINE NV_STATUS
_hwpmProfilerValidateClockGatingOperation
(
    NvU32 op,
    NvU32 current,
    NvU32 *pTargetState
)
{
    if ((op != NV90CC_CTRL_PROFILER_CG_CONTROL_RELEASE) &&
        (current != NV90CC_CTRL_PROFILER_CG_CONTROL_IGNORE))
    {
        //
        // Profilers need to release existing requests before
        // requesting another one.
        //
        return NV_ERR_INVALID_REQUEST;
    }

    switch (op)
    {
        case NV90CC_CTRL_PROFILER_CG_CONTROL_DISABLE:
            *pTargetState = REFCNT_STATE_DISABLED;
            break;
        case NV90CC_CTRL_PROFILER_CG_CONTROL_ENABLE:
            *pTargetState = REFCNT_STATE_ENABLED;
            break;
        case NV90CC_CTRL_PROFILER_CG_CONTROL_RELEASE:
            *pTargetState = REFCNT_STATE_DEFAULT;
            break;
        default:
            return NV_ERR_INVALID_ARGUMENT;
    }

    return NV_OK;
}

/*!
 * @brief Verify the requested clock-gating operation is valid for the profiler
 *        and convert it to a target power feature state.
 *
 * The return value is a function of the input status parameter, where
 * NOT_SUPPORTED error codes are thrown out after setting the per-operation
 * status mask appropriately.
 *
 * @param[in]  cgType           - Clock-gating power feature type that the
 *                                operation applied to
 * @param[in]  status           - Status of the clock-gating operation
 * @param[in]  newRequest       - Request that should be recorded if the
 *                                operation was successful
 * @param[out] pCurrentRequests - Pointer to the profiler's current clock-
 *                                gating request mask, will be updated with
 *                                the newRequest parameter if necessary
 * @param[out] pOpStatusMask    - Pointer to the mask of status codes for each
 *                                each clock-gating control operation; will be
 *                                updated with an appropriate value based on
 *                                the status parameter
 *
 * @returns NV_OK if the operation is either successful or the operation is
 *              not supported on the hardware
 *          NV_ERR_INVALID_STATE if an invalid clock-gating power feature is
 *              encountered
 *          Other return values based on the input status parameter
 */
static NV_INLINE NV_STATUS
_hwpmProfilerSetClockGatingOperationStatus
(
    POWER_FEATURE_TYPE cgType,
    NV_STATUS status,
    NvU32 newRequest,
    NvU32 *pCurrentRequests,
    NvU32 *pOpStatusMask
)
{
    NV_STATUS retStatus = status;
    NvU32 requestStatus = 0;

    switch (status)
    {
        case NV_OK:
            requestStatus = NV90CC_CTRL_PROFILER_CG_CONTROL_REQUEST_FULFILLED;
            break;

        case NV_ERR_STATE_IN_USE:
            requestStatus = NV90CC_CTRL_PROFILER_CG_CONTROL_REQUEST_REJECTED;
            break;

        case NV_ERR_NOT_SUPPORTED:
            requestStatus = NV90CC_CTRL_PROFILER_CG_CONTROL_REQUEST_NOT_SUPPORTED;

            //
            // If the request isn't supported, we will indicate it as
            // such but it will not cause a failure
            //
            retStatus = NV_OK;
            break;

        case NV_ERR_INVALID_ARGUMENT:
        default:
            requestStatus = NV90CC_CTRL_PROFILER_CG_CONTROL_REQUEST_FAILED;
            break;
    }

#define HWPM_PROFILER_SET_REQUEST_AND_STATUS_MASKS(powerFeature)             \
do                                                                           \
{                                                                            \
    if (status == NV_OK)                                                     \
    {                                                                        \
        *pCurrentRequests = FLD_SET_DRF_NUM(90CC,                            \
            _CTRL_PROFILER_CG_CONTROL_MASK, _##powerFeature, newRequest,     \
            (*pCurrentRequests));                                            \
    }                                                                        \
                                                                             \
    if (pOpStatusMask)                                                       \
    {                                                                        \
        *pOpStatusMask = FLD_SET_DRF_NUM(90CC,                               \
            _CTRL_PROFILER_CG_CONTROL_MASK, _##powerFeature, requestStatus,  \
            (*pOpStatusMask));                                               \
    }                                                                        \
}                                                                            \
while (0)

    switch (cgType)
    {
        case POWER_FEATURE_TYPE_ELCG:
            HWPM_PROFILER_SET_REQUEST_AND_STATUS_MASKS(ELCG);
            break;
        case POWER_FEATURE_TYPE_BLCG:
            HWPM_PROFILER_SET_REQUEST_AND_STATUS_MASKS(BLCG);
            break;
        case POWER_FEATURE_TYPE_SLCG:
            HWPM_PROFILER_SET_REQUEST_AND_STATUS_MASKS(SLCG);
            break;
        case POWER_FEATURE_TYPE_ELPG:
            HWPM_PROFILER_SET_REQUEST_AND_STATUS_MASKS(ELPG);
            break;
        case POWER_FEATURE_TYPE_IDLE_PSTATE_CLOCK_SLOWDOWN:
            HWPM_PROFILER_SET_REQUEST_AND_STATUS_MASKS(IDLE_SLOWDOWN);
            break;
        case POWER_FEATURE_TYPE_VAT:
            HWPM_PROFILER_SET_REQUEST_AND_STATUS_MASKS(VAT);
            break;
        default:
            NV_ASSERT(0);
            retStatus = NV_ERR_INVALID_STATE;
            break;
    }

#undef HWPM_PROFILER_SET_REQUEST_AND_STATUS_MASKS

    return retStatus;
}

/*!
 * @brief Attempt to change the clock-gating policy on behalf of a profiler.
 *
 * @param[in]     pGpu             - OBJGPU pointer
 * @param[in]     pHwpm            - OBJHWPM pointer
 * @param[in]     profilerId       - Unique identifier for the requesting
 *                                   profiler
 * @param[in]     controlOps       - Mask of clock-gating control operations;
 *                                   see sdk/nvidia/inc/ctrl/ctrl90cc.h for
 *                                   a description of valid fields and values
 * @param[in,out] pCurrentRequests - Pointer to the mask of the profiler's
 *                                   existing clock-gating control requests
 * @param[out]    pOpStatusMask    - Pointer to the mask of status codes for
 *                                   each clock-gating control operation; see
 *                                   sdk/nvidia/inc/ctrl/ctrl90cc.h for a
 *                                   description of valid fields and values
 *
 * @returns NV_OK if the clock-gating policy operations specified by the
 *              controlOps parameter are successful
 *          NV_ERR_INVALID_POINTER if the pCurrentRequests parameter is NULL
 *          NV_ERR_INVALID_ARGUMENT if the input controlOps is malformed
 *          NV_ERR_STATE_IN_USE if one of the requested clock-gating features
 *              is forced off by the registry but the profiler wants it enabled
 *          Other errors from _hwpmProfilerGetNextClockGatingOperation(),
 *              _hwpmProfilerValidateClockGatingOperation(),
 *              _hwpmProfilerSetClockGatingOperationStatus(),
 *              refcntRequestReference(), and refcntReleaseReferences()
 *
 */
NV_STATUS
hwpmProfilerChangeClockGating_IMPL
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NvU64 profilerId,
    NvU32 controlOps,
    NvU32 *pCurrentRequests,
    NvU32 *pOpStatusMask
)
{
    NV_STATUS status          = NV_OK;
    NV_STATUS retStatus       = NV_OK;
    POBJREFCNT pRefcnt        = NULL;
    NvU32 opsToExecute        = controlOps;
    NvU32 rollbackOps         = 0;
    NvU32 rollback            = 0;
    NvU32 op                  = 0;
    NvU32 currentRequest      = 0;
    NvU32 newRequest          = 0;
    NvU32 powerFeatureValue   = 0;
    NvU32 engTag              = 0;
    POWER_FEATURE_TYPE cgType = 0;
    NvBool bRollbackNeeded    = NV_FALSE;
    NvBool bRollbackExecuted  = NV_FALSE;
    NvBool bFailRemainingOps  = NV_FALSE;

    if (!pCurrentRequests)
    {
        return NV_ERR_INVALID_POINTER;
    }

    // Make sure we only consider known fields
    opsToExecute &= NV90CC_CTRL_PROFILER_CG_CONTROL_MASK_ALL;

    //
    // In the first pass, attempt to set all clock-gating policy as requested.
    // If any fail, do a second pass to rollback the operations already
    // performed. The rollback operation is to set it back to whatever the
    // setting is in the input current control mask.
    //
    do
    {
        bRollbackExecuted = bRollbackNeeded;
        while (opsToExecute)
        {
            status = _hwpmProfilerGetNextClockGatingOperation(
                *pCurrentRequests, &opsToExecute, &cgType, &op, &engTag,
                &rollback, &currentRequest, &newRequest);
            if (status != NV_OK)
            {
                goto op_finish;
            }

            if (bFailRemainingOps)
            {
                status = NV_ERR_GENERIC;
                goto op_finish;
            }

            if ((op != NV90CC_CTRL_PROFILER_CG_CONTROL_IGNORE) &&
                (op != currentRequest))
            {
                //
                // Handle the special case where we do nothing when
                // releasing without an existing request.
                //
                if ((NV90CC_CTRL_PROFILER_CG_CONTROL_RELEASE == op) &&
                    (NV90CC_CTRL_PROFILER_CG_CONTROL_IGNORE == currentRequest))
                {
                    goto op_finish;
                }

                //
                // Verify the operation and convert it to a target power
                // feature value.
                //
                status = _hwpmProfilerValidateClockGatingOperation(op,
                    currentRequest, &powerFeatureValue);
                if (status != NV_OK)
                {
                    goto op_finish;
                }

                //
                // If the the power feature has been forced off by the
                // registry, we must reject enable requests.
                //
                if ((NV_RM_POWER_FEATURE_OFF ==
                        gpuPowerFeatureState(pGpu, cgType, engTag)) &&
                    (powerFeatureValue == REFCNT_STATE_ENABLED))
                {
                    status = NV_ERR_STATE_IN_USE;
                    goto op_finish;
                }

                // Do the actual operation now
#define HWPM_PROFILER_GET_POWER_FEATURE_REFCNT(member)                       \
            pHwpm->powerFeatureRefcnts.member

                switch (cgType)
                {
                    case POWER_FEATURE_TYPE_ELCG:
                    {
                        pRefcnt = HWPM_PROFILER_GET_POWER_FEATURE_REFCNT(
                            elcg);
                        break;
                    }
                    case POWER_FEATURE_TYPE_BLCG:
                    {
                        pRefcnt = HWPM_PROFILER_GET_POWER_FEATURE_REFCNT(
                            blcg);
                        break;
                    }
                    case POWER_FEATURE_TYPE_SLCG:
                    {
                        pRefcnt = HWPM_PROFILER_GET_POWER_FEATURE_REFCNT(
                            slcg);
                        break;
                    }
                    case POWER_FEATURE_TYPE_ELPG:
                    {
                        pRefcnt = HWPM_PROFILER_GET_POWER_FEATURE_REFCNT(
                            elpg);
                        break;
                    }
                    case POWER_FEATURE_TYPE_IDLE_SLOWDOWN:
                    {
                        pRefcnt = HWPM_PROFILER_GET_POWER_FEATURE_REFCNT(
                            idleSlowdown);
                        break;
                    }
                    case POWER_FEATURE_TYPE_VAT:
                    {
                        pRefcnt = HWPM_PROFILER_GET_POWER_FEATURE_REFCNT(vat);
                        break;
                    }
                    default:
                    {
                        NV_ASSERT(0);
                        status = NV_ERR_INVALID_ARGUMENT;
                        goto op_finish;
                    }
                }
#undef HWPM_PROFILER_GET_POWER_FEATURE_REFCNT

                if (pRefcnt == NULL)
                {
                    NV_ASSERT(0);
                    status = NV_ERR_INVALID_STATE;
                    goto op_finish;
                }

                if (powerFeatureValue == REFCNT_STATE_DEFAULT)
                {
                    status = refcntReleaseReferences(pRefcnt,
                                 profilerId, NV_TRUE);
                }
                else
                {
                    status = refcntRequestReference(pRefcnt,
                                 profilerId, powerFeatureValue, NV_FALSE);
                }
            }

op_finish:
            // Only attempt to set the status if this was a valid operation
            if (op != HWPM_PROFILER_INVALID_CG_OPERATION)
            {
                status = _hwpmProfilerSetClockGatingOperationStatus(cgType,
                    status, newRequest, pCurrentRequests,
                    (bRollbackExecuted ? NULL : pOpStatusMask));
            }

            if (!bRollbackExecuted)
            {
                if (status == NV_OK)
                {
                    rollbackOps |= rollback;
                }

                //
                // If the input arguments were bad, we don't attempt any
                // remaining operations.
                //
                bFailRemainingOps |= (status == NV_ERR_INVALID_ARGUMENT);
                bRollbackNeeded   |= (status != NV_OK);
                retStatus          = (retStatus == NV_OK) ? status : retStatus;
            }
            else if (status != NV_OK)
            {
                NV_PRINTF(LEVEL_ERROR,
                          "Rolling back power feature failed! (op = 0x%x, cgType = 0x%x, status = 0x%08x)\n",
                          op, cgType, status);
                DBG_BREAKPOINT();
            }
        }

        // Load the rollback operations in case a rollback is needed
        bFailRemainingOps = NV_FALSE;
        opsToExecute = rollbackOps;
    } while (bRollbackNeeded && !bRollbackExecuted);

    return retStatus;
}

/*!
 * @brief Attempt to reserve the Hardware Perfmon (HWPM) on behalf of the
 *        calling profiler object.
 *
 * If the profiler object was allocated as a child of a subdevice, this will
 * attempt to get an exclusive HWPM reservation on the subdevice. If the
 * profiler object was allocated as a child of a channel group or channel,
 * this will attempt to get an exclusive HWPM reservation only for the
 * hardware context of the parent object.
 *
 * @param[in] pProfiler
 *
 * @returns NV_OK if the reserving client owns the requested reservation
 *          NV_ERR_INVALID_STATE if the OBJHWPM state could not be loaded
 *          Other errors from CliGetProfilerInfo() and
 *              pmReservMgrAddReservation()
 */
NV_STATUS
profilerCtrlCmdProfilerReserveHwpm_IMPL
(
    Profiler *pProfiler
)
{
    NV_STATUS status;
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    POBJPMRESERVMGR pPmReservMgr = NULL;
    PM_RESERVATION_SCOPE scope;
    PM_RESERVATION_PARAMS params = {0};
    PM_RESERVATIONS *pReservations = NULL;
    NvHandle hClient = RES_GET_CLIENT_HANDLE(pProfiler);

    RMCFG_CLASS_ENABLED_OR_ASSERT_AND_BAIL(GF100_PROFILER);
    NV_ASSERT_OR_RETURN((pHwpm != NULL), NV_ERR_INVALID_STATE);

    pPmReservMgr = HWPM_GET_PMRESERVMGR(pGpu, pHwpm);
    NV_ASSERT_OR_RETURN((pPmReservMgr != NULL), NV_ERR_INVALID_STATE);

    NV_ASSERT_OR_RETURN((pProfiler->pContext != NULL), NV_ERR_INVALID_STATE);

    // We already have the reservation in this scope, exit early
    if (pProfiler->bHwpmReservation)
    {
        return NV_OK;
    }

    scope = (pProfiler->pContext->type == HWPM_CONTEXT_TYPE_GLOBAL) ?
                PM_RESERVATION_SCOPE_DEVICE : PM_RESERVATION_SCOPE_CONTEXT;

    params.hOwnerClient     = hClient;
    params.reservationScope = scope;
    params.resourceType     = PM_RESOURCE_TYPE_HWPM_LEGACY;
    params.reservationId    = pProfiler->pContext->id;

    status = pmReservMgrAddReservation(pPmReservMgr, pGpu, pHwpm, &params);
    if (status != NV_OK)
    {
        return status;
    }

    pReservations = &pPmReservMgr->pmReservations;
    // Load hwpm prod values at the first reservation.
    if (pReservations->pInstReservations[0].reservationInfo[PM_RESOURCE_TYPE_HWPM_LEGACY].count == 1)
    {
        hwpmLoadPmmProdValues_HAL(pGpu, pHwpm, hClient);
    }

    pProfiler->bHwpmReservation = NV_TRUE;

    return status;
}

/*!
 * @brief Release an existing Hardware Perfmon (HWPM) reservation on behalf of
 *        the calling profiler object.
 *
 * @param[in] pProfiler
 *
 * @returns NV_OK is the HWPM reservation was released
 *          NV_ERR_INVALID_REQUEST if the profiler object does not own the
 *              HWPM reservation
 *          NV_ERR_INVALID_STATE if the OBJHWPM state could not be loaded
 *          Other errors from CliGetProfilerInfo() and
 *              hwpmProfilerCtxReservationRemove()
 */
NV_STATUS
profilerCtrlCmdProfilerReleaseHwpm_IMPL
(
    Profiler *pProfiler
)
{
    NV_STATUS status;
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    POBJPMRESERVMGR pPmReservMgr = NULL;
    PM_RESERVATION_PARAMS params = {0};

    RMCFG_CLASS_ENABLED_OR_ASSERT_AND_BAIL(GF100_PROFILER);
    NV_ASSERT_OR_RETURN((pHwpm != NULL), NV_ERR_INVALID_STATE);

    pPmReservMgr = HWPM_GET_PMRESERVMGR(pGpu, pHwpm);
    NV_ASSERT_OR_RETURN((pPmReservMgr != NULL), NV_ERR_INVALID_STATE);

    NV_ASSERT_OR_RETURN((pProfiler->pContext != NULL), NV_ERR_INVALID_STATE);

    if (!pProfiler->bHwpmReservation)
    {
        return NV_ERR_INVALID_REQUEST;
    }

    params.resourceType = PM_RESOURCE_TYPE_HWPM_LEGACY;
    params.reservationId = pProfiler->pContext->id;

    status = pmReservMgrRemoveReservation(pPmReservMgr, pGpu, pHwpm, &params);

    pProfiler->bHwpmReservation = NV_FALSE;

    return status;
}

/*!
 * @brief Get information about existing Hardware Perfmon (HWPM) reservations.
 *
 * The information returned will depend on the parent object of the profiler
 * object. If the profiler object was allocated as a child of a subdevice, this
 * command will return information about all reservations (global or
 * per-context) associated with the GPU. If the profiler object was allocated
 * as a child of a channel group or channel, this will only return information
 * about the HWPM reservation (if any) on the parent object's hardware context.
 *
 * @param[in]     pProfiler
 * @param[in,out] pParams
 *
 * @returns NV_OK if the HWPM reservation info could be loaded, or there were
 *              no HWPM reservations at the applicable scope
 *          NV_ERR_INVALID_STATE if the OBJHWPM state could not be loaded or if
 *              the client claimed to hold a HWPM reservation does not exist
 *          Other errors from CliGetProfilerInfo() and
 *              hwpmGetProfilerCtxHwpmReservationOwner()
 */
NV_STATUS
profilerCtrlCmdProfilerGetHwpmReservationInfo_IMPL
(
    Profiler *pProfiler,
    NV90CC_CTRL_HWPM_GET_RESERVATION_INFO_PARAMS *pParams
)
{
    NV_STATUS status;
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    POBJPMRESERVMGR pPmReservMgr = NULL;
    PM_RESERVATION_PARAMS reservationParams = {0};
    NvU32 count = 0;
    PM_RESERVATION_SCOPE scope;

    RMCFG_CLASS_ENABLED_OR_ASSERT_AND_BAIL(GF100_PROFILER);
    NV_ASSERT_OR_RETURN((pHwpm != NULL), NV_ERR_INVALID_STATE);

    pPmReservMgr = HWPM_GET_PMRESERVMGR(pGpu, pHwpm);
    NV_ASSERT_OR_RETURN((pPmReservMgr != NULL), NV_ERR_INVALID_STATE);

    scope = (pProfiler->pContext->type == HWPM_CONTEXT_TYPE_GLOBAL) ?
            PM_RESERVATION_SCOPE_DEVICE : PM_RESERVATION_SCOPE_CONTEXT;
    //
    // In the case that there are existing per-context reservations but no
    // reservation for the context in question, these values will indicate
    // this to the client.
    //
    pParams->pid = 0;
    pParams->bGlobal = NV_FALSE;
    pParams->reservationCount = 0;


    // Check global reservation first
    reservationParams.resourceType = PM_RESOURCE_TYPE_HWPM_LEGACY;
    reservationParams.reservationId = pProfiler->pContext->id;
    reservationParams.reservationScope = scope;
    status = pmReservMgrGetReservationConflictInfo(pPmReservMgr, pGpu, pHwpm, &reservationParams);
    if (status != NV_OK)
    {
        return status;
    }
    count = reservationParams.count;
    scope = reservationParams.reservationScope;

    if (status == NV_OK && count > 0)
    {
        //
        // Translate the owner handle into the client PID - this may fail if
        // there are per-context reservations being held, but not for the
        // context that this profiler object would care about. The default
        // values for the pid and bGlobal fields will handle this case.
        //
        RmClient *pClient;
        NvHandle hOwnerClient;

        hOwnerClient = reservationParams.hOwnerClient;
        if (NV_OK == serverutilGetClientUnderLock(hOwnerClient, &pClient))
        {
            pParams->pid = pClient->ProcID;
            pParams->bGlobal = (scope == PM_RESERVATION_SCOPE_DEVICE);
            pParams->reservationCount = count;
        }
    }

    return NV_OK;
}

/*!
 * @brief Request a set of clock-gating controls on behalf of the calling
 *        profiler object.
 *
 * @param[in]     pProfiler
 * @param[in,out] pParams
 *
 * @returns NV_OK if the clock-gating control requests were fulfilled
 *          NV_ERR_INVALID_STATE if the OBJHWPM state could not be loaded
 *          NV_ERR_INVALID_ARGUMENT if a _RELEASE request is found for any
 *              of the supported clock-gating controls
 *          Other errors from CliGetProfilerInfo() and
 *              hwpmProfilerChangeClockGating()
 */
NV_STATUS
profilerCtrlCmdProfilerRequestCgControls_IMPL
(
    Profiler *pProfiler,
    NV90CC_CTRL_POWER_REQUEST_FEATURES_PARAMS *pParams
)
{
    NV_STATUS status      = NV_OK;
    NV_STATUS statusLoop;
    POBJGPU   pGpu        = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM  pHwpm       = GPU_GET_HWPM(pGpu);
    NvHandle  hClient     = RES_GET_CLIENT_HANDLE(pProfiler);
    NvHandle  hObject     = RES_GET_HANDLE(pProfiler);
    NvU64     requesterId = NV_REQUESTER_CLIENT_OBJECT(hClient, hObject);
    NvU32     statusMask  = 0;

    if (pHwpm == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    // Validate the control mask
    if (FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _ELCG, _RELEASE,
                     pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _BLCG, _RELEASE,
                     pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _SLCG, _RELEASE,
                     pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _ELPG, _RELEASE,
                     pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _IDLE_SLOWDOWN,
                     _RELEASE, pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _VAT, _RELEASE,
                     pParams->controlMask))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    // Stub this call on vGPU guests as power control features are disabled by default
    // TODO: Remove this when power management via VM is enabled for vGPU
    if (IS_VIRTUAL(pGpu))
    {
        status = NV_OK;

        // Status for all power features will be set to 0 in statusMask only if
        // NV90CC_CTRL_POWER_FEATURE_REQUEST_FULFILLED = 0.
        ct_assert(NV90CC_CTRL_POWER_FEATURE_REQUEST_FULFILLED == 0);
        pParams->statusMask = NV90CC_CTRL_POWER_FEATURE_REQUEST_FULFILLED;
        pParams->globalStatus = status;
        return status;
    }

    // Perform the requested operations
    pParams->statusMask = NV90CC_CTRL_POWER_FEATURE_REQUEST_FULFILLED;
    SLI_LOOP_START(SLI_LOOP_FLAGS_BC_ONLY)
    pHwpm = GPU_GET_HWPM(pGpu);
    if (pHwpm == NULL)
    {
        statusLoop = NV_ERR_INVALID_STATE;
    }
    else
    {
        statusLoop = hwpmProfilerChangeClockGating(pGpu, pHwpm,
                                                   requesterId, pParams->controlMask,
                                                   &pProfiler->clockGatingControlMask, // In/Out parameter
                                                   &statusMask);
    }
    // Update the global status if the previous call didn't fail
    if (status == NV_OK)
    {
        status = statusLoop;
        pParams->statusMask |= statusMask;
    }
    SLI_LOOP_END
    // Do not restore pHwpm as not used below.

    //
    // Save off the overall status code for the client and make sure that the
    // command still "succeeds" in most cases, so that the output parameters
    // still get copied out.
    //
    pParams->globalStatus = status;
    if (status != NV_ERR_INVALID_ARGUMENT)
    {
        status = NV_OK;
    }

    return status;
}

/*!
 * @brief Releases a set of clock-gating controls on behalf of the calling
 *        profiler object.
 *
 * @param[in] pProfiler
 * @param[in] pParams
 *
 * @returns NV_OK if the clock-gating control requests were fulfilled
 *          NV_ERR_INVALID_STATE if the OBJHWPM state could not be loaded
 *          NV_ERR_INVALID_ARGUMENT if an _ENABLE or _DISABLE request is found
 *              for any of the supported clock-gating controls
 *          Other errors from CliGetProfilerInfo() and
 *              hwpmProfilerChangeClockGating()
 */
NV_STATUS
profilerCtrlCmdProfilerReleaseCgControls_IMPL
(
    Profiler *pProfiler,
    NV90CC_CTRL_POWER_RELEASE_FEATURES_PARAMS *pParams
)
{
    NV_STATUS status = NV_OK;
    POBJGPU  pGpu    = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm   = GPU_GET_HWPM(pGpu);
    NvHandle hClient = RES_GET_CLIENT_HANDLE(pProfiler);
    NvHandle hObject = RES_GET_HANDLE(pProfiler);
    NvU64 profilerId = NV_REQUESTER_CLIENT_OBJECT(hClient, hObject);

    if (pHwpm == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    // Validate the control mask
    if (FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _ELCG, _DISABLE,
                     pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _ELCG, _ENABLE,
                     pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _BLCG, _DISABLE,
                     pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _BLCG, _ENABLE,
                     pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _SLCG, _DISABLE,
                     pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _SLCG, _ENABLE,
                     pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _ELPG, _DISABLE,
                     pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _ELPG, _ENABLE,
                     pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _IDLE_SLOWDOWN,
                     _DISABLE, pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _IDLE_SLOWDOWN,
                     _ENABLE, pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _VAT, _DISABLE,
                     pParams->controlMask) ||
        FLD_TEST_DRF(90CC, _CTRL_PROFILER_CG_CONTROL_MASK, _VAT, _ENABLE,
                     pParams->controlMask))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    if (!pParams->controlMask || !pProfiler->clockGatingControlMask)
    {
        // No operations required
        return NV_OK;
    }

    // Stub this call on vGPU guests as power control features are disabled by default
    // TODO: Remove this when power management via VM is enabled for vGPU
    if (IS_VIRTUAL(pGpu))
    {
        return NV_OK;
    }

    SLI_LOOP_START(SLI_LOOP_FLAGS_BC_ONLY)
    pHwpm = GPU_GET_HWPM(pGpu);
    status = hwpmProfilerChangeClockGating(pGpu, pHwpm,
                profilerId, pParams->controlMask,
                &pProfiler->clockGatingControlMask, NULL);
    NV_ASSERT(status == NV_OK);
    SLI_LOOP_END

    return status;
}

/*!
 * @brief Performs the various power feature state changes on behalf of the
 *        associated reference counter.
 *
 * @param[in] pRefcnt     - OBJREFCNT pointer
 * @param[in] pDynamic    - OBJHWPM pointer
 * @param[in] oldState    - The current state of the setting
 * @param[in] newState    - The next intended state of the setting
 *
 * @returns NV_OK if the power feature state is successfully changed
 *          NV_ERR_INVALID_STATE if the callback context state of the
 *              reference counter cannot be loaded
 *          NV_ERR_NOT_SUPPORTED if the callback is called on an unknown
 *              reference counter
 *          Other errors from cgStateChange_HAL(),
 *              gpuForceEngSlcgPowerFeatureState_HAL() and 
 *              thermIdleSlowControlForPerfMon_HAL()
 */
#if RMCFG_MODULE_ENABLED(REFCNT)
static NV_STATUS
_hwpmProfilerPowerFeatureStateChange
(
    POBJREFCNT   pRefcnt,
    Dynamic     *pDynamic,
    REFCNT_STATE oldState,
    REFCNT_STATE newState
)
{
    NV_STATUS status        = NV_OK;
    POBJHWPM  pHwpm         = dynamicCast(pDynamic, OBJHWPM);
    POBJGPU   pGpu          = NULL;
    Lpwr     *pLpwr         = NULL;
    LpwrFsm  *pLpwrFsm       = NULL;
    Cg       *pCg           = NULL;
    NvU32     newPowerState = (newState == REFCNT_STATE_DISABLED) ?
                               NV_RM_POWER_FEATURE_OFF : NV_RM_POWER_FEATURE_ON;

    if (pHwpm == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    if (pRefcnt == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    pGpu = HWPM_GET_GPU(pHwpm);
    if (pGpu == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    pLpwr    = GPU_GET_LPWR(pGpu);
    pLpwrFsm = LPWR_GET_LPWR_FSM_IFF(pLpwr);
    pCg      = LPWR_GET_CG_IFF(pLpwr);

    switch (pRefcnt->tag)
    {
        case POWER_FEATURE_TYPE_ELCG:
        case POWER_FEATURE_TYPE_BLCG:
        {
            if (pCg != NULL)
            {
                //
                // Clock gating changes need to be applied to all GRs active in
                // system whenever SMC is enabled. In Future this can be moved to
                // per engine controls, but till then loop thru all GR engines and
                // enforce the settings for all engines.
                //
                if (IS_MIG_ENABLED(pGpu))
                {
                    NvU32 grIdx;
                    KernelBus *pKernelBus = GPU_GET_KERNEL_BUS(pGpu);
                    for (grIdx = 0; grIdx < KGRMGR_MAX_GR; grIdx++)
                    {
                        if (!kbusCheckEngine_HAL(pGpu, pKernelBus, ENG_GR(grIdx)))
                            continue;

                        //
                        // The internal call sets the correct GR in thread state
                        // based on engDesc
                        //
                        status = cgStateChange_HAL(pGpu, pCg, ENG_GR(grIdx),
                                                   pRefcnt->tag, newPowerState);
                    }
                }
                else
                {
                    status = cgStateChange_HAL(pGpu, pCg, ENG_GR(0),
                                               pRefcnt->tag, newPowerState);
                }
            }
            break;
        }
        case POWER_FEATURE_TYPE_SLCG:
        {
            NvU32     deviceBase;
            NV_STATUS status;
            status = hwpmGetDeviceBaseAddress_HAL(pGpu, pHwpm, &deviceBase);
            NV_ASSERT_OR_RETURN(((status == NV_OK) ||
                               (status == NV_ERR_NOT_SUPPORTED)), status);
            if (status == NV_OK)
            {
                gpuForceEngSlcgPowerFeatureState_HAL(pGpu, deviceBase,
                                                     newPowerState);
            }
            break;
        }
        case POWER_FEATURE_TYPE_ELPG:
        {
            if (pLpwrFsm != NULL)
            {
                if (newPowerState == NV_RM_POWER_FEATURE_OFF)
                {
                    if (lpwrFsmGrpCtrlIsSupported(pGpu, pLpwrFsm, RM_PMU_LPWR_GRP_CTRL_ID_GR))
                    {
                        // Disable Lpwr Ctrls in GR group
                        lpwrFsmGrpCtrlDisable(pGpu, pLpwrFsm, RM_PMU_LPWR_GRP_CTRL_ID_GR,
                                           LPWR_FSM_CTRL_EN_DIS_REASON_ID_COUNTER);
                    }
                    else if (lpwrFsmGrpCtrlIsSupported(pGpu, pLpwrFsm, RM_PMU_LPWR_GRP_CTRL_ID_MS))
                    {
                        // Disable Lpwr Ctrls in MS group
                        lpwrFsmGrpCtrlDisable(pGpu, pLpwrFsm, RM_PMU_LPWR_GRP_CTRL_ID_MS,
                                           LPWR_FSM_CTRL_EN_DIS_REASON_ID_COUNTER);
                    }
                    if (pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_BUG_3017664_RESET_HWPM_SUPPORTED))
                    {
                        _hwpmResetHwpmEngine(pGpu, pHwpm);
                    }
                }
                else
                {
                    if (pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_BUG_3017664_RESET_HWPM_SUPPORTED))
                    {
                        _hwpmResetHwpmEngine(pGpu, pHwpm);
                    }
                    if (lpwrFsmGrpCtrlIsSupported(pGpu, pLpwrFsm, RM_PMU_LPWR_GRP_CTRL_ID_GR))
                    {
                        // Enable LpwrFsm Ctrls in GR group
                        lpwrFsmGrpCtrlEnable(pGpu, pLpwrFsm, RM_PMU_LPWR_GRP_CTRL_ID_GR,
                                             LPWR_FSM_CTRL_EN_DIS_REASON_ID_COUNTER);
                    }
                    else if (lpwrFsmGrpCtrlIsSupported(pGpu, pLpwrFsm, RM_PMU_LPWR_GRP_CTRL_ID_MS))
                    {
                        // Enable LpwrFsm Ctrls in MS group
                        lpwrFsmGrpCtrlEnable(pGpu, pLpwrFsm, RM_PMU_LPWR_GRP_CTRL_ID_MS,
                                             LPWR_FSM_CTRL_EN_DIS_REASON_ID_COUNTER);
                    }
                }
            }
            break;
        }
#if RMCFG_MODULE_ENABLED(THERM)
        case POWER_FEATURE_TYPE_IDLE_SLOWDOWN:
        {
            Therm *pTherm = GPU_GET_THERM(pGpu);
            status = thermIdleSlowControlForPerfMon_HAL(pGpu, pTherm,
                (newState == REFCNT_STATE_DISABLED));
            break;
        }
#endif // RMCFG_MODULE_ENABLED(THERM)
#if RMCFG_MODULE_ENABLED(GR)
        case POWER_FEATURE_TYPE_VAT:
        {
            //
            // The below call uses PCHIPLET priv in broadcast mode, so no need
            // for per GR setting
            //
            GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
            NvU32 prevEngine = GR_INDEX_INVALID;
            Graphics *pGr;

            if (IS_MIG_ENABLED(pGpu))
            {
                NV_ASSERT_OK_OR_RETURN(grmgrSetCurrentGrEngine(pGpu, pGrMgr, NV_FALSE,
                                                               0,&prevEngine));
            }

            pGr = GPU_GET_GR(pGpu);
            status = grDisableVAT_HAL(pGpu, pGr,
                (newState == REFCNT_STATE_DISABLED));

            if (IS_MIG_ENABLED(pGpu))
            {
                NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
                        grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
            }
            break;
        }
#endif // RMCFG_MODULE_ENABLED(GR)
        case POWER_FEATURE_TYPE_FLCG:
        {
            if ((pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_FLCG_SUPPORTED_BY_DEFAULT)) &&
                (pCg != NULL))
            {
                if (newPowerState == NV_RM_POWER_FEATURE_OFF)
                {
                    cgPerfmonFlcgDisable(pGpu, pCg);
                }
                else
                {
                    cgPerfmonFlcgEnable(pGpu, pCg);
                }
            }
            break;
        }
        default:
        {
            NV_ASSERT(0);
            status = NV_ERR_NOT_SUPPORTED;
            break;
        }
    }

    return status;
}

#if RMCFG_MODULE_ENABLED(GR)
/**
 * @brief Performs the grctx regops
 *
 * @param pGpu       OBJGPU pointer
 * @param pRegOps    Pointer to NV2080_CTRL_GPU_REG_OP
 * @param regOpCount Number of regOps
 * @param pChannel   Channel pointer
 *
 * @returns NV_OK if regOPS are successful
 */
static NV_STATUS
_hwpmProfilerExecCtxRegOps
(
    POBJGPU pGpu,
    Graphics *pGr,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount,
    Channel *pChannel
)
{
    NV_STATUS status = NV_OK;
    RMTIMEOUT timeout;
    KernelChannel *pKernelChannel = channelGetKernelChannel(pChannel);

    gpuSetTimeout(pGpu, GPU_TIMEOUT_DEFAULT, &timeout, 0);
    status = gpuExecGrCtxRegops_HAL(pGpu, pGr, pKernelChannel, pRegOps, regOpCount, &timeout, NV_FALSE);

    return status;
}

/**
 * @brief Gives the regOps needed for collecting counter values
 *
 * @param pGpu              OBJGPU pointer
 * @param pParams           Pointer to NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS
 * @param pRegOpsShadowRegs Pointer to the array of regOps for shadow registers
 * @param pRegOpsRawRegs Pointer to the array of regOps for raw registers
 *
 * @returns NV_OK if regOP collection is successful
 *          NV_ERR_INVALID_ARGUMENT if any of the arguments are improper
 */
static NV_STATUS
_getRegopsCollectCounterValues
(
    POBJGPU pGpu,
    NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS *pParams,
    NV2080_CTRL_GPU_REG_OP *pRegOpsShadowRegs,
    NV2080_CTRL_GPU_REG_OP *pRegOpsRawRegs
)
{
    NV_STATUS status = NV_OK;
    NvU32 idx = 0;
    NvU32 regIdx = 0;
    NvU32 cntr = 0;
    NvU32 perfmonOffset = 0;
    NvU32 shadowCounterOffsets[NV90CC_CTRL_HWPM_COUNTER_ID__COUNT] = {0};
    NvU32 rawCounterOffsets[NV90CC_CTRL_HWPM_COUNTER_ID__COUNT] = {0};
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);

    // Verify the arguments
    if ((pParams == NULL) || (pRegOpsShadowRegs == NULL) || (pRegOpsRawRegs == NULL))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    status = hwpmGetShadowCounterRegOffsetsModeB_HAL(pGpu, pHwpm, shadowCounterOffsets);
    if (NV_OK != status)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "Error 0x%08x returned from gpuGetShadowCounterRegOffsetsModeB\n",
                  status);
        return status;
    }

    status = hwpmGetRawCounterRegOffsetsModeB_HAL(pGpu, pHwpm, rawCounterOffsets);
    if (NV_OK != status)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "Error 0x%08x returned from gpuGetRawCounterRegOffsetsModeB\n",
                  status);
        return status;
    }

    for (idx = 0; idx < pParams->numPerfmons; idx++)
    {
        perfmonOffset = pParams->perfmons[idx].controlOffset & PMM_BASE_MASK;

        for (cntr = 0; cntr < NV90CC_CTRL_HWPM_COUNTER_ID__COUNT; cntr++)
        {
            pRegOpsShadowRegs[regIdx].regOffset = perfmonOffset + shadowCounterOffsets[cntr];
            pRegOpsShadowRegs[regIdx].regOp = NV2080_CTRL_GPU_REG_OP_READ_32;
            pRegOpsShadowRegs[regIdx].regType = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
            pRegOpsShadowRegs[regIdx].regAndNMaskLo = NV_U32_MAX;

            pRegOpsRawRegs[regIdx].regOffset = perfmonOffset + rawCounterOffsets[cntr];
            pRegOpsRawRegs[regIdx].regOp = NV2080_CTRL_GPU_REG_OP_READ_32;
            pRegOpsRawRegs[regIdx].regType = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
            pRegOpsRawRegs[regIdx].regAndNMaskLo = NV_U32_MAX;
            regIdx++;
        }
    }

    return status;
}

/**
 * @brief Checks if the given channel is resident or non-resident and
 *        collects the counter values likewise
 *
 * @param pGpu              OBJGPU pointer
 * @param pChannel          Channel pointer
 * @param bDoBar0Access     Access type
 * @param pParams           Pointer to NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS
 * @param pRegOpsShadowRegs Pointer to the array of regOps for shadow registers
 * @param pRegOpsRawRegs    Pointer to the array of regOps for raw registers
 *
 * @returns NV_OK if counter collection is successful
 *          NV_ERR_INVALID_ARGUMENT if any of the arguments are improper
 */
static NV_STATUS
_collectCounterValuesModeB_GF100
(
    POBJGPU pGpu,
    Graphics *pGr,
    Channel *pChannel,
    NvBool  bDoBar0Access,
    NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS *pParams,
    NV2080_CTRL_GPU_REG_OP *pRegOpsShadowRegs,
    NV2080_CTRL_GPU_REG_OP *pRegOpsRawRegs
)
{
    NV_STATUS status = NV_OK;
    NvU32 idx = 0;
    NvU32 cntr = 0;
    NvU32 regIdx = 0;

    // Verify the arguments
    if ((pParams == NULL) || (pRegOpsShadowRegs == NULL) || (pRegOpsRawRegs == NULL))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    if (bDoBar0Access)
    {
        // Read from Shadow registers
        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            _hwpmProfilerExecCtxRegOps(pGpu, pGr, pRegOpsShadowRegs,
                                       pParams->numPerfmons * NV90CC_CTRL_HWPM_COUNTER_ID__COUNT,
                                       pChannel));
    }
    else
    {
        //
        // Read values from free running counters and clear them
        // Copy the values read from free-running registers to shadowed ones
        //
        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            _hwpmProfilerExecCtxRegOps(pGpu, pGr, pRegOpsRawRegs,
                                       pParams->numPerfmons * NV90CC_CTRL_HWPM_COUNTER_ID__COUNT,
                                       pChannel));

        for (idx = 0; idx < pParams->numPerfmons * NV90CC_CTRL_HWPM_COUNTER_ID__COUNT; idx++)
        {
            pRegOpsShadowRegs[idx].regValueLo = pRegOpsRawRegs[idx].regValueLo;
            pRegOpsRawRegs[idx].regValueLo    = 0;
            pRegOpsShadowRegs[idx].regOp      = NV2080_CTRL_GPU_REG_OP_WRITE_32;
            pRegOpsRawRegs[idx].regOp         = NV2080_CTRL_GPU_REG_OP_WRITE_32;
        }

        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            _hwpmProfilerExecCtxRegOps(pGpu, pGr, pRegOpsRawRegs,
                                       pParams->numPerfmons * NV90CC_CTRL_HWPM_COUNTER_ID__COUNT,
                                       pChannel));

        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            _hwpmProfilerExecCtxRegOps(pGpu, pGr, pRegOpsShadowRegs,
                                       pParams->numPerfmons * NV90CC_CTRL_HWPM_COUNTER_ID__COUNT,
                                       pChannel));
    }

    regIdx = 0;
    for (idx = 0; idx < pParams->numPerfmons; idx++)
    {
        for (cntr = 0; cntr < NV90CC_CTRL_HWPM_COUNTER_ID__COUNT; cntr++)
        {
            if (pParams->perfmons[idx].readMask & (1 << cntr))
            {
                // Copy values from shadow regs to pParams
                pParams->perfmons[idx].counters[cntr] = pRegOpsShadowRegs[regIdx].regValueLo;
            }
            regIdx++;
        }
    }

    return status;
}

/**
 * @brief Gives the regOps needed for issuing startexperiment trigger
 *
 * @param pGpu              OBJGPU pointer
 * @param pParams           Pointer to NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS
 * @param pRegopStartExp    Pointer to the array of regOps for STARTEXPERIMENT
 * @param pRegopRelShadows  Pointer to the array of regOps for RELEASE_SHADOWS
 *
 * @returns NV_OK if regop collection is successful
 *          NV_ERR_INVALID_ARGUMENT if any of the arguments are improper
 */
static NV_STATUS
_getRegopsStartExperimentDoitTrigger
(
    POBJGPU pGpu,
    NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS *pParams,
    NV2080_CTRL_GPU_REG_OP *pRegopStartExp,
    NV2080_CTRL_GPU_REG_OP *pRegopRelShadows
)
{
    NV_STATUS status = NV_OK;
    NvU32 idx = 0;
    NvU32 perfmonOffset = 0;
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);

    // Verify the arguments
    if ((pParams == NULL) || (pRegopStartExp == NULL) || (pRegopRelShadows == NULL))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    for (idx = 0; idx < pParams->numPerfmons; idx++)
    {
        perfmonOffset = pParams->perfmons[idx].controlOffset & PMM_BASE_MASK;

        pRegopStartExp[idx].regOffset = perfmonOffset + hwpmGetStartExperimentDoItRegOffset_HAL(pGpu, pHwpm);
        pRegopStartExp[idx].regOp = NV2080_CTRL_GPU_REG_OP_WRITE_32;
        pRegopStartExp[idx].regType = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
        pRegopStartExp[idx].regAndNMaskLo = DRF_SHIFTMASK(NV_PERF_PMMSYS_STARTEXPERIMENT_START);
        pRegopStartExp[idx].regValueLo = NV_PERF_PMMSYS_STARTEXPERIMENT_START_DOIT;

        pRegopRelShadows[idx].regOffset = perfmonOffset + hwpmGetReleaseShadowsRegOffset_HAL(pGpu, pHwpm);
        pRegopRelShadows[idx].regOp = NV2080_CTRL_GPU_REG_OP_WRITE_32;
        pRegopRelShadows[idx].regType = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
        pRegopRelShadows[idx].regAndNMaskLo = DRF_SHIFTMASK(NV_PERF_PMMSYS_RELEASE_SHADOWS);
        pRegopRelShadows[idx].regValueLo = NV_PERF_PMMSYS_RELEASE_SHADOWS_DOIT;
    }

    return status;
}

/**
 * @brief Handles the StartExperimentDoIt PMM trigger
 *
 * @param pGpu              OBJGPU pointer
 * @param pChannel          Channel pointer
 * @param bDoBar0Access     Access type
 * @param pParams           Pointer to NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS
 * @param pRegopStartExp    Pointer to the array of regOps for STARTEXPERIMENT
 * @param pRegopRelShadows  Pointer to the array of regOps for RELEASE_SHADOWS
 * @param pRegOpsShadowRegs Pointer to the array of regOps for shadow registers
 * @param pRegOpsRawRegs    Pointer to the array of regOps for raw registers
 *
 * @returns NV_OK if startexperiment trigger is successful
 *          NV_ERR_INVALID_ARGUMENT if any of the arguments are improper
 */
static NV_STATUS
_handleStartExperimentDoitTrigger
(
    POBJGPU pGpu,
    Graphics *pGr,
    Channel *pChannel,
    NvBool  bDoBar0Access,
    NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS *pParams,
    NV2080_CTRL_GPU_REG_OP *pRegopStartExp,
    NV2080_CTRL_GPU_REG_OP *pRegopRelShadows,
    NV2080_CTRL_GPU_REG_OP *pRegOpsShadowRegs,
    NV2080_CTRL_GPU_REG_OP *pRegOpsRawRegs
)
{
    NV_STATUS status = NV_OK;

    // Verify the arguments
    if ((pParams == NULL) || (pRegopStartExp == NULL) || (pRegopRelShadows == NULL) ||
        (pRegOpsShadowRegs == NULL) || (pRegOpsRawRegs == NULL))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    if (bDoBar0Access)
    {
        // Write to STARTEXPERIMENT_DOIT
        status = _hwpmProfilerExecCtxRegOps(pGpu, pGr, pRegopStartExp, pParams->numPerfmons, pChannel);
        if (NV_OK != status)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "Error 0x%08x returned from _hwpmProfilerExecCtxRegOps\n",
                      status);
            return status;
        }

        // Collect the counter values
        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            _collectCounterValuesModeB_GF100(pGpu, pGr, pChannel, bDoBar0Access,
                                             pParams, pRegOpsShadowRegs, pRegOpsRawRegs));

        // Write to the RELEASE_SHADOWS
        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            _hwpmProfilerExecCtxRegOps(pGpu, pGr, pRegopRelShadows,
                                       pParams->numPerfmons, pChannel));
    }
    else
    {
        return _collectCounterValuesModeB_GF100(pGpu, pGr, pChannel, bDoBar0Access, pParams, pRegOpsShadowRegs, pRegOpsRawRegs);
    }

    return status;
}

/**
 * @brief Handles the Tesla PMA trigger mode
 *
 * @param pGpu              OBJGPU pointer
 * @param pChannel          Channel pointer
 * @param bDoBar0Access     Access type
 * @param pParams           Pointer to NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS
 * @param pRegopGlobalTrig  Pointer to the array of regOps for trigger
 * @param pRegOpsShadowRegs Pointer to the array of regOps for shadow registers
 * @param pRegOpsShadowRegs Pointer to the array of regOps for raw registers
 *
 * @returns NV_OK if Tesla mode trigger is successful
 *          NV_ERR_INVALID_ARGUMENT if any of the arguments are improper
 */
static NV_STATUS
_handleTeslaTriggerMode
(
    POBJGPU pGpu,
    Graphics *pGr,
    Channel *pChannel,
    NvBool  bDoBar0Access,
    NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS *pParams,
    NV2080_CTRL_GPU_REG_OP *pRegopGlobalTrig,
    NV2080_CTRL_GPU_REG_OP *pRegOpsShadowRegs,
    NV2080_CTRL_GPU_REG_OP *pRegOpsRawRegs
)
{
    // Verify the arguments
    if ((pParams == NULL) || (pRegopGlobalTrig == NULL) ||
        (pRegOpsShadowRegs == NULL) || (pRegOpsRawRegs == NULL))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    if (bDoBar0Access)
    {
        // Write to the NV_PERF_PMASYS_TRIGGER_GLOBAL_MANUAL_START
        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            _hwpmProfilerExecCtxRegOps(pGpu, pGr, pRegopGlobalTrig, 1, pChannel));
    }

    return _collectCounterValuesModeB_GF100(pGpu, pGr, pChannel, bDoBar0Access, pParams, pRegOpsShadowRegs,
                                            pRegOpsRawRegs);
}

/**
 * @brief Ensure that the user-supplied Perfmon offsets are indeed Perfmon offsets.
 *
 * @param pGpu              OBJGPU pointer
 * @param pParams           Pointer to NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS
 *
 * @returns NV_OK                   if all offsets are valid Perfmon offsets.
 *          NV_ERR_GENERIC          if there is an internal RM error during conversion.
 *          NV_ERR_INVALID_ARGUMENT if any offset fails validation.
 */
static NV_STATUS
_validatePerfmonOffsets
(
    POBJGPU  pGpu,
    NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS *pParams
)
{
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    NvU32    idx   = 0;
    NvBool   isValidAddr  = NV_FALSE;
    NvU32    perfmonOffset = 0;
    NV_STATUS status = NV_OK;

    for (idx = 0; idx < pParams->numPerfmons; idx++)
    {
        perfmonOffset = pParams->perfmons[idx].controlOffset & PMM_BASE_MASK;

        status = hwpmIsPerfmonUnicastAddr_HAL(pGpu, pHwpm, perfmonOffset, &isValidAddr);
        if (NV_OK != status)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "Error 0x%08x returned from hwpmIsPerfmonUnicastAddr for offset 0x%x\n",
                      status, perfmonOffset);
            return NV_ERR_GENERIC;
        }
        if (!isValidAddr)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "validatePerfmonOffsets found invalid perfmon offset: 0x%x\n",
                      perfmonOffset);
            return NV_ERR_INVALID_ARGUMENT;
        }
    }
    return NV_OK;
}

/*
 * @brief  Set the PM Trigger and copy the counter values to the user provided params
 *           if the user has requested for it
 *
 * @param pGpu          OBJGPU pointer
 * @param pGr           OBJGR pointer
 * @param hClient       NvU32 client handle
 * @param pParams       Pointer to NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS
 * @param pChannel      Channel pointer
 *
 * @returns NV_OK if trigger is successful
 *          NV_ERR_INVALID_ARGUMENT if any of the arguments are improper
 *          NV_ERR_NO_MEMORY if regOp array allocation fails
 */
static NV_STATUS
_hwpmProfilerSetPmTriggerRegops
(
    POBJGPU  pGpu,
    Graphics *pGr,
    NvHandle hClient,
    NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS *pParams,
    Channel *pChannel
)
{
    NV_STATUS status = NV_OK;
    NV_STATUS tmpStatus = NV_OK;
    NvBool bDoBar0Access = NV_FALSE;
    NV2080_CTRL_GPU_REG_OP *pRegOpsShadowRegs = NULL;
    NV2080_CTRL_GPU_REG_OP *pRegOpsRawRegs = NULL;

    if (pChannel == NULL)
    {
        NV_PRINTF(LEVEL_ERROR, "Invalid chid!\n");
        return NV_ERR_INVALID_ARGUMENT;
    }

    if (pParams == NULL)
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    // Allocate memory on heap for collecting the shadow counter register offsets
    pRegOpsShadowRegs = portMemAllocNonPaged(sizeof(NV2080_CTRL_GPU_REG_OP) * pParams->numPerfmons * NV90CC_CTRL_HWPM_COUNTER_ID__COUNT);
    if (NULL == pRegOpsShadowRegs)
    {
        return NV_ERR_NO_MEMORY;
    }

    portMemSet(pRegOpsShadowRegs, 0, sizeof(NV2080_CTRL_GPU_REG_OP) * pParams->numPerfmons * NV90CC_CTRL_HWPM_COUNTER_ID__COUNT);

    // Allocate memory on heap for collecting the raw counter register offsets
    pRegOpsRawRegs = portMemAllocNonPaged(sizeof(NV2080_CTRL_GPU_REG_OP) * pParams->numPerfmons * NV90CC_CTRL_HWPM_COUNTER_ID__COUNT);
    if (NULL == pRegOpsRawRegs)
    {
        status = NV_ERR_NO_MEMORY;
        goto Exit;
    }

    portMemSet(pRegOpsRawRegs, 0, sizeof(NV2080_CTRL_GPU_REG_OP) * pParams->numPerfmons * NV90CC_CTRL_HWPM_COUNTER_ID__COUNT);

    // Validate the control offsets before passing them to callees.
    status = _validatePerfmonOffsets(pGpu, pParams);
    if (NV_OK != status)
    {
        goto Exit;
    }

    //
    // Collect all the register offsets which we want to collect the final counter values
    // This will help in reducing the overhead caused if we do it after doing ctxsw stop.
    //
    status = _getRegopsCollectCounterValues(pGpu, pParams, pRegOpsShadowRegs, pRegOpsRawRegs);
    if (NV_OK != status)
    {
        goto Exit;
    }

    switch(pParams->triggerType)
    {
        case NV90CC_CTRL_HWPM_TRIGGER_TYPE_START_EXPERIMENT:
        {
            NV2080_CTRL_GPU_REG_OP *pRegopStartExp = NULL;
            NV2080_CTRL_GPU_REG_OP *pRegopRelShadows = NULL;

            // Allocate memory on heap for collecting the startexperiment trigger register offsets
            pRegopStartExp = portMemAllocNonPaged(sizeof(NV2080_CTRL_GPU_REG_OP) * pParams->numPerfmons);
            if (NULL == pRegopStartExp)
            {
                status = NV_ERR_NO_MEMORY;
                goto Exit;
            }

            portMemSet(pRegopStartExp, 0, sizeof(NV2080_CTRL_GPU_REG_OP) * pParams->numPerfmons);

            // Allocate memory on heap for collecting the RELEASE_SHADOWS register offsets
            pRegopRelShadows = portMemAllocNonPaged(sizeof(NV2080_CTRL_GPU_REG_OP) * pParams->numPerfmons);
            if (NULL == pRegopRelShadows)
            {
                status = NV_ERR_NO_MEMORY;
                goto Clean;
            }

            portMemSet(pRegopRelShadows, 0, sizeof(NV2080_CTRL_GPU_REG_OP) * pParams->numPerfmons);

            //
            // Collect all the register offsets which we want to program for startexperiment trigger
            // This will help in reducing the overhead caused if we do it after doing ctxsw stop.
            //
            status = _getRegopsStartExperimentDoitTrigger(pGpu, pParams, pRegopStartExp, pRegopRelShadows);
            if (NV_OK != status)
            {
                goto Clean;
            }

            //
            // stop FECS context switching, ensuring no context would switch while
            // various context buffers are touched
            //
            status = grStopCtxsw_HAL(pGpu, pGr);
            if (NV_OK != status)
            {
                NV_PRINTF(LEVEL_ERROR,
                          "Error 0x%08x returned from grStopCtxsw\n", status);
                goto Clean;
            }

            //
            // Check if the access is bar0 or non-bar0:
            // If chid belongs to a channel currently active on GR engine,
            // then register access is done via BAR0, otherwise via
            // instance memory.
            //
            bDoBar0Access = grIsChannelResident(pGpu, pGr, pChannel);

            status = _handleStartExperimentDoitTrigger(pGpu, pGr, pChannel, bDoBar0Access, pParams, pRegopStartExp,
                                                       pRegopRelShadows, pRegOpsShadowRegs, pRegOpsRawRegs);

            tmpStatus = grStartCtxsw_HAL(pGpu, pGr);
            if (NV_OK != tmpStatus)
            {
                NV_PRINTF(LEVEL_ERROR,
                          "Error 0x%08x returned from grStartCtxsw.\n",
                          tmpStatus);
                if (status == NV_OK)
                {
                    status = tmpStatus;
                }
            }
Clean:
            // Free up all the extra memory allocated on heap
            portMemFree(pRegopStartExp);

            portMemFree(pRegopRelShadows);
            break;
        }
        case NV90CC_CTRL_HWPM_TRIGGER_TYPE_PMA_TESLA_MODE:
        {
            NV2080_CTRL_GPU_REG_OP regopGlobalTrig;

            regopGlobalTrig.regOffset = NV_PERF_PMASYS_TRIGGER_GLOBAL;
            regopGlobalTrig.regOp = NV2080_CTRL_GPU_REG_OP_WRITE_32;
            regopGlobalTrig.regType = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
            regopGlobalTrig.regAndNMaskLo = DRF_SHIFTMASK(NV_PERF_PMASYS_TRIGGER_GLOBAL_MANUAL_START);
            regopGlobalTrig.regValueLo = DRF_NUM(_PERF, _PMASYS_TRIGGER_GLOBAL, _MANUAL_START,
                                                 NV_PERF_PMASYS_TRIGGER_GLOBAL_MANUAL_START_PULSE);

            //
            // stop FECS context switching, ensuring no context would switch while
            // various context buffers are touched
            //
            status = grStopCtxsw_HAL(pGpu, pGr);
            if (NV_OK != status)
            {
                NV_PRINTF(LEVEL_ERROR,
                          "Error 0x%08x returned from grStopCtxsw\n", status);
                goto Exit;
            }

            //
            // Check if the access is bar0 or non-bar0:
            // If chid belongs to a channel currently active on GR engine,
            // then register access is done via BAR0, otherwise via
            // instance memory.
            //
            bDoBar0Access = grIsChannelResident(pGpu, pGr, pChannel);

            status = _handleTeslaTriggerMode(pGpu, pGr, pChannel, bDoBar0Access, pParams, &regopGlobalTrig,
                                             pRegOpsShadowRegs, pRegOpsRawRegs);

            tmpStatus = grStartCtxsw_HAL(pGpu, pGr);
            if (NV_OK != tmpStatus)
            {
                NV_PRINTF(LEVEL_ERROR,
                          "Error 0x%08x returned from grStartCtxsw.\n",
                          tmpStatus);

                if (status == NV_OK)
                {
                    status = tmpStatus;
                }
            }
            break;
        }
        case NV90CC_CTRL_HWPM_TRIGGER_TYPE_PMA_MIXED_MODE_START:
        case NV90CC_CTRL_HWPM_TRIGGER_TYPE_PMA_MIXED_MODE_END:
        {
            // This mode is currently not supported
            status = NV_ERR_NOT_SUPPORTED;
            break;
        }
        default:
        {
            status = NV_ERR_INVALID_ARGUMENT;
            break;
        }
    }

Exit:
    portMemFree(pRegOpsShadowRegs);

    portMemFree(pRegOpsRawRegs);

    return status;
}
#endif // RMCFG_MODULE_ENABLED(GR)

NV_STATUS
profilerHwpmModeBTriggerCheck_UCODE
(
    Profiler *pProfiler,
    NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS *pParams
)
{
    if (pProfiler == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    if (pParams->numPerfmons > NV90CC_CTRL_HWPM_MAX_PERFMONS)
    {
        return NV_ERR_INVALID_ARGUMENT;
    }
    else if (pParams->numPerfmons == 0)
    {
        // Nothing to be done, just return success
        return NV_OK;
    }

    if (pParams->triggerType == NV90CC_CTRL_HWPM_TRIGGER_TYPE_PMA_TESLA_MODE)
    {
        OBJGPU    *pGpu     = GPU_RES_GET_GPU(pProfiler);
        NV_STATUS rmStatus;
        // Verify against the allowlist before doing the regop
        rmStatus = gpuValidateRegOffset(pGpu, NV_PERF_PMASYS_TRIGGER_GLOBAL);
        if (NV_OK != rmStatus)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "Error 0x%08x returned from gpuValidateRegOffset\n", rmStatus);
            return NV_ERR_INSUFFICIENT_PERMISSIONS;
        }
    }

    return NV_OK;
}

NV_STATUS
profilerHwpmModeBTriggerOp_PHYSICAL
(
    Profiler *pProfiler,
    NV90CC_CTRL_HWPM_MODE_B_TRIGGER_PARAMS *pParams
)
{
    NV_STATUS       rmStatus = NV_OK;
    POBJGPU         pGpu     = GPU_RES_GET_GPU(pProfiler);
    KernelChannel  *pKernelChannel;

    // Check if HWPM reservation is held by the hObject
    if (!pProfiler->bHwpmReservation)
    {
        NV_PRINTF(LEVEL_ERROR, "Perfmon reservation not taken!\n");
        return NV_ERR_INVALID_REQUEST;
    }

    // This control call does not support triggering in global profiling mode
    if (pProfiler->pContext->type == HWPM_CONTEXT_TYPE_GLOBAL)
    {
        NV_PRINTF(LEVEL_ERROR, "PM Ctxsw not enabled!\n");
        return NV_ERR_INVALID_REQUEST;
    }
    else if (pProfiler->pContext->type == HWPM_CONTEXT_TYPE_CHANNEL)
    {
        pKernelChannel = pProfiler->pContext->data.pKernelChannel;
    }
    else
    {
        if (pProfiler->pContext->data.pKernelChannelGroup->chanCount == 0)
        {
            return NV_ERR_INVALID_ARGUMENT;
        }

        pKernelChannel =
            pProfiler->pContext->data.pKernelChannelGroup->pChanList->pHead->pKernelChannel;
        NV_ASSERT_OR_RETURN(pKernelChannel != NULL, NV_ERR_INVALID_STATE);
    }

#if RMCFG_MODULE_ENABLED(GR)
    {
        GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
        NvHandle hClient = RES_GET_CLIENT_HANDLE(pProfiler);
        Graphics *pGr;
        NvU32 prevEngine;
        Channel *pChannel = kchannelGetChannel(pKernelChannel);

        NV_ASSERT_OR_RETURN(pChannel != NULL, NV_ERR_INVALID_STATE);

        // If SMC is enabled. we need engineType to set correct GR
        if (IS_MIG_ENABLED(pGpu))
        {
            if (!NV2080_ENGINE_TYPE_IS_GR(kchannelGetEngineType(pKernelChannel)))
            {
                NV_PRINTF(LEVEL_ERROR, "Call cannot be supported for non-GR engines with SMC-Enabled!\n");
                return NV_ERR_INVALID_REQUEST;
            }

            //
            // Can't use hChannel and hClient combo here as profiler might be profiling
            // a channel which it doesn't own
            //
            NV_ASSERT_OK_OR_RETURN(grmgrSetCurrentGrEngine(pGpu, pGrMgr,
                                                           NV_FALSE,
                                                           NV2080_ENGINE_TYPE_GR_IDX(kchannelGetEngineType(pKernelChannel)),
                                                           &prevEngine));
        }

        pGr = GPU_GET_GR(pGpu);
        rmStatus = _hwpmProfilerSetPmTriggerRegops(pGpu, pGr, hClient,
                                                   pParams, pChannel);

        if (IS_MIG_ENABLED(pGpu))
        {
            NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(rmStatus,
                          grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
        }
    }

    return rmStatus;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}
#endif // RMCFG_MODULE_ENABLED(REFCNT)

NV_STATUS
hwpmCreateMergedAndSortedRegisterRanges
(
    const HWPM_REGISTER_RANGE **pRangesList,
    NvU32 *rangesListSize,
    NvU32 numRanges,
    HWPM_REGISTER_RANGE **ppRanges,
    NvU32 *pRangeSize
)
{
    NV_STATUS status = NV_OK;
    NvU32 i;
    NvU32 rangeSize;
    NvU32 rangeCopySize;
    HWPM_REGISTER_RANGE *pRanges = NULL;
    HWPM_REGISTER_RANGE *pTmpBuffer = NULL;
    HWPM_REGISTER_RANGE *pRangesTmp = NULL;

    rangeSize = 0;
    for (i = 0; i < numRanges; i++)
    {
        if (pRangesList[i] == NULL)
            continue;
        rangeSize += rangesListSize[i];
    }

    if (rangeSize == 0)
        goto _createMergeAndSortedRangesList_EXIT;

    pRanges = portMemAllocNonPaged(rangeSize*sizeof(HWPM_REGISTER_RANGE));
    if (pRanges == NULL)
    {
        status = NV_ERR_NO_MEMORY;
        goto _createMergeAndSortedRangesList_EXIT;
    }
    portMemSet(pRanges, 0, rangeSize*sizeof(HWPM_REGISTER_RANGE));

    pTmpBuffer = portMemAllocNonPaged(rangeSize*sizeof(HWPM_REGISTER_RANGE));
    if (pTmpBuffer == NULL)
    {
        status = NV_ERR_NO_MEMORY;
        goto _createMergeAndSortedRangesList_EXIT;
    }
    portMemSet(pTmpBuffer, 0, rangeSize*sizeof(HWPM_REGISTER_RANGE));

    pRangesTmp = pRanges;
    for (i = 0; i < numRanges; i++)
    {
        if (pRangesList[i] == NULL)
            continue;
        rangeCopySize = rangesListSize[i];
        portMemCopy(pRangesTmp, rangeCopySize*sizeof(HWPM_REGISTER_RANGE), pRangesList[i], rangeCopySize*sizeof(HWPM_REGISTER_RANGE));
        pRangesTmp += rangeCopySize;
    }

    nvMergeSort(pRanges, rangeSize, pTmpBuffer, sizeof(HWPM_REGISTER_RANGE),
        hwpmAllowlistRegisterRangeCompare);

    *ppRanges = pRanges;
    *pRangeSize = rangeSize;
_createMergeAndSortedRangesList_EXIT:
    if (status != NV_OK)
    {
        portMemFree(pRanges);
    }
    portMemFree(pTmpBuffer);
    return status;
}

NvBool hwpmAllowlistRegisterRangeCompare(void *first, void *second)
{
    return (((HWPM_REGISTER_RANGE *)first)->lo <
            ((HWPM_REGISTER_RANGE *)second)->lo);
}

NV_STATUS
getPartitionInfo
(
    NvU32 swizzId,
    NvU32 *partitionType,
    NvBool *isSmcMode
)
{
    if (swizzId == KMIGMGR_SWIZZID_INVALID)
    {
        *isSmcMode = NV_FALSE;
        *partitionType = NV_PARTITION_TYPE_FULL;
    }
    else if (swizzId < KMIGMGR_MAX_GPU_SWIZZID)
    {
        *isSmcMode = NV_TRUE;
        *partitionType = mapSwizzIdtoPartitionType[swizzId];
    }
    else
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    return NV_OK;
}

NV_STATUS
_createRegisterRangesFromConfig
(
    const HWPM_ALLOWLIST_CONFIG_PARAM *pConfig,
    NvBool isSmcEnabled,
    NvBool bcRangesRequested,
    NvU32 *pNumRanges,
    HWPM_REGISTER_RANGE **ppRanges
)
{
    NV_STATUS status = NV_OK;
    HWPM_REGISTER_RANGE *pRanges = NULL;
    const HWPM_REGISTER_RANGE *pRangesList[2] = { NULL };
    NvU32 rangesSize[2] = { 0 };
    NvU32 numRanges = 0;
    NvU32 i;

    *ppRanges = NULL;
    *pNumRanges = 0;

    NV_ASSERT_OR_RETURN((pConfig != NULL), NV_ERR_INVALID_ARGUMENT);

    if (isSmcEnabled && !pConfig->supportedInSmc)
    {
        return NV_OK;
    }

    i = 0;
    if (pConfig->ucRegList != NULL)
    {
        pRangesList[i] = pConfig->ucRegList;
        rangesSize[i] = pConfig->ucRegCount;
        i++;
    }

    if ((pConfig->bcRegList != NULL) && bcRangesRequested)
    {
        pRangesList[i] = pConfig->bcRegList;
        rangesSize[i] = pConfig->bcRegCount;
        i++;
    }

    status = hwpmCreateMergedAndSortedRegisterRanges(pRangesList, rangesSize,
        NV_ARRAY_ELEMENTS32(pRangesList), &pRanges, &numRanges);
    if (status != NV_OK)
    {
        goto _getUnitRegisterList_EXIT;
    }

    *ppRanges = pRanges;
    *pNumRanges = numRanges;

_getUnitRegisterList_EXIT:
    if (status != NV_OK)
    {
        portMemFree(pRanges);
    }
    return status;
}

NV_STATUS
createAllowlist
(
    const HWPM_ALLOWLIST_CONFIG_PARAM *pConfig,
    NvBool isSmcEnabled,
    NvBool bcRangesRequested,
    NvBool *pRegTypes,
    HWPM_REGISTER_RANGE **ppRanges,
    NvU32 *pNumRanges
)
{
    NV_STATUS status = NV_OK;
    HWPM_REGISTER_RANGE *pRanges = NULL;
    NvU32 numRanges;

    *ppRanges = NULL;
    *pNumRanges = 0;

    status = _createRegisterRangesFromConfig(pConfig, isSmcEnabled, bcRangesRequested, &numRanges, &pRanges);
    if (status != NV_OK)
    {
        goto _createAllowlist_Exit;
    }

    if (numRanges == 0)
    {
        goto _createAllowlist_Exit;
    }

    if (pRegTypes != NULL)
        pRegTypes[pConfig->regType] = NV_TRUE;

    *ppRanges = pRanges;
    *pNumRanges = numRanges;

_createAllowlist_Exit:
    if ((status != NV_OK) || (numRanges == 0))
    {
        portMemFree(pRanges);
    }

    return status;
}

NV_STATUS
hwpmExecRegop
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf,
    NvU32 regType,
    NvU32 offset,
    NvU32 val,
    NvU32 mask
)
{
    NV_STATUS status;
    NV2080_CTRL_GPU_REG_OP regOp = {0};

    regOp.regOffset = offset;
    regOp.regOp = NV2080_CTRL_GPU_REG_OP_WRITE_32;
    regOp.regType = pProf->regOpType[regType];
    regOp.regAndNMaskLo = mask;
    regOp.regValueLo = val;

    NV_PRINTF(LEVEL_INFO, "offset(0x%08x) : val(0x%08x) mask(0x%08x)\n", offset, val, mask);
    status = profilerBaseExecRegopsInternal(pProf, pGpu, pHwpm, &regOp, 1);
    if (status != NV_OK)
    {
        return status;
    }
    return status;
}

NV_STATUS
hwpmPollForIdle
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvU32    offset,
    NvU32    waitTimeUs,
    NvBool (*_isUnitIdle)(POBJGPU, POBJHWPM, NvU32)
)
{
    NV_STATUS status = NV_OK;
    NV_STATUS timeoutStatus = NV_OK;
    RMTIMEOUT timeout = {0};

    gpuSetTimeout(pGpu, waitTimeUs, &timeout, GPU_TIMEOUT_FLAGS_TMR);
    while(!(_isUnitIdle(pGpu, pHwpm, offset)))
    {
        if (timeoutStatus == NV_ERR_TIMEOUT)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "Timeout occurred while waiting for PM (0x%08x).\n", offset);
            status = NV_ERR_TIMEOUT;
            break;
        }
        osSpinLoop();
        timeoutStatus = gpuCheckTimeout(pGpu, &timeout);
    }

    return status;
}

NV_STATUS
hwpmGetPerfmonInfo
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    HWPM_PERFMON_DOMAIN groupId,
    const HWPM_PERFMON_INFO **ppPerfmonInfo
)
{
    NvU32 i;
    const HWPM_PERFMON_INFO* perfmonInfosList;
    NvU32 numArray;

    *ppPerfmonInfo = NULL;

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        hwpmGetPerfmonInfoArray_HAL(pGpu, pHwpm, &perfmonInfosList, &numArray));

    for (i = 0; i < numArray; i++)
    {
        const HWPM_PERFMON_INFO *pPerfmonInfo = &perfmonInfosList[i];
        if (pPerfmonInfo->domainGroup == groupId)
        {
            *ppPerfmonInfo = pPerfmonInfo;
            break;
        }
    }

    if (i < numArray)
        return NV_OK;
    else
        return NV_ERR_INVALID_ARGUMENT;
}
