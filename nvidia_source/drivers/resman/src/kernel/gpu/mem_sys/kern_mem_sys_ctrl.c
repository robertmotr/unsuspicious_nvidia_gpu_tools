/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 1993-2022 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#include "core/core.h"
#include "gpu/gpu.h"
#include "gpu/mem_mgr/mem_mgr.h"
#include "gpu/mem_sys/kern_mem_sys.h"
#include "gpu/mem_mgr/heap.h"
#include "gpu/mem_mgr/heap.h"
#include "gpu/bus/kern_bus.h"
#include "kernel/gpu/mig_mgr/kernel_mig_manager.h"
#if RMCFG_MODULE_ENABLED(MIG_MANAGER)
#include "physical/gpu/mig_mgr/mig_manager.h"
#endif
#include "memdesc.h"
#include "gpu/mem_mgr/virt_mem_allocator.h"
#include "gpu/gpu_resource_desc.h"
#include "gpu/subdevice/subdevice.h"
#include "platform/chipset/chipset.h"
#include "ctrl/ctrl0080/ctrl0080fb.h"
#include "ctrl/ctrl2080/ctrl2080fb.h"
#include "core/locks.h"
#include "vgpu/rpc.h"
#include "virtualization/vgpu_mgr.h"
#include "rmapi/client.h"

#if RMCFG_MODULE_ENABLED(MEMORY_SYSTEM)
#include "gpu/mem_sys/mem_sys.h"
#endif // RMCFG_MODULE_ENABLED(MEMORY_SYSTEM)


static NV_STATUS
_fbGetFbInfos(OBJGPU *pGpu, NvHandle hClient, NvHandle hObject, NV2080_CTRL_FB_INFO *pFbInfos, NvU32 fbInfoListSize)
{
    KernelMemorySystem *pKernelMemorySystem  = GPU_GET_KERNEL_MEMORY_SYSTEM(pGpu);
    MemoryManager      *pMemoryManager = GPU_GET_MEMORY_MANAGER(pGpu);
    Heap               *pHeap = GPU_GET_HEAP(pGpu);
    Heap               *pMemoryPartitionHeap = NULL;
    KernelMIGManager   *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);
    NV_STATUS           status = NV_OK;
    NvU32               data = 0;
    NvU32               i = 0;
    NvBool              bIsPmaEnabled = memmgrIsPmaInitialized(pMemoryManager);
    NvBool              bIsMIGInUse = IS_MIG_IN_USE(pGpu);
    NvU64               bytesTotal;
    NvU64               bytesFree;
    NvU64               heapBase;
    NvU64               largestOffset;
    NvU64               largestFree;
    NvU64               val;
    NvU64               routeToPhysicalIdxMask = 0;
    NvBool              bIsClientMIGMonitor = NV_FALSE;
    NvBool              bIsClientMIGProfiler = NV_FALSE;

#if RMCFG_FEATURE_ENABLED(PHYSICAL_RM)
    MemorySystem       *pMemorySystem = GPU_GET_MEMORY_SYSTEM(pGpu);
