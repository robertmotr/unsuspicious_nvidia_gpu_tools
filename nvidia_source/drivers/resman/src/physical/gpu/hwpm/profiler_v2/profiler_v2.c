/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2018-2022 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#include "gpu/subdevice/subdevice.h"
#include "physical/gpu/fifo/channel.h"
#include "os/os.h"
#include "kernel/gpu/fifo/kernel_channel_group_api.h"
#include "kernel/gpu/fifo/kernel_channel_group.h"
#include "core/thread_state.h"
#include "gpu/hwpm/profiler_v2.h"
#include "gpu/hwpm/hwpm.h"
#include "lib/ref_count.h"
#include "lib/base_utils.h"
#include "physical/gpu/nvlink/phys_nvlink.h"
#include "rmapi/rs_utils.h"
#include "kernel/gpu/mig_mgr/kernel_mig_manager.h"
#include "gpu/fifo/kernel_channel.h"
#include "virtualization/hypervisor/hypervisor.h"
#include "vgpu/rpc.h"
#include "kernel/gpu/gr/kernel_graphics.h"
#include "gpu/bus/kern_bus.h"
#include "gpu/mem_mgr/mem_mgr.h"
#if RMCFG_MODULE_ENABLED(GRMGR)
#include "physical/gpu/gr/graphics_manager.h"
#endif // RMCFG_MODULE_ENABLED(GRMGR)
#include "gpu/mem_sys/mem_sys.h"

static NV_STATUS _profilerGetChannel(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, Channel **);
static NV_STATUS _profilerBaseCheckAllowlist(ProfilerBase *pProf, POBJGPU  pGpu, POBJHWPM pHwpm,
    NVB0CC_REGOPS_MODE mode, NV2080_CTRL_GPU_REG_OP *regops, NvU32 count, NvBool bSnap, NvBool *bAllPassed);
static NV_STATUS _profilerBaseValidateHwpmContextOffsets(ProfilerBase *pProf, POBJGPU  pGpu, POBJHWPM pHwpm,
    NVB0CC_REGOPS_MODE mode, NV2080_CTRL_GPU_REG_OP *regops, NvU32 count, NvBool *bAllPassed);
static NV_STATUS _profDisableHwpmSlcg(ProfilerBase *pProf, NvBool disable);
static NV_STATUS _profSetupHwpmState(ProfilerBase *pProf, NvBool setup);
static NV_STATUS _profilerBaseBindBuffersToChannel(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx);
static NV_STATUS _profilerPollForUpdatedMembytes(ProfilerBase *pProfBase, POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx);

static NV_INLINE NvBool
_isDeviceLevelProfilingPermitted(POBJGPU pGpu, ProfilerBase *pProf, API_SECURITY_INFO *pSecInfo)
{
    if (pSecInfo->privLevel >= RS_PRIV_LEVEL_USER_ROOT)
    {
        return NV_TRUE;
    }

    if (!gpuIsRmProfilingPrivileged(pGpu))
    {
        return NV_TRUE;
    }

    return NV_FALSE;
}

#if RMCFG_CLASS_ENABLED(MAXWELL_PROFILER_CONTEXT)
static NV_INLINE NvBool
_isContextLevelProfilingPermitted(POBJGPU pGpu, ProfilerBase *pProf, API_SECURITY_INFO *pSecInfo)
{
    if (pSecInfo->privLevel >= RS_PRIV_LEVEL_USER_ROOT)
    {
        return NV_TRUE;
    }

    if (!gpuIsRmProfilingPrivileged(pGpu))
    {
        return NV_TRUE;
    }

    return NV_FALSE;
}

static NvBool
_isMemoryProfilingPermitted(POBJGPU pGpu, ProfilerBase *pProf, NvHandle hClient)
{
    NvBool bSmcGpuPartitioningEnabled = IS_MIG_IN_USE(pGpu);
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    if (bSmcGpuPartitioningEnabled && !kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, hClient))
    {
        MIG_INSTANCE_REF ref;

        if (kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager, hClient, &ref) != NV_OK)
            return NV_FALSE;

        if (!kmigmgrIsMIGReferenceValid(&ref))
            return NV_FALSE;

        NV_ASSERT_OR_RETURN((ref.pKernelMIGGpuInstance != NULL) && (ref.pMIGComputeInstance != NULL), NV_FALSE);
        /*
         * PM reservation ensures that only partition that owns the PM system can profile, and RM allowlist
         * ensures that only gpu partition's memory counters are visible to a client. Memory is shared between
         * compute instances within a gpu instance so it is possible for a client to snoop on memory counters
         * outside its compute instance. To cover this memory counters are allowed only if the current compute
         * instance can be the only compute instance on the gpu instance during profiling.
         */
        return (ref.pKernelMIGGpuInstance->resourceAllocation.gpcCount ==
                ref.pMIGComputeInstance->resourceAllocation.gpcCount);

    }

    return NV_TRUE;
}

static NvBool
_initProfilingCapabilities(POBJGPU pGpu, ProfilerBase *pProf, API_SECURITY_INFO *pSecInfo, NvHandle hClient)
{
    NvBool anyProfilingAllowed = NV_FALSE;

    NvBool canAccessMemPerfmons = _isMemoryProfilingPermitted(pGpu, pProf, hClient);

    if (pSecInfo->privLevel >= RS_PRIV_LEVEL_USER_ROOT)
    {
        anyProfilingAllowed = NV_TRUE;
        // Admin gets full access.
        pProf->permissions.canAccessAnyReservedPmRegister = NV_TRUE;
    }

    if (_isDeviceLevelProfilingPermitted(pGpu, pProf, pSecInfo))
    {
        anyProfilingAllowed = NV_TRUE;
        pProf->permissions.device.canAccessGrPerfmons = NV_TRUE;
        pProf->permissions.device.canAccessMemPerfmons = canAccessMemPerfmons;
        pProf->permissions.device.canAccessSysPerfmons = NV_TRUE;
        pProf->permissions.device.canAccessPmaTriggerSlice = NV_TRUE;
        pProf->permissions.device.canAccessPmaChannel = NV_TRUE;
        pProf->permissions.device.canAccessSmpc = NV_TRUE;
        pProf->permissions.device.canAccessPcSampler = NV_TRUE;

        pProf->permissions.context.canAccessGrPerfmons = NV_TRUE;
        pProf->permissions.context.canAccessMemPerfmons = canAccessMemPerfmons;
        pProf->permissions.context.canAccessSysPerfmons = NV_TRUE;
        pProf->permissions.context.canAccessPmaTriggerSlice = NV_TRUE;
        pProf->permissions.context.canAccessPmaChannel = NV_TRUE;
        pProf->permissions.context.canAccessSmpc = NV_TRUE;
        pProf->permissions.context.canAccessPcSampler = NV_TRUE;
    }

    if (_isContextLevelProfilingPermitted(pGpu, pProf, pSecInfo))
    {
        anyProfilingAllowed = NV_TRUE;
        pProf->permissions.context.canAccessGrPerfmons = NV_TRUE;
        pProf->permissions.context.canAccessMemPerfmons = canAccessMemPerfmons;
        pProf->permissions.context.canAccessSysPerfmons = NV_TRUE;
        pProf->permissions.context.canAccessPmaTriggerSlice = NV_TRUE;
        pProf->permissions.context.canAccessPmaChannel = NV_TRUE;
        pProf->permissions.context.canAccessSmpc = NV_TRUE;
        pProf->permissions.context.canAccessPcSampler = NV_TRUE;
    }

    return anyProfilingAllowed;
}
#endif // RMCFG_CLASS_ENABLED(MAXWELL_PROFILER_CONTEXT)

static void
_profilerFreeReservationInfo(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
    NvU32 type;

    for (type = 0; type < PM_RESOURCE_TYPE_COUNT; type++)
    {
        if (pProf->reservationInfo[type].pInstReserved != NULL)
        {
            portMemFree(pProf->reservationInfo[type].pInstReserved);
            pProf->reservationInfo[type].pInstReserved = NULL;
            pProf->reservationInfo[type].numInstances = 0;
        }
    }
}

static NV_STATUS
_profilerAllocReservationInfo(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
    NvU32 type;

    for (type = 0; type < PM_RESOURCE_TYPE_COUNT; type++)
    {
        NvU32 numInstances;
        NvBool *pInstReserved = NULL;

        switch (type)
        {
            case PM_RESOURCE_TYPE_PMA_STREAM:
            {
               numInstances = pGpu->pHwpm->maxPmaChannels;
               break;
            }
            default:
            {
               numInstances = 1;
               break;
            }
        }

        pInstReserved = portMemAllocNonPaged(sizeof(NvBool) * numInstances);
        if (pInstReserved == NULL)
        {
            NV_CHECK(LEVEL_ERROR,(pInstReserved != NULL));
            _profilerFreeReservationInfo(pProf, pGpu, pHwpm);
            return NV_ERR_NO_MEMORY;
        }
        portMemSet(pInstReserved, 0, sizeof(NvBool) * numInstances);

        pProf->reservationInfo[type].pInstReserved = pInstReserved;
        pProf->reservationInfo[type].numInstances = numInstances;
    }

    return NV_OK;
}

#if RMCFG_CLASS_ENABLED(MAXWELL_PROFILER_CONTEXT)
NV_STATUS
profilerCtxConstruct_IMPL
(
    ProfilerCtx *pProfCtx,
    CALL_CONTEXT *pCallContext,
    RS_RES_ALLOC_PARAMS_INTERNAL *pParams
)
{
    RsClient *pRsClient = pCallContext->pClient;
    NVB1CC_ALLOC_PARAMETERS *pNvB1ccAllocParams = pParams->pAllocParams;
    RsResourceRef *pParentRef;
    POBJGPU pTargetGpu;
    NvHandle hClient;
    NvHandle hSubDevice;
    RS_ORDERED_ITERATOR it;
    NvU64 ctxId = 0;
    NvU32 i;
    NV_STATUS rmStatus = NV_OK;
    Subdevice *pSubdevice;
    ProfilerBase *pProfBase = staticCast(pProfCtx, ProfilerBase);
    GpuResource *pGpuResource = staticCast(pProfCtx, GpuResource);
    HWPM_PMA_STREAM *pPmaStreamList;
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfCtx);

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    hClient = pRsClient->hClient;
    pParentRef = pCallContext->pResourceRef->pParentRef;

    hSubDevice = pNvB1ccAllocParams->hSubDevice;
    rmStatus = subdeviceGetByHandle(pRsClient, hSubDevice, &pSubdevice);
    if (rmStatus != NV_OK)
        return rmStatus;
    pTargetGpu = GPU_RES_GET_GPU(pSubdevice);

    gpuresSetGpu(pGpuResource, pTargetGpu, NV_FALSE);

    if (IS_MIG_IN_USE(pTargetGpu))
    {
        return NV_ERR_NOT_SUPPORTED;
    }

    // Make sure there is no existing profiler instance on this client.
    it = clientRefOrderedIter(pRsClient, NULL, classId(ProfilerBase), NV_FALSE);
    while (clientRefOrderedIterNext(pRsClient, &it))
    {
        ProfilerBase *pProfExisting = dynamicCast(it.pResourceRef->pResource, ProfilerBase);
        if (hSubDevice == pProfExisting->hSubDevice)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "failed: Active profiling session on the gpu.\n");
            return NV_ERR_STATE_IN_USE;
        }
    }

    if (!_initProfilingCapabilities(pTargetGpu, pProfBase, pParams->pSecInfo, hClient))
    {
        return NV_ERR_INSUFFICIENT_PERMISSIONS;
    }

    //
    // Return early if in Kernel-RM, since OBJHWPM only exists in Physical-RM
    // However we still needed to perform the privilege checks above in Kernel-RM
    //
    if (IS_GSP_CLIENT(pGpu))
        return NV_OK;

    switch (pParentRef->internalClassId)
    {
        case classId(KernelChannel):
        {
            KernelChannel *pKernelChannel = dynamicCast(pParentRef->pResource, KernelChannel);

            NV_ASSERT_OR_RETURN(pKernelChannel != NULL, NV_ERR_INVALID_OBJECT_PARENT);

            ctxId = (NvU64)NV_PTR_TO_NvP64(pKernelChannel->pKernelChannelGroupApi->pKernelChannelGroup->ppEngCtxDesc);

            break;
        }
        case classId(KernelChannelGroupApi):
        {
            KernelChannelGroupApi *pKernelChannelGroupApi = dynamicCast(
                pParentRef->pResource,
                KernelChannelGroupApi);
            KernelChannelGroup *pKernelChannelGroup =
                pKernelChannelGroupApi->pKernelChannelGroup;
            ctxId = (NvU64)NV_PTR_TO_NvP64(pKernelChannelGroup->ppEngCtxDesc);
            break;
        }
        default:
        {
            NV_PRINTF(LEVEL_ERROR,
                      "context profiler parent object needs to be either a channel group or a channel\n");
            return NV_ERR_INVALID_OBJECT_PARENT;
        }
    }

    pPmaStreamList = portMemAllocNonPaged(sizeof(HWPM_PMA_STREAM) * pGpu->pHwpm->maxPmaChannels);
    NV_CHECK_OR_RETURN(LEVEL_ERROR, (pPmaStreamList != NULL), NV_ERR_NO_MEMORY);
    portMemSet(pPmaStreamList, 0, sizeof(HWPM_PMA_STREAM) * pGpu->pHwpm->maxPmaChannels);

    NV_ASSERT_OK_OR_GOTO(rmStatus,
        _profilerAllocReservationInfo(pProfBase, pGpu, pGpu->pHwpm),
        exit);

    pProfBase->reservationScope = PM_RESERVATION_SCOPE_CONTEXT;
    pProfBase->id = ctxId;
    pProfBase->hClient = hClient;
    pProfBase->hSubDevice = hSubDevice;
    for (i = 0; i < HWPM_REGISTER_TYPE_COUNT; i++)
    {
        pProfBase->regOpType[i] = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
    }
    for (i = 0; i < PM_RESOURCE_TYPE_COUNT; i++)
    {
        pProfBase->ctxsw[i] = NV_TRUE;
    }
    pProfBase->hContext = pParentRef->hResource;
    pProfBase->hClientTarget = hClient;
    pProfBase->pPmaStreamList = pPmaStreamList;
    pProfBase->swizzId = KMIGMGR_SWIZZID_INVALID;
    pProfBase->pmaChIdx = INVALID_PMA_CHANNEL_IDX;

    NV_PRINTF(LEVEL_INFO, "Context-level profiler object constructed.\n");
exit:
    if (rmStatus != NV_OK)
    {
        portMemFree(pPmaStreamList);
    }

    return rmStatus;
}

void
profilerCtxDestruct_IMPL
(
    ProfilerCtx *pProfCtx
)
{
    return;
}

NV_STATUS
profilerCtxSetupHwpmLegacy_IMPL(ProfilerCtx *pProf, POBJGPU pGpu, POBJHWPM pHwpm, NvBool bStreamout)
{
#if RMCFG_MODULE_ENABLED(GR)
    NV_STATUS status = NV_OK;
    Graphics *pGr = GPU_GET_GR(pGpu);
    NvU32 pmCtxswMode;
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);
    Channel *pChannel;
    GraphicsContext *pGraphicsContext;

    NV_PRINTF(LEVEL_INFO, "Enter\n");

    pmCtxswMode = bStreamout ? NV2080_CTRL_CTXSW_PM_MODE_STREAM_OUT_CTXSW : NV2080_CTRL_CTXSW_PM_MODE_CTXSW;

    // Retrieve channel from either bare channel or TSG handle
    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        CliGetChannelFromDualHandleRestricted(pProfBase->hClientTarget, pProfBase->hContext, &pChannel));

    NV_ASSERT_OK_OR_RETURN(
        grctxFromChannel(pChannel, &pGraphicsContext));

    status = grctxSetCtxswPmMode(pGpu, pGraphicsContext, pGr, pChannel, pmCtxswMode, pProfBase->pmaChIdx);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "failed to enable context switch mode: %d (status = 0x%x)\n",
                  pmCtxswMode, status);
        return status;
    }

    NV_PRINTF(LEVEL_INFO, "Exit\n");
    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

NV_STATUS
profilerCtxCleanupHwpmLegacy_IMPL(ProfilerCtx *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
#if RMCFG_MODULE_ENABLED(GR)
    NV_STATUS status = NV_OK;
    Graphics *pGr = GPU_GET_GR(pGpu);
    NvU32 pmCtxswMode;
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);
    Channel *pChannel;
    GraphicsContext *pGraphicsContext;

    NV_PRINTF(LEVEL_INFO, "Enter\n");

    // Retrieve channel from either bare channel or TSG handle
    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        CliGetChannelFromDualHandleRestricted(pProfBase->hClientTarget, pProfBase->hContext, &pChannel));

    NV_ASSERT_OK_OR_RETURN(
        grctxFromChannel(pChannel, &pGraphicsContext));

    pmCtxswMode = NV2080_CTRL_CTXSW_PM_MODE_NO_CTXSW;
    status = grctxSetCtxswPmMode(pGpu, pGraphicsContext, pGr, pChannel, pmCtxswMode, INVALID_PMA_CHANNEL_IDX);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "failed to enable context switch mode: %d (status = 0x%x)\n",
                  pmCtxswMode, status);
        return status;
    }

    NV_PRINTF(LEVEL_INFO, "Exit\n");
    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

NV_STATUS
profilerCtxSetupSmpc_IMPL(ProfilerCtx *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
#if RMCFG_MODULE_ENABLED(GR)
    NV_STATUS status = NV_OK;
    Graphics *pGr = GPU_GET_GR(pGpu);
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);
    Channel *pChannel;
    GraphicsContext *pGraphicsContext;

    NV_PRINTF(LEVEL_INFO, "Enter\n");

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        CliGetChannelFromDualHandleRestricted(pProfBase->hClientTarget, pProfBase->hContext, &pChannel));

    NV_ASSERT_OK_OR_RETURN(
        grctxFromChannel(pChannel, &pGraphicsContext));

    grSetGlobalSmpcMode_HAL(pGpu, pGr, NV_FALSE);

    status = grctxSetCtxswSmpcMode(pGpu, pGraphicsContext, pGr, NV2080_CTRL_CTXSW_SMPC_MODE_CTXSW);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "failed to enable SMPC context switch war (status = 0x%x)\n",
                  status);
        return status;
    }

    NV_PRINTF(LEVEL_INFO, "Exit\n");
    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

NV_STATUS
profilerCtxCleanupSmpc_IMPL(ProfilerCtx *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
#if RMCFG_MODULE_ENABLED(GR)
    NV_STATUS status = NV_OK;
    Graphics *pGr = GPU_GET_GR(pGpu);
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);
    Channel *pChannel;
    GraphicsContext *pGraphicsContext;

    NV_PRINTF(LEVEL_INFO, "Enter\n");

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        CliGetChannelFromDualHandleRestricted(pProfBase->hClientTarget, pProfBase->hContext, &pChannel));

    NV_ASSERT_OK_OR_RETURN(
        grctxFromChannel(pChannel, &pGraphicsContext));

    status = grctxSetCtxswSmpcMode(pGpu, pGraphicsContext, pGr, NV2080_CTRL_CTXSW_SMPC_MODE_NO_CTXSW);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "failed to disable SMPC context switch war (status = 0x%x)\n",
                  status);
        return status;
    }

    NV_PRINTF(LEVEL_INFO, "Exit\n");
    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}
#endif // RMCFG_CLASS_ENABLED(MAXWELL_PROFILER_CONTEXT)

/*
 * To be called on vGPU guest only
 * Profiler object will not be fully initialized on vGPU guest,
 * this request will be passed on to vGPU host.
 * Initialize pPmaStreamList on guest to store details PMA stream
 */
static NV_STATUS
_profilerDevConstructVgpuGuest
(
    ProfilerBase *pProfBase,
    RS_RES_ALLOC_PARAMS_INTERNAL *pParams
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfBase);
    HWPM_PMA_STREAM *pPmaStreamList = NULL;
    NvBool *pBindPointAllocated = NULL;

    // Allocate the pPmaStreamList to store info about memaddr buffer CPU mapping
    pPmaStreamList = portMemAllocNonPaged(sizeof(HWPM_PMA_STREAM) * pGpu->pHwpm->maxPmaChannels);
    if (pPmaStreamList == NULL)
    {
        return NV_ERR_NO_MEMORY;
    }

    portMemSet(pPmaStreamList, 0, sizeof(HWPM_PMA_STREAM) * pGpu->pHwpm->maxPmaChannels);

    pBindPointAllocated = portMemAllocNonPaged(sizeof(NvBool) * pGpu->pHwpm->maxPmaChannels);
    if (pBindPointAllocated == NULL)
    {
        portMemFree(pPmaStreamList);
        return NV_ERR_NO_MEMORY;
    }

    portMemSet(pBindPointAllocated, 0, sizeof(NvBool) * pGpu->pHwpm->maxPmaChannels);

    pProfBase->reservationScope = PM_RESERVATION_SCOPE_DEVICE;
    pProfBase->id = 0;
    pProfBase->pPmaStreamList = pPmaStreamList;
    pProfBase->pBindPointAllocated = pBindPointAllocated;
    pProfBase->pmaChIdx = INVALID_PMA_CHANNEL_IDX;

    return NV_OK;
}

NV_STATUS
profilerDevConstructState_VGPU
(
    ProfilerDev *pProfDev,
    CALL_CONTEXT *pCallContext,
    RS_RES_ALLOC_PARAMS_INTERNAL *pParams,
    PROFILER_CLIENT_PERMISSIONS clientPermissions
)
{
    OBJGPU          *pGpu       = GPU_RES_GET_GPU(pProfDev);
    ProfilerBase    *pProfBase  = staticCast(pProfDev, ProfilerBase);
    NV_STATUS       rmStatus    = NV_OK;

    NV_ASSERT_OK_OR_GOTO(rmStatus,
                         _profilerDevConstructVgpuGuest(pProfBase, pParams),
                         profilerDevConstruct_VGPU_EXIT);

    // Issue RPC to allocate Profiler object on vGPU host as well
    NV_RM_RPC_ALLOC_OBJECT(pGpu,
                           pCallContext->pClient->hClient,
                           pCallContext->pResourceRef->pParentRef->hResource,
                           pCallContext->pResourceRef->hResource,
                           MAXWELL_PROFILER_DEVICE,
                           pParams->pAllocParams,
                           rmStatus);

profilerDevConstruct_VGPU_EXIT:
    return rmStatus;
}

