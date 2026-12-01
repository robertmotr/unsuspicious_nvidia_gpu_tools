/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2018-2022 by NVIDIA Corporation.  All rights reserved.  All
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
#include "gpu/perf/objperf.h"
#include "gpu/gpu.h"
#include "gpu/hwpm/pm_reserv_mgr.h"
#include "mem_mgr/mem.h"
#include "gpu/bus/bus.h"
#include "resserv/rs_client.h"
#include "vgpu/rpc.h"
#include "gpu/hwpm/profiler_v2.h"
#include "rmapi/rs_utils.h"
#include "core/thread_state.h"
#include "ctrl/ctrlb0cc/ctrlb0ccinternal.h"
#include "virtualization/hypervisor/hypervisor.h"
#include "kernel/gpu/mem_mgr/mem_mgr.h"
#include "fermi/gf100/gf100_bus.h"
#include "gpu/bus/kern_bus.h"

#if RMCFG_MODULE_ENABLED(GRMGR)
#include "physical/gpu/gr/graphics_manager.h"
#endif // RMCFG_MODULE_ENABLED(GRMGR)
#if RMCFG_MODULE_ENABLED(GR)
#include "physical/gpu/gr/graphics.h"
#endif // RMCFG_MODULE_ENABLED(GR)

/* ------------------------ Macros ----------------------------------------- */

/* ------------------------ Static Function Prototypes --------------------- */
static NV_STATUS _issueRpcToHost(POBJGPU pGpu);

/* ------------------------ Static Const Data ------------------------------ */

/* ------------------------ Public Functions  ------------------------------ */
NV_STATUS
profilerBaseCtrlCmdReserveHwpmLegacy_IMPL
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_RESERVE_HWPM_LEGACY_PARAMS *pParams
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    NV_STATUS status = NV_ERR_GENERIC;
    NvBool bRestoreGr = NV_FALSE;
    NvU32  prevEngine = GR_INDEX_INVALID;
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    if (IS_VIRTUAL(pGpu))
    {
        return _issueRpcToHost(pGpu);
    }

    if (pProfiler->bSmcGpuPartitioningEnabled)
    {
        if (!kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfiler->hClient))
        {
#if RMCFG_MODULE_ENABLED(GRMGR)
            NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = { 0 };

            NV_ASSERT_OK_OR_GOTO(status,
                grmgrCtrlRouteGR(pGpu, pGrMgr, pProfiler->hClient, &grRouteInfo, NULL, &prevEngine),
                profilerBaseCtrlCmdReserveHwpmLegacy_IMPL_EXIT);
            bRestoreGr = NV_TRUE;
#else
            return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GRMGR)
        }
    }

    status = profilerBaseReserveHwpmLegacy(pProfiler, pGpu, pHwpm, pParams->ctxsw);
    if (status != NV_OK)
    {
        goto profilerBaseCtrlCmdReserveHwpmLegacy_IMPL_EXIT;
    }

profilerBaseCtrlCmdReserveHwpmLegacy_IMPL_EXIT:
#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)

    return status;
}

NV_STATUS
profilerBaseCtrlCmdReleaseHwpmLegacy_IMPL
(
    ProfilerBase *pProfiler
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    NV_STATUS status = NV_ERR_GENERIC;
    NvBool bRestoreGr = NV_FALSE;
    NvU32  prevEngine = GR_INDEX_INVALID;
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    if (pProfiler->bSmcGpuPartitioningEnabled)
    {
        if (!kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfiler->hClient))
        {
#if RMCFG_MODULE_ENABLED(GRMGR)
            NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = { 0 };

            NV_ASSERT_OK_OR_GOTO(status,
                grmgrCtrlRouteGR(pGpu, pGrMgr, pProfiler->hClient, &grRouteInfo, NULL, &prevEngine),
                profilerBaseCtrlCmdReleaseHwpmLegacy_IMPL_EXIT);
            bRestoreGr = NV_TRUE;
#else
            return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GRMGR)
        }
    }

    status = profilerBaseReleaseHwpmLegacy(pProfiler, pGpu, pHwpm);
    if (status != NV_OK)
    {
        goto profilerBaseCtrlCmdReleaseHwpmLegacy_IMPL_EXIT;
    }

profilerBaseCtrlCmdReleaseHwpmLegacy_IMPL_EXIT:
#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)
    return status;
}

NV_STATUS
profilerBaseCtrlCmdReservePmAreaSmpc_IMPL
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_RESERVE_PM_AREA_SMPC_PARAMS *pParams
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    NV_STATUS status = NV_OK;
    NvBool bRestoreGr = NV_FALSE;
    NvU32  prevEngine = GR_INDEX_INVALID;
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    if (IS_VIRTUAL(pGpu))
    {
        return _issueRpcToHost(pGpu);
    }

    if (pProfiler->bSmcGpuPartitioningEnabled)
    {
        if (kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfiler->hClient))
        {
            // SMPC is currently not supported for device-level monitoring in SMC mode.
            return NV_ERR_NOT_SUPPORTED;
        }
        else
        {
#if RMCFG_MODULE_ENABLED(GRMGR)
            NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = { 0 };

            NV_ASSERT_OK_OR_GOTO(status,
                grmgrCtrlRouteGR(pGpu, pGrMgr, pProfiler->hClient, &grRouteInfo, NULL, &prevEngine),
                profilerBaseCtrlCmdReservePmAreaSmpc_IMPL_EXIT);
            bRestoreGr = NV_TRUE;
#else
            return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GRMGR)
        }
    }

    status = profilerBaseReservePmAreaSmpc(pProfiler, pGpu, pHwpm, pParams->ctxsw);
    if (status != NV_OK)
    {
        goto profilerBaseCtrlCmdReservePmAreaSmpc_IMPL_EXIT;
    }

profilerBaseCtrlCmdReservePmAreaSmpc_IMPL_EXIT:
#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)
    return status;
}

NV_STATUS
profilerBaseCtrlCmdReleasePmAreaSmpc_IMPL
(
    ProfilerBase *pProfiler
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    NV_STATUS status = NV_OK;
    NvBool bRestoreGr = NV_FALSE;
    NvU32  prevEngine = GR_INDEX_INVALID;
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    if (pProfiler->bSmcGpuPartitioningEnabled)
    {
        if (!kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfiler->hClient))
        {
#if RMCFG_MODULE_ENABLED(GRMGR)
            NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = { 0 };

            NV_ASSERT_OK_OR_GOTO(status,
                grmgrCtrlRouteGR(pGpu, pGrMgr, pProfiler->hClient, &grRouteInfo, NULL, &prevEngine),
                profilerBaseCtrlCmdReleasePmAreaSmpc_IMPL_EXIT);
            bRestoreGr = NV_TRUE;
#else
            return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GRMGR)
        }
    }

    status = profilerBaseReleasePmAreaSmpc(pProfiler, pGpu, pHwpm);
    if (status != NV_OK)
    {
        goto profilerBaseCtrlCmdReleasePmAreaSmpc_IMPL_EXIT;
    }

