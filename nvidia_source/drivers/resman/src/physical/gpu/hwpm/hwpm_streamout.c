/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2019-2022 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

/*!
 * @file
 * @brief  Collection of interfaces for HWPM streamout
 */

/* ------------------------ Includes --------------------------------------- */
#include "noprecomp.h"
#include "gpu/hwpm/hwpm.h"
#include "lib/ref_count.h"
#include "gpu/perf/objperf.h"
#include "gpu/gpu.h"
#include "gpu/mmu/kern_gmmu.h"
#include "mem_mgr/vaspace.h"
#include "gpu/mem_mgr/mem_mgr.h"
#include "gpu/mem_mgr/virt_mem_allocator.h"
#include "resserv/rs_client.h"
#include "vgpu/rpc.h"
#include "fermi/fermi_dma.h"
#include "virtualization/hypervisor/hypervisor.h"
#include "gpu/bus/kern_bus.h"

#include "fermi/fermi_bus.h"
#include "fermi/gf100/gf100_bus.h"

#include "ctrl/ctrl90cc.h"
#include "ctrl/ctrlb0cc.h"
#include "class/cl90f1.h" //FERMI_VASPACE_A
#include "gpu/hwpm/profiler_v1.h"
#include "gpu/hwpm/profiler_v2.h"
#include "rmapi/rs_utils.h"
#include "nvRmReg.h"

/* ------------------------ Macros ----------------------------------------- */
#define PERF_VASPACE_BASE (4*1024*1024*1024ULL)
#define PERF_VASPACE_SIZE (1024*1024*1024*1024ULL)
#define PERF_PER_CTX_VASPACE_SIZE (4*1024*1024*1024ULL)

/* ------------------------ Static Function Prototypes --------------------- */

/* ------------------------ Static Const Data ------------------------------ */

/* ------------------------ Public Functions  ------------------------------ */

static NV_STATUS
_hwpmStreamoutAllocPmaMapping
(
    OBJGPU     *pGpu,
    OBJHWPM    *pHwpm,
    OBJVASPACE *pPmaVAS,
    MEMORY_DESCRIPTOR  *pMemDesc,
    NvU64       virtualAddress
)
{
    VirtMemAllocator *pDma = GPU_GET_DMA(pGpu);
    NV_STATUS status;
    NvU32 flags = DRF_DEF(OS46, _FLAGS, _DMA_UNICAST_REUSE_ALLOC, _TRUE);

    //
    // TEMPORARY WAR FOR PROFILER TEST
    // ProfilerTests/Profilerv2Fixture.ProfilerPmaStreamoutTest/Device_Admin_ModeAllOrNone
    // Allows to have user mappings reflected from the GOPU DMA writes.
    // This needs to be investigated further as
    // - the memdesc UNCACHED within GSP.
    // - the memdesc for the same buffer is CACHED in CPU-RM side.
    // - CACHE_SNOOP is for CACHED memory.
    // -> Check if at the time ouser mapping, CACHE_SNOOP  is set ?
    //
    if (RMCFG_IS_PLATFORM(GSP) ||
    // END OF TEMPORARY WAR
        (memdescGetCpuCacheAttrib(pMemDesc) == NV_MEMORY_CACHED))
    {
        flags |= FLD_SET_DRF(OS46, _FLAGS, _CACHE_SNOOP, _ENABLE, flags);
    }

    // Map it in PMA VA
    status = dmaAllocMapping_HAL(pGpu, pDma, pPmaVAS, pMemDesc, &virtualAddress, flags, NULL, KMIGMGR_SWIZZID_INVALID);
    if (status != NV_OK)
    {
        goto _hwpmStreamoutAllocPmaMapping_EXIT;
    }

_hwpmStreamoutAllocPmaMapping_EXIT:
    return status;
}

static NV_STATUS
_hwpmStreamoutAllocCpuMapping
(
    POBJGPU  pGpu,
    POBJHWPM  pHwpm,
    POBJVASPACE pPmaVAS,
    MEMORY_DESCRIPTOR *pMemDesc,
    NvP64 *ppCpuAddr,
    NvP64 *ppPriv
)
{
    NvP64 pAddr64 = NvP64_NULL;
    NvU8 *pBuf = NULL;
    NV_STATUS status = NV_OK;

    if (memdescGetAddressSpace(pMemDesc) == ADDR_FBMEM)
    {
        pBuf = kbusMapRmAperture_HAL(pGpu, pMemDesc);
        if (pBuf == NULL)
        {
            NV_PRINTF(LEVEL_ERROR, "busMapRmAperture_HAL failed\n");
            status = NV_ERR_GENERIC;
            goto _hwpmStreamoutAllocCpuMapping_EXIT;
        }
        pAddr64 = NV_PTR_TO_NvP64(pBuf);
    }
    else
    {
        status = memdescMap(pMemDesc, 0, pMemDesc->Size, NV_TRUE, NV_PROTECT_READ_WRITE,
            &pAddr64, ppPriv);
        if (status != NV_OK)
        {
            NV_PRINTF(LEVEL_ERROR, "memdescMap failed: 0x%x\n", status);
            goto _hwpmStreamoutAllocCpuMapping_EXIT;
        }
    }

    *ppCpuAddr = pAddr64;

_hwpmStreamoutAllocCpuMapping_EXIT:
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "Error: 0x%x\n", status);
    }

    return status;
}