NV_STATUS
profilerDevConstructStateEpilogue_PHYSICAL
(
    ProfilerDev *pProfDev,
    CALL_CONTEXT *pCallContext,
    RS_RES_ALLOC_PARAMS_INTERNAL *pParams
)
{
    RsClient      *pRsClient = pCallContext->pClient;
    RsResourceRef *pParentRef;
    RS_ORDERED_ITERATOR it;
    NV_STATUS rmStatus = NV_OK;
    NvU32 i;
    NvU32 maxHsCredits;
    ProfilerBase *pProfBase = staticCast(pProfDev, ProfilerBase);
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfDev);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    NVB2CC_ALLOC_PARAMETERS *pNvB2ccAllocParams = pParams->pAllocParams;
    NvHandle hContext = 0;
    NvU32 swizzId = KMIGMGR_SWIZZID_INVALID;
    NvU32 numGpcs = gpuGetLitterValues_HAL(pGpu, NV2080_CTRL_GR_INFO_INDEX_LITTER_NUM_GPCS);
    NvU32 numFbps;
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);
    MemorySystem *pMemorySystem = GPU_GET_MEMORY_SYSTEM(pGpu);
    NvBool bSmcGpuPartitioningEnabled = IS_MIG_IN_USE(pGpu);
    HWPM_REGOP_SNAPSHOT_ELEM *pSnapBuffer = NULL;
    NvU32 snapBufferSize = 0;
    NV2080_CTRL_GPU_REG_OP *pRegopsScratch1 = NULL;
    NV2080_CTRL_GPU_REG_OP *pRegopsScratch2 = NULL;
    HWPM_PMA_STREAM *pPmaStreamList = NULL;
    NvBool *pBindPointAllocated = NULL;

    RMCFG_CLASS_ENABLED_OR_BAIL(MAXWELL_PROFILER_DEVICE);
    NV_PRINTF(LEVEL_INFO, "Enter\n");

    pParentRef = pCallContext->pResourceRef->pParentRef;
    NV_ASSERT_OR_RETURN((pParentRef->internalClassId == classId(Subdevice)),
        NV_ERR_INVALID_OBJECT_PARENT);

    if (pNvB2ccAllocParams->hClientTarget != 0)
    {
        KernelChannel *pKernelChannel;
        rmStatus = CliGetKernelChannel(pNvB2ccAllocParams->hClientTarget, pNvB2ccAllocParams->hContextTarget, &pKernelChannel);
        if (rmStatus != NV_OK)
        {
            RsResourceRef *pChanGrpRef;
            rmStatus = CliGetChannelGroup(pNvB2ccAllocParams->hClientTarget, pNvB2ccAllocParams->hContextTarget,
                                          &pChanGrpRef, NULL);
            if (rmStatus != NV_OK)
            {
                NV_PRINTF(LEVEL_ERROR, "can't get chId/chGrp from handle 0x%08x\n",
                    pNvB2ccAllocParams->hContextTarget);
                return NV_ERR_INVALID_ARGUMENT;
            }
        }
        hContext = pNvB2ccAllocParams->hContextTarget;
    }

    // Make sure there is no existing profiler instance on this client.
    it = clientRefOrderedIter(pRsClient, NULL, classId(ProfilerBase), NV_FALSE);
    while (clientRefOrderedIterNext(pRsClient, &it))
    {
        ProfilerBase *pProfExisting = dynamicCast(it.pResourceRef->pResource, ProfilerBase);
        if (pParams->hParent == pProfExisting->hSubDevice)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "failed: Active profiling session on the gpu.\n");
            return NV_ERR_STATE_IN_USE;
        }
    }

    if (bSmcGpuPartitioningEnabled)
    {
        if (!kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pRsClient->hClient))
        {
            MIG_INSTANCE_REF refProfiler;
            NV_ASSERT_OK_OR_RETURN(kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager,
                pRsClient->hClient, &refProfiler));
            if (pNvB2ccAllocParams->hClientTarget != 0)
            {
                MIG_INSTANCE_REF refProfilee;

                NV_ASSERT_OK_OR_RETURN(kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager,
                    pNvB2ccAllocParams->hClientTarget, &refProfilee));

                // make sure profiler and profilee are subscribed to same partition.
                NV_ASSERT_OR_RETURN(kmigmgrAreMIGReferencesSame(&refProfilee, &refProfiler), NV_ERR_INVALID_REQUEST);
                NV_ASSERT_OR_RETURN((refProfilee.pMIGComputeInstance != NULL) && (refProfiler.pMIGComputeInstance != NULL),
                     NV_ERR_INVALID_REQUEST);
            }
            swizzId = refProfiler.pKernelMIGGpuInstance->swizzId;
        }
        else
        {
            const NvU32 numRegops = NVB0CC_REGOPS_MAX_COUNT;

            pRegopsScratch1 = portMemAllocNonPaged(numRegops*sizeof(*pRegopsScratch1));
            if (pRegopsScratch1 == NULL)
            {
                NV_ASSERT(0);
                rmStatus = NV_ERR_NO_MEMORY;
                goto profilerDevConstruct_EXIT;
            }
            portMemSet(pRegopsScratch1, 0, numRegops*sizeof(*pRegopsScratch1));

            pRegopsScratch2 = portMemAllocNonPaged(numRegops*sizeof(*pRegopsScratch2));
            if (pRegopsScratch2 == NULL)
            {
                NV_ASSERT(0);
                rmStatus = NV_ERR_NO_MEMORY;
                goto profilerDevConstruct_EXIT;
            }
            portMemSet(pRegopsScratch2, 0, numRegops*sizeof(*pRegopsScratch2));
        }

        snapBufferSize = NVB0CC_REGOPS_MAX_COUNT;
        pSnapBuffer = portMemAllocNonPaged(snapBufferSize*sizeof(*pSnapBuffer));
        if (pSnapBuffer == NULL)
        {
            NV_ASSERT(0);
            rmStatus = NV_ERR_NO_MEMORY;
            goto profilerDevConstruct_EXIT;
        }
        portMemSet(pSnapBuffer, 0, snapBufferSize*sizeof(*pSnapBuffer));
    }

    pPmaStreamList = portMemAllocNonPaged(sizeof(HWPM_PMA_STREAM) * pGpu->pHwpm->maxPmaChannels);
    NV_CHECK_OR_ELSE(LEVEL_ERROR, (pPmaStreamList != NULL), rmStatus = NV_ERR_NO_MEMORY; goto profilerDevConstruct_EXIT);
    portMemSet(pPmaStreamList, 0, sizeof(HWPM_PMA_STREAM) * pGpu->pHwpm->maxPmaChannels);

    pBindPointAllocated = portMemAllocNonPaged(sizeof(NvBool) * pGpu->pHwpm->maxPmaChannels);
    NV_CHECK_OR_ELSE(LEVEL_ERROR, (pBindPointAllocated != NULL), rmStatus = NV_ERR_NO_MEMORY; goto profilerDevConstruct_EXIT);
    portMemSet(pBindPointAllocated, 0, sizeof(NvBool) * pGpu->pHwpm->maxPmaChannels);


    NV_ASSERT_OK_OR_GOTO(rmStatus,
        _profilerAllocReservationInfo(pProfBase, pGpu, pGpu->pHwpm),
        profilerDevConstruct_EXIT);

#if RMCFG_MODULE_ENABLED(GRMGR)
    if (pGrMgr != NULL)
    {
        NV_ASSERT_OK_OR_GOTO(rmStatus,
            grmgrGetPartitionGpcCount(pGpu, pGrMgr, pRsClient->hClient, &numGpcs),
            profilerDevConstruct_EXIT);
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)

    maxHsCredits = hwpmGetMaxHighSpeedStreamingCredits_HAL(pGpu, pHwpm);
    numFbps = 0;
    if (bSmcGpuPartitioningEnabled && !kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pRsClient->hClient))
    {
        MIG_INSTANCE_REF ref;
        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager, pRsClient->hClient, &ref));
        numFbps = nvPopCount64(ref.pKernelMIGGpuInstance->pMIGGpuInstance->physFbpMask);
        if (pGpu->pHwpm->maxPmaChannels > 1)
        {
            maxHsCredits = (maxHsCredits*numGpcs)/pGpu->pHwpm->maxPmaChannels;
        }
    }
    else
    {
        numFbps = (pMemorySystem->bGetActiveFbpsWarBug2762001Def ?
                   nvPopCount32(memsysGetActiveFBPs_HAL(pGpu, pMemorySystem)) : 0);
    }

    pProfBase->reservationScope = PM_RESERVATION_SCOPE_DEVICE;
    pProfBase->id = 0;
    pProfBase->hClient = pRsClient->hClient;
    pProfBase->hSubDevice = pParentRef->hResource;
    pProfBase->swizzId = swizzId;
    pProfBase->numGpcs = numGpcs;
    pProfBase->numFbps = numFbps;
    pProfBase->bSmcGpuPartitioningEnabled = bSmcGpuPartitioningEnabled;
    pProfBase->pSnapBuffer = pSnapBuffer;
    pProfBase->snapBufferSize = snapBufferSize;
    pProfBase->pRegopsScratch1 = pRegopsScratch1;
    pProfBase->pRegopsScratch2 = pRegopsScratch2;
    pProfBase->pPmaStreamList = pPmaStreamList;
    pProfBase->pBindPointAllocated = pBindPointAllocated;
    pProfBase->pmaChIdx = INVALID_PMA_CHANNEL_IDX;
    pProfBase->maxHsCredits = maxHsCredits;

    for (i = 0; i < HWPM_REGISTER_TYPE_COUNT; i++)
    {
        pProfBase->regOpType[i] = NV2080_CTRL_GPU_REG_OP_TYPE_GLOBAL;
    }

    for (i = 0; i < PM_RESOURCE_TYPE_COUNT; i++)
    {
        pProfBase->ctxsw[i] = NV_FALSE;
    }

    pProfBase->hClientTarget = pNvB2ccAllocParams->hClientTarget;
    pProfBase->hContext = hContext;

    NV_PRINTF(LEVEL_INFO, "Device-level profiler object constructed.\n");

profilerDevConstruct_EXIT:
    if (rmStatus != NV_OK)
    {
        portMemFree(pSnapBuffer);
        portMemFree(pRegopsScratch1);
        portMemFree(pRegopsScratch2);
        portMemFree(pPmaStreamList);
        portMemFree(pBindPointAllocated);
    }
    return rmStatus;
}

NV_STATUS
profilerDevSetupHwpmLegacy_IMPL(ProfilerDev *pProf, POBJGPU pGpu, POBJHWPM pHwpm, NvBool bStreamout)
{
    NV_STATUS status = NV_OK;
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);

    if (pProfBase->ctxsw[PM_RESOURCE_TYPE_HWPM_LEGACY])
    {
#if RMCFG_MODULE_ENABLED(GR)
        Graphics *pGr = GPU_GET_GR(pGpu);
        Channel *pChannel;
        GraphicsContext *pGraphicsContext;
        NvU32 pmCtxswMode;
        pmCtxswMode = bStreamout ? NV2080_CTRL_CTXSW_PM_MODE_STREAM_OUT_CTXSW : NV2080_CTRL_CTXSW_PM_MODE_CTXSW;

        // Retrieve channel from either bare channel or TSG handle
        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            CliGetChannelFromDualHandleRestricted(pProfBase->hClientTarget, pProfBase->hContext, &pChannel));

        NV_ASSERT_OK_OR_RETURN(
            grctxFromChannel(pChannel, &pGraphicsContext));

        status = grctxSetCtxswPmMode(pGpu, pGraphicsContext, pGr, pChannel, pmCtxswMode, pProfBase->pmaChIdx);
        if (status != NV_OK)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "failed to enable context switch mode: %d (status = 0x%x)\n",
                      pmCtxswMode, status);
            return status;
        }
#else
        return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
    }
    else
    {
        hwpmInitCau_HAL(pGpu, pHwpm, pProfBase);
        hwpmInitPmmRegisters_HAL(pGpu, pHwpm, pProfBase);
        hwpmLoadPmmProdValues_HAL(pGpu, pHwpm, pProfBase->hClient);
    }

    return status;

}

NV_STATUS
profilerDevCleanupHwpmLegacy_IMPL(ProfilerDev *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
    NV_STATUS status = NV_OK;
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);

    if (pProfBase->ctxsw[PM_RESOURCE_TYPE_HWPM_LEGACY])
    {
#if RMCFG_MODULE_ENABLED(GR)
        Graphics *pGr = GPU_GET_GR(pGpu);
        Channel *pChannel;
        GraphicsContext *pGraphicsContext;
        NvU32 pmCtxswMode = NV2080_CTRL_CTXSW_PM_MODE_NO_CTXSW;

        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            CliGetChannelFromDualHandleRestricted(pProfBase->hClientTarget, pProfBase->hContext, &pChannel));

        NV_ASSERT_OK_OR_RETURN(
            grctxFromChannel(pChannel, &pGraphicsContext));

        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grctxSetCtxswPmMode(pGpu, pGraphicsContext, pGr, pChannel, pmCtxswMode, INVALID_PMA_CHANNEL_IDX));
#else
        return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
    }

    return status;
}

static NV_STATUS
_execRegopsHelper_Bar0
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount,
    NvBool bDeviceOnly,
    NvHandle hClient,
    NvBool *validCtxLevelRegops
)
{
    NvU32 i;
    NvU32 regOffset;
    NV_STATUS status = NV_OK;
#if RMCFG_MODULE_ENABLED(GR)
    NvBool bGrAccess;
    NvBool bFullDeviceProfiling;
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);
    GR_IO_APERTURE *pGrAperture;
    NvU64 bar0MapOffset;
    NvU32 bar0MapSize;

    NV_ASSERT_OR_RETURN(pGrMgr != NULL, NV_ERR_INVALID_STATE);
    NV_ASSERT_OK_OR_RETURN(
        grmgrGetGrBar0MapInfo_HAL(pGpu, pGrMgr, &bar0MapOffset, &bar0MapSize));

    bFullDeviceProfiling = kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, hClient);
    //
    // For full device profiling, GR aperture is selected based on the register offset, but
    // for all other usecases, it is non-legacy GR aperture.
    //
    if (!bFullDeviceProfiling)
    {
        Graphics *pGr = GPU_GET_GR(pGpu);
        pGrAperture = &pGr->ioApertureNonZeroBased;
    }
    else
    {
        pGrAperture = pGrMgr->pPhysGrMgr->pLegacyGrAperture;
    }
#endif // RMCFG_MODULE_ENABLED(GR)

    *validCtxLevelRegops = NV_FALSE;
    for (i = 0; i < regOpCount; i++)
    {
#if RMCFG_MODULE_ENABLED(GR)
        NvBool bLegacyAccess;
#endif // RMCFG_MODULE_ENABLED(GR)
        // only perform register operation if it has passed validation.
        if (pRegOps[i].regStatus != NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS)
            continue;

         // perform context level regops only if caller is not limiting to device.
         if (REGOP_TYPE_IS_GR_CTX(pRegOps[i].regType))
         {
             *validCtxLevelRegops = NV_TRUE;
             if (bDeviceOnly)
                 continue;
         }
         // perform global regops only if caller is not limiting to context.
         if (!REGOP_TYPE_IS_GR_CTX(pRegOps[i].regType) && !bDeviceOnly)
            continue;

        regOffset = pRegOps[i].regOffset;

#if RMCFG_MODULE_ENABLED(GR)
        bLegacyAccess = NV_FALSE;
        if (bFullDeviceProfiling)
        {
            // SYS pipe perfmuxes require non-legacy GR aperture, everything else is legacy GR aperture.
            if (hwpmIsRegOffsetSysPipePerfmux_HAL(pGpu, pHwpm, regOffset))
            {
                Graphics *pGr = GPU_GET_GR(pGpu);
                pGrAperture = &pGr->ioApertureNonZeroBased;
            }
            else
            {
                pGrAperture = pGrMgr->pPhysGrMgr->pLegacyGrAperture;
                bLegacyAccess = NV_TRUE;
            }
        }

        bGrAccess = REG_VALID(&pGrAperture->aperture, regOffset - (NvU32)bar0MapOffset);
#endif // RMCFG_MODULE_ENABLED(GR)

        switch (pRegOps[i].regOp)
        {
            case NV2080_CTRL_GPU_REG_OP_READ_32:
            case NV2080_CTRL_GPU_REG_OP_READ_64:
            {
#if RMCFG_MODULE_ENABLED(GR)
                if (bGrAccess)
                {
                    // Legacy GR aperture access requires offset to be adjusted for pgraph base offset.
                    if (bLegacyAccess)
                    {
                        pRegOps[i].regValueLo = REG_RD32(&pGrAperture->aperture, regOffset - (NvU32)bar0MapOffset);
                    }
                    else
                    {
                        pRegOps[i].regValueLo = REG_RD32(&pGrAperture->aperture, regOffset);
                    }
                }
                else
#endif // RMCFG_MODULE_ENABLED(GR)
                {
                    pRegOps[i].regValueLo = GPU_REG_RD32(pGpu, regOffset);
                }

                if (pRegOps[i].regOp == NV2080_CTRL_GPU_REG_OP_READ_64)
                {
#if RMCFG_MODULE_ENABLED(GR)
                    if (bGrAccess)
                    {
                        if (bLegacyAccess)
                        {
                            pRegOps[i].regValueHi = REG_RD32(&pGrAperture->aperture, regOffset + 4 - (NvU32)bar0MapOffset);
                        }
                        else
                        {
                            pRegOps[i].regValueHi = REG_RD32(&pGrAperture->aperture, regOffset + 4);
                        }
                    }
                    else
#endif // RMCFG_MODULE_ENABLED(GR)
                    {
                        pRegOps[i].regValueHi = GPU_REG_RD32(pGpu, regOffset + 4);
                    }
                }
                else
                {
                    pRegOps[i].regValueHi = 0;
                }

                NV_PRINTF(LEVEL_INFO,
                          "reg_op_read: offset 0x%x value 0x%x:0x%x\n",
                          regOffset, pRegOps[i].regValueLo,
                          pRegOps[i].regValueHi);
                break;
            }
            case NV2080_CTRL_GPU_REG_OP_WRITE_32:
            case NV2080_CTRL_GPU_REG_OP_WRITE_64:
            {
                Nvlink *pNvlink = GPU_GET_NVLINK(pGpu);
                NvU32 data32;
                NvU32 data32Hi;

                if (pRegOps[i].regAndNMaskLo == 0xFFFFFFFF)
                {
                    data32 = pRegOps[i].regValueLo;
                }
                else
                {
#if RMCFG_MODULE_ENABLED(GR)
                    if (bGrAccess)
                    {
                        if (bLegacyAccess)
                        {
                            data32 = REG_RD32(&pGrAperture->aperture, regOffset - (NvU32)bar0MapOffset);
                        }
                        else
                        {
                            data32 = REG_RD32(&pGrAperture->aperture, regOffset);
                        }
                    }
                    else
#endif // RMCFG_MODULE_ENABLED(GR)
                    {
                        data32 = GPU_REG_RD32(pGpu, regOffset);
                    }

                    data32 &= ~pRegOps[i].regAndNMaskLo;
                    data32 |= pRegOps[i].regValueLo;
                }
                //
                // Avoid data to be written to include configuration
                // on shared NVLink throughput registers for reserved counters
                //
                if (pNvlink != NULL)
                {
                    nvlinkFilterReservedTpCounterConfig_HAL(pGpu, pNvlink,
                                                            regOffset, &data32);
                }

#if RMCFG_MODULE_ENABLED(GR)
                if (bGrAccess)
                {
                    if (bLegacyAccess)
                    {
                        REG_WR32_UC(&pGrAperture->aperture, regOffset - (NvU32)bar0MapOffset, data32);
                    }
                    else
                    {
                        REG_WR32_UC(&pGrAperture->aperture, regOffset, data32);
                    }
                }
                else
#endif // RMCFG_MODULE_ENABLED(GR)
                {
                    GPU_REG_WR32_UC(pGpu, regOffset, data32);
                }

                data32Hi = 0;
                if (pRegOps[i].regOp == NV2080_CTRL_GPU_REG_OP_WRITE_64)
                {
                    if (pRegOps[i].regAndNMaskHi == 0xFFFFFFFF)
                    {
                        data32Hi = pRegOps[i].regValueHi;
                    }
                    else
                    {
#if RMCFG_MODULE_ENABLED(GR)
                        if (bGrAccess)
                        {
                            if (bLegacyAccess)
                            {
                                data32Hi = REG_RD32(&pGrAperture->aperture, regOffset - (NvU32)bar0MapOffset + 4);
                            }
                            else
                            {
                                data32Hi = REG_RD32(&pGrAperture->aperture, regOffset + 4);
                            }
                        }
                        else
#endif // RMCFG_MODULE_ENABLED(GR)
                        {
                            data32Hi = GPU_REG_RD32(pGpu, regOffset + 4);
                        }

                        data32Hi &= ~pRegOps[i].regAndNMaskHi;
                        data32Hi |= pRegOps[i].regValueHi;
                    }

#if RMCFG_MODULE_ENABLED(GR)
                    if (bGrAccess)
                    {
                        if (bLegacyAccess)
                        {
                            REG_WR32_UC(&pGrAperture->aperture, regOffset - (NvU32)bar0MapOffset + 4, data32Hi);
                        }
                        else
                        {
                            REG_WR32_UC(&pGrAperture->aperture, regOffset + 4, data32Hi);
                        }
                    }
                    else
#endif // RMCFG_MODULE_ENABLED(GR)
                    {
                        GPU_REG_WR32_UC(pGpu, regOffset + 4, data32Hi);
                    }
                }
                NV_PRINTF(LEVEL_INFO,
                          "reg_op_write: offset 0x%x value 0x%x:0x%x\n",
                          regOffset, data32, data32Hi);
                break;
            }
            default:
            {
                NV_ASSERT(0);
                break;
            }
        }
    }

    return status;
}

static NV_STATUS
_execCtxRegopsHelper
(
    ProfilerBase *pProf,
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount
)
{
#if RMCFG_MODULE_ENABLED(GR)
    NV_STATUS status = NV_OK;
    Channel *pChannel;
    Graphics *pGr = GPU_GET_GR(pGpu);
    RMTIMEOUT timeout;
    NvBool validCtxLevelRegops = NV_FALSE;

    NV_ASSERT_OK_OR_RETURN(_profilerGetChannel(pProf, pGpu, pHwpm, &pChannel));

    threadStateResetTimeout(pGpu);
    gpuSetTimeout(pGpu, GPU_TIMEOUT_DEFAULT, &timeout, 0);

    NV_ASSERT_OK_OR_RETURN(grStopCtxsw_HAL(pGpu, pGr));

    if (grIsChannelResident(pGpu, pGr, pChannel))
    {
        NV_ASSERT_OK_OR_GOTO(status,
            _execRegopsHelper_Bar0(pGpu, pHwpm, pRegOps, regOpCount, NV_FALSE, pProf->hClient, &validCtxLevelRegops),
            _execCtxRegopsHelper_EXIT);
    }
    else
    {
        NV_ASSERT_OK_OR_GOTO(status,
            gpuExecGrCtxRegops_HAL(pGpu, pGr, channelGetKernelChannel(pChannel), pRegOps, regOpCount, &timeout, NV_FALSE),
            _execCtxRegopsHelper_EXIT);
    }

_execCtxRegopsHelper_EXIT:
    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, grStartCtxsw_HAL(pGpu, pGr));
    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