profilerBaseCtrlCmdReleasePmAreaSmpc_IMPL_EXIT:
#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)
    return status;
}

NV_STATUS
profilerBaseCtrlCmdReservePmAreaPcSampler_IMPL
(
    ProfilerBase *pProfiler
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    NV_STATUS status = NV_OK;
    NvBool bRestoreGr = NV_FALSE;
    NvU32 prevEngine = GR_INDEX_INVALID;
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    if (IS_VIRTUAL(pGpu))
    {
        return _issueRpcToHost(pGpu);
    }

    if (pProfiler->hContext == 0)
    {
        NV_PRINTF(LEVEL_ERROR, "PC Sampling reservation is only allowed with a valid GR context.\n");
        return NV_ERR_NOT_SUPPORTED;
    }

    if (pProfiler->bSmcGpuPartitioningEnabled)
    {
        if (kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfiler->hClient))
        {
            NV_PRINTF(LEVEL_ERROR, "PC Sampling reservation is not supported for device-level monitoring in SMC mode.\n");
            return NV_ERR_NOT_SUPPORTED;
        }
        else
        {
#if RMCFG_MODULE_ENABLED(GRMGR)
            NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = { 0 };

            NV_ASSERT_OK_OR_GOTO(status,
                grmgrCtrlRouteGR(pGpu, pGrMgr, pProfiler->hClient, &grRouteInfo, NULL, &prevEngine),
                profilerBaseCtrlCmdReservePmAreaPcSamper_IMPL_EXIT);
            bRestoreGr = NV_TRUE;
#else
            return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GRMGR)
        }
    }

    NV_ASSERT_OK_OR_GOTO(status,
        profilerBaseReservePmAreaPcSampler(pProfiler, pGpu, pHwpm),
        profilerBaseCtrlCmdReservePmAreaPcSamper_IMPL_EXIT);

profilerBaseCtrlCmdReservePmAreaPcSamper_IMPL_EXIT:
#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)
    return status;
}

NV_STATUS
profilerBaseCtrlCmdReleasePmAreaPcSampler_IMPL
(
    ProfilerBase *pProfiler
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    NV_STATUS status = NV_OK;
    NvBool bRestoreGr = NV_FALSE;
    NvU32 prevEngine = GR_INDEX_INVALID;
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    if (pProfiler->bSmcGpuPartitioningEnabled)
    {
        if (!kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfiler->hClient))
        {
#if RMCFG_MODULE_ENABLED(GRMGR)
            NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = { 0 };

            NV_ASSERT_OK_OR_GOTO(status,
                grmgrCtrlRouteGR(pGpu, pGrMgr, pProfiler->hClient, &grRouteInfo, NULL, &prevEngine),
                profilerBaseCtrlCmdReleasePmAreaPcSampler_IMPL_EXIT);
            bRestoreGr = NV_TRUE;
#else
            return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GRMGR)
        }
    }

    NV_ASSERT_OK_OR_GOTO(status,
        profilerBaseReleasePmAreaPcSampler(pProfiler, pGpu, pHwpm),
        profilerBaseCtrlCmdReleasePmAreaPcSampler_IMPL_EXIT);

profilerBaseCtrlCmdReleasePmAreaPcSampler_IMPL_EXIT:
#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)
    return status;
}

/*
 * To be called on vGPU guest only.
 * Will issue RPC to vGPU host and map memBytes buffer to guest CPU VA
 */
static NV_STATUS
_profilerBaseCtrlCmdAllocPmaStreamVgpuGuest
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_ALLOC_PMA_STREAM_PARAMS *pParams,
    Memory *pMemPmaAvailBytes,
    Memory *pMemPmaBuffer
)
{
    NV_STATUS status = NV_OK;
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    NvP64 pPriv = NvP64_NULL;
    NvP64 pCpuAddr = NvP64_NULL;
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    RM_API   *pRmApi = rmapiGetInterface(RMAPI_GPU_LOCK_INTERNAL);
    NvHandle  hClient = RES_GET_CLIENT_HANDLE(pProfiler);
    NvHandle  hObject = RES_GET_HANDLE(pProfiler);
    PMEMORY_DESCRIPTOR pTgtMemDescPmaAvailBytes = NULL;
    PMEMORY_DESCRIPTOR pTgtMemDescPmaBuffer = NULL;
    NVB0CC_CTRL_INTERNAL_SRIOV_PROMOTE_PMA_STREAM_PARAMS promoteParams;

    // vGPU only supports PMA buffers to be allocated in sysmem
    NV_ASSERT_OR_RETURN ((memdescGetAddressSpace(pMemPmaAvailBytes->pMemDesc) == ADDR_SYSMEM),
                          NV_ERR_NOT_SUPPORTED);
    NV_ASSERT_OR_RETURN ((memdescGetAddressSpace(pMemPmaBuffer->pMemDesc) == ADDR_SYSMEM),
                          NV_ERR_NOT_SUPPORTED);

    status = _issueRpcToHost(pGpu);
    if (status != NV_OK)
    {
        return status;
    }

    // Map user-sent MEM_BYTES_ADDR buffer in CPU VA for guest RM to access the available bytes
    status = memdescCreateSubMem(&pTgtMemDescPmaAvailBytes,
                                 pMemPmaAvailBytes->pMemDesc, NULL,
                                 pParams->pmaBytesAvailableOffset,
                                 NVB0CC_PMA_BYTES_AVAILABLE_SIZE);
    if (status != NV_OK)
    {
        goto _profilerBaseCtrlCmdAllocPmaStreamVgpuGuest_EXIT;
    }

    status = memdescMap(pTgtMemDescPmaAvailBytes, 0, pTgtMemDescPmaAvailBytes->Size, NV_TRUE,
                        NV_PROTECT_READ_WRITE, &pCpuAddr, &pPriv);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "Mapping of MEM_BYTES_ADDR buffer into CPU VA failed: 0x%x\n", status);
        goto _profilerBaseCtrlCmdAllocPmaStreamVgpuGuest_EXIT;
    }

    if (pProfiler->pPmaStreamList) {
        pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pNumBytesBufDesc = pTgtMemDescPmaAvailBytes;
        pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pNumBytesCpuAddr = pCpuAddr;
        pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pNumBytesCpuAddrPriv = pPriv;
    }
    else {
        status = NV_ERR_INVALID_STATE;
        goto _profilerBaseCtrlCmdAllocPmaStreamVgpuGuest_EXIT;
    }

    // In full SRIOV, buffer VAs will be generated on host, but they can be bound to PMA engine
    // on host only. Thus, generate VAs and HWPM IB and convey them to host.
    if (IS_SRIOV_FULL_GUEST(pGpu))
    {
        status = memdescCreateSubMem(&pTgtMemDescPmaBuffer,
                                     pMemPmaBuffer->pMemDesc, NULL,
                                     pParams->pmaBufferOffset,
                                     pParams->pmaBufferSize);
        if (status != NV_OK)
        {
            goto _profilerBaseCtrlCmdAllocPmaStreamVgpuGuest_EXIT;
        }

        pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pRecordBufDesc = pTgtMemDescPmaBuffer;

        status = hwpmStreamoutAllocPmaStream(pGpu, pHwpm, pProfiler->id,
                                             pTgtMemDescPmaBuffer,
                                             pTgtMemDescPmaAvailBytes,
                                             pParams->pmaChannelIdx,
                                             &pProfiler->pPmaStreamList[pParams->pmaChannelIdx]);
        if (status != NV_OK)
        {
            goto _profilerBaseCtrlCmdAllocPmaStreamVgpuGuest_EXIT;
        }

        promoteParams.pmaChannelIdx = pParams->pmaChannelIdx;

        status = pRmApi->Control(pRmApi,
                                 hClient,
                                 hObject,
                                 NVB0CC_CTRL_CMD_INTERNAL_SRIOV_PROMOTE_PMA_STREAM,
                                 &promoteParams, sizeof(promoteParams));
        if (status != NV_OK)
        {
            goto _profilerBaseCtrlCmdAllocPmaStreamVgpuGuest_EXIT;
        }

        pParams->pmaBufferVA    = pProfiler->pPmaStreamList[pParams->pmaChannelIdx].vaddrRecordBuf;
    }

    pProfiler->pPmaStreamList[pParams->pmaChannelIdx].bValid = NV_TRUE;

