// How to use this: rmspy.h.
//
// A CUDA program gets GPU memory with two requests to the driver. This library's ioctl() is
// found before the C library's; it passes every request on and keeps what the driver answered:
//
//   1. NV_ESC_RM_ALLOC of an NV01_MEMORY_LOCAL_USER object: the driver allocates a block of
//      video memory, and its reply holds the block's physical address.
//   2. UVM_MAP_EXTERNAL_ALLOCATION: the driver maps the block at a virtual address. That
//      address is the pointer cudaMalloc() returns.
//
// rmspyGetPhysicalAddr() finds the mapping around a pointer, then that mapping's block. Both are
// forgotten when the program frees them (NV_ESC_RM_FREE, UVM_FREE).
#define _GNU_SOURCE                 // RTLD_NEXT
#include "rmspy.h"

#include <dlfcn.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <nvmisc.h>                 // FLD_TEST_DRF
#include <nvos.h>                   // NVOS00/NVOS21/NVOS64_PARAMETERS, NV_MEMORY_ALLOCATION_PARAMS
#include <nv-ioctl-numbers.h>       // NV_IOCTL_MAGIC
#include <nv_escape.h>              // NV_ESC_RM_ALLOC, NV_ESC_RM_FREE
#include <class/cl0040.h>           // NV01_MEMORY_LOCAL_USER
#include <uvm_ioctl.h>              // UVM_MAP_EXTERNAL_ALLOCATION, UVM_FREE

#define MAX_RECORDS     65536
#define UVM_DEVICE_NODE "/dev/nvidia-uvm"

// A block of video memory the program allocated. A handle names it only within its client.
typedef struct
{
    NvHandle hClient;
    NvHandle hMemory;
    NvU64    uSize;
    NvU64    uPhysicalAddress;      // of the block's first byte
    bool     bContiguous;
} block_t;

// A range of virtual addresses the program mapped a block at.
typedef struct
{
    NvHandle hClient;
    NvHandle hMemory;
    NvU64    uBase;
    NvU64    uLength;
    NvU64    uOffset;               // the byte of the block that is at uBase
} mapping_t;

static block_t         blocks[MAX_RECORDS];
static size_t          uBlockCount;
static mapping_t       mappings[MAX_RECORDS];
static size_t          uMappingCount;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;    // CUDA calls the driver from several threads

static void recordBlock(size_t uRequestSize, const void *pRequest)
{
    // open-gpu-kernel-modules/src/nvidia/arch/nvalloc/unix/src/escape.c:385 - the request is NVOS21_PARAMETERS or the longer NVOS64_PARAMETERS, told apart by size
    // open-gpu-kernel-modules/src/common/sdk/nvidia/inc/nvos.h:477 - both start with the same five fields, so pApi reads those of either. Only status moves
    const NVOS21_PARAMETERS *pApi       = pRequest;
    const NVOS64_PARAMETERS *pApiAccess = pRequest;
    NvU32                    status;

    if (uRequestSize == sizeof(NVOS21_PARAMETERS)) {
        status = pApi->status;
    } else if (uRequestSize == sizeof(NVOS64_PARAMETERS)) {
        status = pApiAccess->status;
    } else {
        return;
    }
    if (status != NV_OK || pApi->hClass != NV01_MEMORY_LOCAL_USER || pApi->pAllocParms == 0) {
        return;
    }

    const NV_MEMORY_ALLOCATION_PARAMS *pReply = NvP64_VALUE(pApi->pAllocParms);

    if (!FLD_TEST_DRF(OS32, _ATTR, _LOCATION, _VIDMEM, pReply->attr)) {
        return;
    }

    // open-gpu-kernel-modules/src/nvidia/src/kernel/mem_mgr/video_mem.c:814 - offsetOut = memdescGetPhysAddr(..., AT_GPU, 0): the address as the GPU sees it
    // open-gpu-kernel-modules/src/nvidia/src/kernel/mem_mgr/video_mem.c:1077 - and the driver hands it back in the reply: pAllocData->offset = offsetOut
    // open-gpu-kernel-modules/src/nvidia/src/kernel/mem_mgr/video_mem.c:346 - the reply's attr says whether the block came out as one physical run
    block_t block = {
        .hClient          = pApi->hRoot,
        .hMemory          = pApi->hObjectNew,
        .uSize            = pReply->size,
        .uPhysicalAddress = pReply->offset,
        .bContiguous      = FLD_TEST_DRF(OS32, _ATTR, _PHYSICALITY, _CONTIGUOUS, pReply->attr),
    };

    pthread_mutex_lock(&lock);
    if (uBlockCount < MAX_RECORDS) {
        blocks[uBlockCount] = block;
        uBlockCount++;
    } else {
        fprintf(stderr, "rmspy: more than %d blocks, this one is not kept\n", MAX_RECORDS);
    }
    pthread_mutex_unlock(&lock);

    if (getenv("RMSPY_LOG") != NULL) {
        fprintf(stderr, "[rmspy] block 0x%x: %llu bytes at physical 0x%llx, %s\n",
                block.hMemory, block.uSize, block.uPhysicalAddress,
                block.bContiguous ? "contiguous" : "not contiguous");
    }
}