#endif // RMCFG_FEATURE_ENABLED(PHYSICAL_RM)

    ct_assert(NV2080_CTRL_FB_INFO_INDEX_MAX < NV_NBITS_IN_TYPE(routeToPhysicalIdxMask));

    if (!RMCFG_FEATURE_ENABLED(PMA))
        return NV_ERR_NOT_SUPPORTED;

    if (bIsMIGInUse)
    {
        bIsClientMIGMonitor = !RMCFG_IS_PLATFORM(GSP) && rmclientIsCapableByHandle(hClient, NV_RM_CAP_SYS_SMC_MONITOR);
        bIsClientMIGProfiler = kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, hClient);
    }

    //
    // Most MIG queries require GPU instance info that is only kept in the Physical RM. Flag
    // the indices that will need to be fulfilled by the GSP when in offload mode, and
    // also load the per-GPU instance heap for others.
    //
    for (i = 0; i < fbInfoListSize; i++)
    {
        switch (pFbInfos[i].index)
        {
            // The cases which aren't affected by MIG
            case NV2080_CTRL_FB_INFO_INDEX_TILE_REGION_COUNT:
            case NV2080_CTRL_FB_INFO_INDEX_TILE_REGION_FREE_COUNT:
            case NV2080_CTRL_FB_INFO_INDEX_BANK_SWIZZLE_ALIGNMENT:
            case NV2080_CTRL_FB_INFO_INDEX_BANK_COUNT:
            case NV2080_CTRL_FB_INFO_INDEX_OVERLAY_OFFSET_ADJUSTMENT:
            case NV2080_CTRL_FB_INFO_INDEX_FB_TAX_SIZE_KB:
            case NV2080_CTRL_FB_INFO_INDEX_RAM_LOCATION:
            case NV2080_CTRL_FB_INFO_INDEX_FB_IS_BROKEN:
            case NV2080_CTRL_FB_INFO_INDEX_L2CACHE_ONLY_MODE:
            case NV2080_CTRL_FB_INFO_INDEX_SMOOTHDISP_RSVD_BAR1_SIZE:
            case NV2080_CTRL_FB_INFO_INDEX_HEAP_OFFLINE_SIZE:
            case NV2080_CTRL_FB_INFO_INDEX_SUSPEND_RESUME_RSVD_SIZE:
            case NV2080_CTRL_FB_INFO_INDEX_ALLOW_PAGE_RETIREMENT:
            case NV2080_CTRL_FB_INFO_POISON_FUSE_ENABLED:
            case NV2080_CTRL_FB_INFO_FBPA_ECC_ENABLED:
            case NV2080_CTRL_FB_INFO_DYNAMIC_PAGE_OFFLINING_ENABLED:
            case NV2080_CTRL_FB_INFO_INDEX_FORCED_BAR1_64KB_MAPPING_ENABLED:
            case NV2080_CTRL_FB_INFO_INDEX_P2P_MAILBOX_SIZE:
            case NV2080_CTRL_FB_INFO_INDEX_P2P_MAILBOX_ALIGNMENT:
            case NV2080_CTRL_FB_INFO_INDEX_P2P_MAILBOX_BAR1_MAX_OFFSET_64KB:
            {
                continue;
            }
            case NV2080_CTRL_FB_INFO_INDEX_BUS_WIDTH:
            case NV2080_CTRL_FB_INFO_INDEX_PARTITION_COUNT:
            case NV2080_CTRL_FB_INFO_INDEX_PARTITION_MASK:
            case NV2080_CTRL_FB_INFO_INDEX_FBP_MASK:
            case NV2080_CTRL_FB_INFO_INDEX_FBP_COUNT:
            case NV2080_CTRL_FB_INFO_INDEX_L2CACHE_SIZE:
            case NV2080_CTRL_FB_INFO_INDEX_LTC_COUNT:
            case NV2080_CTRL_FB_INFO_INDEX_LTS_COUNT:
            case NV2080_CTRL_FB_INFO_INDEX_LTC_MASK:
            case NV2080_CTRL_FB_INFO_INDEX_MEMORYINFO_VENDOR_ID:
            case NV2080_CTRL_FB_INFO_INDEX_TRAINIG_2T:
            case NV2080_CTRL_FB_INFO_INDEX_PSEUDO_CHANNEL_MODE:
            case NV2080_CTRL_FB_INFO_INDEX_COMPRESSION_SIZE:
            case NV2080_CTRL_FB_INFO_INDEX_DRAM_PAGE_STRIDE:
            case NV2080_CTRL_FB_INFO_INDEX_RAM_CFG:
            case NV2080_CTRL_FB_INFO_INDEX_RAM_TYPE:
            {
                // This info is only known by the Physical RM. Redirect it there.
                if (IS_GSP_CLIENT(pGpu))
                {
                    routeToPhysicalIdxMask |= BIT64(i);
                }

                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_TOTAL_RAM_SIZE:
            case NV2080_CTRL_FB_INFO_INDEX_RAM_SIZE:
            {
                //
                // If MIG is enabled and device profiling/monitoring
                // is not in use we check for GPU instance subscription
                // and provide GPU instance local info. Unsubscribed + unprivileged
                // clients may still query global info for the above list of
                // indices.
                //
                if (bIsMIGInUse &&
                    !bIsClientMIGProfiler && !bIsClientMIGMonitor)
                {
                    MIG_INSTANCE_REF ref;
                    status = kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager,
                                                             hClient, &ref);

                    if ((status != NV_OK) && !kmigmgrIsMIGReferenceValid(&ref))
                    {
                        status = NV_OK;
                        break;
                    }
                }

                // Fall through to the default case to get the memory partition heap
            }
            default:
            {
                //
                // If MIG is enabled and device profiling/monitoring
                // is not in use we check for GPU instance subscription
                // and provide GPU instance local info
                //
                if (bIsMIGInUse &&
                    !bIsClientMIGProfiler && !bIsClientMIGMonitor)
                {
                    NV_CHECK_OR_RETURN(LEVEL_INFO, (kmigmgrGetMemoryPartitionHeapFromClient(pGpu,
                                       pKernelMIGManager, hClient, &pMemoryPartitionHeap) == NV_OK),
                                       NV_ERR_INSUFFICIENT_PERMISSIONS);

                    //
                    // If client is associated with a GPU instance then point pHeap
                    // to client's memory partition heap
                    //
                    if (pMemoryPartitionHeap != NULL)
                        pHeap = pMemoryPartitionHeap;
                }
                break;
            }
        }
    }

    // If we have any infos that need to be populated by Physical RM, query now
    if (routeToPhysicalIdxMask != 0)
    {
        RM_API *pRmApi = GPU_GET_PHYSICAL_RMAPI(pGpu);
        NV2080_CTRL_FB_GET_INFO_V2_PARAMS *pParams =
            portMemAllocNonPaged(sizeof(NV2080_CTRL_FB_GET_INFO_V2_PARAMS));
        NvU32 physIdx = 0;

        portMemSet(pParams, 0, sizeof(*pParams));
        FOR_EACH_INDEX_IN_MASK(64, i, routeToPhysicalIdxMask)
        {
            pParams->fbInfoList[physIdx++].index = pFbInfos[i].index;
        }
        FOR_EACH_INDEX_IN_MASK_END;

        pParams->fbInfoListSize = physIdx;

        NV_CHECK_OK_OR_ELSE(status, LEVEL_ERROR,
            pRmApi->Control(pRmApi, hClient, hObject,
                            NV2080_CTRL_CMD_FB_GET_INFO_V2,
                            pParams, sizeof(*pParams)),
            portMemFree(pParams);
            return status;
        );

        physIdx = 0;
        FOR_EACH_INDEX_IN_MASK(64, i, routeToPhysicalIdxMask)
        {
            NV_ASSERT(pFbInfos[i].index == pParams->fbInfoList[physIdx].index);
            pFbInfos[i].data = pParams->fbInfoList[physIdx++].data;
        }
        FOR_EACH_INDEX_IN_MASK_END;

        portMemFree(pParams);
    }

    for (i = 0; i < fbInfoListSize; i++)
    {
        // Skip info already populated by Physical RM
        if ((routeToPhysicalIdxMask & BIT64(i)) != 0)
            continue;

        switch (pFbInfos[i].index)
        {
#if RMCFG_FEATURE_ENABLED(PHYSICAL_RM)
            case NV2080_CTRL_FB_INFO_INDEX_COMPRESSION_SIZE:
            {
                NvU64 data64 = memsysCountCompressibleSize_HAL(pGpu, pMemorySystem);
                data = NvU64_LO32(data64);
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_DRAM_PAGE_STRIDE:
            {
                data = memsysDramPageStride_HAL(pGpu, pMemorySystem);
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_PARTITION_COUNT:
            {
                if (IS_VIRTUAL(pGpu))
                {
                    VGPU_STATIC_INFO *pVSI = GPU_GET_STATIC_INFO(pGpu);
                    if (pVSI != NULL)
                    {
                        data = nvPopCount64(pVSI->fbioMask);
                    }
                    else
                    {
                        status = NV_ERR_NOT_SUPPORTED;
                        data = 0;
                    }
                }
                else
                {
                    //
                    // If MIG is enabled and device profiling is not
                    // in use we check for GPU instance subscription and provide GPU instance
                    // local info
                    //
                    if (bIsMIGInUse && !bIsClientMIGProfiler)
                    {
                        MIG_INSTANCE_REF ref;
                        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
                            kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager, hClient, &ref));
                        data = nvPopCount64(ref.pKernelMIGGpuInstance->pMIGGpuInstance->physFbpaMask);
                        status = NV_OK;
                    }
                    else
                    {
                        status = memsysGetFBPACount_HAL(pGpu, pMemorySystem, &data);
                    }
                }
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_PARTITION_MASK:
            {
                if (IS_VIRTUAL(pGpu))
                {
                    VGPU_STATIC_INFO *pVSI = GPU_GET_STATIC_INFO(pGpu);
                    if (pVSI != NULL)
                    {
                        data = pVSI->fbioMask;
                    }
                    else
                    {
                        status = NV_ERR_NOT_SUPPORTED;
                        data = 0;
                    }
                }
                else
                {
                    //
                    // If MIG is enabled and device profiling is not
                    // in use we check for GPU instance subscription and provide GPU instance
                    // local info
                    //
                    if (bIsMIGInUse && !bIsClientMIGProfiler)
                    {
                        MIG_INSTANCE_REF ref;
                        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
                            kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager, hClient, &ref));
                        data = (NVBIT32(nvPopCount64(ref.pKernelMIGGpuInstance->pMIGGpuInstance->physFbpaMask)) - 1);
                        status = NV_OK;
                    }
                    else
                    {
                        status = memsysGetPartitionMask_HAL(pGpu, pMemorySystem, &data);
                    }
                }
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_FBP_MASK:
            {
                if (IS_VIRTUAL(pGpu))
                {
                    VGPU_STATIC_INFO *pVSI = GPU_GET_STATIC_INFO(pGpu);
                    if (pVSI != NULL)
                    {
                        data = pVSI->fbpMask;
                    }
                    else
                    {
                        status = NV_ERR_NOT_SUPPORTED;
                        data = 0;
                    }
                }
                else
                {
                    //
                    // If MIG is enabled and device profiling is not
                    // in use we check for GPU instance subscription and provide GPU instance
                    // local info
                    //
                    if (bIsMIGInUse && !bIsClientMIGProfiler)
                    {
                        MIG_INSTANCE_REF ref;
                        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
                            kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager, hClient, &ref));
                        data = (NVBIT32(nvPopCount64(ref.pKernelMIGGpuInstance->pMIGGpuInstance->physFbpMask)) - 1);
                        status = NV_OK;
                    }
                    else
                    {
                        status = memsysGetFBPMask_HAL(pGpu, pMemorySystem, &data);
                    }
                }
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_BUS_WIDTH:
            {
                if (IS_VIRTUAL(pGpu))
                {
                    VGPU_STATIC_INFO *pVSI = GPU_GET_STATIC_INFO(pGpu);
                    if (pVSI != NULL)
                    {
                        data = pVSI->fbBusWidth;
                    }
                    else
                    {
                        status = NV_ERR_NOT_SUPPORTED;
                        data = 0;
                    }
                }
                else
                {
                    if (bIsMIGInUse && !bIsClientMIGMonitor && !bIsClientMIGProfiler)
                    {
                        status = memsysGetPartitionBusWidth_HAL(pGpu, pMemorySystem, &data, hClient);
                    }
                    else
                    {
                        status = memsysGetBusWidth_HAL(pGpu, pMemorySystem, &data);
                    }
                }
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_RAM_CFG:
            {
                status = memsysGetRamCfg_HAL(pGpu, pMemorySystem, &data);
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_RAM_TYPE:
            {
                data = memsysGetRamType(pMemorySystem);

                if ((NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR3_BGA144 == data) ||
                    (NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR3_BGA136 == data))
                {
                    data = NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR3;
                }
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_FBP_COUNT:
            {
                if (IS_VIRTUAL(pGpu))
                {
                    VGPU_STATIC_INFO *pVSI = GPU_GET_STATIC_INFO(pGpu);
                    if (pVSI != NULL)
                    {
                        data = nvPopCount64(pVSI->fbpMask);
                    }
                    else
                    {
                        status = NV_ERR_NOT_SUPPORTED;
                        data = 0;
                    }
                }
                else
                {
                    //
                    // If MIG is enabled and device profiling is not
                    // in use we check for GPU instance subscription and provide GPU instance
                    // local info
                    //
                    if (bIsMIGInUse && !bIsClientMIGProfiler)
                    {
                        MIG_INSTANCE_REF ref;
                        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
                            kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager, hClient, &ref));
                        data = nvPopCount64(ref.pKernelMIGGpuInstance->pMIGGpuInstance->physFbpMask);
                        status = NV_OK;
                    }
                    else
                    {
                        status = memsysGetFBPCount_HAL(pGpu, pMemorySystem, &data);
                    }
                }
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_L2CACHE_SIZE:
            {
                if (bIsMIGInUse && !bIsClientMIGProfiler)
                {
                    MIG_INSTANCE_REF ref;
                    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
                        kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager, hClient, &ref));
                    data = (NvU32)memsysGetL2CacheSizeForPartition_HAL(pGpu, pMemorySystem, ref.pKernelMIGGpuInstance);
                }
                else
                {
                    data = memsysGetL2CacheSize_HAL(pGpu, pMemorySystem);
                }
                break;
            }

            case NV2080_CTRL_FB_INFO_INDEX_LTC_COUNT:
            {
                if (IS_VIRTUAL(pGpu))
                {
                    VGPU_STATIC_INFO *pVSI = GPU_GET_STATIC_INFO(pGpu);
                    if (pVSI != NULL)
                    {
                        data = nvPopCount64(pVSI->ltcMask);
                    }
                    else
                    {
                        status = NV_ERR_NOT_SUPPORTED;
                        data = 0;
                    }
                }
                else
                {
                    //
                    // If MIG is enabled and device profiling is not
                    // in use we check for GPU instance subscription and provide GPU instance
                    // local info
                    //
                    if (bIsMIGInUse && !bIsClientMIGProfiler)
                    {
                        MIG_INSTANCE_REF ref;
                        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
                            kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager, hClient, &ref));
                        data = nvPopCount64(ref.pKernelMIGGpuInstance->pMIGGpuInstance->physLtcMask);
                    }
                    else
                    {
                        data = memsysGetActiveLTCCount_HAL(pGpu, pMemorySystem);
                    }
                }
                break;
            }

            case NV2080_CTRL_FB_INFO_INDEX_LTS_COUNT:
            {
                if (IS_VIRTUAL(pGpu))
                {
                    VGPU_STATIC_INFO *pVSI = GPU_GET_STATIC_INFO(pGpu);
                    if (pVSI != NULL)
                    {
                        data = pVSI->ltsCount;
                    }
                    else
                    {
                        status = NV_ERR_NOT_SUPPORTED;
                        data = 0;
                    }
                }
                else
                {
                    //
                    // If MIG is enabled and device profiling is not
                    // in use we check for GPU instance subscription and provide GPU instance
                    // local info
                    //
                    if (bIsMIGInUse && !bIsClientMIGProfiler)
                    {
                        MIGManager *pMIGManager = GPU_GET_MIG_MANAGER(pGpu);
                        MIG_INSTANCE_REF ref;
                        NvU32 ltcIdx = 0;
                        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
                            kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager, hClient, &ref));
                        data = 0;
                        FOR_EACH_INDEX_IN_MASK(64, ltcIdx, ref.pKernelMIGGpuInstance->pMIGGpuInstance->physLtcMask)
                        {
                            data += nvPopCount32(migmgrGetLTSMaskForPhysLTC(pGpu, pMIGManager, ref.pKernelMIGGpuInstance, ltcIdx));
                        }
                        FOR_EACH_INDEX_IN_MASK_END
                    }
                    else
                    {
                        data = memsysGetActiveLTSCount_HAL(pGpu, pMemorySystem);
                    }
                }
                break;
            }

            case NV2080_CTRL_FB_INFO_INDEX_LTC_MASK:
            {
                if (IS_VIRTUAL(pGpu))
                {
                    VGPU_STATIC_INFO *pVSI = GPU_GET_STATIC_INFO(pGpu);
                    if (pVSI != NULL)
                    {
                        data = pVSI->ltcMask;
                    }
                    else
                    {
                        status = NV_ERR_NOT_SUPPORTED;
                        data = 0;
                    }
                }
                else
                {
                    //
                    // If MIG is enabled and device profiling is not
                    // in use we check for GPU instance subscription and provide GPU instance
                    // local info
                    //
                    if (bIsMIGInUse && !bIsClientMIGProfiler)
                    {
                        MIG_INSTANCE_REF ref;
                        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
                            kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager, hClient, &ref));
                        data = (NvU32)(NVBIT64(nvPopCount64(ref.pKernelMIGGpuInstance->pMIGGpuInstance->physLtcMask)) - 1);
                        status = NV_OK;
                    }
                    else
                    {
                        NvU32 idx = 0;
                        NvU32 ltcPerFbpCount = 0;
                        NvU32 activeFbpMask  = 0;
                        NvU32 activeLtcMask  = 0;

                        if (memsysIsGetActiveFbpsWarBug2762001Def(pMemorySystem))
                        {
                            ltcPerFbpCount = memsysGetLTCPerFBPCount_HAL(pGpu, pMemorySystem);
                            activeFbpMask  = memsysGetActiveFBPs_HAL(pGpu, pMemorySystem);

                            // Get physical LTC Ids
                            FOR_EACH_INDEX_IN_MASK(32, idx, activeFbpMask)
                            {
                                activeLtcMask |=
                                    (memsysGetActiveLTCsForFBP_HAL(pGpu, pMemorySystem, (NvU8)idx) << (idx * ltcPerFbpCount));
                            }
                            FOR_EACH_INDEX_IN_MASK_END
                        }

                        data = activeLtcMask;
                        status = NV_OK;
                    }
                }
                break;
            }

            case NV2080_CTRL_FB_INFO_INDEX_MEMORYINFO_VENDOR_ID:
            {
                //
                // Not all GPUs support this feature so check that
                // we have memoryTypeInfo from which to get the vendor ID
                // to delineate those that do not.
                //
                if (pMemorySystem->memoryTypeInfo.numMemInfoEntries == 0)
                    data = NV2080_CTRL_FB_INFO_MEMORYINFO_VENDOR_ID_UNKNOWN;
                else
                    data = pMemorySystem->memoryTypeInfo.current[pMemorySystem->memoryPartitionInfo.defaultPartitionGroupId].VendorID;
                break;
            }

            // SDDR4 only.
            case NV2080_CTRL_FB_INFO_INDEX_TRAINIG_2T:
            {
                data = pMemorySystem->bTraining2T;
                break;
            }

            case NV2080_CTRL_FB_INFO_INDEX_PSEUDO_CHANNEL_MODE:
            {
                if ((pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_HBM2 ||
                     pMemorySystem->RamType == NV2080_CTRL_FB_INFO_RAM_TYPE_HBM3) &&
                    (pMemorySystem->tableRamTypeFromDDRMode[pMemorySystem->ddrMode] == pMemorySystem->RamType))
                {
                    data = NV2080_CTRL_FB_INFO_PSEUDO_CHANNEL_MODE_ENABLED;
                }
                else if (pMemorySystem->tableRamTypeFromDDRMode[pMemorySystem->ddrMode] == NV2080_CTRL_FB_INFO_RAM_TYPE_HBM1)
                {
                    data = NV2080_CTRL_FB_INFO_PSEUDO_CHANNEL_MODE_DISABLED;
                }
                else
                {
                    data = NV2080_CTRL_FB_INFO_PSEUDO_CHANNEL_MODE_UNSUPPORTED;
                }
                break;
            }