NV_STATUS
profilerDevExecRegopsInternal_IMPL
(
    ProfilerDev *pProf,
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount
)
{
    NV_STATUS status = NV_OK;
    NvBool validCtxLevelRegops = NV_FALSE;
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);

    status =  _execRegopsHelper_Bar0(pGpu, pHwpm, pRegOps, regOpCount, NV_TRUE, pProfBase->hClient, &validCtxLevelRegops);
    if (status != NV_OK)
    {
        return status;
    }

    if (validCtxLevelRegops)
    {
        status = _execCtxRegopsHelper(pProfBase, pGpu, pHwpm, pRegOps, regOpCount);
        if (status != NV_OK)
        {
            return status;
        }
    }

    return status;
}

NV_STATUS
profilerDevExecRegops_IMPL
(
    ProfilerDev *pProf,
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount,
    NVB0CC_REGOPS_MODE mode,
    NvBool *pAllPassed
)
{
    NV_STATUS status = NV_OK;
    NvBool validCtxLevelRegops = NV_FALSE;
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);

    *pAllPassed = NV_TRUE;
    status =  _execRegopsHelper_Bar0(pGpu, pHwpm, pRegOps, regOpCount, NV_TRUE, pProfBase->hClient, &validCtxLevelRegops);
    if (status != NV_OK)
    {
        return status;
    }

    // handle context level regops if caller has requested mixed (context + device) regops.
    if (validCtxLevelRegops)
    {
        *pAllPassed = NV_FALSE;
        status = _profilerBaseValidateHwpmContextOffsets(pProfBase, pGpu, pHwpm, mode, pRegOps, regOpCount, pAllPassed);
        if (status != NV_OK)
        {
            NV_PRINTF(LEVEL_ERROR, "Invalid context offset: 0x%08x\n", status);
            return status;
        }

        status = _execCtxRegopsHelper(pProfBase, pGpu, pHwpm, pRegOps, regOpCount);
        if (status != NV_OK)
        {
            return status;
        }
    }

    return status;
}

#if RMCFG_CLASS_ENABLED(MAXWELL_PROFILER_CONTEXT)
NV_STATUS
profilerCtxExecRegops_IMPL
(
    ProfilerCtx *pProf,
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount,
    NVB0CC_REGOPS_MODE mode,
    NvBool *pAllPassed
)
{
#if RMCFG_MODULE_ENABLED(GR)
    NV_STATUS status = NV_OK;
    Graphics *pGr = GPU_GET_GR(pGpu);
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);

    *pAllPassed = NV_FALSE;
    status = _profilerBaseValidateHwpmContextOffsets(pProfBase, pGpu, pHwpm, mode, pRegOps, regOpCount, pAllPassed);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "Invalid context offset: 0x%08x\n", status);
        return status;
    }

    NV_ASSERT_OK_OR_RETURN(grStopCtxsw_HAL(pGpu, pGr));

    NV_ASSERT_OK_OR_GOTO(status,
        profilerBaseExecRegopsInternal(staticCast(pProf, ProfilerBase), pGpu, pHwpm, pRegOps, regOpCount),
        profilerCtxExecRegops_EXIT);

profilerCtxExecRegops_EXIT:
    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, grStartCtxsw_HAL(pGpu, pGr));

    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}
#endif // RMCFG_CLASS_ENABLED(MAXWELL_PROFILER_CONTEXT)

NV_STATUS
profilerDevSetupSmpc_IMPL(ProfilerDev *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
#if RMCFG_MODULE_ENABLED(GR)
    NV_STATUS status = NV_OK;
    Graphics *pGr = GPU_GET_GR(pGpu);
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);

    if (pProfBase->ctxsw[PM_RESOURCE_TYPE_SMPC])
    {
        Channel *pChannel;
        GraphicsContext *pGraphicsContext;

        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            CliGetChannelFromDualHandleRestricted(pProfBase->hClientTarget, pProfBase->hContext, &pChannel));

        NV_ASSERT_OK_OR_RETURN(
            grctxFromChannel(pChannel, &pGraphicsContext));

        grSetGlobalSmpcMode_HAL(pGpu, pGr, NV_FALSE);

        status = grctxSetCtxswSmpcMode(pGpu, pGraphicsContext, pGr, NV2080_CTRL_CTXSW_SMPC_MODE_CTXSW);
        if (status != NV_OK)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "failed to enable SMPC context switch war (status = 0x%x)\n",
                      status);
            return status;
        }
    }
    else
    {
        status = grSetGlobalSmpcMode_HAL(pGpu, pGr, NV_TRUE);
        if (status != NV_OK)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "failed to enable SMPC global mode (status = 0x%x)\n",
                      status);
            return status;
        }
    }

    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

NV_STATUS
profilerDevCleanupSmpc_IMPL(ProfilerDev *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
#if RMCFG_MODULE_ENABLED(GR)
    NV_STATUS status = NV_OK;
    Graphics *pGr = GPU_GET_GR(pGpu);
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);

    if (pProfBase->ctxsw[PM_RESOURCE_TYPE_SMPC])
    {
        Channel *pChannel;
        GraphicsContext *pGraphicsContext;

        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            CliGetChannelFromDualHandleRestricted(pProfBase->hClientTarget, pProfBase->hContext, &pChannel));

        NV_ASSERT_OK_OR_RETURN(
            grctxFromChannel(pChannel, &pGraphicsContext));


        status = grctxSetCtxswSmpcMode(pGpu, pGraphicsContext, pGr, NV2080_CTRL_CTXSW_SMPC_MODE_NO_CTXSW);
        if (status != NV_OK)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "failed to disable SMPC context switch war (status = 0x%x)\n",
                      status);
            return status;
        }
    }
    else
    {
        status = grSetGlobalSmpcMode_HAL(pGpu, pGr, NV_FALSE);
        if (status != NV_OK)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "failed to disable SMPC global mode (status = 0x%x)\n",
                      status);
            return status;
        }
    }

    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

static NV_STATUS
_profDisableHwpmSlcg
(
    ProfilerBase *pProf,
    NvBool disable
)
{
    NV_STATUS status = NV_OK;
#if RMCFG_MODULE_ENABLED(REFCNT)
    POBJGPU pGpu = GPU_RES_GET_GPU(pProf);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    POBJREFCNT pRefcnt;

    // Temporary until open source split of profilerBase is completed.
    if (IS_GSP_CLIENT(pGpu))
    {
        return NV_OK;
    }

    // If the the power feature has been forced off by the registry, we must ignore enable/disable requests.
    if (NV_RM_POWER_FEATURE_OFF == gpuPowerFeatureState(pGpu, POWER_FEATURE_TYPE_SLCG, ENG_PERF))
    {
        return NV_OK;
    }

    pRefcnt = pHwpm->powerFeatureRefcnts.slcg;
    if (pRefcnt == NULL)
    {
        status = NV_ERR_INVALID_STATE;
        goto _profDisableHwpmSlcg_EXIT;
    }

    if (disable)
    {
        status = refcntRequestReference(pRefcnt, pProf->profilerId, REFCNT_STATE_DISABLED, NV_FALSE);
    }
    else
    {
        status = refcntReleaseReferences(pRefcnt, pProf->profilerId, NV_FALSE);
    }

_profDisableHwpmSlcg_EXIT:
#endif
    return status;
}

static NV_STATUS
_profDisableHwpmFlcg
(
    ProfilerBase *pProf,
    NvBool disable
)
{
    NV_STATUS status = NV_OK;
#if RMCFG_MODULE_ENABLED(REFCNT)
    POBJGPU pGpu = GPU_RES_GET_GPU(pProf);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    POBJREFCNT pRefcnt;

    // Temporary until open source split of profilerBase is completed.
    if (IS_GSP_CLIENT(pGpu))
    {
        return NV_OK;
    }

    pRefcnt = pHwpm->powerFeatureRefcnts.hwpmFlcg;
    if (pRefcnt == NULL)
    {
        status = NV_ERR_INVALID_STATE;
        goto exit;
    }

    if (disable)
    {
        status = refcntRequestReference(pRefcnt, pProf->profilerId, REFCNT_STATE_DISABLED, NV_FALSE);
    }
    else
    {
        status = refcntReleaseReferences(pRefcnt, pProf->profilerId, NV_FALSE);
    }

exit:
#endif
    return status;
}

static NV_STATUS
_profSetupHwpmState
(
    ProfilerBase *pProf,
    NvBool setup
)
{
    NV_STATUS status = NV_OK;
#if RMCFG_MODULE_ENABLED(REFCNT)
    POBJGPU pGpu = GPU_RES_GET_GPU(pProf);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    POBJREFCNT pRefcnt = pHwpm->pHwpmStateSetupRefcnt;

    // Temporary until open source split of profilerBase is completed.
    if (IS_GSP_CLIENT(pGpu))
    {
        return NV_OK;
    }

    if (pRefcnt == NULL)
    {
        status = NV_ERR_INVALID_STATE;
        goto _profSetupHwpmState_EXIT;
    }

    if (setup)
    {
        NV_ASSERT_OK_OR_GOTO(status,
            refcntRequestReference(pRefcnt, pProf->profilerId, REFCNT_STATE_ENABLED, NV_FALSE),
            _profSetupHwpmState_EXIT);
    }
    else
    {
        NV_ASSERT_OK_OR_GOTO(status,
            refcntReleaseReferences(pRefcnt, pProf->profilerId, NV_FALSE),
            _profSetupHwpmState_EXIT);
    }

_profSetupHwpmState_EXIT:
#endif
    return status;
}

static NV_STATUS
_profDestructFineGrainedDynamicAllowlists
(
    ProfilerBase *pProf
)
{
    NV_STATUS status = NV_OK;

    portMemFree(pProf->dynamicAllowlist.pGrPerfmuxesRanges);
    pProf->dynamicAllowlist.pGrPerfmuxesRanges = NULL;
    pProf->dynamicAllowlist.grPerfmuxesRangesSize = 0;

    portMemFree(pProf->dynamicAllowlist.pGrPerfmonsRanges);
    pProf->dynamicAllowlist.pGrPerfmonsRanges = NULL;
    pProf->dynamicAllowlist.grPerfmonsRangesSize = 0;

    portMemFree(pProf->dynamicAllowlist.pSysPerfmuxesRanges);
    pProf->dynamicAllowlist.pSysPerfmuxesRanges = NULL;
    pProf->dynamicAllowlist.sysPerfmuxesRangesSize = 0;

    portMemFree(pProf->dynamicAllowlist.pSysPerfmonsRanges);
    pProf->dynamicAllowlist.pSysPerfmonsRanges = NULL;
    pProf->dynamicAllowlist.sysPerfmonsRangesSize = 0;

    portMemFree(pProf->dynamicAllowlist.pMemPerfmuxesRanges);
    pProf->dynamicAllowlist.pMemPerfmuxesRanges = NULL;
    pProf->dynamicAllowlist.memPerfmuxesRangesSize = 0;

    portMemFree(pProf->dynamicAllowlist.pMemPerfmonsRanges);
    pProf->dynamicAllowlist.pMemPerfmonsRanges = NULL;
    pProf->dynamicAllowlist.memPerfmonsRangesSize = 0;

    portMemSet(pProf->dynamicAllowlist.validPerfmonsRegTypes, 0, sizeof(NvBool)*HWPM_REGISTER_TYPE_COUNT);
    portMemSet(pProf->dynamicAllowlist.validPerfmuxesRegTypes, 0, sizeof(NvBool)*HWPM_REGISTER_TYPE_COUNT);
    return status;
}

static NV_STATUS
_profConstructFineGrainedDynamicAllowlists
(
    ProfilerBase *pProf
)
{
    NV_STATUS status = NV_OK;
    POBJGPU pGpu = GPU_RES_GET_GPU(pProf);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    NvBool *validPerfmonsRegTypes = pProf->dynamicAllowlist.validPerfmonsRegTypes;
    NvBool *validPerfmuxesRegTypes = pProf->dynamicAllowlist.validPerfmuxesRegTypes;
    NvU32 swizzId = pProf->swizzId;

    if (((pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE) &&
         pProf->permissions.device.canAccessSysPerfmons) ||
        ((pProf->reservationScope == PM_RESERVATION_SCOPE_CONTEXT) &&
         pProf->permissions.context.canAccessSysPerfmons))
    {
        NV_ASSERT_OK_OR_GOTO(status,
            hwpmConstructPmAreaSysPerfmuxesAllowlist_HAL(pGpu, pHwpm, swizzId, NV_TRUE, validPerfmuxesRegTypes,
                &pProf->dynamicAllowlist.pSysPerfmuxesRanges, &pProf->dynamicAllowlist.sysPerfmuxesRangesSize),
            _profConstructFineGrainedDynamicAllowlists_EXIT);

        NV_ASSERT_OK_OR_GOTO(status,
            hwpmConstructPmAreaSysPerfmonsAllowlist_HAL(pGpu, pHwpm, swizzId, NV_FALSE, validPerfmonsRegTypes,
                &pProf->dynamicAllowlist.pSysPerfmonsRanges, &pProf->dynamicAllowlist.sysPerfmonsRangesSize),
            _profConstructFineGrainedDynamicAllowlists_EXIT);
    }

    if (((pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE) &&
         pProf->permissions.device.canAccessGrPerfmons) ||
        ((pProf->reservationScope == PM_RESERVATION_SCOPE_CONTEXT) &&
         pProf->permissions.context.canAccessGrPerfmons))
    {
        NV_ASSERT_OK_OR_GOTO(status,
            hwpmConstructPmAreaGrPerfmuxesAllowlist_HAL(pGpu, pHwpm, swizzId, NV_TRUE, validPerfmuxesRegTypes,
                &pProf->dynamicAllowlist.pGrPerfmuxesRanges, &pProf->dynamicAllowlist.grPerfmuxesRangesSize),
            _profConstructFineGrainedDynamicAllowlists_EXIT);

        NV_ASSERT_OK_OR_GOTO(status,
            hwpmConstructPmAreaGrPerfmonsAllowlist_HAL(pGpu, pHwpm, swizzId, pProf->numGpcs, NV_FALSE,
                validPerfmonsRegTypes, &pProf->dynamicAllowlist.pGrPerfmonsRanges,
                &pProf->dynamicAllowlist.grPerfmonsRangesSize),
            _profConstructFineGrainedDynamicAllowlists_EXIT);
    }

    if (((pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE) &&
         pProf->permissions.device.canAccessMemPerfmons) ||
        ((pProf->reservationScope == PM_RESERVATION_SCOPE_CONTEXT) &&
         pProf->permissions.context.canAccessMemPerfmons))
    {
        NV_ASSERT_OK_OR_GOTO(status,
            hwpmConstructPmAreaMemPerfmuxesAllowlist_HAL(pGpu, pHwpm, swizzId, NV_TRUE, validPerfmuxesRegTypes,
                &pProf->dynamicAllowlist.pMemPerfmuxesRanges, &pProf->dynamicAllowlist.memPerfmuxesRangesSize),
            _profConstructFineGrainedDynamicAllowlists_EXIT);

        NV_ASSERT_OK_OR_GOTO(status,
            hwpmConstructPmAreaMemPerfmonsAllowlist_HAL(pGpu, pHwpm, swizzId, NV_FALSE, validPerfmonsRegTypes,
                &pProf->dynamicAllowlist.pMemPerfmonsRanges, &pProf->dynamicAllowlist.memPerfmonsRangesSize),
            _profConstructFineGrainedDynamicAllowlists_EXIT);
    }

_profConstructFineGrainedDynamicAllowlists_EXIT:
    if (status != NV_OK)
        _profDestructFineGrainedDynamicAllowlists(pProf);

    return status;
}

NV_STATUS
profilerBaseConstructState_IMPL
(
    ProfilerBase *pProf,
    CALL_CONTEXT *pCallContext,
    RS_RES_ALLOC_PARAMS_INTERNAL *pParams
)
{
    RsClient *pRsClient = pCallContext->pClient;

    pProf->profilerId = NV_REQUESTER_CLIENT_OBJECT(pRsClient->hClient, pCallContext->pResourceRef->hResource);

    return NV_OK;
}

/*
 * This function does the following:
 * 1. Initialize membytes buffer on guest, ensuring no membytes streamout is in progress.
 * 2. Issue RPC to vGPU host to idle PMA channel and trigger membytes streaming.
 * 3. If required, wait on guest until updated membytes value is received
 */
NV_STATUS profilerBaseQuiesceStreamout_IMPL(ProfilerBase *pProf, POBJGPU pGpu, OBJHWPM *pHwpm, NvU32 pmaChIdx)
{
    NV_STATUS rmStatus = NV_OK;
    CALL_CONTEXT *pCallContext = resservGetTlsCallContext();
    NVB0CC_CTRL_INTERNAL_QUIESCE_PMA_CHANNEL_PARAMS pmaIdleParams = {0};

    if (pProf->pPmaStreamList == NULL)
        return NV_ERR_INVALID_STATE;

    volatile NvU32 *pMemBytesAddr = NvP64_VALUE(pProf->pPmaStreamList[pmaChIdx].pNumBytesCpuAddr);

    if (pMemBytesAddr == NULL)
    {
        NV_PRINTF(LEVEL_ERROR, "Invalid MEM_BYTES_ADDR.\n");
        return NV_ERR_INVALID_STATE;
    }

    // Check if any membytes streamout is in progress
    if (*pMemBytesAddr == NVB0CC_AVAILABLE_BYTES_DEFAULT_VALUE)
    {
        // Complete any pending membytes streamout
        rmStatus = _profilerPollForUpdatedMembytes(pProf, pGpu, pHwpm, pmaChIdx);
    }

    *pMemBytesAddr = NVB0CC_AVAILABLE_BYTES_DEFAULT_VALUE;

    pmaIdleParams.pmaChannelIdx = pmaChIdx;

    // Issue RPC to quiesce PMA channel
    NV_RM_RPC_CONTROL(pGpu,
                      pCallContext->pClient->hClient,
                      pCallContext->pResourceRef->hResource,
                      NVB0CC_CTRL_CMD_INTERNAL_QUIESCE_PMA_CHANNEL,
                      &pmaIdleParams, sizeof(NVB0CC_CTRL_INTERNAL_QUIESCE_PMA_CHANNEL_PARAMS),
                      rmStatus);

    if (rmStatus != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR,"Waiting for PMA to be idle failed with error 0x%x\n",
                  rmStatus);
        return rmStatus;
    }

    // If membytes streaming was triggered, wait on guest for it to complete
    if (pmaIdleParams.bMembytesPollingRequired)
    {
        rmStatus = _profilerPollForUpdatedMembytes(pProf, pGpu, pHwpm, pmaChIdx);
    }

    return rmStatus;
}

void
profilerBaseDestructState_VGPU
(
    ProfilerBase *pProf
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProf);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    NvU32 pmaChIdx;
    CALL_CONTEXT *pCallContext = resservGetTlsCallContext();
    NV_STATUS rmStatus = NV_OK;

    if (pProf->pPmaStreamList == NULL)
        return;

    // Handle quiesce streamout on guest, then issue RPC to free Profiler
    // object on host, which will handle rest of the teardown
    for (pmaChIdx = 0; pmaChIdx < pHwpm->maxPmaChannels; pmaChIdx++)
    {
        if (!pProf->pPmaStreamList[pmaChIdx].bValid)
        {
            continue;
        }

        rmStatus = profilerBaseQuiesceStreamout(pProf, pGpu, pHwpm, pmaChIdx);
    }

    // Issue RPC to vGPU host to free Profiler object allocated on host
    NV_RM_RPC_FREE(pGpu,
                   pCallContext->pClient->hClient,
                   pCallContext->pResourceRef->pParentRef->hResource,
                   pCallContext->pResourceRef->hResource,
                   rmStatus);

    // Free membytes CPU mapping on guest
    for (pmaChIdx = 0; pmaChIdx < pHwpm->maxPmaChannels; pmaChIdx++)
    {
        if (!pProf->pPmaStreamList[pmaChIdx].bValid)
        {
            continue;
        }

        if (IS_SRIOV_FULL_GUEST(pGpu))
        {
            hwpmStreamoutFreePmaStream(pGpu, pHwpm, pProf->id,
                                       &pProf->pPmaStreamList[pmaChIdx], pmaChIdx);
            continue;
        }

        if (pProf->pPmaStreamList[pmaChIdx].pNumBytesCpuAddr != NvP64_NULL )
        {
            memdescUnmap(pProf->pPmaStreamList[pmaChIdx].pNumBytesBufDesc, NV_TRUE, osGetCurrentProcess(),
                         pProf->pPmaStreamList[pmaChIdx].pNumBytesCpuAddr,
                         pProf->pPmaStreamList[pmaChIdx].pNumBytesCpuAddrPriv);
        }

        if (pProf->pPmaStreamList[pmaChIdx].pNumBytesBufDesc != NULL )
        {
            memdescFree(pProf->pPmaStreamList[pmaChIdx].pNumBytesBufDesc);
            memdescDestroy(pProf->pPmaStreamList[pmaChIdx].pNumBytesBufDesc);
        }

        pProf->pPmaStreamList[pmaChIdx].bValid = NV_FALSE;
    }

    portMemFree(pProf->pPmaStreamList);
    pProf->pPmaStreamList = NULL;

    portMemFree(pProf->pBindPointAllocated);
    pProf->pBindPointAllocated = NULL;

    return;
}

void
profilerBaseDestructState_PHYSICAL
(
    ProfilerBase *pProf
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProf);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);
    NvBool bRestoreGr = NV_FALSE;
    NvU32  prevEngine = GR_INDEX_INVALID;
    NvU32 pmaChIdx;
    NvU32 i;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