// The driver may give a freed handle to the next block, so a freed block is forgotten.
static void forgetBlock(const NVOS00_PARAMETERS *pFree)
{
    if (pFree->status != NV_OK) {
        return;
    }

    pthread_mutex_lock(&lock);
    for (size_t i = 0; i < uBlockCount; i++) {
        if (blocks[i].hClient == pFree->hRoot && blocks[i].hMemory == pFree->hObjectOld) {
            blocks[i] = blocks[uBlockCount - 1];        // the last block takes its place
            uBlockCount--;
            break;
        }
    }
    pthread_mutex_unlock(&lock);
}

// open-gpu-kernel-modules/kernel-open/nvidia-uvm/uvm_ioctl.h:491 - base, length, offset, hClient and hMemory of the mapping
static void recordMapping(const UVM_MAP_EXTERNAL_ALLOCATION_PARAMS *pMap)
{
    if (pMap->rmStatus != NV_OK) {
        return;
    }

    mapping_t mapping = {
        .hClient = pMap->hClient,
        .hMemory = pMap->hMemory,
        .uBase   = pMap->base,
        .uLength = pMap->length,
        .uOffset = pMap->offset,
    };

    pthread_mutex_lock(&lock);
    if (uMappingCount < MAX_RECORDS) {
        mappings[uMappingCount] = mapping;
        uMappingCount++;
    } else {
        fprintf(stderr, "rmspy: more than %d mappings, this one is not kept\n", MAX_RECORDS);
    }
    pthread_mutex_unlock(&lock);

    if (getenv("RMSPY_LOG") != NULL) {
        fprintf(stderr, "[rmspy] block 0x%x, from its byte 0x%llx: mapped at virtual 0x%llx, %llu bytes\n",
                mapping.hMemory, mapping.uOffset, mapping.uBase, mapping.uLength);
    }
}

// open-gpu-kernel-modules/kernel-open/nvidia-uvm/uvm_va_range.c:682 - a UVM_FREE that succeeds takes away the whole range base .. base + length - 1
static void forgetMappings(const UVM_FREE_PARAMS *pFree)
{
    if (pFree->rmStatus != NV_OK) {
        return;
    }

    pthread_mutex_lock(&lock);
    size_t uKept = 0;
    for (size_t i = 0; i < uMappingCount; i++) {
        bool bFreed = mappings[i].uBase >= pFree->base && mappings[i].uBase - pFree->base < pFree->length;

        if (!bFreed) {
            mappings[uKept] = mappings[i];              // the others close the gap and stay in order
            uKept++;
        }
    }
    uMappingCount = uKept;
    pthread_mutex_unlock(&lock);
}