static NV_STATUS
_hwpmStreamoutFreeCpuMapping
(
    POBJGPU  pGpu,
    POBJHWPM  pHwpm,
    POBJVASPACE pPmaVAS,
    MEMORY_DESCRIPTOR *pMemDesc,
    NvP64 pCpuAddr,
    NvP64 pPriv
)
{
    NvU8 *pCpuAddrTmp = NvP64_VALUE(pCpuAddr);

    if (pCpuAddrTmp != NULL)
    {
        if (memdescGetAddressSpace(pMemDesc) == ADDR_FBMEM)
        {
            kbusUnmapRmAperture_HAL(pGpu, pMemDesc, &pCpuAddrTmp, NV_TRUE);
        }
        else
        {
            memdescUnmap(pMemDesc, NV_TRUE, osGetCurrentProcess(), pCpuAddr, pPriv);
        }
    }

    return NV_OK;
}

static NV_STATUS
hwpmInstBlkConstruct(POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx)
{
    MemoryManager    *pMemoryManager   = GPU_GET_MEMORY_MANAGER(pGpu);
    NV_STATUS         status;
    NvU32             allocFlags       = MEMDESC_FLAGS_NONE;
    MEMORY_DESCRIPTOR *pInstBlkMemDesc = NULL;
    NvU32             addrSpace        = ADDR_FBMEM;
    NvU32             attr             = NV_MEMORY_WRITECOMBINED;

    // For SRIOV Heavy, the Instance Block allocation will be redirected to
    // host RM subheap. Subheap is used by host RM to allocate memory
    // on behalf of the guest(VF) context.
    if (gpuIsWarBug200577889SriovHeavyEnabled(pGpu))
    {
        allocFlags |= MEMDESC_FLAGS_OWNED_BY_CURRENT_DEVICE;
    }

    memdescOverrideInstLoc(DRF_VAL(_REG_STR_RM, _INST_LOC_4, _HWPM_PMA, pGpu->instLocOverrides4),
                           "HWPM PMA instblk", &addrSpace, &attr);

    if ((status = memdescCreate(&pInstBlkMemDesc, pGpu,
                                GF100_BUS_INSTANCEBLOCK_SIZE,
                                GF100_BUS_INSTANCEBLOCK_SIZE,
                                NV_TRUE,
                                addrSpace,
                                attr,
                                allocFlags)) != NV_OK)
    {
        goto constructInstBlkMemDesc_EXIT;
    }

    if ((memdescGetAddressSpace(pInstBlkMemDesc) == ADDR_SYSMEM) &&
        (gpuIsInstanceMemoryAlwaysCached(pGpu)))
    {
        memdescSetGpuCacheAttrib(pInstBlkMemDesc, NV_MEMORY_CACHED);
    }

    if ((status = memdescAlloc(pInstBlkMemDesc)) != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "couldn't allocate PERF instblk!\n");
        goto constructInstBlkMemDesc_EXIT;
    }

    status = memmgrMemDescMemSet(pMemoryManager, pInstBlkMemDesc, 0, TRANSFER_FLAGS_NONE);
    if (NV_OK != status)
    {
        goto constructInstBlkMemDesc_EXIT;
    }

    pHwpm->streamoutState[pmaChIdx].pInstBlkMemDesc = pInstBlkMemDesc;

constructInstBlkMemDesc_EXIT:
    if (status != NV_OK)
    {
        if (pInstBlkMemDesc != NULL)
        {
            memdescFree(pInstBlkMemDesc);
            memdescDestroy(pInstBlkMemDesc);
        }
    }
    return status;
}