_profilerBaseCtrlCmdAllocPmaStreamVgpuGuest_EXIT:
    if (status != NV_OK)
    {
        if (pCpuAddr != NvP64_NULL)
        {
            memdescUnmap(pTgtMemDescPmaAvailBytes, NV_TRUE, osGetCurrentProcess(), pCpuAddr, pPriv);
            if (pProfiler->pPmaStreamList)
            {
                pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pNumBytesCpuAddr = NvP64_NULL;
                pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pNumBytesCpuAddrPriv = NvP64_NULL;
            }
        }
        if (pTgtMemDescPmaAvailBytes)
        {
            memdescFree(pTgtMemDescPmaAvailBytes);
            memdescDestroy(pTgtMemDescPmaAvailBytes);
            if (pProfiler->pPmaStreamList)
            {
                pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pNumBytesBufDesc = NULL;
            }
        }
        if (pTgtMemDescPmaBuffer)
        {
            memdescFree(pTgtMemDescPmaBuffer);
            memdescDestroy(pTgtMemDescPmaBuffer);
            if (pProfiler->pPmaStreamList)
            {
                pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pRecordBufDesc = NULL;
            }
        }
    }

    return status;
}

NV_STATUS
profilerBaseCtrlCmdInternalAllocPmaStream_IMPL
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_ALLOC_PMA_STREAM_PARAMS *pParams
)
{
    POBJGPU            pGpu                     = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM           pHwpm                    = GPU_GET_HWPM(pGpu);
    GraphicsManager   *pGrMgr                   = GPU_GET_GRMGR(pGpu);
    RsResourceRef     *pProfilerRef             = RES_GET_REF(pProfiler);
    RsResourceRef     *pMemoryPmaBufferRef      = NULL;
    RsResourceRef     *pMemoryPmaAvailBytesRef  = NULL;
    Memory            *pMemPmaBuffer            = NULL;
    Memory            *pMemPmaAvailBytes        = NULL;
    PMEMORY_DESCRIPTOR pTgtMemDescPmaBuffer     = NULL;
    PMEMORY_DESCRIPTOR pTgtMemDescPmaAvailBytes = NULL;
    NV_STATUS          status                   = NV_OK;
    NvBool             bSubmemPmaBuffer         = NV_FALSE;
    NvBool             bSubmemPmaAvailBytes     = NV_FALSE;
    NvBool             bRestoreGr               = NV_FALSE;
    NvU32              prevEngine               = GR_INDEX_INVALID;
    NvHandle           hClient                  = RES_GET_CLIENT_HANDLE(pProfiler);
    KernelMIGManager  *pKernelMIGManager        = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    // On full SRIOV, the PMA buffers will be managed on guest itself. Host will not have memory
    // references to the buffers. Thus, host will only acquire reservation and setup HWPM.
    if (IS_SRIOV_FULL_HOST(pGpu))
    {
        status = profilerBaseAllocPmaStream(pProfiler, pGpu, pHwpm,
            pTgtMemDescPmaBuffer, pTgtMemDescPmaAvailBytes, pParams->ctxsw, &pParams->pmaChannelIdx, &pParams->pmaBufferVA);
        if (status != NV_OK)
        {
            goto profilerBaseCtrlCmdAllocPmaStream_IMPL_EXIT;
        }
        return status;
    }

    status = serverutilGetResourceRef(hClient, pParams->hMemPmaBuffer, &pMemoryPmaBufferRef);
    if (status != NV_OK)
    {
        return status;
    }

    pMemPmaBuffer = dynamicCast(pMemoryPmaBufferRef->pResource, Memory);
    if (pMemPmaBuffer == NULL)
    {
        return NV_ERR_INVALID_OBJECT;
    }

    status = serverutilGetResourceRef(hClient, pParams->hMemPmaBytesAvailable,
                                      &pMemoryPmaAvailBytesRef);
    if (status != NV_OK)
    {
        return status;
    }

    pMemPmaAvailBytes = dynamicCast(pMemoryPmaAvailBytesRef->pResource, Memory);
    if (pMemPmaAvailBytes == NULL)
    {
        return NV_ERR_INVALID_OBJECT;
    }

    if ((pParams->pmaBufferSize > NVB0CC_PMA_BUFFER_SIZE_MAX) ||
        (pMemPmaBuffer->pMemDesc == NULL) ||
        (pMemPmaBuffer->pMemDesc->Size < (pParams->pmaBufferSize + pParams->pmaBufferOffset)))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    if ((pMemPmaAvailBytes->pMemDesc == NULL) ||
        (pMemPmaAvailBytes->pMemDesc->Size <
         (pParams->pmaBytesAvailableOffset + NVB0CC_PMA_BYTES_AVAILABLE_SIZE)))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    // Client must pass a RO buffer handle for available bytes buffer
    if (!RMCFG_IS_PLATFORM(MODS) && !FLD_TEST_DRF(OS32, _ATTR2, _PROTECTION_USER, _READ_ONLY, pMemPmaAvailBytes->Attr2))
    {
        NV_PRINTF(LEVEL_ERROR,
                  "failed: Memory 0x%x provided is not read only (Attr2: 0x%08x).\n",
                   pParams->hMemPmaBytesAvailable, pMemPmaAvailBytes->Attr2);
        return NV_ERR_INVALID_ARGUMENT;
    }

    if (IS_VIRTUAL(pGpu))
    {
        return _profilerBaseCtrlCmdAllocPmaStreamVgpuGuest(pProfiler, pParams, pMemPmaAvailBytes, pMemPmaBuffer);
    }

    if (pProfiler->bSmcGpuPartitioningEnabled)
    {
        if (!kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfiler->hClient))
        {
#if RMCFG_MODULE_ENABLED(GRMGR)
            NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = { 0 };

            NV_ASSERT_OK_OR_GOTO(status,
                grmgrCtrlRouteGR(pGpu, pGrMgr, pProfiler->hClient, &grRouteInfo, NULL, &prevEngine),
                profilerBaseCtrlCmdAllocPmaStream_IMPL_EXIT);
            bRestoreGr = NV_TRUE;
#else
            return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GRMGR)
        }
    }

    status = memdescCreateSubMem(&pTgtMemDescPmaBuffer, pMemPmaBuffer->pMemDesc, NULL,
        pParams->pmaBufferOffset, pParams->pmaBufferSize);
    if (status != NV_OK)
    {
        goto profilerBaseCtrlCmdAllocPmaStream_IMPL_EXIT;
    }
    bSubmemPmaBuffer = NV_TRUE;

    status = memdescCreateSubMem(&pTgtMemDescPmaAvailBytes, pMemPmaAvailBytes->pMemDesc, NULL,
        pParams->pmaBytesAvailableOffset, NVB0CC_PMA_BYTES_AVAILABLE_SIZE);
    if (status != NV_OK)
    {
        goto profilerBaseCtrlCmdAllocPmaStream_IMPL_EXIT;
    }
    bSubmemPmaAvailBytes = NV_TRUE;

    status = profilerBaseAllocPmaStream(pProfiler, pGpu, pHwpm,
        pTgtMemDescPmaBuffer, pTgtMemDescPmaAvailBytes, pParams->ctxsw, &pParams->pmaChannelIdx, &pParams->pmaBufferVA);
    if (status != NV_OK)
    {
        goto profilerBaseCtrlCmdAllocPmaStream_IMPL_EXIT;
    }

    pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pMemoryPmaAvailBytesRef = pMemoryPmaAvailBytesRef;
    pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pMemoryPmaBufferRef = pMemoryPmaBufferRef;

    refAddDependant(pMemoryPmaAvailBytesRef, pProfilerRef);
    refAddDependant(pMemoryPmaBufferRef, pProfilerRef);