// open-gpu-kernel-modules/kernel-open/nvidia-uvm/uvm_ioctl.h:40 - a UVM request is a plain small number (33, 34), which could mean anything on another file
static bool isUvmDevice(int fd)
{
    char    link[64];
    char    target[64];
    ssize_t length;

    snprintf(link, sizeof(link), "/proc/self/fd/%d", fd);
    length = readlink(link, target, sizeof(target) - 1);
    if (length < 0) {
        return false;
    }
    target[length] = '\0';
    return strcmp(target, UVM_DEVICE_NODE) == 0;
}

// The program's ioctl() calls arrive here, because a preloaded library is searched first.
int ioctl(int fd, unsigned long request, ...)
{
    static int (*pRealIoctl)(int, unsigned long, void *);
    va_list      arguments;

    va_start(arguments, request);
    void *pArgument = va_arg(arguments, void *);
    va_end(arguments);

    if (pRealIoctl == NULL) {
        pRealIoctl = dlsym(RTLD_NEXT, "ioctl");         // the next ioctl in line: the C library's
    }

    int result = pRealIoctl(fd, request, pArgument);
    if (result != 0 || pArgument == NULL) {
        return result;
    }

    bool bRmRequest = (_IOC_TYPE(request) == NV_IOCTL_MAGIC);

    if (bRmRequest && _IOC_NR(request) == NV_ESC_RM_ALLOC) {
        recordBlock(_IOC_SIZE(request), pArgument);
    } else if (bRmRequest && _IOC_NR(request) == NV_ESC_RM_FREE) {
        forgetBlock(pArgument);
    } else if (request == UVM_MAP_EXTERNAL_ALLOCATION && isUvmDevice(fd)) {
        recordMapping(pArgument);
    } else if (request == UVM_FREE && isUvmDevice(fd)) {
        forgetMappings(pArgument);
    }
    return result;
}

// The newest mapping that holds the address.
// open-gpu-kernel-modules/kernel-open/nvidia-uvm/uvm.h:1872 - a new mapping takes the place of what it overlaps
static const mapping_t *findMapping(NvU64 uAddress)
{
    for (size_t i = uMappingCount; i > 0; i--) {
        const mapping_t *pMapping = &mappings[i - 1];

        if (uAddress >= pMapping->uBase && uAddress - pMapping->uBase < pMapping->uLength) {
            return pMapping;
        }
    }
    return NULL;
}

static const block_t *findBlock(NvHandle hClient, NvHandle hMemory)
{
    for (size_t i = uBlockCount; i > 0; i--) {
        const block_t *pBlock = &blocks[i - 1];

        if (pBlock->hClient == hClient && pBlock->hMemory == hMemory) {
            return pBlock;
        }
    }
    return NULL;
}

int rmspyGetPhysicalAddr(
    const void *pGpuAddress,        // in
    uint64_t   *pPhysicalAddress,   // out
    uint64_t   *pContiguousBytes    // out
)
{
    NvU64       uAddress = (NvU64)(uintptr_t)pGpuAddress;
    const char *pProblem = NULL;

    pthread_mutex_lock(&lock);

    const mapping_t *pMapping = findMapping(uAddress);
    const block_t   *pBlock   = NULL;

    if (pMapping != NULL) {
        pBlock = findBlock(pMapping->hClient, pMapping->hMemory);
    }

    if (pMapping == NULL) {
        pProblem = "is in no mapping that was made while the library was loaded";
    } else if (pBlock == NULL) {
        pProblem = "is not in video memory that was allocated while the library was loaded";
    } else if (!pBlock->bContiguous) {
        pProblem = "is in a block the driver did not allocate as one physical run";
    } else {
        NvU64 uOffsetInBlock = pMapping->uOffset + (uAddress - pMapping->uBase);

        *pPhysicalAddress = pBlock->uPhysicalAddress + uOffsetInBlock;
        *pContiguousBytes = pBlock->uSize - uOffsetInBlock;
    }

    pthread_mutex_unlock(&lock);

    if (pProblem != NULL) {
        fprintf(stderr, "rmspy: %p %s\n", pGpuAddress, pProblem);
        return -1;
    }
    return 0;
}