#if RMCFG_MODULE_ENABLED(GRMGR)
    if (pProf->bSmcGpuPartitioningEnabled)
    {
        if (!kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProf->hClient))
        {
            NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = { 0 };

            grmgrCtrlRouteGR(pGpu, pGrMgr, pProf->hClient, &grRouteInfo, NULL, &prevEngine);
            bRestoreGr = NV_TRUE;
        }
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)

    if (pProf->bBound)
    {
        profilerBaseUnbindPmResources(pProf, pGpu, pHwpm);
    }

    if (pProf->pPmaStreamList != NULL)
    {
        for (pmaChIdx = 0; pmaChIdx < pHwpm->maxPmaChannels; pmaChIdx++)
        {
            if (pProf->pPmaStreamList[pmaChIdx].bValid)
            {
                profilerBaseFreePmaStream(pProf, pGpu, pHwpm, pmaChIdx);
            }
        }
    }

    if (pProf->reservationInfo[PM_RESOURCE_TYPE_HWPM_LEGACY].pInstReserved != NULL)
    {
        profilerBaseReleaseHwpmLegacy(pProf, pGpu, pHwpm);
    }

    if (pProf->reservationInfo[PM_RESOURCE_TYPE_SMPC].pInstReserved != NULL)
    {
        profilerBaseReleasePmAreaSmpc(pProf, pGpu, pHwpm);
    }

    if (pProf->reservationInfo[PM_RESOURCE_TYPE_PC_SAMPLER].pInstReserved != NULL)
    {
        profilerBaseReleasePmAreaPcSampler(pProf, pGpu, pHwpm);
    }

    for (i = 0; i < PM_RESOURCE_TYPE_COUNT; i++)
    {
        if (pProf->reservationInfo[i].pInstReserved != NULL)
        {
            NvU32 j;
            for (j = 0; j < pProf->reservationInfo[i].numInstances; j++)
            {
                if (pProf->reservationInfo[i].pInstReserved[j])
                {
                    profilerBaseReleaseReservation(pProf, pGpu, pHwpm, i, j);
                }
            }
        }
    }

#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine);
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)

    portMemFree(pProf->pSnapBuffer);
    pProf->pSnapBuffer = NULL;

    portMemFree(pProf->pRegopsScratch1);
    pProf->pRegopsScratch1 = NULL;

    portMemFree(pProf->pRegopsScratch2);
    pProf->pRegopsScratch2 = NULL;

    portMemFree(pProf->pPmaStreamList);
    pProf->pPmaStreamList = NULL;

    portMemFree(pProf->pBindPointAllocated);
    pProf->pBindPointAllocated = NULL;

    _profilerFreeReservationInfo(pProf, pGpu, pHwpm);

    NV_PRINTF(LEVEL_INFO, "Exit.\n");
    return;
}

NV_STATUS
profilerBaseAcquireReservation_IMPL(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, PM_RESOURCE_TYPE type, NvU32* pIdx)
{
    NV_STATUS status = NV_OK;
    POBJPMRESERVMGR pPmReservMgr = HWPM_GET_PMRESERVMGR(pGpu, pHwpm);
    PM_RESERVATION_SCOPE reservationScope = pProf->reservationScope;
    PM_RESERVATION_PARAMS params = {0};
    NvBool bReserved = NV_FALSE;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    params.hOwnerClient = pProf->hClient;
    params.reservationScope = reservationScope;
    params.resourceType = type;
    params.reservationId = pProf->id;
    params.canAccessAnyResource = pProf->permissions.canAccessAnyReservedPmRegister;

    NV_PRINTF(LEVEL_INFO,
              "hCLient: 0x%08x, scope: %d, type: %d, id:0x%llx.\n",
              pProf->hClient, reservationScope, type, pProf->id);

    status = pmReservMgrAddReservation(pPmReservMgr, pGpu, pHwpm, &params);
    if (status != NV_OK)
    {
        goto profilerBaseAcquireReservation_EXIT;
    }
    bReserved = NV_TRUE;

    if (pProf->reservationInfo[type].pInstReserved[params.resourceIdx])
    {
        status = NV_ERR_INVALID_STATE;
        goto profilerBaseAcquireReservation_EXIT;
    }

    *pIdx = params.resourceIdx;
    pProf->reservationInfo[type].pInstReserved[*pIdx] = NV_TRUE;

profilerBaseAcquireReservation_EXIT:
    if (status != NV_OK)
    {
        if (bReserved)
        {
            (void)pmReservMgrRemoveReservation(pPmReservMgr, pGpu, pHwpm, &params);
        }
    }
    NV_PRINTF(LEVEL_INFO, "Exit (status: 0x%08x).\n", status);
    return status;
}

NV_STATUS
profilerBaseReleaseReservation_IMPL(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, PM_RESOURCE_TYPE type, NvU32 idx)
{
    NV_STATUS status = NV_OK;
    POBJPMRESERVMGR pPmReservMgr = HWPM_GET_PMRESERVMGR(pGpu, pHwpm);
    PM_RESERVATION_PARAMS params = {0};

    NV_PRINTF(LEVEL_INFO, "Enter.\n");
    if ((idx >= pProf->reservationInfo[type].numInstances) ||
        !pProf->reservationInfo[type].pInstReserved[idx])
    {
        return NV_ERR_INVALID_REQUEST;
    }

    params.hOwnerClient = pProf->hClient;
    params.resourceType = type;
    params.reservationId = pProf->id;
    params.resourceIdx = idx;
    params.canAccessAnyResource = pProf->permissions.canAccessAnyReservedPmRegister;

    NV_PRINTF(LEVEL_INFO,
              "hCLient: 0x%08x, scope: %d, type: %d, id:0x%llx.\n",
              pProf->hClient, pProf->reservationScope, type, pProf->id);

    status = pmReservMgrRemoveReservation(pPmReservMgr, pGpu, pHwpm, &params);
    if (status != NV_OK)
    {
        goto profilerBaseReleaseReservation_EXIT;
    }
    pProf->reservationInfo[type].pInstReserved[idx] = NV_FALSE;

profilerBaseReleaseReservation_EXIT:
    NV_PRINTF(LEVEL_INFO, "Exit (status: 0x%08x).\n", status);
    return status;
}

NV_STATUS
profilerBaseReserveHwpmLegacy_IMPL(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, NvBool bCtxsw)
{
    NV_STATUS status = NV_OK;
    PM_RESOURCE_TYPE type = PM_RESOURCE_TYPE_HWPM_LEGACY;
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);
    NvBool bReserved = NV_FALSE;
    NvBool dynamicAllowlistsSetup = NV_FALSE;
    NvU32 resourceIdx;
    NvU32 i;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    if (pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE)
    {
        if (!pProf->permissions.device.canAccessPmaTriggerSlice ||
            (!pProf->permissions.device.canAccessMemPerfmons &&
             !pProf->permissions.device.canAccessSysPerfmons &&
             !pProf->permissions.device.canAccessGrPerfmons))
        {
            return NV_ERR_INSUFFICIENT_PERMISSIONS;
        }

        if (bCtxsw && (pProf->hContext == 0))
        {
            return NV_ERR_INVALID_REQUEST;
        }
    }

    if (pProf->reservationScope == PM_RESERVATION_SCOPE_CONTEXT)
    {
        if (!pProf->permissions.context.canAccessPmaTriggerSlice ||
            (!pProf->permissions.context.canAccessMemPerfmons &&
             !pProf->permissions.context.canAccessSysPerfmons &&
             !pProf->permissions.context.canAccessGrPerfmons))
        {
            return NV_ERR_INSUFFICIENT_PERMISSIONS;
        }
    }

    if (pProf->bBound)
    {
        return NV_ERR_INVALID_REQUEST;
    }

    NV_ASSERT_OK_OR_GOTO(status,
        profilerBaseAcquireReservation(pProf, pGpu, pHwpm, type, &resourceIdx),
        profilerBaseReserveHwpmLegacy_EXIT);
    bReserved = NV_TRUE;

    if (pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_FINE_GRAINED_RESOURCES_SUPPORTED))
    {
        NV_ASSERT_OK_OR_GOTO(status, _profConstructFineGrainedDynamicAllowlists(pProf),
            profilerBaseReserveHwpmLegacy_EXIT);
        dynamicAllowlistsSetup = NV_TRUE;
        if ((pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE) && bCtxsw)
        {
            for (i = 0; i < HWPM_REGISTER_TYPE_COUNT; i++)
            {
                if (pProf->dynamicAllowlist.validPerfmonsRegTypes[i] ||
                    pProf->dynamicAllowlist.validPerfmuxesRegTypes[i])
                    pProf->regOpType[i] = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
            }
        }

        if (pProf->bSmcGpuPartitioningEnabled)
        {
            if (!kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProf->hClient))
            {
                // for smc profiling, allocate maps for register offsets' translation.
                NV_ASSERT_OK_OR_GOTO(status,
                    hwpmConstructIndexMapInfo_HAL(pGpu, pHwpm, pGrMgr, pProf->hClient, pProf->swizzId,
                        pProf->numGpcs, &pProf->pMapInfo),
                    profilerBaseReserveHwpmLegacy_EXIT);
            }
        }
    }

    NV_ASSERT_OK_OR_GOTO(status,
        hwpmConstructCauAllowlistRanges_HAL(pGpu, pHwpm, pProf->swizzId, &pProf->dynamicAllowlist.pCauRanges,
            &pProf->dynamicAllowlist.cauRangesSize), profilerBaseReserveHwpmLegacy_EXIT);

    if (pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE)
    {
        if (bCtxsw)
        {
            pProf->regOpType[HWPM_REGISTER_TYPE_HWPM_PERFMON] = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
            pProf->regOpType[HWPM_REGISTER_TYPE_HWPM_ROUTER] = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
            pProf->regOpType[HWPM_REGISTER_TYPE_HWPM_PERFMUX] = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
            pProf->regOpType[HWPM_REGISTER_TYPE_CAU] = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
            if (!pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_PMA_STREAM_HAS_PMA_COMMAND_SLICE))
                pProf->regOpType[HWPM_REGISTER_TYPE_HWPM_PMA_TRIGGER] = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
            pProf->ctxsw[type] = NV_TRUE;
        }
    }

profilerBaseReserveHwpmLegacy_EXIT:
    if (status != NV_OK)
    {
        if (pProf->pMapInfo != NULL)
        {
            hwpmDestructIndexMapInfo_HAL(pGpu, pHwpm, pProf->pMapInfo);
            pProf->pMapInfo = NULL;
        }
        if (dynamicAllowlistsSetup)
        {
            _profDestructFineGrainedDynamicAllowlists(pProf);
        }
        if (pProf->dynamicAllowlist.pCauRanges != NULL)
        {
            portMemFree(pProf->dynamicAllowlist.pCauRanges);
            pProf->dynamicAllowlist.pCauRanges = NULL;
            pProf->dynamicAllowlist.cauRangesSize = 0;
        }
        if (bReserved)
        {
            profilerBaseReleaseReservation(pProf, pGpu, pHwpm, type, resourceIdx);
        }
    }
    NV_PRINTF(LEVEL_INFO, "Exit (status: 0x%08x).\n", status);
    return status;
}

NV_STATUS
profilerBaseReleaseHwpmLegacy_IMPL(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
    NV_STATUS status = NV_OK;
    PM_RESOURCE_TYPE type = PM_RESOURCE_TYPE_HWPM_LEGACY;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    if (!pProf->reservationInfo[type].pInstReserved[0])
    {
        return NV_ERR_INVALID_REQUEST;
    }

    if (pProf->bBound)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, profilerBaseUnbindPmResources(pProf, pGpu, pHwpm));
    }

    if (pProf->pMapInfo != NULL)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            hwpmDestructIndexMapInfo_HAL(pGpu, pHwpm, pProf->pMapInfo));
        pProf->pMapInfo = NULL;
    }

    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, profilerBaseReleaseReservation(pProf, pGpu, pHwpm, type, 0));

    if (pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE)
    {
        if (pProf->ctxsw[type])
        {
            pProf->ctxsw[type] = NV_FALSE;
        }
    }

    NV_PRINTF(LEVEL_INFO, "Exit (status: 0x%08x).\n", status);
    return status;
}

NV_STATUS
profilerBaseReservePmAreaSmpc_IMPL(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, NvBool bCtxsw)
{
    NV_STATUS status = NV_OK;
    PM_RESOURCE_TYPE type = PM_RESOURCE_TYPE_SMPC;
    NvBool bReserved = NV_FALSE;
    NvU32 resourceIdx;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    if (pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE)
    {
        if (!pProf->permissions.device.canAccessSmpc)
        {
            return NV_ERR_INSUFFICIENT_PERMISSIONS;
        }

        if (!bCtxsw && !pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_IS_DEVICE_LEVEL_SMPC_SUPPORTED))
        {
            return NV_ERR_NOT_SUPPORTED;
        }

        if (bCtxsw && (pProf->hContext == 0))
        {
            return NV_ERR_INVALID_REQUEST;
        }
    }

    if (pProf->reservationScope == PM_RESERVATION_SCOPE_CONTEXT)
    {
        if (!pProf->permissions.context.canAccessSmpc)
        {
            return NV_ERR_INSUFFICIENT_PERMISSIONS;
        }
    }

    if (pProf->bBound)
    {
        return NV_ERR_INVALID_REQUEST;
    }

    NV_ASSERT_OK_OR_GOTO(status,
        profilerBaseAcquireReservation(pProf, pGpu, pHwpm, type, &resourceIdx),
        profilerBaseReservePmAreaSmpc_EXIT);
    bReserved = NV_TRUE;

    NV_ASSERT_OK_OR_GOTO(status,
        hwpmConstructSmpcAllowlistRanges_HAL(pGpu, pHwpm, pProf->hClient, pProf->numGpcs, &pProf->dynamicAllowlist.pSmpcRanges,
            &pProf->dynamicAllowlist.smpcRangesSize), profilerBaseReservePmAreaSmpc_EXIT);

    if (pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE)
    {
        if (bCtxsw)
        {
            pProf->regOpType[HWPM_REGISTER_TYPE_SMPC] = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
            pProf->ctxsw[type] = NV_TRUE;
        }
    }

profilerBaseReservePmAreaSmpc_EXIT:
    if (status != NV_OK)
    {
        if (pProf->dynamicAllowlist.pSmpcRanges != NULL)
        {
            portMemFree(pProf->dynamicAllowlist.pSmpcRanges);
            pProf->dynamicAllowlist.pSmpcRanges = NULL;
            pProf->dynamicAllowlist.smpcRangesSize = 0;
        }

        if (bReserved)
        {
            profilerBaseReleaseReservation(pProf, pGpu, pHwpm, type, resourceIdx);
        }
    }
    NV_PRINTF(LEVEL_INFO, "Exit (status: 0x%08x).\n", status);
    return status;
}

NV_STATUS
profilerBaseReleasePmAreaSmpc_IMPL(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
    NV_STATUS status = NV_OK;
    PM_RESOURCE_TYPE type = PM_RESOURCE_TYPE_SMPC;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");
    if (!pProf->reservationInfo[type].pInstReserved[0])
    {
        return NV_ERR_INVALID_REQUEST;
    }

    if (pProf->bBound)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, profilerBaseUnbindPmResources(pProf, pGpu, pHwpm));
    }

    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, profilerBaseReleaseReservation(pProf, pGpu, pHwpm, type, 0));

    if (pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE)
    {
        if (pProf->ctxsw[type])
        {
            pProf->ctxsw[type] = NV_FALSE;
        }
    }

    NV_PRINTF(LEVEL_INFO, "Exit (status: 0x%08x).\n", status);
    return status;
}

NV_STATUS
profilerBaseReservePmaStream_IMPL(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, NvBool bCtxsw, NvU32 *pPmaChIdx)
{
    NV_STATUS status = NV_OK;
    PM_RESOURCE_TYPE type = PM_RESOURCE_TYPE_PMA_STREAM;
    NvU32 resourceIdx;

    status = profilerBaseAcquireReservation(pProf, pGpu, pHwpm, type, &resourceIdx);
    if (status != NV_OK)
    {
        goto profilerBaseReservePmaStream_EXIT;
    }

    if (pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_PMA_STREAM_HAS_PMA_COMMAND_SLICE))
    {
        if ((pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE) && bCtxsw)
        {
            pProf->regOpType[HWPM_REGISTER_TYPE_HWPM_PMA_TRIGGER] = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
            pProf->regOpType[HWPM_REGISTER_TYPE_HWPM_PMA_CHANNEL] = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
        }
    }

    *pPmaChIdx = resourceIdx;
profilerBaseReservePmaStream_EXIT:
    return status;
}

NV_STATUS
profilerBaseAllocPmaStream_IMPL(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, MEMORY_DESCRIPTOR *pRecordBufDesc, MEMORY_DESCRIPTOR *pNumBytesBufDesc, NvBool bCtxsw, NvU32 *pmaChannelIdx, NvU64 *pPmaBufferVA)
{
    NV_STATUS status = NV_OK;
    NvBool bReserved = NV_FALSE;
    PM_RESOURCE_TYPE type = PM_RESOURCE_TYPE_PMA_STREAM;
    NvU32 pmaChIdx;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    if (pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE)
    {
        if (!pProf->permissions.device.canAccessPmaChannel)
        {
            return NV_ERR_INSUFFICIENT_PERMISSIONS;
        }

        if (bCtxsw)
        {
            return NV_ERR_NOT_SUPPORTED;
        }

        if (bCtxsw && !pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_IS_PMA_STREAM_CTXSW_SUPPORTED))
        {
            return NV_ERR_NOT_SUPPORTED;
        }
    }

    if (pProf->reservationScope == PM_RESERVATION_SCOPE_CONTEXT)
    {
        if (!pProf->permissions.context.canAccessPmaChannel)
        {
            return NV_ERR_INSUFFICIENT_PERMISSIONS;
        }

        if (!pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_IS_PMA_STREAM_CTXSW_SUPPORTED))
        {
            return NV_ERR_NOT_SUPPORTED;
        }
    }

    if (pProf->bBound)
    {
        return NV_ERR_INVALID_REQUEST;
    }

#ifndef NV_MODS
    if (pProf->pmaChIdx != INVALID_PMA_CHANNEL_IDX)
    {
        return NV_ERR_INVALID_REQUEST;
    }
#endif

    NV_ASSERT_OK_OR_GOTO(status, profilerBaseReservePmaStream(pProf, pGpu, pHwpm, bCtxsw, &pmaChIdx),
        profilerBaseAllocPmaStream_EXIT);
    bReserved = NV_TRUE;

    // Skip this call on vgpu host as PMA VA space creation and mappings will be handled in VF space(guest).
    if (!IS_SRIOV_FULL_HOST(pGpu))
    {
        NV_ASSERT_OK_OR_GOTO(status,
            hwpmStreamoutAllocPmaStream(pGpu, pHwpm, pProf->id, pRecordBufDesc,
                                        pNumBytesBufDesc, pmaChIdx, &pProf->pPmaStreamList[pmaChIdx]),
            profilerBaseAllocPmaStream_EXIT);

        *pPmaBufferVA = pProf->pPmaStreamList[pmaChIdx].vaddrRecordBuf;
    }

    *pmaChannelIdx = pmaChIdx;
#ifndef NV_MODS
    pProf->pmaChIdx = pmaChIdx;
#endif
profilerBaseAllocPmaStream_EXIT:
    if (status != NV_OK)
    {
        pProf->pmaChIdx = INVALID_PMA_CHANNEL_IDX;

        if (bReserved)
        {
            profilerBaseReleaseReservation(pProf, pGpu, pHwpm, type, pmaChIdx);
        }
    }

    NV_PRINTF(LEVEL_INFO, "Exit (status: 0x%08x).\n", status);
    return status;
}

NV_STATUS
profilerBaseFreePmaStream_IMPL(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx)
{
    NV_STATUS status = NV_OK;
    PM_RESOURCE_TYPE type = PM_RESOURCE_TYPE_PMA_STREAM;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    if ((pmaChIdx >= pProf->reservationInfo[type].numInstances) || !pProf->reservationInfo[type].pInstReserved[pmaChIdx])
    {
        return NV_ERR_INVALID_REQUEST;
    }

    if (pProf->bBound)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, profilerBaseUnbindPmResources(pProf, pGpu, pHwpm));
    }

    // PMA VA space creation and destruction will be handled on the guest in full SRIOV
    if (!IS_SRIOV_FULL_HOST(pGpu))
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
        hwpmStreamoutFreePmaStream(pGpu, pHwpm, pProf->id, &pProf->pPmaStreamList[pmaChIdx], pmaChIdx));
    }

    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, profilerBaseReleaseReservation(pProf, pGpu, pHwpm, type, pmaChIdx));

    pProf->pmaChIdx = INVALID_PMA_CHANNEL_IDX;

    NV_PRINTF(LEVEL_INFO, "Exit (status: 0x%08x).\n", status);
    return status;
}


static NV_STATUS
_profilerGetFineGrainedPerfmuxesAllowlists(ProfilerBase *pProf, HWPM_REGISTER_RANGE **ppRanges, NvU32 *pNumRanges)
{
    NV_STATUS status = NV_OK;
    const HWPM_REGISTER_RANGE *rangesList[3];
    NvU32 rangesSize[3];
    HWPM_REGISTER_RANGE *pRanges = NULL;
    NvU32 numRanges = 0;

    rangesList[0] = pProf->dynamicAllowlist.pGrPerfmuxesRanges;
    rangesSize[0] = pProf->dynamicAllowlist.grPerfmuxesRangesSize;

    rangesList[1] = pProf->dynamicAllowlist.pMemPerfmuxesRanges;
    rangesSize[1] = pProf->dynamicAllowlist.memPerfmuxesRangesSize;

    rangesList[2] = pProf->dynamicAllowlist.pSysPerfmuxesRanges;
    rangesSize[2] = pProf->dynamicAllowlist.sysPerfmuxesRangesSize;

    NV_ASSERT_OK_OR_GOTO(status,
        hwpmCreateMergedAndSortedRegisterRanges(rangesList, rangesSize, NV_ARRAY_ELEMENTS32(rangesList), &pRanges, &numRanges),
        _profilerGetFineGrainedPerfmuxesAllowlist_EXIT);

   *ppRanges = pRanges;
   *pNumRanges = numRanges;
_profilerGetFineGrainedPerfmuxesAllowlist_EXIT:
    if (status != NV_OK)
    {
        portMemFree(pRanges);
    }
    return status;
}