profilerBaseCtrlCmdAllocPmaStream_IMPL_EXIT:
    if (status != NV_OK)
    {
        if (bSubmemPmaBuffer)
        {
            memdescFree(pTgtMemDescPmaBuffer);
            memdescDestroy(pTgtMemDescPmaBuffer);
        }
        if (bSubmemPmaAvailBytes)
        {
            memdescFree(pTgtMemDescPmaAvailBytes);
            memdescDestroy(pTgtMemDescPmaAvailBytes);
        }
    }
#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)
    return status;
}

NV_STATUS
_profilerBaseCtrlCmdFreePmaStreamVgpuGuest
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_FREE_PMA_STREAM_PARAMS *pParams
)
{
    NV_STATUS      status                  = NV_OK;
    POBJGPU        pGpu                    = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM       pHwpm                   = GPU_GET_HWPM(pGpu);

    // Handle quiesce streamout on guest, then issue RPC to host, which will handle
    // freeing of PMA stream.
    status = profilerBaseQuiesceStreamout(pProfiler,pGpu, pHwpm, pParams->pmaChannelIdx);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR,"Failed to quiesce HWPM streamout. Error 0x%x\n", status);
        return status;
    }

    status = _issueRpcToHost(pGpu);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR,"Failed to free PMA stream. Error 0x%x\n", status);
        return status;
    }

    if (IS_SRIOV_FULL_GUEST(pGpu))
    {
        hwpmStreamoutFreePmaStream(pGpu, pHwpm, pProfiler->id,
                                   &pProfiler->pPmaStreamList[pParams->pmaChannelIdx], pParams->pmaChannelIdx);
    }

    pProfiler->pPmaStreamList[pParams->pmaChannelIdx].bValid = NV_FALSE;

    return status;
}

NV_STATUS
profilerBaseCtrlCmdFreePmaStream_IMPL
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_FREE_PMA_STREAM_PARAMS *pParams
)
{
    POBJGPU           pGpu                    = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM          pHwpm                   = GPU_GET_HWPM(pGpu);
    GraphicsManager  *pGrMgr                  = GPU_GET_GRMGR(pGpu);
    RsResourceRef    *pProfilerRef            = RES_GET_REF(pProfiler);
    RsResourceRef    *pMemoryPmaBufferRef     = NULL;
    RsResourceRef    *pMemoryPmaAvailBytesRef = NULL;
    NV_STATUS         status                  = NV_OK;
    NvBool            bRestoreGr              = NV_FALSE;
    NvU32             prevEngine              = GR_INDEX_INVALID;
    KernelMIGManager *pKernelMIGManager       = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    if (pParams->pmaChannelIdx > (pHwpm->maxPmaChannels - 1))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    if (IS_VIRTUAL(pGpu))
    {
        return _profilerBaseCtrlCmdFreePmaStreamVgpuGuest(pProfiler, pParams);
    }

    if (pProfiler->bSmcGpuPartitioningEnabled)
    {
        if (!kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfiler->hClient))
        {
#if RMCFG_MODULE_ENABLED(GRMGR)
            NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = { 0 };

            NV_ASSERT_OK_OR_GOTO(status,
                grmgrCtrlRouteGR(pGpu, pGrMgr, pProfiler->hClient, &grRouteInfo, NULL, &prevEngine),
                profilerBaseCtrlCmdFreePmaStream_IMPL_EXIT);
            bRestoreGr = NV_TRUE;
#else
            return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GRMGR)
        }
    }

    pMemoryPmaAvailBytesRef = pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pMemoryPmaAvailBytesRef;
    if (pMemoryPmaAvailBytesRef != NULL)
    {
        refRemoveDependant(pMemoryPmaAvailBytesRef, pProfilerRef);
        pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pMemoryPmaAvailBytesRef = NULL;
    }

    pMemoryPmaBufferRef = pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pMemoryPmaBufferRef;
    if (pMemoryPmaBufferRef != NULL)
    {
        refRemoveDependant(pMemoryPmaBufferRef, pProfilerRef);
        pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pMemoryPmaBufferRef = NULL;
    }

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
                        profilerBaseFreePmaStream(pProfiler, pGpu, pHwpm, pParams->pmaChannelIdx),
                        profilerBaseCtrlCmdFreePmaStream_IMPL_EXIT);