#endif // RMCFG_FEATURE_ENABLED(PHYSICAL_RM)
            case NV2080_CTRL_FB_INFO_INDEX_TILE_REGION_COUNT:
            {
                data = 0;
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_TILE_REGION_FREE_COUNT:
            {
                // Obsolete
                data = 0;
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_BAR1_SIZE:
            {
                GETBAR1INFO bar1Info = {0};
                status = memmgrGetBAR1InfoForClient_HAL(pGpu, pMemoryManager, hClient, &bar1Info);
                if (status != NV_OK)
                    data = 0;
                else
                    data = bar1Info.bar1Size;

                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_BAR1_AVAIL_SIZE:
            {
                GETBAR1INFO bar1Info = {0};
                status = memmgrGetBAR1InfoForClient_HAL(pGpu, pMemoryManager, hClient, &bar1Info);
                if (status != NV_OK)
                    data = 0;
                else
                    data = bar1Info.bar1AvailSize;

                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_BAR1_MAX_CONTIGUOUS_AVAIL_SIZE:
            {
                GETBAR1INFO bar1Info = {0};
                status = memmgrGetBAR1InfoForClient_HAL(pGpu, pMemoryManager, hClient, &bar1Info);
                if (status != NV_OK)
                    data = 0;
                else
                    data = bar1Info.bar1MaxContigAvailSize;

                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_BANK_SWIZZLE_ALIGNMENT:
            {
                GETBAR1INFO bar1Info = {0};
                status = memmgrGetBAR1InfoForClient_HAL(pGpu, pMemoryManager, hClient, &bar1Info);
                if (status != NV_OK)
                    data = 0;
                else
                    data = bar1Info.bankSwizzleAlignment;

                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_TOTAL_RAM_SIZE:
            {
                if (pMemoryPartitionHeap != NULL)
                {
                    NvU32 heapSizeKb;
                    if (bIsPmaEnabled)
                    {
                        pmaGetTotalMemory(&pHeap->pmaObject, &bytesTotal);
                        NV_ASSERT(NvU64_HI32(bytesTotal >> 10) == 0);
                        heapSizeKb = NvU64_LO32(bytesTotal >> 10);
                    }
                    else
                    {
                        NvU64 size;

                        heapGetSize(pHeap, &size);
                        NV_ASSERT(NvU64_HI32(size >> 10) == 0);
                        heapSizeKb = NvU64_LO32(size >> 10);
                    }
                    data = heapSizeKb;
                    break;
                }
                else
                {
                    NV_ASSERT(0 == NvU64_HI32(pMemoryManager->Ram.fbTotalMemSizeMb << 10));
                    data = NvU64_LO32(NV_MIN((pMemoryManager->Ram.fbTotalMemSizeMb << 10), (pMemoryManager->Ram.fbOverrideSizeMb << 10)));
                    break;
                }
            }
            case NV2080_CTRL_FB_INFO_INDEX_RAM_SIZE:
            {
                if (pMemoryPartitionHeap != NULL)
                {
                    NvU32 heapSizeKb;
                    if (bIsPmaEnabled)
                    {
                        pmaGetTotalMemory(&pHeap->pmaObject, &bytesTotal);
                        NV_ASSERT(NvU64_HI32(bytesTotal >> 10) == 0);
                        heapSizeKb = NvU64_LO32(bytesTotal >> 10);
                    }
                    else
                    {
                        NvU64 size;

                        heapGetSize(pHeap, &size);
                        NV_ASSERT(NvU64_HI32(size >> 10) == 0);
                        heapSizeKb = NvU64_LO32(size >> 10);
                    }
                    data = heapSizeKb;
                    break;
                }
                NV_ASSERT(0 == NvU64_HI32(pMemoryManager->Ram.fbTotalMemSizeMb << 10));
                data = NvU64_LO32(NV_MIN((pMemoryManager->Ram.fbTotalMemSizeMb << 10), (pMemoryManager->Ram.fbOverrideSizeMb << 10)));
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_USABLE_RAM_SIZE:
            {
                if (pMemoryPartitionHeap != NULL)
                {
                    NvU32 heapSizeKb;
                    if (bIsPmaEnabled)
                    {
                        pmaGetTotalMemory(&pHeap->pmaObject, &bytesTotal);
                        NV_ASSERT(NvU64_HI32(bytesTotal >> 10) == 0);
                        heapSizeKb = NvU64_LO32(bytesTotal >> 10);
                    }
                    else
                    {
                        NvU64 size;

                        heapGetSize(pHeap, &size);
                        NV_ASSERT(NvU64_HI32(size >> 10) == 0);
                        heapSizeKb = NvU64_LO32(size >> 10);
                    }
                    data = heapSizeKb;
                    break;
                }
                NV_ASSERT(0 == NvU64_HI32(pMemoryManager->Ram.fbUsableMemSize >> 10));
                data = NvU64_LO32(NV_MIN((pMemoryManager->Ram.fbUsableMemSize >> 10), (pMemoryManager->Ram.fbOverrideSizeMb << 10)));
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_HEAP_SIZE:
            {
                if (bIsPmaEnabled)
                {
                    pmaGetTotalMemory(&pHeap->pmaObject, &bytesTotal);
                    NV_ASSERT(NvU64_HI32(bytesTotal >> 10) == 0);
                    data = NvU64_LO32(bytesTotal >> 10);
                }
                else
                {
                    NvU64 size;

                    heapGetUsableSize(pHeap, &size);
                    NV_ASSERT(NvU64_HI32(size >> 10) == 0);
                    data = NvU64_LO32(size >> 10);
                }
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_HEAP_START:
            {
                if (pMemoryPartitionHeap != NULL)
                {
                    if (bIsPmaEnabled)
                    {
                        pmaGetLargestFree(&pHeap->pmaObject, &largestFree, &heapBase, &largestOffset);
                    }
                    else
                    {
                        status = heapInfo(pHeap, &bytesFree, &bytesTotal, &heapBase,
                                          &largestOffset, &largestFree);
                    }
                    data = NvU64_LO32(heapBase >> 10);
                }
                else
                {
                    //
                    // Returns start of heap in kbytes. This is zero unless
                    // VGA display memory is reserved.
                    //
                    heapGetBase(pHeap, &heapBase);
                    data = NvU64_LO32(heapBase >> 10);
                    NV_ASSERT(((NvU64) data << 10ULL) == heapBase);
                }
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_HEAP_FREE:
            {
                if (bIsClientMIGMonitor || bIsClientMIGProfiler)
                {
                    bytesFree = 0;

                    //
                    // Add free memory across the all valid MIG GPU instances and
                    // the global heap.
                    //
                    // As MIG uses the global heap when memory is not
                    // partitioned, skip getting information from it.
                    //
                    if (kmigmgrIsMIGMemPartitioningEnabled(pGpu, pKernelMIGManager))
                    {
                        memmgrGetFreeMemoryForAllMIGGPUInstances(pGpu, pMemoryManager, &val);
                        bytesFree = val;
                    }

                    if (bIsPmaEnabled)
                        pmaGetFreeMemory(&pHeap->pmaObject, &val);
                    else
                        heapGetFree(pHeap, &val);

                    bytesFree += val;

                    NV_ASSERT(NvU64_HI32(bytesFree >> 10) == 0);
                    data = NvU64_LO32(bytesFree >> 10);
                }
                else if (bIsPmaEnabled)
                {
                    pmaGetFreeMemory(&pHeap->pmaObject, &bytesFree);

                    NV_ASSERT(NvU64_HI32(bytesFree >> 10) == 0);
                    data = NvU64_LO32(bytesFree >> 10);
                }
                else
                {
                    NvU64 size;

                    heapGetFree(pHeap, &size);
                    NV_ASSERT(NvU64_HI32(size >> 10) == 0);
                    data = NvU64_LO32(size >> 10);
                }
                break;
            }

            case NV2080_CTRL_FB_INFO_INDEX_VISTA_RESERVED_HEAP_SIZE:
            {
                //
                // If PMA is enabled, ideally we wouldn't have any reserved heap but UVM vidheapctrl
                // allocations are not accounted for by KMD. RM will reserve it.
                //
                if (bIsPmaEnabled)
                {
                    if (pMemoryPartitionHeap != NULL)
                    {
                        data = 0;
                        break;
                    }

                    NvU64 uvmReserveMem = 0;
                    memmgrCalcReservedFbSpaceForUVM_HAL(pGpu, pMemoryManager, &uvmReserveMem);
                    // Ceil bytes and return the # of KB
                    data = NvU64_LO32(NV_CEIL(uvmReserveMem, 1024));
                }
                else
                {
                    memmgrCalcReservedFbSpace(pGpu, pMemoryManager);
                    // heap size in kbytes
                    data = memmgrGetReservedHeapSizeMb_HAL(pGpu, pMemoryManager) << 10;
                }
                break;
            }

            case NV2080_CTRL_FB_INFO_INDEX_MAPPABLE_HEAP_SIZE:
            {
                if (bIsPmaEnabled)
                {
                    NvU32 heapSizeKb;

                    pmaGetTotalMemory(&pHeap->pmaObject, &bytesTotal);
                    NV_ASSERT(NvU64_HI32(bytesTotal >> 10) == 0);
                    heapSizeKb = NvU64_LO32(bytesTotal >> 10);

                    data = memmgrGetMappableRamSizeMb(pMemoryManager) << 10;
                    if (data > heapSizeKb)
                        data = heapSizeKb;
                }
                else
                {
                    NvU64 size;
                    NvU32 heapSizeKb;

                    heapGetSize(pHeap, &size);
                    NV_ASSERT(NvU64_HI32(size >> 10) == 0);
                    heapSizeKb = NvU64_LO32(size >> 10);

                    data = memmgrGetMappableRamSizeMb(pMemoryManager) << 10;
                    if (data > heapSizeKb)
                        data = heapSizeKb;
                }
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_BANK_COUNT:
            {
                data = 1;
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_OVERLAY_OFFSET_ADJUSTMENT:
            {
                data = 0;
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_FB_TAX_SIZE_KB:
            {
                bytesTotal = memmgrGetFbTaxSize_HAL(pGpu, pMemoryManager);
                data = NvU64_LO32(bytesTotal >> 10);
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_HEAP_BASE_KB:
            {
                if (bIsPmaEnabled)
                {
                    pmaGetLargestFree(&pHeap->pmaObject, &largestFree, &heapBase, &largestOffset);
                }
                else
                {
                    status = heapInfo(pHeap, &bytesFree, &bytesTotal, &heapBase,
                                      &largestOffset, &largestFree);
                }

                data = NvU64_LO32(heapBase >> 10);
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_LARGEST_FREE_REGION_SIZE_KB:
            {
                if (bIsPmaEnabled)
                {
                    pmaGetLargestFree(&pHeap->pmaObject, &largestFree, &heapBase, &largestOffset);
                }
                else
                {
                    status = heapInfo(pHeap, &bytesFree, &bytesTotal, &heapBase,
                                      &largestOffset, &largestFree);
                }

                data = NvU64_LO32(largestFree >> 10);
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_LARGEST_FREE_REGION_BASE_KB:
            {
                if (bIsPmaEnabled)
                {
                    pmaGetLargestFree(&pHeap->pmaObject, &largestFree, &heapBase, &largestOffset);
                }
                else
                {
                    status = heapInfo(pHeap, &bytesFree, &bytesTotal, &heapBase,
                                      &largestOffset, &largestFree);
                }

                data = NvU64_LO32(largestOffset >> 10);
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_RAM_LOCATION:
            {
                data = NV2080_CTRL_FB_INFO_RAM_LOCATION_GPU_DEDICATED;
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_FB_IS_BROKEN:
            {
                data = (pGpu->getProperty(pGpu, PDB_PROP_GPU_BROKEN_FB) &&
                        !pGpu->getProperty(pGpu, PDB_PROP_GPU_ZERO_FB)) ? 1 : 0;
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_L2CACHE_ONLY_MODE:
            {
                data = gpuIsCacheOnlyModeEnabled(pGpu) ? 1 : 0;
                break;
            }

            case NV2080_CTRL_FB_INFO_INDEX_SMOOTHDISP_RSVD_BAR1_SIZE:
            {
                data = pGpu->uefiScanoutSurfaceSizeInMB;
                break;
            }

            case NV2080_CTRL_FB_INFO_INDEX_HEAP_OFFLINE_SIZE:
            {
                data = pHeap->dynamicBlacklistSize;
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_1TO1_COMPTAG_ENABLED:
            {
                const MEMORY_SYSTEM_STATIC_CONFIG *pMemorySystemConfig = kmemsysGetStaticConfig(pGpu, pKernelMemorySystem);
                data = (pMemorySystemConfig->bOneToOneComptagLineAllocation) ? 1 : 0;
                break;
            }

            case NV2080_CTRL_FB_INFO_INDEX_SUSPEND_RESUME_RSVD_SIZE:
            {
                NvU64 rsvdSize = memmgrGetRsvdSizeForSr_HAL(pGpu, pMemoryManager);
                NV_ASSERT(NvU64_HI32(rsvdSize) == 0);
                data = NvU64_LO32(rsvdSize);
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_ALLOW_PAGE_RETIREMENT:
            {
                data = pGpu->getProperty(pGpu, PDB_PROP_GPU_ALLOW_PAGE_RETIREMENT) ? 1 : 0;
                break;
            }
            case NV2080_CTRL_FB_INFO_POISON_FUSE_ENABLED:
            {
                data = gpuIsGlobalPoisonFuseEnabled(pGpu) ? 1 : 0;
                break;
            }
            case NV2080_CTRL_FB_INFO_FBPA_ECC_ENABLED:
            {
                const MEMORY_SYSTEM_STATIC_CONFIG *pMemorySystemConfig =
                    kmemsysGetStaticConfig(pGpu, GPU_GET_KERNEL_MEMORY_SYSTEM(pGpu));
                data = (pMemorySystemConfig->bEnabledEccFBPA) ? 1: 0;
                break;
            }
            case NV2080_CTRL_FB_INFO_DYNAMIC_PAGE_OFFLINING_ENABLED:
            {
                data = pMemoryManager->bEnableDynamicPageOfflining ? 1 : 0;
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_FORCED_BAR1_64KB_MAPPING_ENABLED:
            {
                KernelBus *pKernelBus = GPU_GET_KERNEL_BUS(pGpu);
                data = kbusIsBar1Force64KBMappingEnabled(pKernelBus);
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_P2P_MAILBOX_SIZE:
            {
                KernelBus *pKernelBus = GPU_GET_KERNEL_BUS(pGpu);
                data = 0;
                if (kbusIsP2pMailboxClientAllocated(pKernelBus))
                    kbusGetP2PMailboxAttributes_HAL(pGpu, pKernelBus, &data, NULL, NULL);
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_P2P_MAILBOX_ALIGNMENT:
            {
                KernelBus *pKernelBus = GPU_GET_KERNEL_BUS(pGpu);
                data = 0;
                if (kbusIsP2pMailboxClientAllocated(pKernelBus))
                    kbusGetP2PMailboxAttributes_HAL(pGpu, pKernelBus, NULL, &data, NULL);
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_P2P_MAILBOX_BAR1_MAX_OFFSET_64KB:
            {
                KernelBus *pKernelBus = GPU_GET_KERNEL_BUS(pGpu);
                data = 0;
                if (kbusIsP2pMailboxClientAllocated(pKernelBus))
                    kbusGetP2PMailboxAttributes_HAL(pGpu, pKernelBus, NULL, NULL, &data);
                break;
            }
#if RMCFG_MODULE_ENABLED(CONF_COMPUTE)
            case NV2080_CTRL_FB_INFO_INDEX_PROTECTED_MEM_SIZE_TOTAL_KB:
            {
                if (gpuIsCCorApmFeatureEnabled(pGpu))
                {
                    if (bIsPmaEnabled)
                    {
                        pmaGetTotalProtectedMemory(&pHeap->pmaObject, &bytesTotal);
                        NV_ASSERT(NvU64_HI32(bytesTotal >> 10) == 0);
                        data = NvU64_LO32(bytesTotal >> 10);
                    }
                    else
                    {
                        //
                        // We should never reach here given that PMA is enabled
                        // on all platforms where confidential compute is supported
                        //
                        NV_ASSERT(0);
                        data = 0;
                        status = NV_ERR_INVALID_ARGUMENT;
                    }
                }
                else
                {
                    data = 0;
                }
                break;
            }
            case NV2080_CTRL_FB_INFO_INDEX_PROTECTED_MEM_SIZE_FREE_KB:
            {
                if (gpuIsCCorApmFeatureEnabled(pGpu))
                {
                    if (bIsPmaEnabled)
                    {
                        pmaGetFreeProtectedMemory(&pHeap->pmaObject, &bytesFree);
                        NV_ASSERT(NvU64_HI32(bytesFree >> 10) == 0);
                        data = NvU64_LO32(bytesFree >> 10);
                    }
                    else
                    {
                        //
                        // We should never reach here given that PMA is enabled
                        // on all platforms where confidential compute is supported
                        //
                        NV_ASSERT(0);
                        data = 0;
                        status = NV_ERR_INVALID_ARGUMENT;
                    }
                }
                else
                {
                    data = 0;
                }
                break;
            }
#endif // RMCFG_MODULE_ENABLED(CONF_COMPUTE)
            default:
            {
                data = 0;
                status = NV_ERR_INVALID_ARGUMENT;
                break;
            }
        }

        if (status != NV_OK)
            break;
        // save off data value
        pFbInfos[i].data = data;
    }

    return status;
}

//
// subdeviceCtrlCmdFbGetInfo
//
// Lock Requirements:
//      Assert that API and Gpus lock held on entry
//
NV_STATUS
subdeviceCtrlCmdFbGetInfo_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_FB_GET_INFO_PARAMS *pFbInfoParams
)
{
    OBJGPU *pGpu = GPU_RES_GET_GPU(pSubdevice);
    NvHandle hClient = RES_GET_CLIENT_HANDLE(pSubdevice);
    NvHandle hObject = RES_GET_HANDLE(pSubdevice);

    LOCK_ASSERT_AND_RETURN(rmApiLockIsOwner() && rmDeviceGpuLockIsOwner(pGpu->gpuInstance));

    if ((pFbInfoParams->fbInfoListSize == 0) ||
        (NvP64_VALUE(pFbInfoParams->fbInfoList) == NULL))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    return _fbGetFbInfos(pGpu, hClient, hObject, NvP64_VALUE(pFbInfoParams->fbInfoList), pFbInfoParams->fbInfoListSize);
}

//
// subdeviceCtrlCmdFbGetInfoV2
//
// Lock Requirements:
//      Assert that API and Gpus lock held on entry
//
NV_STATUS
subdeviceCtrlCmdFbGetInfoV2_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_FB_GET_INFO_V2_PARAMS *pFbInfoParams
)
{
    OBJGPU *pGpu = GPU_RES_GET_GPU(pSubdevice);
    NvHandle hClient = RES_GET_CLIENT_HANDLE(pSubdevice);
    NvHandle hObject = RES_GET_HANDLE(pSubdevice);

    LOCK_ASSERT_AND_RETURN(rmApiLockIsOwner() && rmDeviceGpuLockIsOwner(pGpu->gpuInstance));

    if ((pFbInfoParams->fbInfoListSize > NV2080_CTRL_FB_INFO_MAX_LIST_SIZE) ||
        (pFbInfoParams->fbInfoListSize == 0))
    {
       return NV_ERR_INVALID_ARGUMENT;
    }

    return _fbGetFbInfos(pGpu, hClient, hObject, pFbInfoParams->fbInfoList, pFbInfoParams->fbInfoListSize);
}

//
// subdeviceCtrlCmdFbGetCarveoutAddressInfo
//
// Lock Requirements:
//      Assert that API and GPUs lock held on entry
//
NV_STATUS
subdeviceCtrlCmdFbGetCarveoutAddressInfo_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_FB_GET_SYSTEM_CARVEOUT_ADDRESS_SPACE_INFO *pParams
)
{

    LOCK_ASSERT_AND_RETURN(rmApiLockIsOwner() && rmGpuLockIsOwner());

    pParams->StartAddr = 0x0;
    pParams->SpaceSize = 0x0;

    return NV_ERR_GENERIC;
}

//
// subdeviceCtrlCmdFbSetGpuCacheAllocPolicy
//
// Lock Requirements:
//      Assert that GPUs lock held on entry
//      Called from SW method w/o API lock
//
NV_STATUS
subdeviceCtrlCmdFbSetGpuCacheAllocPolicy_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_FB_GPU_CACHE_ALLOC_POLICY_PARAMS *pParams
)
{
    LOCK_ASSERT_AND_RETURN(rmGpuLockIsOwner());

    // Map engine to FBBA client
    return NV_ERR_NOT_SUPPORTED;
}

//
// subdeviceCtrlCmdFbGetGpuCacheAllocPolicy
//
// Lock Requirements:
//      Assert that API and GPUs lock held on entry
//
NV_STATUS
subdeviceCtrlCmdFbGetGpuCacheAllocPolicy_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_FB_GPU_CACHE_ALLOC_POLICY_PARAMS *pGpuCacheAllocPolicyParams
)
{

    NV_STATUS status = NV_ERR_NOT_SUPPORTED;
    LOCK_ASSERT_AND_RETURN(rmApiLockIsOwner() && rmGpuLockIsOwner());

    pGpuCacheAllocPolicyParams->allocPolicy = 0;

    NV_PRINTF(LEVEL_ERROR, "Failed to read Client reads ALLOC policy\n");
    return status;
}

//
// subdeviceCtrlCmdFbSetGpuCacheAllocPolicyV2
//
// Lock Requirements:
//      Assert that GPUs lock held on entry
//      Called from SW method w/o API lock
//
NV_STATUS
subdeviceCtrlCmdFbSetGpuCacheAllocPolicyV2_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_FB_GPU_CACHE_ALLOC_POLICY_V2_PARAMS *pParams
)
{
#if RMCFG_FEATURE_ENABLED(RM_BASIC_LOCK_MODEL)
    CALL_CONTEXT *pCallContext = resservGetTlsCallContext();
    RmCtrlParams *pRmCtrlParams = pCallContext->pControlParams;
#endif // RM_BASIC_LOCK_MODEL
    NV_STATUS status = NV_ERR_NOT_SUPPORTED;

    // Bug 724186 -- Skip this check for deferred API
    LOCK_ASSERT_AND_RETURN(pRmCtrlParams->bDeferredApi || rmGpuLockIsOwner());

    NV_PRINTF(LEVEL_ERROR, "Failed to set alloc policy\n");
    return status;
}

//
// subdeviceCtrlCmdFbGetGpuCacheAllocPolicyV2
//
// Lock Requirements:
//      Assert that API and GPUs lock held on entry
//
NV_STATUS
subdeviceCtrlCmdFbGetGpuCacheAllocPolicyV2_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_FB_GPU_CACHE_ALLOC_POLICY_V2_PARAMS *pParams
)
{
    NV_STATUS status = NV_ERR_NOT_SUPPORTED;

    NV_ASSERT_OR_RETURN(rmApiLockIsOwner() && rmGpuLockIsOwner(), NV_ERR_INVALID_LOCK_STATE);

    NV_PRINTF(LEVEL_ERROR, "Failed to get alloc policy.\n");
    return status;
}

//
// subdeviceCtrlCmdFbGetCliManagedOfflinedPages
//
// Lock Requirements:
//      Assert that API and Gpus lock held on entry
//

NV_STATUS
subdeviceCtrlCmdFbGetCliManagedOfflinedPages_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_FB_GET_CLI_MANAGED_OFFLINED_PAGES_PARAMS *pOsOfflinedParams
)
{
    OBJGPU             *pGpu                = GPU_RES_GET_GPU(pSubdevice);
    Heap               *pHeap               = GPU_GET_HEAP(pGpu);
    MemoryManager      *pMemoryManager      = GPU_GET_MEMORY_MANAGER(pGpu);
    BLACKLIST_CHUNK    *pBlacklistChunks    = pHeap->blackList.pBlacklistChunks;
    NvU64               pageAddress;
    NvU32               i;
    NvU32               osBlackListCount    = 0;
    NvU32               chunk;
    NvU64               chunks[NV2080_CTRL_FB_OFFLINED_PAGES_MAX_PAGES];
    NvU32               pageSize;
    NvU32               numChunks           = 0;

    LOCK_ASSERT_AND_RETURN(rmApiLockIsOwner() && rmGpuLockIsOwner());
    if (!IsSLIEnabled(pGpu))
    {
        if (memmgrIsPmaInitialized(pMemoryManager))
        {
            // If PMA is enabled Client pages are located here.
            pmaGetClientBlacklistedPages(&pHeap->pmaObject, chunks, &pageSize, &numChunks);

            NV_ASSERT(numChunks <= NV2080_CTRL_FB_OFFLINED_PAGES_MAX_PAGES);

            for (chunk = 0; chunk < numChunks; chunk++)
            {
                pOsOfflinedParams->offlinedPages[chunk] = (NvU32)(chunks[chunk] >> RM_PAGE_SHIFT);
            }
            pOsOfflinedParams->validEntries = numChunks;
            pOsOfflinedParams->pageSize     = pageSize;
        }
        else
        {
            // Iterate over the heap blacklist array to get the OS blacklisted regions
            for (i = 0; i < pHeap->blackList.count; i++)
            {
                // Extract only the globally excluded page offsets
                if (!pBlacklistChunks[i].bIsValid)
                {
                    pageAddress = pBlacklistChunks[i].physOffset;
                    pOsOfflinedParams->offlinedPages[osBlackListCount] = (NvU32) (pageAddress >> RM_PAGE_SHIFT);
                    osBlackListCount++;
                }
            }
            pOsOfflinedParams->validEntries = osBlackListCount;
            pOsOfflinedParams->pageSize = RM_PAGE_SIZE;
        }
        return NV_OK;
    }
    else
        return NV_ERR_NOT_SUPPORTED;
}

/*!
 * @brief This call can be used to update the NUMA status.
 *
 * Lock Requirements:
 *      Assert that API and GPUs lock held on entry
 *
 * @param[in] pSubdevice Subdevice
 * @param[in] pParams    pointer to control parameters
 *
 * @return NV_OK When successful
 *         NV_ERR_INVALID_STATE Otherwise
 */
NV_STATUS
subdeviceCtrlCmdFbUpdateNumaStatus_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_FB_UPDATE_NUMA_STATUS_PARAMS *pParams
)
{
    OBJGPU             *pGpu                = GPU_RES_GET_GPU(pSubdevice);
    KernelMemorySystem *pKernelMemorySystem = GPU_GET_KERNEL_MEMORY_SYSTEM(pGpu);
    Heap               *pHeap               = GPU_GET_HEAP(pGpu);
    PMA                *pPma                = &pHeap->pmaObject;
    NV_STATUS          status               = NV_OK;

    if (!RMCFG_FEATURE_ENABLED(PMA))
        return NV_ERR_NOT_SUPPORTED;

    LOCK_ASSERT_AND_RETURN(rmApiLockIsOwner() && rmGpuLockIsOwner());

    if (pParams->bOnline)
    {
        status = pmaNumaOnlined(pPma, pGpu->numaNodeId,
                                pKernelMemorySystem->coherentCpuFbBase,
                                pKernelMemorySystem->numaOnlineSize);
    }
    else
    {
        pmaNumaOfflined(pPma);
    }

    return status;
}

/*
 * @brief This call can be used to get NUMA related information.
 *
 * Lock Requirements:
 *      Assert that API and GPUs lock held on entry
 *
 * @param[in] pSubdevice Subdevice
 * @param[in] pParams    pointer to control parameters
 *
 * @return NV_OK When successful
 *         NV_ERR_INVALID_STATE Otherwise
 */
NV_STATUS
subdeviceCtrlCmdFbGetNumaInfo_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_FB_GET_NUMA_INFO_PARAMS *pParams
)
{
    OBJGPU              *pGpu                 = GPU_RES_GET_GPU(pSubdevice);
    KernelMemorySystem  *pKernelMemorySystem  = GPU_GET_KERNEL_MEMORY_SYSTEM(pGpu);
    MemoryManager       *pMemoryManager       = GPU_GET_MEMORY_MANAGER(pGpu);
    BLACKLIST_ADDRESS   *pBlAddrs;
    NvU32                numaOfflineIdx       = 0;
    NvU32                idx;
    NV_STATUS            status;
    NvU32                count;
    const MEMORY_SYSTEM_STATIC_CONFIG *pMemorySystemConfig =
        kmemsysGetStaticConfig(pGpu, pKernelMemorySystem);

    LOCK_ASSERT_AND_RETURN(rmApiLockIsOwner() && rmGpuLockIsOwner());

    if (pParams->numaOfflineAddressesCount >
        NV_ARRAY_ELEMENTS(pParams->numaOfflineAddresses))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    pParams->numaNodeId = pGpu->numaNodeId;
    pParams->numaMemAddr = pKernelMemorySystem->coherentCpuFbBase + pKernelMemorySystem->numaOnlineBase;
    pParams->numaMemSize = pKernelMemorySystem->numaOnlineSize;

    if (pParams->numaOfflineAddressesCount == 0)
    {
        return NV_OK;
    }

    if (!(pGpu->getProperty(pGpu, PDB_PROP_GPU_ALLOW_PAGE_RETIREMENT) &&
          gpuCheckPageRetirementSupport_HAL(pGpu)))
    {
        pParams->numaOfflineAddressesCount = 0;
        return NV_OK;
    }

    count = pMemorySystemConfig->maximumBlacklistPages;
    pBlAddrs = portMemAllocNonPaged(sizeof(BLACKLIST_ADDRESS) * count);
    if (pBlAddrs == NULL)
    {
        return NV_ERR_NO_MEMORY;
    }

    status = memmgrGetBlackListPages_HAL(pGpu, pMemoryManager, pBlAddrs, &count);
    NV_ASSERT(status != NV_ERR_BUFFER_TOO_SMALL);

    if(status == NV_OK)
    {
        for (idx = 0; idx < count; idx++)
        {
            NvU64 offset = pBlAddrs[idx].address;

            if (numaOfflineIdx >= pParams->numaOfflineAddressesCount)
            {
                status = NV_ERR_BUFFER_TOO_SMALL;
                break;
            }

            // Only tell the caller about Offline pages in the NUMA region.
            if (offset < pParams->numaMemSize)
            {
                pParams->numaOfflineAddresses[numaOfflineIdx++] = pParams->numaMemAddr + offset;
            }
            else
            {
                NV_PRINTF(LEVEL_INFO, "retired page address 0x%llx not in NUMA region\n",
                          offset);
            }
        }
    }
    else
    {
        // No offlined pages or failure to read offlined addresses.
        status = NV_OK;
    }

    pParams->numaOfflineAddressesCount = numaOfflineIdx;

    portMemFree(pBlAddrs);

    return status;
}

NV_STATUS
subdeviceCtrlCmdFbSetZbcReferenced_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_INTERNAL_MEMSYS_SET_ZBC_REFERENCED_PARAMS *pParams
)
{
    OBJGPU       *pGpu          = GPU_RES_GET_GPU(pSubdevice);
    CALL_CONTEXT *pCallContext  = resservGetTlsCallContext();
    NvU32         gfid;

    NV_ASSERT_OK_OR_RETURN(vgpuGetCallingContextGfid(pGpu, &gfid));

#if !RMCFG_IS_PLATFORM(GSP)
    NV_CHECK_OR_RETURN(LEVEL_ERROR, IS_GFID_VF(gfid) || pCallContext->secInfo.privLevel >= RS_PRIV_LEVEL_KERNEL, NV_ERR_INSUFFICIENT_PERMISSIONS);
#endif

    if (IS_VIRTUAL(pGpu) || IS_GSP_CLIENT(pGpu))
    {
        RmCtrlParams *pRmCtrlParams = pCallContext->pControlParams;
        NV_STATUS     status        = NV_OK;

        NV_RM_RPC_CONTROL(pGpu,
                          pRmCtrlParams->hClient,
                          pRmCtrlParams->hObject,
                          pRmCtrlParams->cmd,
                          pRmCtrlParams->pParams,
                          pRmCtrlParams->paramsSize,
                          status);

        return status;
    }

#if RMCFG_FEATURE_ENABLED(PHYSICAL_RM)
    MemorySystem *pMemorySystem = GPU_GET_MEMORY_SYSTEM(pGpu);

#if RMCFG_MODULE_ENABLED(VGPUMGR) && (!RMCFG_FEATURE_ENABLED(VGPU_GSP_PLUGIN_OFFLOAD) || !RMCFG_FEATURE_ENABLED(KERNEL_RM))
    if (IS_GFID_VF(gfid))
    {
        HOST_VGPU_DEVICE *pHostVgpuDevice;

        NV_ASSERT_OK_OR_RETURN(vgpuGetCallingContextHostVgpuDevice(pGpu, &pHostVgpuDevice));
        pHostVgpuDevice->bZbcSurfacesExist = pParams->bZbcSurfacesExist;
    }
    else
#endif
    {
        pMemorySystem->bPfZbcSurfacesExist = pParams->bZbcSurfacesExist;
    }

    memsysFlushZBCTableIfRequired(pGpu, pMemorySystem);
#endif // RMCFG_FEATURE_ENABLED(PHYSICAL_RM)

    return NV_OK;
}

/*!
 * @brief This call can be used to flush L2 followed by FB or
 * just the FB.
 *
 * If L2 ops are needed, either _INVALIDATE or _WRITE_BACK
 * or both flags set to _YES is required. Specifying both
 * to _YES implies EVICT.
 *
 * If only the FB flush is needed, only the
 * _APERTURE and _FB_FLUSH_YES are needed.
 *
 * If only L2 ops are needed (i.e. no FB flush following
 * it), _FB_FLUSH_NO is needed in addition to the other
 * L2 ops flags.
 *
 * Lock Requirements:
 *      Assert that API and GPUs lock held on entry
 *
 * @param[in] pSubdevice Subdevice
 * @param[in] pCacheFlushParams Various flush flags
 *
 */
NV_STATUS
subdeviceCtrlCmdFbFlushGpuCache_IMPL
(
    Subdevice *pSubdevice,
    NV2080_CTRL_FB_FLUSH_GPU_CACHE_PARAMS *pCacheFlushParams
)
{
    OBJGPU             *pGpu = GPU_RES_GET_GPU(pSubdevice);
    KernelMemorySystem *pKernelMemorySystem = GPU_GET_KERNEL_MEMORY_SYSTEM(pGpu);
    NV_STATUS           status = NV_OK;
    FB_CACHE_MEMTYPE    memType = FB_CACHE_MEM_UNDEFINED;
    FB_CACHE_OP         cacheOp = FB_CACHE_OP_UNDEFINED;
    KernelBus          *pKernelBus = GPU_GET_KERNEL_BUS(pGpu);
    NvBool              bWriteback = NV_FALSE;
    NvBool              bInvalidate = NV_FALSE;

    LOCK_ASSERT_AND_RETURN(rmApiLockIsOwner() && rmGpuLockIsOwner());

    // Either WriteBack or Invalidate are required for Cache Ops
    if (FLD_TEST_DRF(2080, _CTRL_FB_FLUSH_GPU_CACHE_FLAGS, _WRITE_BACK,
                     _YES, pCacheFlushParams->flags))
    {
        bWriteback = NV_TRUE;
    }
    if (FLD_TEST_DRF(2080, _CTRL_FB_FLUSH_GPU_CACHE_FLAGS, _INVALIDATE,
                _YES, pCacheFlushParams->flags))
    {
        bInvalidate = NV_TRUE;
    }

    if (bWriteback || bInvalidate )
    {
        // Cache Ops Path

        switch (DRF_VAL(2080, _CTRL_FB_FLUSH_GPU_CACHE_FLAGS, _APERTURE,
                    pCacheFlushParams->flags))
        {
            case NV2080_CTRL_FB_FLUSH_GPU_CACHE_FLAGS_APERTURE_VIDEO_MEMORY:
                memType = FB_CACHE_VIDEO_MEMORY;
                break;
            case NV2080_CTRL_FB_FLUSH_GPU_CACHE_FLAGS_APERTURE_SYSTEM_MEMORY:
                memType = FB_CACHE_SYSTEM_MEMORY;
                break;
            case NV2080_CTRL_FB_FLUSH_GPU_CACHE_FLAGS_APERTURE_PEER_MEMORY:
                memType = FB_CACHE_PEER_MEMORY;
                break;
            default:
                NV_PRINTF(LEVEL_ERROR, "Invalid aperture.\n");
                return NV_ERR_INVALID_ARGUMENT;
        }

        if (bWriteback && bInvalidate)
        {
            cacheOp = FB_CACHE_EVICT;
        }
        else if (!bWriteback && bInvalidate)
        {
            cacheOp = FB_CACHE_INVALIDATE;
        }
        else if (bWriteback && !bInvalidate)
        {
            cacheOp = FB_CACHE_WRITEBACK;
        }
        else
        {
            NV_PRINTF(LEVEL_ERROR,
                      "Must specify at least one of WRITE_BACK or INVALIDATE\n");
            return NV_ERR_INVALID_ARGUMENT;
        }

        switch (DRF_VAL(2080, _CTRL_FB_FLUSH_GPU_CACHE_FLAGS, _FLUSH_MODE,
                    pCacheFlushParams->flags))
        {
            case NV2080_CTRL_FB_FLUSH_GPU_CACHE_FLAGS_FLUSH_MODE_ADDRESS_ARRAY:
                if ((pCacheFlushParams->addressArraySize == 0) ||
                        (pCacheFlushParams->addressArraySize >
                        NV2080_CTRL_FB_FLUSH_GPU_CACHE_MAX_ADDRESSES))
                {
                    NV_PRINTF(LEVEL_ERROR, "Invalid array size (0x%x)\n",
                              pCacheFlushParams->addressArraySize);
                    status = NV_ERR_INVALID_ARGUMENT;
                    break;
                }

                if(pCacheFlushParams->memBlockSizeBytes == 0)
                {
                    NV_PRINTF(LEVEL_ERROR, "Invalid memBlock size (0x%llx)\n",
                              pCacheFlushParams->memBlockSizeBytes);
                    status = NV_ERR_INVALID_ARGUMENT;
                    break;
                }

                status = NV_ERR_GENERIC;
                break;
            case NV2080_CTRL_FB_FLUSH_GPU_CACHE_FLAGS_FLUSH_MODE_FULL_CACHE:
                status = kmemsysCacheOp_HAL(pGpu, pKernelMemorySystem, NULL, memType, cacheOp);
                break;
            default:
                NV_PRINTF(LEVEL_ERROR, "Invalid FLUSH_MODE 0x%x\n",
                          DRF_VAL(2080, _CTRL_FB_FLUSH_GPU_CACHE_FLAGS, _FLUSH_MODE, pCacheFlushParams->flags));
                return NV_ERR_INVALID_ARGUMENT;
        }
    }

    // FB Flush
    if (FLD_TEST_DRF(2080, _CTRL_FB_FLUSH_GPU_CACHE_FLAGS, _FB_FLUSH,
                     _YES, pCacheFlushParams->flags))
    {
        NV_CHECK_OK_OR_CAPTURE_FIRST_ERROR(status, LEVEL_ERROR,
                        kbusFlush_HAL(pGpu, pKernelBus, BUS_FLUSH_VIDEO_MEMORY));
    }

    return status;
}