static NV_STATUS
_profilerGetFineGrainedPerfmonsAllowlists(ProfilerBase *pProf, HWPM_REGISTER_RANGE **ppRanges, NvU32 *pNumRanges)
{
    NV_STATUS status = NV_OK;
    const HWPM_REGISTER_RANGE *rangesList[3] = { NULL };
    NvU32 rangesSize[3] = { 0 };
    HWPM_REGISTER_RANGE *pRanges = NULL;
    NvU32 numRanges = 0;

    rangesList[0] = pProf->dynamicAllowlist.pGrPerfmonsRanges;
    rangesSize[0] = pProf->dynamicAllowlist.grPerfmonsRangesSize;

    rangesList[1] = pProf->dynamicAllowlist.pMemPerfmonsRanges;
    rangesSize[1] = pProf->dynamicAllowlist.memPerfmonsRangesSize;

    rangesList[2] = pProf->dynamicAllowlist.pSysPerfmonsRanges;
    rangesSize[2] = pProf->dynamicAllowlist.sysPerfmonsRangesSize;

    NV_ASSERT_OK_OR_GOTO(status, hwpmCreateMergedAndSortedRegisterRanges(rangesList, rangesSize, NV_ARRAY_ELEMENTS32(rangesList), &pRanges, &numRanges),
        _profilerGetFineGrainedPerfmonsAllowlists_EXIT);

   *ppRanges = pRanges;
   *pNumRanges = numRanges;
_profilerGetFineGrainedPerfmonsAllowlists_EXIT:
    if (status != NV_OK)
    {
        portMemFree(pRanges);
    }

    return status;
}

static NV_STATUS
_profilerGetPerfmuxesAllowlists(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, HWPM_REGISTER_RANGE **ppRanges, NvU32 *pNumRanges)
{
    NV_STATUS status = NV_OK;
    HWPM_REGISTER_RANGE *pPerfmuxRanges = NULL;
    NvU32 numRanges = 0;

    *ppRanges = NULL;
    *pNumRanges = 0;

    if (pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_FINE_GRAINED_RESOURCES_SUPPORTED))
    {
        NV_ASSERT_OK_OR_GOTO(status,
            _profilerGetFineGrainedPerfmuxesAllowlists(pProf, &pPerfmuxRanges, &numRanges),
            _profilerGetPerfmuxesAllowlists_EXIT);
    }
    else
    {
        const HWPM_REGISTER_RANGE *pPerfmuxRangesTmp = NULL;

        hwpmGetRegisterRanges_HAL(pGpu, pHwpm, HWPM_REGISTER_RANGE_TYPE_HWPM_PERFMUX, &pPerfmuxRangesTmp,
            &numRanges);
        if (numRanges == 0)
            goto _profilerGetPerfmuxesAllowlists_EXIT;

        pPerfmuxRanges =  portMemAllocNonPaged(numRanges*sizeof(HWPM_REGISTER_RANGE));
        if (pPerfmuxRanges == NULL)
        {
            NV_ASSERT(0);
            status = NV_ERR_NO_MEMORY;
            goto _profilerGetPerfmuxesAllowlists_EXIT;
        }
        portMemSet(pPerfmuxRanges, 0, numRanges*sizeof(HWPM_REGISTER_RANGE));
        portMemCopy(pPerfmuxRanges, numRanges*sizeof(HWPM_REGISTER_RANGE), pPerfmuxRangesTmp, numRanges*sizeof(HWPM_REGISTER_RANGE));
    }

    *ppRanges = pPerfmuxRanges;
    *pNumRanges = numRanges;

_profilerGetPerfmuxesAllowlists_EXIT:
    if (status != NV_OK)
    {
        portMemFree(pPerfmuxRanges);
    }
    return status;
}

static NV_STATUS
_profilerGetPerfmonsAllowlists(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, HWPM_REGISTER_RANGE **ppRanges, NvU32 *pNumRanges)
{
    NV_STATUS status = NV_OK;
    HWPM_REGISTER_RANGE *pPerfmonRanges = NULL;
    NvU32 numRanges = 0;

    *ppRanges = NULL;
    *pNumRanges = 0;

    if (pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_FINE_GRAINED_RESOURCES_SUPPORTED))
    {
        NV_ASSERT_OK_OR_GOTO(status,
            _profilerGetFineGrainedPerfmonsAllowlists(pProf, &pPerfmonRanges, &numRanges),
            _profilerGetPerfmonsAllowlists_EXIT);
    }
    else
    {
        const HWPM_REGISTER_RANGE *pPerfmonRangesTmp = NULL;

        hwpmGetRegisterRanges_HAL(pGpu, pHwpm, HWPM_REGISTER_RANGE_TYPE_HWPM_PERFMON,
            &pPerfmonRangesTmp, &numRanges);
        if (numRanges == 0)
            goto _profilerGetPerfmonsAllowlists_EXIT;
        pPerfmonRanges = portMemAllocNonPaged(numRanges*sizeof(HWPM_REGISTER_RANGE));
        if (pPerfmonRanges == NULL)
        {
            NV_ASSERT(0);
            status = NV_ERR_NO_MEMORY;
            goto _profilerGetPerfmonsAllowlists_EXIT;
        }
        portMemSet(pPerfmonRanges, 0, numRanges*sizeof(HWPM_REGISTER_RANGE));
        portMemCopy(pPerfmonRanges, numRanges*sizeof(HWPM_REGISTER_RANGE), pPerfmonRangesTmp, numRanges*sizeof(HWPM_REGISTER_RANGE));
    }

    *ppRanges = pPerfmonRanges;
    *pNumRanges = numRanges;

_profilerGetPerfmonsAllowlists_EXIT:
    if (status != NV_OK)
    {
        portMemFree(pPerfmonRanges);
    }
    return status;
}

static NV_STATUS
_profilerBaseBuildAllowlist(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
    NV_STATUS status = NV_OK;
    const HWPM_REGISTER_RANGE *pSmpcRanges = NULL;
    const HWPM_REGISTER_RANGE *pPcSamplerRanges = NULL;
    const HWPM_REGISTER_RANGE *pRouterRanges = NULL;
    const HWPM_REGISTER_RANGE *pPmaTriggerRanges = NULL;
    const HWPM_REGISTER_RANGE *pPmaChannelRanges = NULL;
    const HWPM_REGISTER_RANGE *pCauRanges = NULL;
    HWPM_REGISTER_RANGE *pOuterRanges = NULL;
    HWPM_REGISTER_RANGE *pTmpBuffer = NULL;
    HWPM_REGISTER_RANGE *pOuterRangesTmp = NULL;
    HWPM_REGISTER_RANGE *pPerfmuxRanges = NULL;
    HWPM_REGISTER_RANGE *pPerfmonRanges = NULL;
    NvU32 perfmuxRangesSize = 0;
    NvU32 smpcCount = 0;
    NvU32 pcSamplerRangesSize = 0;
    NvU32 perfmonRangesSize = 0;
    NvU32 routerCount = 0;
    NvU32 pmaTriggerCount = 0;
    NvU32 pmaChannelCount = 0;
    NvU32 cauCount = 0;
    NvU32 outerRangesSize = 0;
    NvU32 i = 0;

    /* get register ranges for all reserved PM resources. */
    if (pProf->reservationInfo[PM_RESOURCE_TYPE_SMPC].pInstReserved[0])
    {
        pSmpcRanges = pProf->dynamicAllowlist.pSmpcRanges;
        smpcCount = pProf->dynamicAllowlist.smpcRangesSize;
        outerRangesSize += smpcCount;
    }

    if (pProf->reservationInfo[PM_RESOURCE_TYPE_PC_SAMPLER].pInstReserved[0])
    {
        pPcSamplerRanges = pProf->dynamicAllowlist.pPcSamplerRanges;
        pcSamplerRangesSize = pProf->dynamicAllowlist.pcSamplerRangesSize;
        outerRangesSize += pcSamplerRangesSize;
    }

    if (pProf->reservationInfo[PM_RESOURCE_TYPE_HWPM_LEGACY].pInstReserved[0])
    {
        NV_ASSERT_OK_OR_GOTO(status,
            _profilerGetPerfmonsAllowlists(pProf, pGpu, pHwpm, &pPerfmonRanges, &perfmonRangesSize),
            profilerBaseBuildAllowlist_EXIT);
        outerRangesSize += perfmonRangesSize;

        hwpmGetRegisterRanges_HAL(pGpu, pHwpm, HWPM_REGISTER_RANGE_TYPE_HWPM_ROUTER,
            &pRouterRanges, &routerCount);
        outerRangesSize += routerCount;
        hwpmGetRegisterRanges_HAL(pGpu, pHwpm, HWPM_REGISTER_RANGE_TYPE_HWPM_PMA_TRIGGER, &pPmaTriggerRanges, &pmaTriggerCount);
        outerRangesSize += pmaTriggerCount;

        if (pProf->dynamicAllowlist.pCauRanges)
        {
            pCauRanges = pProf->dynamicAllowlist.pCauRanges;
            cauCount = pProf->dynamicAllowlist.cauRangesSize;
        }
        else
        {
            hwpmGetRegisterRanges_HAL(pGpu, pHwpm, HWPM_REGISTER_RANGE_TYPE_CAU, &pCauRanges, &cauCount);
        }
        outerRangesSize += cauCount;
    }

    //TODO: handle per PMA channel allowlist
    if (pProf->reservationInfo[PM_RESOURCE_TYPE_PMA_STREAM].pInstReserved[0])
    {
        hwpmGetRegisterRanges_HAL(pGpu, pHwpm, HWPM_REGISTER_RANGE_TYPE_HWPM_PMA_CHANNEL, &pPmaChannelRanges, &pmaChannelCount);
        outerRangesSize += pmaChannelCount;
    }

    if (outerRangesSize == 0)
        goto profilerBaseBuildAllowlist_EXIT;

    pOuterRanges = portMemAllocNonPaged(outerRangesSize*sizeof(HWPM_REGISTER_RANGE));
    if (pOuterRanges == NULL)
    {
        NV_ASSERT(0);
        status = NV_ERR_NO_MEMORY;
        goto profilerBaseBuildAllowlist_EXIT;
    }
    portMemSet(pOuterRanges, 0, outerRangesSize*sizeof(HWPM_REGISTER_RANGE));

    pTmpBuffer = portMemAllocNonPaged(outerRangesSize*sizeof(HWPM_REGISTER_RANGE));
    if (pTmpBuffer == NULL)
    {
        NV_ASSERT(0);
        status = NV_ERR_NO_MEMORY;
        goto profilerBaseBuildAllowlist_EXIT;
    }
    portMemSet(pTmpBuffer, 0, outerRangesSize*sizeof(HWPM_REGISTER_RANGE));

    pOuterRangesTmp = pOuterRanges;
    if (pSmpcRanges != NULL)
    {
        portMemCopy(pOuterRangesTmp, smpcCount*sizeof(HWPM_REGISTER_RANGE), pSmpcRanges, smpcCount*sizeof(HWPM_REGISTER_RANGE));
        pOuterRangesTmp += smpcCount;
    }

    if (pPcSamplerRanges != NULL)
    {
        portMemCopy(pOuterRangesTmp, pcSamplerRangesSize*sizeof(HWPM_REGISTER_RANGE), pPcSamplerRanges, pcSamplerRangesSize*sizeof(HWPM_REGISTER_RANGE));
        pOuterRangesTmp += pcSamplerRangesSize;
    }

    if (pPerfmonRanges != NULL)
    {
        portMemCopy(pOuterRangesTmp, perfmonRangesSize*sizeof(HWPM_REGISTER_RANGE), pPerfmonRanges, perfmonRangesSize*sizeof(HWPM_REGISTER_RANGE));
        pOuterRangesTmp += perfmonRangesSize;
    }

    if (pRouterRanges != NULL)
    {
        portMemCopy(pOuterRangesTmp, routerCount*sizeof(HWPM_REGISTER_RANGE), pRouterRanges, routerCount*sizeof(HWPM_REGISTER_RANGE));
        pOuterRangesTmp += routerCount;
    }

    if (pPmaTriggerRanges != NULL)
    {
        portMemCopy(pOuterRangesTmp, pmaTriggerCount*sizeof(HWPM_REGISTER_RANGE), pPmaTriggerRanges, pmaTriggerCount*sizeof(HWPM_REGISTER_RANGE));
        pOuterRangesTmp += pmaTriggerCount;
    }

    if (pCauRanges != NULL)
    {
        portMemCopy(pOuterRangesTmp, cauCount*sizeof(HWPM_REGISTER_RANGE), pCauRanges, cauCount*sizeof(HWPM_REGISTER_RANGE));
        pOuterRangesTmp += cauCount;
    }

    if (pPmaChannelRanges != NULL)
    {
        portMemCopy(pOuterRangesTmp, pmaChannelCount*sizeof(HWPM_REGISTER_RANGE), pPmaChannelRanges, pmaChannelCount*sizeof(HWPM_REGISTER_RANGE));
        pOuterRangesTmp += pmaChannelCount;
    }

    nvMergeSort(pOuterRanges, outerRangesSize, pTmpBuffer, sizeof(HWPM_REGISTER_RANGE),
        hwpmAllowlistRegisterRangeCompare);

    for (i = 0; i < outerRangesSize; i++)
    {
        NV_PRINTF(LEVEL_INFO, "%08x - %08x type: %u\n", pOuterRanges[i].lo, pOuterRanges[i].hi, pOuterRanges[i].type);
    }

    /* get bitvectors for allowlisted registers for all reserved PM resources. */
    if (pProf->reservationInfo[PM_RESOURCE_TYPE_SMPC].pInstReserved[0])
    {
        const NvU8 *pSmpcBitVector = NULL;
        NvU32 smpcBitVectorSize = 0;
        NvU32 stride = 0;

        hwpmGetRegisterStride_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_SMPC, &stride);
        hwpmGetUserRegisterBitVector_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_SMPC, &pSmpcBitVector, &smpcBitVectorSize);
        pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_SMPC].pData = pSmpcBitVector;
        pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_SMPC].size = smpcBitVectorSize;
        pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_SMPC].stride = stride;

    }

    if (pProf->reservationInfo[PM_RESOURCE_TYPE_HWPM_LEGACY].pInstReserved[0])
    {
        const NvU8 *pPerfmonBitVector = NULL;
        const NvU8 *pRouterBitVector = NULL;
        const NvU8 *pPmaTriggerBitVector = NULL;
        const NvU8 *pCauBitVector = NULL;
        NvU32 perfmonBitVectorSize = 0;
        NvU32 routerBitVectorSize = 0;
        NvU32 pmatriggerBitVectorSize = 0;
        NvU32 cauBitVectorSize = 0;
        NvU32 stride = 0;

        if (pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_FINE_GRAINED_RESOURCES_SUPPORTED))
        {
            for (i = 0; i < HWPM_REGISTER_TYPE_COUNT; i++)
            {
                if (pProf->dynamicAllowlist.validPerfmonsRegTypes[i])
                {
                    // all perfmons have same stride and bitvector, so using generic query
                    hwpmGetRegisterStride_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_HWPM_PERFMON, &stride);
                    hwpmGetUserRegisterBitVector_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_HWPM_PERFMON, &pPerfmonBitVector, &perfmonBitVectorSize);
                    pProf->allowlist.bitvectors[i].pData = pPerfmonBitVector;
                    pProf->allowlist.bitvectors[i].size = perfmonBitVectorSize;
                    pProf->allowlist.bitvectors[i].stride = stride;
                }
            }
        }
        else
        {
            hwpmGetRegisterStride_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_HWPM_PERFMON, &stride);
            hwpmGetUserRegisterBitVector_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_HWPM_PERFMON, &pPerfmonBitVector, &perfmonBitVectorSize);
            pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_PERFMON].pData = pPerfmonBitVector;
            pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_PERFMON].size = perfmonBitVectorSize;
            pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_PERFMON].stride = stride;
        }

        hwpmGetRegisterStride_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_HWPM_ROUTER, &stride);
        hwpmGetUserRegisterBitVector_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_HWPM_ROUTER, &pRouterBitVector, &routerBitVectorSize);
        pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_ROUTER].pData = pRouterBitVector;
        pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_ROUTER].size = routerBitVectorSize;
        pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_ROUTER].stride = stride;

        if (!pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_PMA_STREAM_HAS_PMA_COMMAND_SLICE))
        {
            hwpmGetRegisterStride_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_HWPM_PMA_TRIGGER, &stride);
            hwpmGetUserRegisterBitVector_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_HWPM_PMA_TRIGGER, &pPmaTriggerBitVector, &pmatriggerBitVectorSize);
            pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_PMA_TRIGGER].pData = pPmaTriggerBitVector;
            pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_PMA_TRIGGER].size = pmatriggerBitVectorSize;
            pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_PMA_TRIGGER].stride = stride;
        }

        hwpmGetRegisterStride_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_CAU, &stride);
        hwpmGetUserRegisterBitVector_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_CAU, &pCauBitVector, &cauBitVectorSize);
        pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_CAU].pData = pCauBitVector;
        pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_CAU].size = cauBitVectorSize;
        pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_CAU].stride = stride;
    }

    if (pProf->reservationInfo[PM_RESOURCE_TYPE_PMA_STREAM].pInstReserved[0])
    {
        const NvU8 *pPmaChannelBitVector = NULL;
        const NvU8 *pPmaTriggerBitVector = NULL;
        NvU32 pmachannelBitVectorSize = 0;
        NvU32 pmatriggerBitVectorSize = 0;
        NvU32 stride = 0;

        hwpmGetRegisterStride_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_HWPM_PMA_CHANNEL, &stride);
        hwpmGetUserRegisterBitVector_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_HWPM_PMA_CHANNEL, &pPmaChannelBitVector, &pmachannelBitVectorSize);
        pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_PMA_CHANNEL].pData = pPmaChannelBitVector;
        pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_PMA_CHANNEL].size = pmachannelBitVectorSize;
        pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_PMA_CHANNEL].stride = stride;

        if (pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_PMA_STREAM_HAS_PMA_COMMAND_SLICE))
        {
            hwpmGetRegisterStride_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_HWPM_PMA_TRIGGER, &stride);
            hwpmGetUserRegisterBitVector_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_HWPM_PMA_TRIGGER, &pPmaTriggerBitVector, &pmatriggerBitVectorSize);
            pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_PMA_TRIGGER].pData = pPmaTriggerBitVector;
            pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_PMA_TRIGGER].size = pmatriggerBitVectorSize;
            pProf->allowlist.bitvectors[HWPM_REGISTER_TYPE_HWPM_PMA_TRIGGER].stride = stride;
        }
    }

    /**
     * Get allowlisted register ranges for perf-muxes. Note: we handle perf-muxes as a special case,
     * as these registers are spread chip wide.
     */
    if (pProf->reservationInfo[PM_RESOURCE_TYPE_HWPM_LEGACY].pInstReserved[0])
    {
        NV_ASSERT_OK_OR_GOTO(status,
            _profilerGetPerfmuxesAllowlists(pProf, pGpu, pHwpm, &pPerfmuxRanges, &perfmuxRangesSize),
            profilerBaseBuildAllowlist_EXIT);
    }

    pProf->dynamicAllowlist.pOuterRanges = pOuterRanges;
    pProf->dynamicAllowlist.outerRangesSize = outerRangesSize;

    pProf->dynamicAllowlist.pPerfmuxesRanges = pPerfmuxRanges;
    pProf->dynamicAllowlist.perfmuxesRangesSize = perfmuxRangesSize;
profilerBaseBuildAllowlist_EXIT:
    portMemFree(pTmpBuffer);
    portMemFree(pPerfmonRanges);
    if (status != NV_OK)
    {
        portMemFree(pOuterRanges);

        portMemFree(pPerfmuxRanges);
    }

    return status;
}

static void
_profilerBaseFreeAllowlist(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
    portMemFree(pProf->dynamicAllowlist.pOuterRanges);
    pProf->dynamicAllowlist.pOuterRanges = NULL;
    pProf->dynamicAllowlist.outerRangesSize = 0;

    portMemFree(pProf->dynamicAllowlist.pPerfmuxesRanges);
    pProf->dynamicAllowlist.pPerfmuxesRanges = NULL;
    pProf->dynamicAllowlist.perfmuxesRangesSize = 0;

    portMemFree(pProf->dynamicAllowlist.pSmpcRanges);
    pProf->dynamicAllowlist.pSmpcRanges = NULL;
    pProf->dynamicAllowlist.smpcRangesSize = 0;

    portMemFree(pProf->dynamicAllowlist.pCauRanges);
    pProf->dynamicAllowlist.pCauRanges = NULL;
    pProf->dynamicAllowlist.cauRangesSize = 0;

    portMemFree(pProf->dynamicAllowlist.pPcSamplerRanges);
    pProf->dynamicAllowlist.pPcSamplerRanges = NULL;
    pProf->dynamicAllowlist.pcSamplerRangesSize = 0;

    _profDestructFineGrainedDynamicAllowlists(pProf);
    return;
}

NV_STATUS
profilerBaseBindPmResources_IMPL(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
    NV_STATUS status = NV_OK;
    NvBool bSetupSmpc = NV_FALSE;
    NvBool bSetupStreamout = NV_FALSE;
    NvBool bSetupNonStreamout = NV_FALSE;
    NvBool bAllowlistBuilt = NV_FALSE;
    NvBool bPmTriggerSet  = NV_FALSE;
    NvBool anyPmaStreamReserved;
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);
    NvBool slcgDisabled = NV_FALSE;
    NvBool flcgDisabled = NV_FALSE;
    NvBool hwpmStateSetup = NV_FALSE;
    NvU32 i;
#if RMCFG_MODULE_ENABLED(REFCNT)
    POBJREFCNT        pRefcnt = NULL;
    NvU32             profilerId = pProf->id;
#endif

    NV_PRINTF(LEVEL_INFO, "Enter\n");

    if (pProf->bBound)
    {
        return NV_ERR_STATE_IN_USE;
    }

    anyPmaStreamReserved = NV_FALSE;
    for (i = 0; i < pProf->reservationInfo[PM_RESOURCE_TYPE_PMA_STREAM].numInstances; i++)
    {
        anyPmaStreamReserved = pProf->reservationInfo[PM_RESOURCE_TYPE_PMA_STREAM].pInstReserved[i];
        if (anyPmaStreamReserved)
        {
            break;
        }
    }

    // to bind pma stream with pm system, hwpm reservation is needed.
    if (anyPmaStreamReserved &&
        !pProf->reservationInfo[PM_RESOURCE_TYPE_HWPM_LEGACY].pInstReserved[0])
    {
        return NV_ERR_INVALID_REQUEST;
    }


    NV_ASSERT_OK_OR_GOTO(status, _profSetupHwpmState(pProf,  NV_TRUE),
        profilerBaseBindPmResources_EXIT);
    hwpmStateSetup = NV_TRUE;

    NV_ASSERT_OK_OR_GOTO(status, _profDisableHwpmFlcg(pProf, NV_TRUE),
        profilerBaseBindPmResources_EXIT);
    flcgDisabled = NV_TRUE;

    NV_ASSERT_OK_OR_GOTO(status, _profDisableHwpmSlcg(pProf, NV_TRUE),
        profilerBaseBindPmResources_EXIT);
    slcgDisabled = NV_TRUE;