profilerBaseCtrlCmdFreePmaStream_IMPL_EXIT:
#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)
    return status;
}

NV_STATUS
profilerBaseCtrlCmdInternalQuiescePmaChannel_IMPL
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_INTERNAL_QUIESCE_PMA_CHANNEL_PARAMS *pParams
)
{
    NV_STATUS status = NV_OK;
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    NvBool bRestoreGr = NV_FALSE;
    NvU32  prevEngine = GR_INDEX_INVALID;
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    if (pProfiler->bSmcGpuPartitioningEnabled)
    {
        if (!kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfiler->hClient))
        {
#if RMCFG_MODULE_ENABLED(GRMGR)
            NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = { 0 };

            NV_ASSERT_OK_OR_GOTO(status,
                grmgrCtrlRouteGR(pGpu, pGrMgr, pProfiler->hClient, &grRouteInfo, NULL, &prevEngine),
                profilerBaseCtrlCmdInternalQuiescePmaChannel_IMPL_EXIT);
            bRestoreGr = NV_TRUE;
#else
            return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GRMGR)
        }
    }

    status = profilerBaseQuiescePmaChannel(pProfiler, pGpu, pHwpm, pParams->pmaChannelIdx, &pParams->bMembytesPollingRequired);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "Failed to quiesce PMA channel. Error: 0x%x\n", status);
    }

profilerBaseCtrlCmdInternalQuiescePmaChannel_IMPL_EXIT:
#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)

    return status;
}

/*
 * To be used on full SRIOV only.
 * Promotes the PMA buffers and HWPM IB allocated on VF to PF context
 */
NV_STATUS
profilerBaseCtrlCmdInternalSriovPromotePmaStream_IMPL
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_INTERNAL_SRIOV_PROMOTE_PMA_STREAM_PARAMS *pParams
)
{
    NvU32 status = NV_OK;
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    NvU32 pmaChIdx = pParams->pmaChannelIdx;
    PMEMORY_DESCRIPTOR    pInstBlkMemDesc = NULL;
    MemoryManager    *pMemoryManager = GPU_GET_MEMORY_MANAGER(pGpu);
    NvBool IBAllocated = NV_FALSE;

    if (IS_SRIOV_FULL_GUEST(pGpu))
    {
        pParams->pmaBufferVA = pProfiler->pPmaStreamList[pmaChIdx].vaddrRecordBuf;
        pParams->membytesVA = pProfiler->pPmaStreamList[pmaChIdx].vaddrNumBytesBuf;
        pParams->pmaBufferSize = pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pRecordBufDesc->Size;

        pInstBlkMemDesc = pHwpm->streamoutState[pmaChIdx].pInstBlkMemDesc;

        pParams->hwpmIBPA = memdescGetPhysAddr(pInstBlkMemDesc, AT_GPU, 0);
        pParams->hwpmIBAperture = memdescGetAddressSpace(pInstBlkMemDesc);

        // vGPU only supports IBs allocation in FB memory
        NV_ASSERT_OR_RETURN ((pParams->hwpmIBAperture == ADDR_FBMEM),
                              NV_ERR_NOT_SUPPORTED);

        return _issueRpcToHost(pGpu);
    }
    else if (IS_SRIOV_FULL_HOST(pGpu))
    {
        pProfiler->pPmaStreamList[pmaChIdx].vaddrRecordBuf = pParams->pmaBufferVA;
        pProfiler->pPmaStreamList[pmaChIdx].vaddrNumBytesBuf = pParams->membytesVA;
        pProfiler->pPmaStreamList[pmaChIdx].vaddr = pParams->pmaBufferVA;
        pProfiler->pPmaStreamList[pmaChIdx].size = pParams->pmaBufferSize;
        pProfiler->pPmaStreamList[pmaChIdx].bValid = NV_TRUE;

        status = memdescCreate(&pHwpm->streamoutState[pmaChIdx].pInstBlkMemDesc, pGpu,
                               GF100_BUS_INSTANCEBLOCK_SIZE,
                               GF100_BUS_INSTANCEBLOCK_SIZE, NV_TRUE,
                               pParams->hwpmIBAperture,
                               NV_MEMORY_WRITECOMBINED, MEMDESC_FLAGS_NONE);
        if (status != NV_OK)
        {
            return status;
        }
        IBAllocated = NV_TRUE;

        memdescDescribe(pHwpm->streamoutState[pmaChIdx].pInstBlkMemDesc,
                        pParams->hwpmIBAperture, pParams->hwpmIBPA,
                        GF100_BUS_INSTANCEBLOCK_SIZE);

        status = memmgrSetMemDescPageSize_HAL(pGpu, pMemoryManager,
                                              pHwpm->streamoutState[pmaChIdx].pInstBlkMemDesc,
                                              AT_GPU, RM_ATTR_PAGE_SIZE_4KB);
        if (status != NV_OK)
        {
            goto fail;
        }
    }
    else
    {
        return NV_ERR_NOT_SUPPORTED;
    }
fail:
    if (status != NV_OK && IBAllocated == NV_TRUE)
    {
        memdescFree(pHwpm->streamoutState[pmaChIdx].pInstBlkMemDesc);
    }

    return NV_OK;
}

NV_STATUS
profilerBaseCtrlCmdBindPmResources_IMPL
(
    ProfilerBase *pProfiler
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    NV_STATUS status = NV_OK;
    NvBool bRestoreGr = NV_FALSE;
    NvU32  prevEngine = GR_INDEX_INVALID;
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    if (IS_VIRTUAL(pGpu))
    {
        return _issueRpcToHost(pGpu);
    }

    if (pProfiler->bSmcGpuPartitioningEnabled)
    {
        if (!kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfiler->hClient))
        {
#if RMCFG_MODULE_ENABLED(GRMGR)
            NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = { 0 };

            NV_ASSERT_OK_OR_GOTO(status,
                grmgrCtrlRouteGR(pGpu, pGrMgr, pProfiler->hClient, &grRouteInfo, NULL, &prevEngine),
                profilerBaseCtrlCmdBindPmResources_IMPL_EXIT);
            bRestoreGr = NV_TRUE;
#else
            return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GRMGR)
        }
    }

    status = profilerBaseBindPmResources(pProfiler, pGpu, pHwpm);
    if (status != NV_OK)
    {
        goto profilerBaseCtrlCmdBindPmResources_IMPL_EXIT;
    }