static NV_STATUS
hwpmStreamoutInstBlkDestruct(POBJGPU pGpu, POBJHWPM pHwpm, NvU32 pmaChIdx)
{
    // Free the Instblk Surface resources
    if (pHwpm->streamoutState[pmaChIdx].pInstBlkMemDesc != NULL)
    {
        memdescFree(pHwpm->streamoutState[pmaChIdx].pInstBlkMemDesc);
        memdescDestroy(pHwpm->streamoutState[pmaChIdx].pInstBlkMemDesc);
        pHwpm->streamoutState[pmaChIdx].pInstBlkMemDesc = NULL;
    }

    return NV_OK;
}

/*!
 * @brief: Creates VA Space and Inst block corresponding to a
 * given Channel ID
 */
NV_STATUS
hwpmStreamoutCreatePmaVaSpace_IMPL
(
    POBJGPU     pGpu,
    POBJHWPM    pHwpm,
    NvU32       pmaChIdx
)
{
    POBJVMM           pVmm             = SYS_GET_VMM(SYS_GET_INSTANCE());
    KernelGmmu       *pKernelGmmu      = GPU_GET_KERNEL_GMMU(pGpu);
    POBJVASPACE       pVAS             = NULL;
    NvU64             vaSpaceStartAddr = pHwpm->vaSpaceBase;
    NvU64             vaRangeLimit     = pHwpm->vaSpaceBase + pHwpm->vaSpaceSize - 1;
    NvU32             flags;
    NV_STATUS         status;
    NvBool            bRootPageDirPinned = NV_FALSE;
    INST_BLK_INIT_PARAMS params = {0};

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    NV_ASSERT_OR_RETURN((pHwpm->streamoutState[pmaChIdx].pPmaVAS == NULL), NV_ERR_INVALID_STATE);

    status = hwpmInstBlkConstruct(pGpu, pHwpm, pmaChIdx);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "Failed to construct PMA Instance block. Status 0x%x\n",
                  status);
        goto hwpmStreamoutCreatePmaVaSpace_EXIT;
    }

    // Initialize a heap for PERF VASpace
    flags  = DRF_DEF(_VASPACE, _FLAGS, _BIG_PAGE_SIZE, _DEFAULT) |
             VASPACE_FLAGS_ENABLE_VMM |
             VASPACE_FLAGS_HWPM;

    // For SRIOV Heavy, the VA space page tables will be redirected to
    // host RM subheap. Subheap is used by host RM to allocate memory
    // on behalf of the guest(VF) context.
    if (gpuIsWarBug200577889SriovHeavyEnabled(pGpu))
    {
        flags |= VASPACE_FLAGS_ALLOW_PAGES_IN_PHYS_MEM_SUBALLOCATOR;
    }

    status = vmmCreateVaspace(pVmm, FERMI_VASPACE_A, 0, NVBIT(pGpu->gpuInstance),
                              vaSpaceStartAddr, vaRangeLimit, 0, 0, NULL,
                              flags, &pVAS);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "Could not construct PMA vaspace object. Status 0x%x\n",
                  status);
        pVAS = NULL;
        goto hwpmStreamoutCreatePmaVaSpace_EXIT;
    }

    status = vaspacePinRootPageDir(pVAS, pGpu);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "Error Locking down VA space root.\n");
        goto hwpmStreamoutCreatePmaVaSpace_EXIT;
    }
    bRootPageDirPinned = NV_TRUE;

    status = kgmmuInstBlkInit(pKernelGmmu, pHwpm->streamoutState[pmaChIdx].pInstBlkMemDesc,
                             pVAS, FIFO_PDB_IDX_BASE, &params);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "Error initializing HWPM PMA Instance Block.\n");
        goto hwpmStreamoutCreatePmaVaSpace_EXIT;
    }

    pHwpm->streamoutState[pmaChIdx].pPmaVAS = pVAS;

hwpmStreamoutCreatePmaVaSpace_EXIT:
    if (status != NV_OK)
    {
        if (bRootPageDirPinned)
        {
            vaspaceUnpinRootPageDir(pVAS, pGpu);
        }
        if (pVAS != NULL)
        {
            vmmDestroyVaspace(pVmm, pVAS);
        }
        hwpmStreamoutInstBlkDestruct(pGpu, pHwpm, pmaChIdx);
        pHwpm->streamoutState[pmaChIdx].pPmaVAS = NULL;
    }
    NV_PRINTF(LEVEL_INFO, "Exit: 0x%08x\n", status);
    return status;
}

/*!
 * @brief: Frees VA Space and Inst block
 */