#if RMCFG_MODULE_ENABLED(REFCNT)
    if (anyPmaStreamReserved)
    {
        for (i = 0; i < pHwpm->maxPmaChannels; i++)
        {
            if (pProf->pPmaStreamList[i].bValid)
            {
                pRefcnt = pHwpm->streamoutState[i].pHwpmIbBindRefcnt;
                if (pRefcnt == NULL)
                {
                    return NV_ERR_INVALID_STATE;
                }

                status = refcntRequestReference(pRefcnt, profilerId, REFCNT_STATE_ENABLED, NV_FALSE);
                NV_ASSERT_OK_OR_RETURN(status);

                pProf->pBindPointAllocated[i] = NV_TRUE;
            }
        }
    }
#endif

    if (pProf->reservationInfo[PM_RESOURCE_TYPE_SMPC].pInstReserved[0])
    {
        NV_ASSERT_OK_OR_GOTO(status, profilerBaseSetupSmpc(pProf, pGpu, pHwpm),
            profilerBaseBindPmResources_EXIT);
        bSetupSmpc = NV_TRUE;
    }

    if (pProf->reservationInfo[PM_RESOURCE_TYPE_HWPM_LEGACY].pInstReserved[0])
    {
        NV_ASSERT_OK_OR_GOTO(status, profilerBaseSetupHwpmLegacy(pProf, pGpu, pHwpm, anyPmaStreamReserved),
            profilerBaseBindPmResources_EXIT);
        bSetupNonStreamout = NV_TRUE;
        if (anyPmaStreamReserved)
        {
            NV_ASSERT_OK_OR_GOTO(status, profilerBaseSetupHwpmStreamout(pProf, pGpu, pHwpm),
                profilerBaseBindPmResources_EXIT);
            bSetupStreamout = NV_TRUE;
        }

        if (pProf->bSmcGpuPartitioningEnabled
           && !kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProf->hClient)
           && (pProf->pmaChIdx != INVALID_PMA_CHANNEL_IDX))
        {

            /*
             * disable trigger for all engines and enable only for SMC and HWPM engine.
             */
            NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR, hwpmEnablePmTriggerForAllEngines_HAL(pGpu, pHwpm, pProf->pmaChIdx, NV_FALSE),
                profilerBaseBindPmResources_EXIT);

#if RMCFG_MODULE_ENABLED(GR)
            {
                Graphics *pGr = GPU_GET_GR(pGpu);
                NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR, hwpmEnablePmTriggerForGrEngine_HAL(pGpu, pHwpm, pGr->PublicId, pProf->pmaChIdx, NV_TRUE),
                    profilerBaseBindPmResources_EXIT);
            }
#endif // RMCFG_MODULE_ENABLED(GR)

            NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR, hwpmEnablePmTriggerForHwpmEngine_HAL(pGpu, pHwpm, pProf->pmaChIdx, NV_TRUE),
                profilerBaseBindPmResources_EXIT);

            bPmTriggerSet = NV_TRUE;
        }
    }

    NV_ASSERT_OK_OR_GOTO(status, _profilerBaseBuildAllowlist(pProf, pGpu, pHwpm),
        profilerBaseBindPmResources_EXIT);
    bAllowlistBuilt = NV_TRUE;

    // Do the same for the Trigger Slice

    pProf->bBound = NV_TRUE;

    for (i = 0; i < HWPM_REGISTER_TYPE_COUNT; i++)
    {
        NV_PRINTF(LEVEL_INFO, " regType[%d]: %d\n", i, pProf->regOpType[i]);
    }
profilerBaseBindPmResources_EXIT:
    if (status != NV_OK)
    {
        if (bAllowlistBuilt)
        {
            _profilerBaseFreeAllowlist(pProf, pGpu, pHwpm);
        }
        if (bPmTriggerSet)
        {
            // reset back to all enabled.
            hwpmEnablePmTriggerForAllEngines_HAL(pGpu, pHwpm, pProf->pmaChIdx, NV_TRUE);
        }
        if (bSetupStreamout)
        {
            for (i = 0; i < pProf->reservationInfo[PM_RESOURCE_TYPE_PMA_STREAM].numInstances; i++)
            {
                profilerBaseCleanupHwpmStreamout(pProf, pGpu, pHwpm, i);
            }
        }
        if (bSetupNonStreamout)
        {
            profilerBaseCleanupHwpmLegacy(pProf, pGpu, pHwpm);
        }
        if (bSetupSmpc)
        {
            profilerBaseCleanupSmpc(pProf, pGpu, pHwpm);
        }

#if RMCFG_MODULE_ENABLED(REFCNT)
        for (i = 0; i < pHwpm->maxPmaChannels; i++)
        {
            pRefcnt = pHwpm->streamoutState[i].pHwpmIbBindRefcnt;
            if (pProf->pBindPointAllocated[i] == NV_TRUE)
            {
                refcntReleaseReferences(pRefcnt, profilerId, NV_TRUE);
            }

            pProf->pBindPointAllocated[i] = NV_FALSE;
        }
#endif
        if (slcgDisabled)
        {
            _profDisableHwpmSlcg(pProf, NV_FALSE);
        }
        if (flcgDisabled)
        {
            _profDisableHwpmFlcg(pProf, NV_FALSE);
        }
        if (hwpmStateSetup)
        {
            _profSetupHwpmState(pProf,  NV_FALSE);
        }
    }

    NV_PRINTF(LEVEL_INFO, "Exit (0x%08x)\n", status);
    return status;
}

#if RMCFG_CLASS_ENABLED(MAXWELL_PROFILER_CONTEXT)
NV_STATUS
profilerCtxSetupHwpmStreamout_IMPL(ProfilerCtx *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
#if RMCFG_MODULE_ENABLED(GR)
    NV_STATUS status = NV_OK;
    Graphics *pGr = GPU_GET_GR(pGpu);
    Channel *pChannel;
    GraphicsContext *pGraphicsContext;
    NvU32 pmaChIdx;
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);
    NvBool bSetupHwpmStreamout = NV_FALSE;
    NvBool bPerfmonSecureConfigSet = NV_FALSE;
    NvBool bDgMapping = NV_FALSE;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    status = _profilerGetChannel(pProfBase, pGpu, pHwpm, &pChannel);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "Failed to find channel id (status: 0x%08x)\n",
                  status);
        return status;
    }

    NV_ASSERT_OK_OR_RETURN(grctxFromChannel(pChannel, &pGraphicsContext));

    // Ensure the channel is a valid GR channel
    NV_CHECK_OR_RETURN(LEVEL_INFO, grctxIsValid(pGpu, pGraphicsContext), NV_ERR_INVALID_STATE);

    NV_ASSERT_OK_OR_GOTO(status, profilerBaseSetupHwpmLegacy(pProfBase, pGpu, pHwpm, NV_TRUE),
        profilerCtxSetupHwpmStreamout_EXIT);
    bSetupHwpmStreamout = NV_TRUE;

    NV_ASSERT_OK_OR_GOTO(status, grStopCtxsw_HAL(pGpu, pGr),
        profilerCtxSetupHwpmStreamout_EXIT);

    pmaChIdx = pProfBase->pmaChIdx;
    NV_ASSERT_OK_OR_GOTO(status, hwpmInitPmaCommandSliceRegisters_HAL(pGpu, pHwpm, pProfBase, pmaChIdx),
        profilerCtxSetupHwpmStreamout_EXIT);

    NV_ASSERT_OK_OR_GOTO(status, hwpmInitPmaChannelRegisters_HAL(pGpu, pHwpm, pProfBase, pmaChIdx),
        profilerCtxSetupHwpmStreamout_EXIT);

    NV_ASSERT_OK_OR_GOTO(status, hwpmResetHighSpeedStreamingCredits_HAL(pGpu, pHwpm, pProfBase, pmaChIdx),
        profilerCtxSetupHwpmStreamout_EXIT);

    NV_ASSERT_OK_OR_GOTO(status, _profilerBaseBindBuffersToChannel(pProfBase, pGpu, pHwpm, pmaChIdx),
        profilerCtxSetupHwpmStreamout_EXIT);

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
        hwpmMapDataGeneratorsToChannel_HAL(pGpu, pHwpm, pProfBase, pmaChIdx, NV_TRUE),
        profilerCtxSetupHwpmStreamout_EXIT);
    bDgMapping = NV_TRUE;

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
        hwpmSetSecureConfigForPerfmons_HAL(pGpu, pHwpm, pProfBase, pmaChIdx, NV_TRUE),
        profilerCtxSetupHwpmStreamout_EXIT);
    bPerfmonSecureConfigSet = NV_TRUE;

profilerCtxSetupHwpmStreamout_EXIT:
    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, grStartCtxsw_HAL(pGpu, pGr));

    if (status != NV_OK)
    {
        if (bPerfmonSecureConfigSet)
        {
            hwpmSetSecureConfigForPerfmons_HAL(pGpu, pHwpm, pProfBase, pmaChIdx, NV_FALSE);
        }

        if (bDgMapping)
        {
            hwpmMapDataGeneratorsToChannel_HAL(pGpu, pHwpm, pProfBase, pmaChIdx, NV_FALSE);
        }

        if (bSetupHwpmStreamout)
        {
            profilerBaseCleanupHwpmLegacy(pProfBase, pGpu, pHwpm);
        }
    }

    NV_PRINTF(LEVEL_INFO, "Exit.\n");

    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}
#endif // RMCFG_CLASS_ENABLED(MAXWELL_PROFILER_CONTEXT)

/*!
 * @brief helper function to get membytes by having h/w stream it to memory.
 */
static NV_STATUS
_profilerBasePmaStreamGetUpdatedMemBytes(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx, NvBool bWait)
{
    NV_STATUS status = NV_OK;
    RMTIMEOUT timeout = {0};
    volatile NvU32 *pMemBytesAddr = NvP64_VALUE(pProf->pPmaStreamList[pmaChIdx].pNumBytesCpuAddr);

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    if (pMemBytesAddr == NULL)
    {
        NV_PRINTF(LEVEL_ERROR, "Invalid MEM_BYTES_ADDR.\n");
        return NV_ERR_INVALID_STATE;
    }

    threadStateResetTimeout(pGpu);
    gpuSetTimeout(pGpu, GPU_TIMEOUT_DEFAULT, &timeout, 0);

    *pMemBytesAddr = NVB0CC_AVAILABLE_BYTES_DEFAULT_VALUE;
    hwpmPmaStreamTriggerMemBytesStreaming_HAL(pGpu, pHwpm, pProf, pmaChIdx);

    if (bWait)
    {
        while (*pMemBytesAddr == NVB0CC_AVAILABLE_BYTES_DEFAULT_VALUE)
        {
            if (status == NV_ERR_TIMEOUT)
            {
                NV_PRINTF(LEVEL_ERROR,
                          "timeout occurred while waiting for PM streamout to idle.\n");
                break;
            }
            osSpinLoop();
            status = gpuCheckTimeout(pGpu, &timeout);
        }

        NV_PRINTF(LEVEL_INFO, "status=0x%08x, *MEM_BYTES_ADDR=0x%08x.\n", status,
                  *pMemBytesAddr);
    }

    return status;
}

static NV_STATUS
_profilerQuiesceHwpmStreamoutResident(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx)
{
    NV_STATUS status = NV_OK;

    // enable streamout
    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, hwpmPmaStreamEnable_HAL(pGpu, pHwpm, pProf, NV_TRUE, pmaChIdx));

    // disable all perfmons
    if (pProf->reservationInfo[PM_RESOURCE_TYPE_HWPM_LEGACY].pInstReserved[0])
    {
        hwpmDisableAllPerfmons_HAL(pGpu, pHwpm, pProf);
    }

    //
    // disabling CAUs ensures that CAUs don't respond to overflow request from smpc,
    // and handle triggers purely in passthrough mode i.e. don't wait for data from
    // smpc. This doesn't prevent CAUs to stream the data to router that it has already
    // received or is receiving.
    //
    if (pProf->reservationInfo[PM_RESOURCE_TYPE_HWPM_LEGACY].pInstReserved[0] &&
        pProf->reservationInfo[PM_RESOURCE_TYPE_SMPC].pInstReserved[0])
    {
        hwpmDisableCau_HAL(pGpu, pHwpm, pProf);
    }

    //
    // disabling SMPC ensures that it doesn't produce overflow request, doesn't stream data to CAU.
    // SMPC will finish streaming the data that it has already started streaming.
    //
    if (pProf->reservationInfo[PM_RESOURCE_TYPE_SMPC].pInstReserved[0])
    {
        hwpmDisableSmpc_HAL(pGpu, pHwpm, pProf->hClient);
    }

    // wait for routers to idle/quiescent
    hwpmWaitForIdlePmmRouters_HAL(pGpu, pHwpm, pProf);

    // wait for pma to idle/quiescent
    hwpmWaitForIdlePma_HAL(pGpu, pHwpm, pmaChIdx);

    // NOTE: credits must be reset before disabling HS streaming
    hwpmResetHighSpeedStreamingCredits_HAL(pGpu, pHwpm, pProf, pmaChIdx);

    // disable streamout
    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, hwpmPmaStreamEnable_HAL(pGpu, pHwpm, pProf, NV_FALSE, pmaChIdx));

    // Will be handled on vGPU guest instead of host
    // TODO: Switch to using PDB property for this
    if (!hypervisorIsVgxHyper())
    {
        // wait for all the inflight records from fb-hub to stream out.
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            _profilerBasePmaStreamGetUpdatedMemBytes(pProf, pGpu, pHwpm, pmaChIdx, NV_TRUE));
    }

    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "Failed to quiesce HWPM streamout (status: 0x%08x)\n",
                  status);
    }

    return status;
}

static NV_STATUS
_profilerBaseCleanupHwpmStreamout(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx)
{
#if RMCFG_MODULE_ENABLED(GR)
    NV_STATUS status = NV_OK;
    Graphics *pGr = GPU_GET_GR(pGpu);
    KernelGraphics *pKernelGraphics = GPU_GET_KERNEL_GRAPHICS(pGpu, pGr->PublicId);
    const KGRAPHICS_STATIC_INFO *pKernelGraphicsStaticInfo = kgraphicsGetStaticInfo(pGpu, pKernelGraphics);
    KernelGraphicsContext *pKernelGraphicsContext;
    KernelGraphicsContextUnicast *pKernelGraphicsContextUnicast;
    Channel *pChannel;
    NvU8 *pPmBuf;
    NvU32 i;
    NvU32 pmCtxSize;

    NV_ASSERT_OR_RETURN(pKernelGraphicsStaticInfo != NULL, NV_ERR_INVALID_STATE);
    NV_ASSERT_OR_RETURN(pKernelGraphicsStaticInfo->pContextBuffersInfo != NULL, NV_ERR_INVALID_STATE);
    pmCtxSize = pKernelGraphicsStaticInfo->pContextBuffersInfo->engine[NV0080_CTRL_FIFO_GET_ENGINE_CONTEXT_PROPERTIES_ENGINE_ID_GRAPHICS_PM].size;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    status = _profilerGetChannel(pProf, pGpu, pHwpm, &pChannel);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "Failed to find channel id (status: 0x%08x)\n",
                  status);
        return status;
    }

    NV_ASSERT_OK_OR_RETURN(
        grctxGetKernelGraphicsContextFromChannel(pChannel, &pKernelGraphicsContext));

    NV_ASSERT_OK_OR_RETURN(
        kgrctxGetUnicast(pGpu, pKernelGraphicsContext, &pKernelGraphicsContextUnicast));

    NV_ASSERT_OK_OR_RETURN(grStopCtxsw_HAL(pGpu, pGr));

    if (grIsChannelResident(pGpu, pGr, pChannel))
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            _profilerQuiesceHwpmStreamoutResident(pProf, pGpu, pHwpm, pmaChIdx));
    }
    else
    {
        //
        // if context is non-resident, clear pm ctxsw buffer to make sure hwpm picks
        // up init image if context becomes resident before pm ctxsw mode is disabled.
        //
        pPmBuf = kbusMapRmAperture_HAL(pGpu,
                                       pKernelGraphicsContextUnicast->pmCtxswBuffer.memDesc);
        if (pPmBuf == NULL)
        {
            if (status == NV_OK)
                status = NV_ERR_INSUFFICIENT_RESOURCES;
        }
        else
        {
            for (i = 0; i < pmCtxSize; i += 4)
                MEM_WR32(pPmBuf + i, 0);

            kbusUnmapRmAperture_HAL(pGpu,
                                    pKernelGraphicsContextUnicast->pmCtxswBuffer.memDesc,
                                    &pPmBuf, NV_TRUE);
        }
    }

    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, hwpmPmaStreamBindRecordBuffer_HAL(pGpu, pHwpm, pProf, 0, 0, pmaChIdx));

    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, hwpmPmaStreamBindMemBytesBuffer_HAL(pGpu, pHwpm, pProf, 0, pmaChIdx));

    // clear secure config (unmap channel from the perfmons)
    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, hwpmSetSecureConfigForPerfmons_HAL(pGpu, pHwpm, pProf, pmaChIdx, NV_FALSE));

    // unmap DGs from the routers
    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, hwpmMapDataGeneratorsToChannel_HAL(pGpu, pHwpm, pProf, pmaChIdx, NV_FALSE));

    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
        grStartCtxsw_HAL(pGpu, pGr));

    NV_PRINTF(LEVEL_INFO, "Exit.\n");

    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

#if RMCFG_CLASS_ENABLED(MAXWELL_PROFILER_CONTEXT)
NV_STATUS
profilerCtxCleanupHwpmStreamout_IMPL(ProfilerCtx *pProf, POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx)
{
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);
    return _profilerBaseCleanupHwpmStreamout(pProfBase, pGpu, pHwpm, pmaChIdx);
}
#endif // RMCFG_CLASS_ENABLED(MAXWELL_PROFILER_CONTEXT)

static NV_STATUS
_profilerBaseBindBuffersToChannel(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx)
{
    NvU64 vaddr;
    NvU64 size;
    NvBool bBoundRecordBuffer = NV_FALSE;
    NvBool bBoundMemBytesBuffer = NV_FALSE;
    NV_STATUS status = NV_OK;

    vaddr = pProf->pPmaStreamList[pmaChIdx].vaddrRecordBuf;
    size = pProf->pPmaStreamList[pmaChIdx].size;
    NV_PRINTF(LEVEL_INFO, "virtual address: 0x%016llx, size: 0x%016llx, PMA ChIdx: %u\n",
              vaddr, size, pmaChIdx);

    NV_ASSERT_OK_OR_GOTO(status,
        hwpmPmaStreamBindRecordBuffer_HAL(pGpu, pHwpm, pProf, vaddr, (NvU32)size, pmaChIdx),
        exit);
    bBoundRecordBuffer = NV_TRUE;

    NV_ASSERT_OK_OR_GOTO(status,
        hwpmPmaStreamBindMemBytesBuffer_HAL(pGpu, pHwpm, pProf, pProf->pPmaStreamList[pmaChIdx].vaddrNumBytesBuf, pmaChIdx),
        exit);
    bBoundMemBytesBuffer = NV_TRUE;

exit:
    if (status != NV_OK)
    {
        if (bBoundMemBytesBuffer)
        {
            hwpmPmaStreamBindMemBytesBuffer_HAL(pGpu, pHwpm, pProf, 0, pmaChIdx);
        }
        if (bBoundRecordBuffer)
        {
             hwpmPmaStreamBindRecordBuffer_HAL(pGpu, pHwpm, pProf, 0, 0, pmaChIdx);
        }
    }
    return status;
}

NV_STATUS
profilerDevSetupHwpmStreamout_IMPL(ProfilerDev *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
    NV_STATUS status = NV_OK;
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);
    NvU32 pmaChIdx;
    NvBool bSetupHwpmStreamout = NV_FALSE;
    NvBool bPerfmonSecureConfigSet = NV_FALSE;
    NvBool bDgMapping = NV_FALSE;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    NV_ASSERT_OK_OR_GOTO(status, profilerBaseSetupHwpmLegacy(pProfBase, pGpu, pHwpm, NV_TRUE),
        profilerDevSetupHwpmStreamout_EXIT);
    bSetupHwpmStreamout = NV_TRUE;

    if (pProfBase->pmaChIdx != INVALID_PMA_CHANNEL_IDX)
    {
        pmaChIdx = pProfBase->pmaChIdx;
        NV_ASSERT_OK_OR_GOTO(status, hwpmInitPmaCommandSliceRegisters_HAL(pGpu, pHwpm, pProfBase, pmaChIdx),
            profilerDevSetupHwpmStreamout_EXIT);

        NV_ASSERT_OK_OR_GOTO(status, hwpmInitPmaChannelRegisters_HAL(pGpu, pHwpm, pProfBase, pmaChIdx),
            profilerDevSetupHwpmStreamout_EXIT);

        NV_ASSERT_OK_OR_GOTO(status, hwpmResetHighSpeedStreamingCredits_HAL(pGpu, pHwpm, pProfBase, pProfBase->pmaChIdx),
            profilerDevSetupHwpmStreamout_EXIT);
    }

    for (pmaChIdx = 0; pmaChIdx < pProfBase->reservationInfo[PM_RESOURCE_TYPE_PMA_STREAM].numInstances; pmaChIdx++)
    {
        if (pProfBase->reservationInfo[PM_RESOURCE_TYPE_PMA_STREAM].pInstReserved[pmaChIdx])
        {
            NV_ASSERT_OK_OR_GOTO(status, _profilerBaseBindBuffersToChannel(pProfBase, pGpu, pHwpm, pmaChIdx),
                profilerDevSetupHwpmStreamout_EXIT);
        }
    }

    // setup privileged state for the channel.
    if (pProfBase->pmaChIdx != INVALID_PMA_CHANNEL_IDX)
    {
        pmaChIdx = pProfBase->pmaChIdx;
        NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
            hwpmMapDataGeneratorsToChannel_HAL(pGpu, pHwpm, pProfBase, pmaChIdx, NV_TRUE),
            profilerDevSetupHwpmStreamout_EXIT);
        bDgMapping = NV_TRUE;

        NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
            hwpmSetSecureConfigForPerfmons_HAL(pGpu, pHwpm, pProfBase, pmaChIdx, NV_TRUE),
            profilerDevSetupHwpmStreamout_EXIT);
        bPerfmonSecureConfigSet = NV_TRUE;
    }

profilerDevSetupHwpmStreamout_EXIT:
    if (status != NV_OK)
    {
        if (bPerfmonSecureConfigSet)
        {
            hwpmSetSecureConfigForPerfmons_HAL(pGpu, pHwpm, pProfBase, pProfBase->pmaChIdx, NV_FALSE);
        }
        if (bDgMapping)
        {
            hwpmMapDataGeneratorsToChannel_HAL(pGpu, pHwpm, pProfBase, pProfBase->pmaChIdx, NV_FALSE);
        }

        if (bSetupHwpmStreamout)
        {
            profilerBaseCleanupHwpmLegacy(pProfBase, pGpu, pHwpm);
        }
    }

    NV_PRINTF(LEVEL_INFO, "Exit.\n");

    return status;
}