profilerBaseCtrlCmdBindPmResources_IMPL_EXIT:
#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)
    return status;
}

NV_STATUS
profilerBaseCtrlCmdUnbindPmResources_IMPL
(
    ProfilerBase *pProfiler
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    NV_STATUS status = NV_OK;
    NvBool bRestoreGr = NV_FALSE;
    NvU32  prevEngine = GR_INDEX_INVALID;
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    if (pProfiler->bSmcGpuPartitioningEnabled)
    {
        if (!kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfiler->hClient))
        {
#if RMCFG_MODULE_ENABLED(GRMGR)
            NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = { 0 };

            NV_ASSERT_OK_OR_GOTO(status,
                grmgrCtrlRouteGR(pGpu, pGrMgr, pProfiler->hClient, &grRouteInfo, NULL, &prevEngine),
                profilerBaseCtrlCmdUnbindPmResources_IMPL_EXIT);
            bRestoreGr = NV_TRUE;
#else
            return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GRMGR)
        }
    }

    status = profilerBaseUnbindPmResources(pProfiler, pGpu, pHwpm);
    if (status != NV_OK)
    {
        goto profilerBaseCtrlCmdUnbindPmResources_IMPL_EXIT;
    }

profilerBaseCtrlCmdUnbindPmResources_IMPL_EXIT:
#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)
    return status;
}

/*!
 * @brief this function handles device profiling (DCGM) regops in SMC mode.
 *
 * Regops are broken into 2 lists: syspipe perfmuxes and the rest. syspipe perfmuxes
 * require looping on all the active GRs.
 */
static NV_STATUS
_profilerExecDeviceProfilingRegopsSmcMode
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_EXEC_REG_OPS_PARAMS *pParams
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    NV2080_CTRL_GPU_REG_OP *pSysPipeRegops = pProfiler->pRegopsScratch1;
    NV2080_CTRL_GPU_REG_OP *pNonSysPipeRegops = pProfiler->pRegopsScratch2;
    HWPM_REGOP_SNAPSHOT_ELEM *pSnapBuffer = pProfiler->pSnapBuffer;
    NV_STATUS status = NV_OK;
    NvU32 i;
    NvU32 sysPipeRegopCount;
    NvU32 nonSysPipeRegopCount;
    NvBool bAllPassed;

    NV_PRINTF(LEVEL_ERROR, "Enter.\n");

    if ((pSysPipeRegops == NULL) || (pNonSysPipeRegops == NULL) || (pSnapBuffer == NULL))
        return NV_ERR_INVALID_STATE;

    sysPipeRegopCount = 0;
    nonSysPipeRegopCount = 0;
    for (i = 0; i < pParams->regOpCount; i++)
    {
        if (hwpmIsRegOffsetSysPipePerfmux_HAL(pGpu, pHwpm, pParams->regOps[i].regOffset))
        {
            pSysPipeRegops[sysPipeRegopCount++] = pParams->regOps[i];
            //
            // repurpose HWPM_REGISTER_TYPE_SMC_PERFMUX  to indicate that these offsets are of type
            // sys-pipe in pgraph range.
            //
            pSnapBuffer[i].type = HWPM_REGISTER_TYPE_SMC_PERFMUX;
        }
        else
        {
            pNonSysPipeRegops[nonSysPipeRegopCount++] = pParams->regOps[i];
            //
            // repurpose HWPM_REGISTER_TYPE_INVALID to indicate that these offsets are of type not same as
            // sys-pipe perfmuxes in pgraph range.
            //
            pSnapBuffer[i].type = HWPM_REGISTER_TYPE_INVALID;
        }
    }

    pParams->bPassed = NV_FALSE;
    bAllPassed = NV_TRUE;

#if RMCFG_MODULE_ENABLED(GR)
    if (sysPipeRegopCount != 0)
    {
        NvU32 grIdx;
        KernelBus *pKernelBus = GPU_GET_KERNEL_BUS(pGpu);
        GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);

        // for syspipe perfmuxes loop over all the GRs
        for (grIdx = 0; grIdx < KGRMGR_MAX_GR; grIdx++)
        {
            NvU32 prevEngine = GR_INDEX_INVALID;
            Graphics *pGr;
            NvBool bPassed;

            if (!kbusCheckEngine_HAL(pGpu, pKernelBus, ENG_GR(grIdx)))
            {
                continue;
            }

            NV_ASSERT_OK_OR_GOTO(status,
                grmgrSetCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, grIdx, &prevEngine),
                exit);

            pGr = GPU_GET_GR(pGpu);
            bPassed = NV_TRUE;
            if (grIsEnabled_HAL(pGpu, pGr, NV_FALSE))
            {
                NV_PRINTF(LEVEL_INFO, "syspipe perfmux regops on gr-idx: %u.\n", grIdx);
                status = profilerBaseExecRegopsExternal(pProfiler, pGpu, pHwpm, pSysPipeRegops,
                    sysPipeRegopCount, pParams->mode, &bPassed);
            }

            // restore GR window even if regops failed while preserving the previous status.
            NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
                grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));

            if (status != NV_OK)
                goto exit;

            bAllPassed = bAllPassed && bPassed;
        }
    }
#endif // RMCFG_MODULE_ENABLED(GR)

    if (nonSysPipeRegopCount != 0)
    {
            NvBool bPassed;

            NV_PRINTF(LEVEL_INFO, "non syspipe regops \n");

            NV_ASSERT_OK_OR_GOTO(status,
                profilerBaseExecRegopsExternal(pProfiler, pGpu, pHwpm, pNonSysPipeRegops,
                    nonSysPipeRegopCount, pParams->mode, &bPassed),
                exit);
            bAllPassed = bAllPassed && bPassed;
    }

    sysPipeRegopCount = 0;
    nonSysPipeRegopCount = 0;
    // copy back
    for (i = 0; i < pParams->regOpCount; i++)
    {
        if (pSnapBuffer[i].type == HWPM_REGISTER_TYPE_SMC_PERFMUX)
        {
            pParams->regOps[i] = pSysPipeRegops[sysPipeRegopCount++];
        }
        else
        {
            pParams->regOps[i] = pNonSysPipeRegops[nonSysPipeRegopCount++];
        }
    }
    pParams->bPassed = bAllPassed;