NV_STATUS
hwpmStreamoutFreePmaVaSpace_IMPL
(
    POBJGPU     pGpu,
    POBJHWPM    pHwpm,
    NvU32       pmaChIdx
)
{
    OBJSYS *pSys = SYS_GET_INSTANCE();
    POBJVMM pVmm = SYS_GET_VMM(pSys);
    POBJVASPACE pVAS = pHwpm->streamoutState[pmaChIdx].pPmaVAS;

    NV_PRINTF(LEVEL_INFO, "Enter.\n");

    if (pVAS != NULL)
    {
        vaspaceUnpinRootPageDir(pVAS, pGpu);
        vmmDestroyVaspace(pVmm, pVAS);
        hwpmStreamoutInstBlkDestruct(pGpu, pHwpm, pmaChIdx);
        pHwpm->streamoutState[pmaChIdx].pPmaVAS = NULL;
    }

    // Reset GFID in SRIOV mode
    if (gpuIsSriovEnabled(pGpu))
    {
        hwpmPmaStreamSriovSetGfid_HAL(pGpu, pHwpm, pmaChIdx, 0);
    }

    NV_PRINTF(LEVEL_INFO, "Exit.\n");

    return NV_OK;
}

/*!
 * @brief: Allocates a PMA stream for HWPM to streamout records.
 *
 * Each PMA stream can have upto 4GB of VA space, and PMA stream can not straddle
 * 4GB boundary.
 * Caller needs to provide two memory buffers, one for streaming records, and other
 * for streaming mem bytes (unread bytes).
 */
NV_STATUS
hwpmStreamoutAllocPmaStream_IMPL
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NvU64 profilerId,
    MEMORY_DESCRIPTOR *pRecordBufDesc,
    MEMORY_DESCRIPTOR *pNumBytesBufDesc,
    NvU32 pmaChIdx,
    HWPM_PMA_STREAM *pPmaStream
)
{
    POBJVASPACE       pPmaVAS;
    NvU64             virtSize;
    NvU64             virtualAddress = 0;
    NvU64             virtualAddress2 = 0;
    NvU64             vaAlign;
    NvU32             pageSize;
    NvU64             vaSizeRequested;
    VAS_ALLOC_FLAGS   allocFlags = {0};
    NV_STATUS         status = NV_OK;
    NvP64             pCpuAddr = NvP64_NULL;
    NvP64             pPriv = NvP64_NULL;

#if RMCFG_MODULE_ENABLED(REFCNT)
    POBJREFCNT        pRefcnt = pHwpm->streamoutState[pmaChIdx].pPmaVasRefcnt;
    NvBool            bRefCnted = NV_FALSE;

    if (pRefcnt == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }
    status = refcntRequestReference(pRefcnt, profilerId, REFCNT_STATE_ENABLED, NV_FALSE);
    NV_ASSERT_OK_OR_RETURN(status);
    bRefCnted = NV_TRUE;
#endif

    pPmaVAS = pHwpm->streamoutState[pmaChIdx].pPmaVAS;
    if (pPmaVAS == NULL)
    {
        status = NV_ERR_INVALID_STATE;
        goto hwpmStreamoutAllocPmaStream_EXIT;
    }

    if (pPmaStream->bValid)
    {
        status = NV_ERR_INVALID_STATE;
        goto hwpmStreamoutAllocPmaStream_EXIT;
    }

    pageSize = vaspaceGetBigPageSize(pPmaVAS);
    vaSizeRequested = RM_ALIGN_UP(pRecordBufDesc->Size, pageSize) + RM_ALIGN_UP(pNumBytesBufDesc->Size, pageSize);
    if(vaSizeRequested > PERF_PER_CTX_VASPACE_SIZE)
    {
        status = NV_ERR_INVALID_ARGUMENT;
        goto hwpmStreamoutAllocPmaStream_EXIT;
    }

    allocFlags.bLazy = NV_TRUE;
    virtSize = PERF_PER_CTX_VASPACE_SIZE;
    vaAlign = virtSize;
    status = vaspaceAlloc(pPmaVAS, virtSize, vaAlign,
                          vaspaceGetVaStart(pPmaVAS), vaspaceGetVaLimit(pPmaVAS),
                          0, allocFlags, &virtualAddress);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR, "vaspaceAlloc failed: 0x%08x\n", status);
        goto hwpmStreamoutAllocPmaStream_EXIT;
    }

    status = _hwpmStreamoutAllocPmaMapping(pGpu, pHwpm, pPmaVAS, pRecordBufDesc, virtualAddress);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "Failed to map records buffer to pma vaspace: 0x%08x\n",
                  status);
        goto hwpmStreamoutAllocPmaStream_EXIT;
    }

    // memBytes va start right after record buffer va.
    virtualAddress2 = virtualAddress + RM_ALIGN_UP(pRecordBufDesc->Size, pageSize);
    status = _hwpmStreamoutAllocPmaMapping(pGpu, pHwpm, pPmaVAS, pNumBytesBufDesc, virtualAddress2);
    if (status != NV_OK)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "Failed to map available bytes buffer to pma vaspace: 0x%08x\n",
                  status);
        goto hwpmStreamoutAllocPmaStream_EXIT;
    }

    // CPU mapping of membytes buffer is not required on vGPU host, will be handled on guest
    if (!hypervisorIsVgxHyper())
    {
        status = _hwpmStreamoutAllocCpuMapping(pGpu, pHwpm, pPmaVAS, pNumBytesBufDesc, &pCpuAddr, &pPriv);
        if (status != NV_OK)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "Failed to map available bytes buffer to cpu vaspace: 0x%08x\n",
                      status);
            goto hwpmStreamoutAllocPmaStream_EXIT;
        }
    }

    pPmaStream->pRecordBufDesc = pRecordBufDesc;
    pPmaStream->pNumBytesBufDesc = pNumBytesBufDesc;
    pPmaStream->pNumBytesCpuAddr = pCpuAddr;
    pPmaStream->pNumBytesCpuAddrPriv = pPriv;
    pPmaStream->vaddr = virtualAddress;
    pPmaStream->vaddrRecordBuf = virtualAddress;
    pPmaStream->vaddrNumBytesBuf = virtualAddress2;
    pPmaStream->size = pRecordBufDesc->Size;
    pPmaStream->pmaChannelIdx = pmaChIdx;
    pPmaStream->bValid = NV_TRUE;