static NV_STATUS
_profilerPollForUpdatedMembytes(ProfilerBase *pProfBase, POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx)
{
    NV_STATUS status = NV_OK;
    RMTIMEOUT timeout = {0};
    volatile NvU32 *pMemBytesAddr = NvP64_VALUE(pProfBase->pPmaStreamList[pmaChIdx].pNumBytesCpuAddr);

    if (pMemBytesAddr == NULL)
    {
        NV_PRINTF(LEVEL_ERROR, "Invalid MEM_BYTES_ADDR.\n");
        return NV_ERR_INVALID_STATE;
    }

    threadStateResetTimeout(pGpu);
    gpuSetTimeout(pGpu, GPU_TIMEOUT_DEFAULT, &timeout, 0);

    while (*pMemBytesAddr == NVB0CC_AVAILABLE_BYTES_DEFAULT_VALUE)
    {
        if (status == NV_ERR_TIMEOUT)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "timeout occurred while waiting for PM streamout to idle.\n");
            break;
        }
        osSpinLoop();
        status = gpuCheckTimeout(pGpu, &timeout);
    }

    NV_PRINTF(LEVEL_INFO, "status=0x%08x, *MEM_BYTES_ADDR=0x%08x.\n", status,
              *pMemBytesAddr);

    return status;
}

NV_STATUS
_profilerBaseQuiescePmaChannelDevice(ProfilerBase *pProfBase, POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx, NvBool *bMembytesPollingRequired)
{
    NV_STATUS status = NV_OK;

    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
        _profilerQuiesceHwpmStreamoutResident(pProfBase, pGpu, pHwpm, pmaChIdx));

    hwpmPmaStreamTriggerMemBytesStreaming_HAL(pGpu, pHwpm, pProfBase, pmaChIdx);

    *bMembytesPollingRequired = NV_TRUE;

    return status;
}

NV_STATUS
_profilerBaseQuiescePmaChannelCtxsw(ProfilerBase *pProfBase, POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx, NvBool *bMembytesPollingRequired)
{
#if RMCFG_MODULE_ENABLED(GR)
    NV_STATUS status = NV_OK;
    Graphics *pGr = GPU_GET_GR(pGpu);
    KernelGraphics *pKernelGraphics = GPU_GET_KERNEL_GRAPHICS(pGpu, pGr->PublicId);
    const KGRAPHICS_STATIC_INFO *pKernelGraphicsStaticInfo = kgraphicsGetStaticInfo(pGpu, pKernelGraphics);
    KernelGraphicsContext *pKernelGraphicsContext;
    KernelGraphicsContextUnicast *pKernelGraphicsContextUnicast;
    Channel *pChannel;
    NvU8 *pPmBuf;
    NvU32 i;
    NvU32 pmCtxSize;

    NV_ASSERT_OR_RETURN(pKernelGraphicsStaticInfo != NULL, NV_ERR_INVALID_STATE);
    NV_ASSERT_OR_RETURN(pKernelGraphicsStaticInfo->pContextBuffersInfo != NULL, NV_ERR_INVALID_STATE);
    pmCtxSize = pKernelGraphicsStaticInfo->pContextBuffersInfo->engine[NV0080_CTRL_FIFO_GET_ENGINE_CONTEXT_PROPERTIES_ENGINE_ID_GRAPHICS_PM].size;

    status = _profilerGetChannel(pProfBase, pGpu, pHwpm, &pChannel);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "Failed to find channel id (status: 0x%08x)\n",
                  status);
        return status;
    }

    NV_ASSERT_OK_OR_RETURN(
        grctxGetKernelGraphicsContextFromChannel(pChannel, &pKernelGraphicsContext));

    NV_ASSERT_OK_OR_RETURN(
        kgrctxGetUnicast(pGpu, pKernelGraphicsContext, &pKernelGraphicsContextUnicast));

    NV_ASSERT_OK_OR_RETURN(grStopCtxsw_HAL(pGpu, pGr));

    if (grIsChannelResident(pGpu, pGr, pChannel))
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            _profilerBaseQuiescePmaChannelDevice(pProfBase, pGpu, pHwpm, pmaChIdx, bMembytesPollingRequired));
    }
    else
    {
        //
        // if context is non-resident, clear pm ctxsw buffer to make sure hwpm picks
        // up init image if context becomes resident before pm ctxsw mode is disabled.
        //
        pPmBuf = kbusMapRmAperture_HAL(pGpu,
                                       pKernelGraphicsContextUnicast->pmCtxswBuffer.memDesc);
        if (pPmBuf == NULL)
        {
            if (status == NV_OK)
                status = NV_ERR_INSUFFICIENT_RESOURCES;
        }
        else
        {
            for (i = 0; i < pmCtxSize; i += 4)
                MEM_WR32(pPmBuf + i, 0);

            kbusUnmapRmAperture_HAL(pGpu,
                                    pKernelGraphicsContextUnicast->pmCtxswBuffer.memDesc,
                                    &pPmBuf, NV_TRUE);
        }

        *bMembytesPollingRequired = NV_FALSE;
    }

    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
        grStartCtxsw_HAL(pGpu, pGr));

    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

/*
 * This function will quiesce ongoing HWPM streamout and wait for PMA engine to become idle
 */
NV_STATUS
profilerBaseQuiescePmaChannel_IMPL(ProfilerBase *pProfBase, POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx, NvBool *bMembytesPollingRequired)
{
    NV_STATUS status = NV_OK;

    if (pProfBase->ctxsw[PM_RESOURCE_TYPE_HWPM_LEGACY])
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            _profilerBaseQuiescePmaChannelCtxsw(pProfBase, pGpu, pHwpm, pmaChIdx, bMembytesPollingRequired));
    }
    else
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            _profilerBaseQuiescePmaChannelDevice(pProfBase, pGpu, pHwpm, pmaChIdx, bMembytesPollingRequired));
    }

    return status;
}

NV_STATUS
profilerDevCleanupHwpmStreamout_IMPL(ProfilerDev *pProf, POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx)
{
    NV_STATUS status = NV_OK;
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    if (pProfBase->ctxsw[PM_RESOURCE_TYPE_HWPM_LEGACY])
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            _profilerBaseCleanupHwpmStreamout(pProfBase, pGpu, pHwpm, pmaChIdx));

    }
    else
    {
        // Will be handled on vGPU guest instead of host
        // TODO: Switch to using PDB property for this
        if (!hypervisorIsVgxHyper())
        {
            NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
              _profilerQuiesceHwpmStreamoutResident(pProfBase, pGpu, pHwpm, pmaChIdx));
        }

        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            hwpmPmaStreamBindRecordBuffer_HAL(pGpu, pHwpm, pProfBase, 0, 0, pmaChIdx));

        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            hwpmPmaStreamBindMemBytesBuffer_HAL(pGpu, pHwpm, pProfBase, 0, pmaChIdx));

        // clear secure config (unmap channel from the perfmons)
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            hwpmSetSecureConfigForPerfmons_HAL(pGpu, pHwpm, pProfBase, pmaChIdx, NV_FALSE));

        // unmap DGs from the routers
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            hwpmMapDataGeneratorsToChannel_HAL(pGpu, pHwpm, pProfBase, pmaChIdx, NV_FALSE));

    }

    NV_PRINTF(LEVEL_INFO, "Exit.\n");

    return status;
}

NV_STATUS
profilerBaseUnbindPmResources_IMPL(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
    NV_STATUS status = NV_OK;
    NvU32 i;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    if (!pProf->bBound)
    {
        return NV_ERR_INVALID_REQUEST;
    }

    _profilerBaseFreeAllowlist(pProf, pGpu, pHwpm);

    if (pProf->reservationInfo[PM_RESOURCE_TYPE_HWPM_LEGACY].pInstReserved[0])
    {
        for (i = 0; i < pProf->reservationInfo[PM_RESOURCE_TYPE_PMA_STREAM].numInstances; i++)
        {
            if (pProf->reservationInfo[PM_RESOURCE_TYPE_PMA_STREAM].pInstReserved[i])
            {
                NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
                    profilerBaseCleanupHwpmStreamout(pProf, pGpu, pHwpm, i));
                NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
                    hwpmEnablePmTriggerForAllEngines_HAL(pGpu, pHwpm, i, NV_TRUE));
            }
        }

        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            profilerBaseCleanupHwpmLegacy(pProf, pGpu, pHwpm));
    }

    if (pProf->reservationInfo[PM_RESOURCE_TYPE_SMPC].pInstReserved[0])
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, profilerBaseCleanupSmpc(pProf, pGpu, pHwpm));
    }

#if RMCFG_MODULE_ENABLED(REFCNT)
    for (i = 0; i < pHwpm->maxPmaChannels; i++)
    {
        if (pHwpm->streamoutState[i].hwpmIbBindState)
        {
            if (pHwpm->streamoutState[i].pHwpmIbBindRefcnt == NULL)
            {
                return NV_ERR_INVALID_STATE;
            }
            refcntReleaseReferences(pHwpm->streamoutState[i].pHwpmIbBindRefcnt, pProf->id, NV_TRUE);
            pProf->pBindPointAllocated[i] = NV_FALSE;
        }
    }
#endif

    pProf->bBound = NV_FALSE;

    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, _profDisableHwpmSlcg(pProf, NV_FALSE));
    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, _profDisableHwpmFlcg(pProf, NV_FALSE));
    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, _profSetupHwpmState(pProf,  NV_FALSE));

    NV_PRINTF(LEVEL_INFO, "Exit.\n");

    return status;
}

static NV_INLINE NV_STATUS
_validateRegOp
(
    ProfilerBase *pProf,
    POBJGPU pGpu,
    NV2080_CTRL_GPU_REG_OP *pRegOp
)
{
    NV_STATUS status = NV_OK;

    pRegOp->regStatus = NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS;

    // validate operation
    switch (pRegOp->regOp)
    {
        case NV2080_CTRL_GPU_REG_OP_READ_32:
        case NV2080_CTRL_GPU_REG_OP_READ_64:
        case NV2080_CTRL_GPU_REG_OP_WRITE_32:
        case NV2080_CTRL_GPU_REG_OP_WRITE_64:
        {
            break;
        }
        default:
        {
            NV_PRINTF(LEVEL_ERROR, "bad op: 0x%x\n", pRegOp->regOp);
            pRegOp->regStatus |= NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OP;
            status = NV_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    // make sure offset is properly aligned
    if (pRegOp->regOffset & 0x3)
    {
        NV_PRINTF(LEVEL_ERROR, "misaligned offset: 0x%x\n", pRegOp->regOffset);

        pRegOp->regStatus |= NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OFFSET;
        status = NV_ERR_INVALID_ARGUMENT;
    }

    return status;
}

static NV_INLINE NV_STATUS
_validateRegopsAllOrNoneMode(ProfilerBase *pProf, POBJGPU pGpu, NV2080_CTRL_GPU_REG_OP *pRegOps, NvU32 regOpCount)
{
    NV_STATUS status = NV_OK;
    NvU32 i;

    for (i = 0; i < regOpCount; i++)
    {
       if (_validateRegOp(pProf, pGpu, &(pRegOps[i])) != NV_OK)
       {
           NV_PRINTF(LEVEL_ERROR,
                     "Failed: Validation failed (Reg: 0x%08x, op: %d, type: %d .\n",
                     pRegOps[i].regOffset, pRegOps[i].regOp, pRegOps[i].regType);
           return NV_ERR_INVALID_ARGUMENT;
       }
    }

    return status;
}

static NV_INLINE NV_STATUS
_validateRegopsContinueOnErrorMode(ProfilerBase *pProf, POBJGPU pGpu, NV2080_CTRL_GPU_REG_OP *pRegOps, NvU32 regOpCount, NvBool *bAllPassed)
{
    NvU32 i;

    *bAllPassed = NV_TRUE;

    for (i = 0; i < regOpCount; i++)
    {
       if (_validateRegOp(pProf, pGpu, &(pRegOps[i])) != NV_OK)
       {
           NV_PRINTF(LEVEL_INFO,
                     "Failed: Validation failed (Reg: 0x%08x, op: %d, type: %d .\n",
                     pRegOps[i].regOffset, pRegOps[i].regOp, pRegOps[i].regType);
           *bAllPassed = NV_FALSE;
       }
    }

    return NV_OK;
}

static NV_INLINE void
_restoreRegisterOffsets(ProfilerBase *pProf, NV2080_CTRL_GPU_REG_OP *pRegOps, NvU32 regOpCount)
{
    NvU32 i;

    for (i = 0; i < regOpCount; i++)
    {
        if (pRegOps[i].regStatus != NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS)
            continue;
        NV_PRINTF(LEVEL_INFO, "0x%08x => 0x%08x\n",  pProf->pSnapBuffer[i].offset, pRegOps[i].regOffset);
        pRegOps[i].regOffset = pProf->pSnapBuffer[i].offset;
    }
}

NV_STATUS
profilerBaseExecRegopsExternal_IMPL
(
    ProfilerBase *pProf,
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount,
    NVB0CC_REGOPS_MODE mode,
    NvBool *pAllRegopsPassed
)
{
    NV_STATUS status = NV_OK;
    NvBool bAllPassed = NV_FALSE;
    NvBool allRegopsPassed = NV_FALSE;
    NvBool bVirtualized = NV_FALSE;
    NvBool bTranslated = NV_FALSE;
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    if (!pProf->bBound)
    {
       NV_PRINTF(LEVEL_ERROR, "Failed: PM Resources not bound.\n");
       return NV_ERR_INVALID_REQUEST;
    }

    *pAllRegopsPassed = NV_FALSE;
    allRegopsPassed = NV_TRUE;
    switch (mode)
    {
        case NVB0CC_REGOPS_MODE_CONTINUE_ON_ERROR:
            status = _validateRegopsContinueOnErrorMode(pProf, pGpu, pRegOps, regOpCount, &bAllPassed);
            break;

        case NVB0CC_REGOPS_MODE_ALL_OR_NONE:
            status = _validateRegopsAllOrNoneMode(pProf, pGpu, pRegOps, regOpCount);
            break;

        default:
            status = NV_ERR_INVALID_ARGUMENT;
            break;
    }
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_INFO, "Failed to validate regops: 0x%08x\n", status);
        return status;
    }

    if (!bAllPassed)
        allRegopsPassed = NV_FALSE;

    if (pProf->bSmcGpuPartitioningEnabled && !kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProf->hClient))
    {
        //
        // for smc profiling, registers are virtualized and require translation
        // to real offsets.
        //
        bVirtualized = NV_TRUE;
    }

    bAllPassed = NV_FALSE;
    status = _profilerBaseCheckAllowlist(pProf, pGpu, pHwpm, mode, pRegOps, regOpCount, bVirtualized, &bAllPassed);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "Failed allowlist check: 0x%08x\n", status);
        goto exit;
    }

    if (!bAllPassed)
        allRegopsPassed = NV_FALSE;

    if (bVirtualized)
    {
        NV_ASSERT_OK_OR_GOTO(status, (regOpCount <= pProf->snapBufferSize) ? NV_OK : NV_ERR_INVALID_STATE,
            exit);

        NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
            hwpmTranslateRegopsOffset_HAL(pGpu, pHwpm, pProf->pMapInfo, mode, pProf->pSnapBuffer,
                pRegOps, regOpCount, &bAllPassed),
            exit);
        bTranslated = NV_TRUE;

        allRegopsPassed = allRegopsPassed && bAllPassed;
    }

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
        profilerBaseExecRegops(pProf, pGpu, pHwpm, pRegOps, regOpCount, mode, &bAllPassed),
        exit);

    if (!bAllPassed)
        allRegopsPassed = NV_FALSE;

    *pAllRegopsPassed = allRegopsPassed;

exit:
    if (bTranslated)
    {
        _restoreRegisterOffsets(pProf, pRegOps, regOpCount);
    }

    NV_PRINTF(LEVEL_INFO, "Exit.\n");

    return status;
}

static NV_STATUS
_profilerGetChannel(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, Channel **ppChannel)
{
    RsClient *pRsClient;
    RsResourceRef *pParentRef;
    Channel *pChannel;

    NV_ASSERT_OR_RETURN((NV_OK == serverGetClientUnderLock(&g_resServ, pProf->hClientTarget, &pRsClient)),
        NV_ERR_INVALID_STATE);

    NV_ASSERT_OR_RETURN((NV_OK == clientGetResourceRef(pRsClient, pProf->hContext, &pParentRef)),
        NV_ERR_INVALID_STATE);

    switch (pParentRef->internalClassId)
    {
        case classId(Channel):
        {
            pChannel = dynamicCast(pParentRef->pResource, Channel);
            break;
        }
        case classId(KernelChannelGroupApi):
        {
            KernelChannelGroupApi *pKernelChannelGroupApi = dynamicCast(
                pParentRef->pResource,
                KernelChannelGroupApi);
            KernelChannelGroup *pKernelChannelGroup =
                pKernelChannelGroupApi->pKernelChannelGroup;

            pChannel = fifoGetChannelFromChanNode(
                pKernelChannelGroup->pChanList->pHead);
            NV_ASSERT_OR_RETURN(pChannel != NULL, NV_ERR_INVALID_STATE);
            break;
        }
        case classId(KernelChannel):
        {
            KernelChannel *pKernelChannel = dynamicCast(pParentRef->pResource, KernelChannel);

            pChannel = kchannelGetChannel(pKernelChannel);
            break;
        }
        default:
        {
            NV_PRINTF(LEVEL_ERROR,
                      "context profiler parent object must be either a channel group or a channel: 0x%x\n", pParentRef->internalClassId);
            DBG_BREAKPOINT();
            return NV_ERR_INVALID_STATE;
        }
    }

    *ppChannel = pChannel;
    return NV_OK;
}

#if RMCFG_CLASS_ENABLED(MAXWELL_PROFILER_CONTEXT)
NV_STATUS
profilerCtxExecRegopsInternal_IMPL
(
    ProfilerCtx *pProf,
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NV2080_CTRL_GPU_REG_OP *pRegOps,
    NvU32 regOpCount
)
{
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);
    return _execCtxRegopsHelper(pProfBase, pGpu, pHwpm, pRegOps, regOpCount);
}

NV_STATUS profilerCtxPmaStreamUpdateGetPut_IMPL
(
    ProfilerCtx *pProf,
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NvU32 pmaChIdx,
    NvU32 bytesConsumed,
    NvBool bUpdateAvailableBytes,
    NvBool bWait,
    NvU32 *pBytesAvailable,
    NvBool bReturnPut,
    NvU32 *pPutPtr
)
{
#if RMCFG_MODULE_ENABLED(GR)
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);
    NV_STATUS status = NV_OK;
    Graphics *pGr = GPU_GET_GR(pGpu);
    Channel *pChannel;
    volatile NvU32 *pMemBytesAddr = NvP64_VALUE(pProfBase->pPmaStreamList[pmaChIdx].pNumBytesCpuAddr);
    NvU32 memBytes;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    NV_ASSERT_OK_OR_RETURN(_profilerGetChannel(pProfBase, pGpu, pHwpm, &pChannel));

    NV_ASSERT_OK_OR_RETURN(grStopCtxsw_HAL(pGpu, pGr));

    if (grIsChannelResident(pGpu, pGr, pChannel))
    {
        if (bytesConsumed != 0)
            hwpmPmaStreamMemBump_HAL(pGpu, pHwpm, bytesConsumed, pmaChIdx);

        if(bUpdateAvailableBytes)
        {
            NV_ASSERT_OK_OR_GOTO(status,
                _profilerBasePmaStreamGetUpdatedMemBytes(pProfBase, pGpu, pHwpm, pmaChIdx, bWait),
                profilerCtxPmaStreamUpdateGetPut_EXIT);
            if (bWait)
                *pBytesAvailable = *pMemBytesAddr;
        }
    }
    else
    {
        NV_ASSERT_OK_OR_GOTO(status,
            hwpmPmaStreamGetMemBytes_HAL(pGpu, pHwpm, pProfBase, pmaChIdx, &memBytes),
            profilerCtxPmaStreamUpdateGetPut_EXIT);

        NV_PRINTF(LEVEL_INFO, "mem_bytes: 0x%08x, bytesConsumed: 0x%08x\n",
                  memBytes, bytesConsumed);

        // emulate PMA MEM_BUMP write, which allows integer underflow.
        if (bytesConsumed != 0)
        {
            memBytes -= bytesConsumed;
            NV_ASSERT_OK_OR_GOTO(status,
                hwpmPmaStreamSetMemBytes_HAL(pGpu, pHwpm, pProfBase, memBytes, pmaChIdx),
                profilerCtxPmaStreamUpdateGetPut_EXIT);
        }

        if(bUpdateAvailableBytes)
        {
            // emulate streaming of mem_bytes.
            *pMemBytesAddr = memBytes;
            if (bWait)
                *pBytesAvailable = *pMemBytesAddr;
        }
    }

    if (bReturnPut)
    {
        NV_ASSERT_OK_OR_GOTO(status,
            hwpmPmaStreamGetMemHead_HAL(pGpu, pHwpm, pProfBase, pmaChIdx, pPutPtr),
            profilerCtxPmaStreamUpdateGetPut_EXIT);
    }

profilerCtxPmaStreamUpdateGetPut_EXIT:
    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, grStartCtxsw_HAL(pGpu, pGr));

    NV_PRINTF(LEVEL_INFO, "Exit.\n");
    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}
#endif // RMCFG_CLASS_ENABLED(MAXWELL_PROFILER_CONTEXT)

NV_STATUS profilerDevPmaStreamUpdateGetPut_IMPL
(
    ProfilerDev *pProf,
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NvU32 pmaChIdx,
    NvU32 bytesConsumed,
    NvBool bUpdateAvailableBytes,
    NvBool bWait,
    NvU32 *pBytesAvailable,
    NvBool bReturnPut,
    NvU32 *pPutPtr
)
{
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);
    NV_STATUS status = NV_OK;
    volatile NvU32 *pMemBytesAddr = NvP64_VALUE(pProfBase->pPmaStreamList[pmaChIdx].pNumBytesCpuAddr);

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    if (bytesConsumed != 0)
        hwpmPmaStreamMemBump_HAL(pGpu, pHwpm, bytesConsumed, pmaChIdx);

    if(bUpdateAvailableBytes)
    {
        // vGPU host will only trigger PMA streamout. If required,
        // vGPU guest will read the memBytes buffer to wait for updated value
        if (hypervisorIsVgxHyper())
        {
            hwpmPmaStreamTriggerMemBytesStreaming_HAL(pGpu, pHwpm, pProfBase, pmaChIdx);
        }
        else
        {
            NV_ASSERT_OK_OR_GOTO(status,
                _profilerBasePmaStreamGetUpdatedMemBytes(pProfBase, pGpu, pHwpm, pmaChIdx, bWait),
                profilerDevPmaStreamUpdateGetPut_EXIT);

            if (bWait)
                *pBytesAvailable = *pMemBytesAddr;
        }
    }

    if (bReturnPut)
    {
        NV_ASSERT_OK_OR_GOTO(status,
            hwpmPmaStreamGetMemHead_HAL(pGpu, pHwpm, pProfBase, pmaChIdx, pPutPtr),
            profilerDevPmaStreamUpdateGetPut_EXIT);
    }