exit:

    NV_PRINTF(LEVEL_ERROR, "Exit.\n");
    return status;
}

NV_STATUS
profilerBaseCtrlCmdExecRegops_IMPL
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_EXEC_REG_OPS_PARAMS *pParams
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    NV_STATUS status = NV_ERR_GENERIC;
    NvBool bRestoreGr = NV_FALSE;
    NvBool bDeviceProfilingSmcMode = NV_FALSE;
    NvU32  prevEngine = GR_INDEX_INVALID;
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    NV_ASSERT_OR_RETURN((pParams->regOpCount <= NVB0CC_REGOPS_MAX_COUNT),
        NV_ERR_INVALID_ARGUMENT);

    if (IS_VIRTUAL(pGpu))
    {
        return _issueRpcToHost(pGpu);
    }

    if (pProfiler->bSmcGpuPartitioningEnabled)
    {
        if (!kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfiler->hClient))
        {
#if RMCFG_MODULE_ENABLED(GRMGR)
            NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = { 0 };

            NV_ASSERT_OK_OR_GOTO(status,
                grmgrCtrlRouteGR(pGpu, pGrMgr, pProfiler->hClient, &grRouteInfo, NULL, &prevEngine),
                profilerBaseCtrlCmdExecRegops_IMPL_EXIT);
            bRestoreGr = NV_TRUE;
#else
            return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GRMGR)
        }
        else
        {
            bDeviceProfilingSmcMode = NV_TRUE;
        }
    }

    if (bDeviceProfilingSmcMode)
    {
        NV_ASSERT_OK_OR_GOTO(status,
            _profilerExecDeviceProfilingRegopsSmcMode(pProfiler, pParams),
            profilerBaseCtrlCmdExecRegops_IMPL_EXIT);
    }
    else
    {
        status = profilerBaseExecRegopsExternal(pProfiler, pGpu, pHwpm, pParams->regOps,
            pParams->regOpCount, pParams->mode, &pParams->bPassed);
        if (status != NV_OK)
        {
            goto profilerBaseCtrlCmdExecRegops_IMPL_EXIT;
        }
    }

profilerBaseCtrlCmdExecRegops_IMPL_EXIT:
#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)
    return status;
}

/*
 * To be called on vGPU guest only.
 * Will issue RPC to vGPU host and optionally, wait in guest to get updated available membytes
 */
static NV_STATUS
_profilerBaseCtrlCmdPmaStreamUpdateGetPutVgpuGuest
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_PMA_STREAM_UPDATE_GET_PUT_PARAMS *pParams
)
{
    NV_STATUS status = NV_OK;
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    volatile NvU32 *pMemBytesAddr = NvP64_VALUE(pProfiler->pPmaStreamList[pParams->pmaChannelIdx].pNumBytesCpuAddr);

    if (pParams->bUpdateAvailableBytes)
    {
        *pMemBytesAddr = NVB0CC_AVAILABLE_BYTES_DEFAULT_VALUE;
    }

    status = _issueRpcToHost(pGpu);
    if (status != NV_OK)
    {
        return status;
    }

    // Wait on guest for PMA unit to streamout updated available membytes
    if (pParams->bUpdateAvailableBytes && pParams->bWait)
    {
        RMTIMEOUT timeout = {0};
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

        pParams->bytesAvailable = *pMemBytesAddr;

        NV_PRINTF(LEVEL_INFO, "status=0x%08x, *MEM_BYTES_ADDR=0x%08x.\n", status,
                  *pMemBytesAddr);
    }

    return status;
}

NV_STATUS
profilerBaseCtrlCmdPmaStreamUpdateGetPut_IMPL
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_PMA_STREAM_UPDATE_GET_PUT_PARAMS *pParams
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    NV_STATUS status = NV_ERR_GENERIC;
    NvBool bRestoreGr = NV_FALSE;
    NvU32  prevEngine = GR_INDEX_INVALID;
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    if (pParams->pmaChannelIdx > (pHwpm->maxPmaChannels - 1))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    if (IS_VIRTUAL(pGpu))
    {
        return _profilerBaseCtrlCmdPmaStreamUpdateGetPutVgpuGuest(pProfiler, pParams);
    }

    if (pProfiler->bSmcGpuPartitioningEnabled)
    {
        if (!kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProfiler->hClient))
        {
#if RMCFG_MODULE_ENABLED(GRMGR)
            NV2080_CTRL_GR_ROUTE_INFO grRouteInfo = { 0 };

            NV_ASSERT_OK_OR_GOTO(status,
                grmgrCtrlRouteGR(pGpu, pGrMgr, pProfiler->hClient, &grRouteInfo, NULL, &prevEngine),
                profilerBaseCtrlCmdPmaStreamUpdateGetPut_IMPL_EXIT);
            bRestoreGr = NV_TRUE;
#else
            return NV_ERR_NOT_SUPPORTED;
#endif // RMCFG_MODULE_ENABLED(GRMGR)
        }
    }

    status = profilerBasePmaStreamUpdateGetPut(pProfiler, pGpu, pHwpm, pParams->pmaChannelIdx, (NvU32)pParams->bytesConsumed,
        pParams->bUpdateAvailableBytes, pParams->bWait, (NvU32 *)&pParams->bytesAvailable, pParams->bReturnPut,
        (NvU32 *)&pParams->putPtr);
    if (status != NV_OK)
    {
        goto profilerBaseCtrlCmdPmaStreamUpdateGetPut_IMPL_EXIT;
    }

profilerBaseCtrlCmdPmaStreamUpdateGetPut_IMPL_EXIT:
#if RMCFG_MODULE_ENABLED(GRMGR)
    if (bRestoreGr)
    {
        NV_ASSERT_OK_OR_CAPTURE_FIRST_ERROR(status,
            grmgrRestoreCurrentGrEngine(pGpu, pGrMgr, NV_FALSE, &prevEngine));
    }
#endif // RMCFG_MODULE_ENABLED(GRMGR)
    return status;
}