hwpmStreamoutAllocPmaStream_EXIT:
    if (status != NV_OK)
    {
        if (pCpuAddr != NvP64_NULL)
        {
            _hwpmStreamoutFreeCpuMapping(pGpu, pHwpm, pPmaVAS, pNumBytesBufDesc, pCpuAddr, pPriv);
        }

        if (virtualAddress != 0)
        {
            // free va allocations and mappings
            vaspaceFree(pPmaVAS, virtualAddress);
        }
#if RMCFG_MODULE_ENABLED(REFCNT)
        if (bRefCnted)
        {
            refcntReleaseReferences(pRefcnt, profilerId, NV_TRUE);
        }
#endif
    }
    return status;
}

/*!
 * @brief: Frees a PMA stream.
 */
NV_STATUS
hwpmStreamoutFreePmaStream_IMPL(POBJGPU pGpu, POBJHWPM pHwpm, NvU64 profilerId, HWPM_PMA_STREAM *pPmaStream, NvU32 pmaChIdx)
{
    POBJVASPACE pPmaVAS = pHwpm->streamoutState[pmaChIdx].pPmaVAS;
#if RMCFG_MODULE_ENABLED(REFCNT)
    POBJREFCNT  pRefcnt = pHwpm->streamoutState[pmaChIdx].pPmaVasRefcnt;
    if (pRefcnt == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }
#endif

    if (pPmaVAS == NULL)
    {
        return NV_ERR_INVALID_STATE;
    }

    if (!pPmaStream->bValid)
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    if (pPmaStream->pNumBytesCpuAddr != NvP64_NULL)
    {
        _hwpmStreamoutFreeCpuMapping(pGpu, pHwpm, pPmaVAS, pPmaStream->pNumBytesBufDesc, pPmaStream->pNumBytesCpuAddr,
            pPmaStream->pNumBytesCpuAddrPriv);
    }
    pPmaStream->pNumBytesCpuAddr = NvP64_NULL;
    pPmaStream->pNumBytesCpuAddrPriv = NvP64_NULL;

    if(pPmaStream->vaddr != 0)
    {
        vaspaceFree(pPmaVAS, pPmaStream->vaddr);
    }
    pPmaStream->vaddr = 0;
    pPmaStream->size = 0;

    memdescDestroy(pPmaStream->pRecordBufDesc);
    pPmaStream->pRecordBufDesc = NULL;
    pPmaStream->vaddrRecordBuf = 0;

    memdescDestroy(pPmaStream->pNumBytesBufDesc);
    pPmaStream->pNumBytesBufDesc = NULL;
    pPmaStream->vaddrNumBytesBuf = 0;

    pPmaStream->pmaChannelIdx = INVALID_PMA_CHANNEL_IDX;
    pPmaStream->bValid = NV_FALSE;

#if RMCFG_MODULE_ENABLED(REFCNT)
    refcntReleaseReferences(pRefcnt, profilerId, NV_TRUE);
#endif

    return NV_OK;
}