profilerDevPmaStreamUpdateGetPut_EXIT:
    NV_PRINTF(LEVEL_INFO, "Exit.\n");
    return status;
}

static NV_INLINE NvBool
_profilerRangeSearch(const HWPM_REGISTER_RANGE *pRegisterRanges, unsigned int count, unsigned int offset, HWPM_REGISTER_TYPE *type)
{
    NvU32 start;
    NvU32 end;
    NvU32 mid;
    NvBool res;

    if (pRegisterRanges == NULL)
       return NV_FALSE;

    mid = 0;
    start = 0;
    end = count - 1;
    while (start < end)
    {
        mid = start + ((end - start + 1) / 2);
        if (offset < pRegisterRanges[mid].lo)
        {
            end = mid - 1;
        }
        else
        {
            start = mid;
        }
    }
    res = ((offset >= pRegisterRanges[end].lo) && (offset <= pRegisterRanges[end].hi));
    if (res)
    {
        *type = pRegisterRanges[end].type;
        // For PC Sampler register, each range should only contains one register.
        if (*type == HWPM_REGISTER_TYPE_PC_SAMPLER)
        {
            NV_ASSERT_OR_RETURN((pRegisterRanges[end].lo == pRegisterRanges[end].hi), NV_FALSE);
        }
    }
    NV_PRINTF(LEVEL_INFO, "%s \t 0x%08x (range: 0x%08x - 0x%08x) type: %d %u %u %u\n",
              ((res == 0) ? "FAILED" : "PASSED"), offset, pRegisterRanges[end].lo, pRegisterRanges[end].hi, (int)*type, start, mid, end);
    return res;
}


static NV_INLINE NvBool
_profilerBitVectorTest(PROFILER_ALLOWLIST *pWl, unsigned int offset, HWPM_REGISTER_TYPE type)
{
    const NvU8 *pBitField = pWl->bitvectors[type].pData;
    NvU32 stride = pWl->bitvectors[type].stride;
    NvU32 numElements = pWl->bitvectors[type].size;
    NvU32 rangeOffset = offset & (stride-1);
    rangeOffset >>= 2;

    if (type == HWPM_REGISTER_TYPE_PC_SAMPLER)
    {
        // For PC Sampler register, there is no corresponding bitvector.
        NV_ASSERT_OR_RETURN(pBitField == NULL, NV_FALSE);
        NV_ASSERT_OR_RETURN(numElements == 0, NV_FALSE);
        return NV_TRUE;
    }

    NV_PRINTF(LEVEL_INFO, "offset: 0x%08x, stride: 0x%08x, numElements: %d, rangeOffset: 0x%08x, type: %d\n",
        offset, stride, numElements, rangeOffset, type);

    return (rangeOffset < numElements*8 ? (NvBool) !!(pBitField[rangeOffset/8] & NVBIT(rangeOffset%8)) : NV_FALSE);
}

static NV_INLINE NvU8
_profilerGetRegOpType(ProfilerBase *pProf, HWPM_REGISTER_TYPE regType)
{
    return pProf->regOpType[regType];
}

static NV_STATUS
_profilerBaseCheckAllowlist
(
    ProfilerBase *pProf,
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NVB0CC_REGOPS_MODE mode,
    NV2080_CTRL_GPU_REG_OP *regops,
    NvU32 count,
    NvBool bSnap,
    NvBool *bAllPassed
)
{
    NV_STATUS status = NV_OK;
    NvU32 i;
    PROFILER_DYNAMIC_ALLOWLIST *pDynamicAllowlist = &pProf->dynamicAllowlist;

    NV_ASSERT_OR_RETURN(((mode == NVB0CC_REGOPS_MODE_ALL_OR_NONE) ||
                       (mode == NVB0CC_REGOPS_MODE_CONTINUE_ON_ERROR)),
                      NV_ERR_INVALID_ARGUMENT);

    *bAllPassed = NV_FALSE;
    for (i = 0; i < count; i++)
    {
        NV2080_CTRL_GPU_REG_OP *pRegOp = &regops[i];
        NvBool bFound = NV_FALSE;
        NvU32 offset;
        NvBool is64BitOp = NV_FALSE;
        HWPM_REGISTER_TYPE type = HWPM_REGISTER_TYPE_INVALID;
        HWPM_REGISTER_TYPE typeOther = HWPM_REGISTER_TYPE_INVALID;

        if ((pRegOp->regOp == NV2080_CTRL_GPU_REG_OP_WRITE_64) ||
            (pRegOp->regOp == NV2080_CTRL_GPU_REG_OP_READ_64))
            is64BitOp = NV_TRUE;

        if (pRegOp->regStatus != NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS)
        {
            continue;
        }

        offset = pRegOp->regOffset;

        bFound = _profilerRangeSearch(pDynamicAllowlist->pOuterRanges, pDynamicAllowlist->outerRangesSize, offset, &type);
        if (bFound)
        {
            if (is64BitOp)
            {
                bFound = _profilerRangeSearch(pDynamicAllowlist->pOuterRanges, pDynamicAllowlist->outerRangesSize,
                                              offset+4, &typeOther);
                if (typeOther != type)
                    bFound = NV_FALSE;
            }

            if (bFound)
            {

                if (!pProf->permissions.canAccessAnyReservedPmRegister)
                {
                    bFound = _profilerBitVectorTest(&pProf->allowlist, offset, type);
                    if (is64BitOp && bFound)
                    {
                        bFound = _profilerBitVectorTest(&pProf->allowlist, offset+4, type);
                    }
                }
            }
        }
        else
        {
            bFound = _profilerRangeSearch(pProf->dynamicAllowlist.pPerfmuxesRanges, pProf->dynamicAllowlist.perfmuxesRangesSize,
                                          offset, &type);
            if (bFound)
            {
                if (is64BitOp)
                {
                    bFound = _profilerRangeSearch(pProf->dynamicAllowlist.pPerfmuxesRanges, pProf->dynamicAllowlist.perfmuxesRangesSize,
                                                  offset+4, &typeOther);
                    if (typeOther != type)
                        bFound = NV_FALSE;
                }
            }
        }

        if (pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_DYNAMIC_SKIP_ALLOWLIST_CHECK))
        {
            // pretend allowlist check passed.
            bFound = NV_TRUE;
        }

        if (bFound)
        {
            if (bSnap)
            {
                pProf->pSnapBuffer[i].offset = offset;
                pProf->pSnapBuffer[i].type = type;
            }

            pRegOp->regType = _profilerGetRegOpType(pProf, type);
            pRegOp->regStatus = NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS;
            NV_PRINTF(LEVEL_INFO, "offset: 0x%x, regop type: %s\n",
                      offset, REGOP_TYPE_IS_GR_CTX(pRegOp->regType) ? "Context" : "Device");
        }
        else
        {
            NV_PRINTF(LEVEL_INFO, "bad offset: 0x%x\n", offset);
            pRegOp->regStatus = NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OFFSET;
            status = NV_ERR_INSUFFICIENT_PERMISSIONS;
            if (mode == NVB0CC_REGOPS_MODE_ALL_OR_NONE)
                break;
        }
    }

    if (status == NV_OK)
        *bAllPassed = NV_TRUE;

    if (mode == NVB0CC_REGOPS_MODE_CONTINUE_ON_ERROR)
        status = NV_OK;

    return status;
}

#if RMCFG_MODULE_ENABLED(GR)
static NV_INLINE NvBool
_findRegOpOffsetinCtxswBuffer(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm, Graphics *pGr, NV2080_CTRL_GPU_REG_OP *pRegOp)
{
    PROFILER_DYNAMIC_ALLOWLIST *pDynamicAllowlist = &pProf->dynamicAllowlist;
    NvU32 offsetLo;
    NvU32 offsetHi;
    NvU32 numOffsets;
    NvU32 offsetAddr;
    NvU32 regOffset = pRegOp->regOffset;
    NV_STATUS status = NV_OK;
    HWPM_REGISTER_TYPE type = HWPM_REGISTER_TYPE_INVALID;
    NvBool found = NV_FALSE;

    _profilerRangeSearch(pDynamicAllowlist->pOuterRanges, pDynamicAllowlist->outerRangesSize, regOffset, &type);

    if ((type == HWPM_REGISTER_TYPE_SMPC) || (type == HWPM_REGISTER_TYPE_PC_SAMPLER))
    {
        status = grGetCtxBufferOffsets_HAL(pGpu, pGr, regOffset, 1, &offsetLo,
                                           &offsetAddr, &numOffsets);

        if ((status == NV_OK) && (offsetLo != 0))
        {

            if ((pRegOp->regOp == NV2080_CTRL_GPU_REG_OP_WRITE_64) ||
                (pRegOp->regOp == NV2080_CTRL_GPU_REG_OP_READ_64))
            {
                status = grGetCtxBufferOffsets_HAL(pGpu, pGr, regOffset + 4, 1, &offsetHi,
                                                   &offsetAddr, &numOffsets);
                if ((status == NV_OK) && (offsetHi != 0))
                    found = NV_TRUE;
            }
            else
            {
                found = NV_TRUE;
            }
        }
    }
    else
    {
        status = grGetPmCtxBufferOffsets_HAL(pGpu, pGr, regOffset, 1,
                                             &offsetLo, &offsetAddr, &numOffsets);
        if (status == NV_OK)
        {
            if ((pRegOp->regOp == NV2080_CTRL_GPU_REG_OP_WRITE_64) ||
                (pRegOp->regOp == NV2080_CTRL_GPU_REG_OP_READ_64))
            {
                status = grGetPmCtxBufferOffsets_HAL(pGpu, pGr, regOffset + 4, 1,
                                                     &offsetHi, &offsetAddr, &numOffsets);
                if (status == NV_OK)
                    found = NV_TRUE;
            }
            else
            {
                found = NV_TRUE;
            }
        }
    }

    if (found)
    {
        pRegOp->regStatus = NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS;
        NV_PRINTF(LEVEL_INFO, "found ctx offset: 0x%x in %s buffer\n",
              regOffset, (type == HWPM_REGISTER_TYPE_SMPC) ? "SMPC" : "HWPM");
    }
    else
    {
        pRegOp->regStatus = NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OFFSET;
        NV_PRINTF(LEVEL_ERROR, "bad ctx offset: 0x%x\n", regOffset);
    }

    return found;
}
#endif // RMCFG_MODULE_ENABLED(GR)

/**
 * @brief Validates if regop offsets are per context offsets, it only checks regops that are valid.
 */
static NV_STATUS
_profilerBaseValidateHwpmContextOffsets
(
    ProfilerBase *pProf,
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NVB0CC_REGOPS_MODE mode,
    NV2080_CTRL_GPU_REG_OP *regops,
    NvU32 count,
    NvBool *bAllPassed
)
{
#if RMCFG_MODULE_ENABLED(GR)
    NV_STATUS status = NV_OK;
    Graphics *pGr = GPU_GET_GR(pGpu);
    NvU32 i;

    *bAllPassed = NV_FALSE;
    for (i = 0; i < count; i++)
    {
        NV2080_CTRL_GPU_REG_OP *pRegOp = &regops[i];

        if ((pRegOp->regStatus != NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS) ||
            (!REGOP_TYPE_IS_GR_CTX(pRegOp->regType)))
        {
            continue;
        }

        if (!_findRegOpOffsetinCtxswBuffer(pProf, pGpu, pHwpm, pGr, pRegOp))
        {
            status = NV_ERR_INVALID_ARGUMENT;
            if (mode == NVB0CC_REGOPS_MODE_ALL_OR_NONE)
            {
                break;
            }
        }
    }

    if (status == NV_OK)
        *bAllPassed = NV_TRUE;

    if (mode == NVB0CC_REGOPS_MODE_CONTINUE_ON_ERROR)
        status = NV_OK;

    return status;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GR)
}

NV_STATUS
profilerBaseReservePmAreaPcSampler_IMPL(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
    NV_STATUS status = NV_OK;
    const PM_RESOURCE_TYPE resourceType = PM_RESOURCE_TYPE_PC_SAMPLER;
    NvBool bReserved = NV_FALSE;
    NvU32 resourceIdx;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    if (pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE)
    {
        if (!pProf->permissions.device.canAccessPcSampler)
        {
            return NV_ERR_INSUFFICIENT_PERMISSIONS;
        }
    }

    if (pProf->reservationScope == PM_RESERVATION_SCOPE_CONTEXT)
    {
        if (!pProf->permissions.context.canAccessPcSampler)
        {
            return NV_ERR_INSUFFICIENT_PERMISSIONS;
        }
    }

    if (pProf->bBound)
    {
        return NV_ERR_INVALID_REQUEST;
    }

    NV_ASSERT_OK_OR_GOTO(status,
        profilerBaseAcquireReservation(pProf, pGpu, pHwpm, resourceType, &resourceIdx),
        profilerBaseReservePmAreaPcSampler_EXIT);
    bReserved = NV_TRUE;

    NV_ASSERT_OK_OR_GOTO(status,
        hwpmConstructPcSamplerAllowlistRanges_HAL(pGpu, pHwpm, pProf->hClient, pProf->numGpcs, &pProf->dynamicAllowlist.pPcSamplerRanges,
            &pProf->dynamicAllowlist.pcSamplerRangesSize), profilerBaseReservePmAreaPcSampler_EXIT);

    if (pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE)
    {
        pProf->regOpType[HWPM_REGISTER_TYPE_PC_SAMPLER] = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
        pProf->ctxsw[resourceType] = NV_TRUE;
    }

profilerBaseReservePmAreaPcSampler_EXIT:
    if (status != NV_OK)
    {
        if (pProf->dynamicAllowlist.pPcSamplerRanges != NULL)
        {
            portMemFree(pProf->dynamicAllowlist.pPcSamplerRanges);
            pProf->dynamicAllowlist.pPcSamplerRanges = NULL;
            pProf->dynamicAllowlist.pcSamplerRangesSize = 0;
        }

        if (bReserved)
        {
            profilerBaseReleaseReservation(pProf, pGpu, pHwpm, resourceType, resourceIdx);
        }
    }
    NV_PRINTF(LEVEL_INFO, "Exit (status: 0x%08x).\n", status);
    return status;
}

NV_STATUS
profilerBaseReleasePmAreaPcSampler_IMPL(ProfilerBase *pProf, POBJGPU pGpu, POBJHWPM pHwpm)
{
    NV_STATUS status = NV_OK;
    const PM_RESOURCE_TYPE type = PM_RESOURCE_TYPE_PC_SAMPLER;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");
    if (!pProf->reservationInfo[type].pInstReserved[0])
    {
        return NV_ERR_INVALID_REQUEST;
    }

    if (pProf->bBound)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, profilerBaseUnbindPmResources(pProf, pGpu, pHwpm));
    }

    NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status, profilerBaseReleaseReservation(pProf, pGpu, pHwpm, type, 0));

    if (pProf->reservationScope == PM_RESERVATION_SCOPE_DEVICE)
    {
        if (pProf->ctxsw[type])
        {
            pProf->ctxsw[type] = NV_FALSE;
        }
    }

    NV_PRINTF(LEVEL_INFO, "Exit (status: 0x%08x).\n", status);
    return status;
}


static inline NvBool
_translateChiplet(HWPM_INDEX_MAP_INFO *pMapInfo, const NvU32 chipletIdx, const NvU32 chipletType, NvU32 *pRealChipletIdx, NvU32 *pChipletKind)
{
    *pRealChipletIdx = HWPM_INVALID_INDEX;
    *pChipletKind = HWPM_PMM_CHIPLET_KIND_INVALID;
    switch(chipletType)
    {
        case NVB0CC_CHIPLET_TYPE_SYS:
        {
            *pChipletKind = HWPM_PMM_CHIPLET_KIND_SYS;
            *pRealChipletIdx = chipletIdx;
            break;
        }
        case NVB0CC_CHIPLET_TYPE_FBP:
        {
            *pChipletKind = HWPM_PMM_CHIPLET_KIND_FBP;
            *pRealChipletIdx = (pMapInfo ? pMapInfo->fbpMap.pElems[chipletIdx] : chipletIdx);
            break;
        }
        case NVB0CC_CHIPLET_TYPE_GPC:
        {
            *pChipletKind = HWPM_PMM_CHIPLET_KIND_GPC;
            *pRealChipletIdx = (pMapInfo ? pMapInfo->gpcMap.pElems[chipletIdx] : chipletIdx);
            break;
        }
        default:
        {
            break;
        }
    }

    if ((*pRealChipletIdx == HWPM_INVALID_INDEX) || (*pChipletKind == HWPM_PMM_CHIPLET_KIND_INVALID))
    {
        return NV_FALSE;
    }

    return NV_TRUE;
}

NV_STATUS
profilerDevSetHsCredits_IMPL
(
    ProfilerDev *pProf,
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NVB0CC_CTRL_SET_HS_CREDITS_PARAMS* pParams
)
{
    NvU32 i;
    NV_STATUS status;
    HWPM_INDEX_MAP_INFO *pMapInfo;
    ProfilerBase *pProfBase = staticCast(pProf, ProfilerBase);
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);
    NvU32 pmaChIdx;
    NvU32 numChannels;

    numChannels = 0;
    for (i = 0; i < pHwpm->maxPmaChannels; i++)
    {
        if (pProfBase->pPmaStreamList[i].bValid)
        {
            numChannels++;
        }
    }
    // this interface is not supported if more than 1 channel is allocated by the client.
    NV_CHECK_OR_RETURN(LEVEL_ERROR, (numChannels <= 1), NV_ERR_NOT_SUPPORTED);

    pmaChIdx = pParams->pmaChannelIdx;
    NV_CHECK_OR_RETURN(LEVEL_ERROR, pProfBase->pPmaStreamList[pmaChIdx].bValid, NV_ERR_INVALID_REQUEST);

    if (!pProfBase->bBound)
    {
        return NV_ERR_INVALID_REQUEST;
    }

    pMapInfo = NULL;
    if (pProfBase->bSmcGpuPartitioningEnabled && !kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfBase->hClient))
    {
        pMapInfo = pProfBase->pMapInfo;
        NV_CHECK_OR_RETURN(LEVEL_ERROR, (pMapInfo != NULL), NV_ERR_INVALID_STATE);
    }

    NV_CHECK_OK_OR_ELSE(status, LEVEL_ERROR, 
        hwpmResetHighSpeedStreamingCredits_HAL(pGpu, pHwpm, pProfBase, pmaChIdx),
        return status;);

    for (i = 0; i < pParams->numEntries; i++)
    {
        NvU32 realChipletIdx;
        NvU32 chipletKind;
        const NvU32 chipletType = pParams->creditInfo[i].chipletType;
        const NvU32 chipletIdx = pParams->creditInfo[i].chipletIndex;
        const NvU32 numCredits = pParams->creditInfo[i].numCredits;

        NV_ASSERT_TRUE_OR_GOTO(status,
            _translateChiplet(pMapInfo, chipletIdx, chipletType, &realChipletIdx, &chipletKind),
            NV_ERR_INVALID_STATE, resetCreditsAndExit);
        NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
            hwpmSetHighSpeedStreamingCredits_HAL(pGpu, pHwpm, pProfBase, chipletKind, pmaChIdx, realChipletIdx, numCredits), resetCreditsAndExit);
    }

    // Make sure all the writes to all the chiplets are finished.
    gpuIssuePriFence_HAL(pGpu, GPU_PRI_FENCE_TARGET_ALL);
resetCreditsAndExit:
    if (status != NV_OK)
    {
        hwpmResetHighSpeedStreamingCredits_HAL(pGpu, pHwpm, pProfBase, pmaChIdx);
    }

    return status;
}

NV_STATUS
profilerDevGetHsCredits_IMPL
(
    ProfilerDev *pProf,
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NVB0CC_CTRL_GET_HS_CREDITS_PARAMS* pParams
)
{
    NvU32 i;
    NV_STATUS status;
    HWPM_INDEX_MAP_INFO *pMapInfo;
    ProfilerBase *pProfBase  = staticCast(pProf, ProfilerBase);
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);
    NvU32 pmaChIdx;
    NvU32 numChannels;

    numChannels = 0;
    for (i = 0; i < pHwpm->maxPmaChannels; i++)
    {
        if (pProfBase->pPmaStreamList[i].bValid)
        {
            numChannels++;
        }
    }
    // this interface is not supported if more than 1 channel is allocated by the client.
    NV_CHECK_OR_RETURN(LEVEL_ERROR, (numChannels <= 1), NV_ERR_NOT_SUPPORTED);

    pmaChIdx = pParams->pmaChannelIdx;
    NV_CHECK_OR_RETURN(LEVEL_ERROR, pProfBase->pPmaStreamList[pmaChIdx].bValid, NV_ERR_INVALID_REQUEST);

    if (!pProfBase->bBound)
    {
        return NV_ERR_INVALID_REQUEST;
    }

    status = NV_OK;
    pMapInfo = NULL;
    if (pProfBase->bSmcGpuPartitioningEnabled && !kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfBase->hClient))
    {
        pMapInfo = pProfBase->pMapInfo;
        NV_CHECK_OR_RETURN(LEVEL_ERROR, (pMapInfo != NULL), NV_ERR_INVALID_STATE);
    }

    for (i = 0; i < pParams->numEntries; i++)
    {
        NvU32 realChipletIdx;
        NvU32 chipletKind;
        NvU32 numCredits = 0;
        const NvU32 chipletType = pParams->creditInfo[i].chipletType;
        const NvU32 chipletIdx = pParams->creditInfo[i].chipletIndex;

        NV_ASSERT_TRUE_OR_GOTO(status,
            _translateChiplet(pMapInfo, chipletIdx, chipletType, &realChipletIdx, &chipletKind),
            NV_ERR_INVALID_STATE, exit);
        NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
            hwpmGetHighSpeedStreamingCredits_HAL(pGpu, pHwpm, pProfBase, chipletKind, pmaChIdx, realChipletIdx, &numCredits), exit);
        pParams->creditInfo[i].numCredits = numCredits;
    }

exit:
    return status;
}