NV_STATUS
profilerBaseCtrlCmdInternalPermissionsInit_IMPL
(
    ProfilerBase *pProf,
    NVB0CC_CTRL_INTERNAL_PERMISSIONS_INIT_PARAMS *pParams
)
{
    if (pParams->bAdminProfilingPermitted)
    {
        pProf->permissions.canAccessAnyReservedPmRegister = NV_TRUE;
    }

    if (pParams->bDevProfilingPermitted)
    {
        pProf->permissions.device.canAccessGrPerfmons = NV_TRUE;
        pProf->permissions.device.canAccessMemPerfmons = pParams->bMemoryProfilingPermitted;
        pProf->permissions.device.canAccessSysPerfmons = NV_TRUE;
        pProf->permissions.device.canAccessPmaTriggerSlice = NV_TRUE;
        pProf->permissions.device.canAccessPmaChannel = NV_TRUE;
        pProf->permissions.device.canAccessSmpc = NV_TRUE;
        pProf->permissions.device.canAccessPcSampler = NV_TRUE;

        pProf->permissions.context.canAccessGrPerfmons = NV_TRUE;
        pProf->permissions.context.canAccessMemPerfmons = pParams->bMemoryProfilingPermitted;
        pProf->permissions.context.canAccessSysPerfmons = NV_TRUE;
        pProf->permissions.context.canAccessPmaTriggerSlice = NV_TRUE;
        pProf->permissions.context.canAccessPmaChannel = NV_TRUE;
        pProf->permissions.context.canAccessSmpc = NV_TRUE;
        pProf->permissions.context.canAccessPcSampler = NV_TRUE;
    }

    return NV_OK;
}

/*
 * vGPU:
 *
 * Since vGPU does all real hardware management in the
 * host, there is nothing to do at this point in the
 * guest OS (where IS_VIRTUAL(pGpu) is true).
 * Thus, route RmCtrl call to host as RPC.
 */
static NV_STATUS _issueRpcToHost(POBJGPU pGpu)
{
    NV_STATUS status = NV_OK;
    CALL_CONTEXT *pCallContext = resservGetTlsCallContext();
    RmCtrlParams *pRmCtrlParams = pCallContext->pControlParams;

    NV_RM_RPC_CONTROL(pGpu,
                      pRmCtrlParams->hClient,
                      pRmCtrlParams->hObject,
                      pRmCtrlParams->cmd,
                      pRmCtrlParams->pParams,
                      pRmCtrlParams->paramsSize,
                      status);

    return status;
}

NV_STATUS
profilerBaseCtrlCmdGetTotalHsCredits_IMPL
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_GET_TOTAL_HS_CREDITS_PARAMS* pParams
)
{
    pParams->numCredits = pProfiler->maxHsCredits;
    return NV_OK;
}

static inline NvBool
_processCreditInfoEntry(ProfilerBase *pProf, NVB0CC_CTRL_PMA_STREAM_HS_CREDITS_INFO* pCreditInfo, NvU32 *pNumCredits)
{
    const NvU32 chipletType = pCreditInfo->chipletType;
    const NvU32 chipletIdx = pCreditInfo->chipletIndex;
    const NvU32 numCredits = pCreditInfo->numCredits;
    NvBool bInvalidChipletType = NV_FALSE;
    NvU32 maxChiplets = 0;

    if (pNumCredits)
    {
        *pNumCredits = 0;
    }

    switch(chipletType)
    {
        case NVB0CC_CHIPLET_TYPE_SYS:
        {
            maxChiplets = 1;
            break;
        }
        case NVB0CC_CHIPLET_TYPE_FBP:
        {
            maxChiplets = pProf->numFbps;
            break;
        }
        case NVB0CC_CHIPLET_TYPE_GPC:
        {
            maxChiplets = pProf->numGpcs; 
            break;
        }
        default:
        {
            bInvalidChipletType = NV_TRUE;
            break;
        }
    }
    if (bInvalidChipletType || (chipletIdx >= maxChiplets))
    {
        return NV_FALSE;
    }

    if (pNumCredits)
    {
        *pNumCredits = numCredits;
    }
    return NV_TRUE;
}

NV_STATUS
profilerBaseCtrlCmdSetHsCredits_IMPL
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_SET_HS_CREDITS_PARAMS* pParams
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    NvU32 totalCredits;
    NvU32 pmaChIdx;
    NvU32 i;

    pmaChIdx = pParams->pmaChannelIdx;
    NV_CHECK_OR_RETURN(LEVEL_ERROR, pmaChIdx < pHwpm->maxPmaChannels, NV_ERR_INVALID_ARGUMENT);
    NV_CHECK_OR_RETURN(LEVEL_ERROR, pParams->numEntries <= NVB0CC_MAX_CREDIT_INFO_ENTRIES, NV_ERR_INVALID_ARGUMENT);

    totalCredits = 0;
    for (i = 0; i < pParams->numEntries; i++)
    {
        NvU32 numCredits = 0;

        if (!_processCreditInfoEntry(pProfiler, &pParams->creditInfo[i], &numCredits))
        {
            pParams->statusInfo.status = NVB0CC_HS_CREDITS_CMD_STATUS_INVALID_CHIPLET;
            pParams->statusInfo.entryIndex = i;
            return NV_ERR_INVALID_ARGUMENT;
        }
        totalCredits += numCredits;
    }

    if (totalCredits > pProfiler->maxHsCredits)
    {
        pParams->statusInfo.status = NVB0CC_HS_CREDITS_CMD_STATUS_INVALID_CREDITS;
        return NV_ERR_INVALID_ARGUMENT;
    }

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR, profilerBaseSetHsCredits(pProfiler, pGpu, pHwpm, pParams));
    return NV_OK;
}

NV_STATUS
profilerBaseCtrlCmdGetHsCredits_IMPL
(
    ProfilerBase *pProfiler,
    NVB0CC_CTRL_GET_HS_CREDITS_PARAMS* pParams
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pProfiler);
    POBJHWPM pHwpm = GPU_GET_HWPM(pGpu);
    NvU32 pmaChIdx;
    NvU32 i;

    pmaChIdx = pParams->pmaChannelIdx;
    NV_CHECK_OR_RETURN(LEVEL_ERROR, pmaChIdx < pHwpm->maxPmaChannels, NV_ERR_INVALID_ARGUMENT);
    NV_CHECK_OR_RETURN(LEVEL_ERROR, pParams->numEntries <= NVB0CC_MAX_CREDIT_INFO_ENTRIES, NV_ERR_INVALID_ARGUMENT);

    for (i = 0; i < pParams->numEntries; i++)
    {
        if (!_processCreditInfoEntry(pProfiler, &pParams->creditInfo[i], NULL))
        {
            pParams->statusInfo.status = NVB0CC_HS_CREDITS_CMD_STATUS_INVALID_CHIPLET;
            pParams->statusInfo.entryIndex = i;
            return NV_ERR_INVALID_ARGUMENT;
        }
    }

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR, profilerBaseGetHsCredits(pProfiler, pGpu, pHwpm, pParams));
    return NV_OK;
}
