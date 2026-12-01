/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2018-2022 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#include "gpu/hwpm/hwpm.h"
#include "gpu/mem_sys/mem_sys.h"
#include "fermi/fermi_bus.h"
#include "ctrl/ctrl90cc.h"
#include "lib/base_utils.h"

#if RMCFG_MODULE_ENABLED(GR)
#include "gpu/gr/graphics.h"
#endif // RMCFG_MODULE_ENABLED(GR)

#include "ampere/ga100/dev_graphics_nobundle.h"
#include "ampere/ga100/dev_perf.h"
#include "ampere/ga100/dev_perf_addendum.h"

/* ------------------------ Macros ----------------------------------------- */
#define NV_PERF_PMMSYS_OLD                0x00263FFF:0x00260000 /* RW--D */

static inline NV_STATUS _hwpmSetHighSpeedStreamingCredits_GA100(POBJGPU pGpu, POBJHWPM pHwpm, ProfilerBase *pProf, NvU32 offset, NvU32 numCredits);

/*!
 * @brief Get the Device base address for NV_PERF_PMMSYS
 *
 * @param[in]   pGpu          OBJGPU pointer
 * @param[in]   pHwpm         OBJHWPM pointer
 * @param[out]  pDeviceBase   device base
 *
 * @return      NV_ERR_INVALID_POINTER if pDeviceBase is NULL
 *              NV_OK otherwise
 */
NV_STATUS
hwpmGetDeviceBaseAddress_GA100
(
    POBJGPU     pGpu,
    POBJHWPM    pHwpm,
    NvU32      *pDeviceBase
)
{
    NvU32 netlist;

    NV_ASSERT_OR_RETURN((pDeviceBase != NULL), NV_ERR_INVALID_POINTER);
    if (GPU_CHECK_NETLIST_VERSION(HAL_IMPL_GA100, 15))
    {
        *pDeviceBase = DEVICE_BASE(NV_PERF_PMMSYS_OLD);
    }
    else
    {
        *pDeviceBase = DEVICE_BASE(NV_PERF_PMMSYS);
    }

    return NV_OK;
}

/*!
 * @brief Returns the base address of NV_PERF_PMMFBP_FBPGS_LTCS
 *
 * @param[in]   pGpu    OBJGPU pointer
 * @param[in]   pHwpm   OBJHWPM pointer
 *
 * @return NvU32     Address
 */
NvU32
hwpmGetPmmFbpgsLtcBase_GA100
(
    POBJGPU     pGpu,
    POBJHWPM    pHwpm
)
{
    return DRF_BASE(NV_PERF_PMMFBP_FBPGS_LTCS);
}

/**
 * For Mode B counter collection, there are two sets of registers:
 *     1. Raw counter registers
 *     2. Shadow registers
 * Once the counters are enabled after the counter configuration, the raw counter registers
 * start counting. Upon trigger, the counter value is copied from the raw registers to the
 * shadow registers. The user can then get the counter value by reading the shadow registers
 * After the value is copied from the raw registers to the shadowed ones, the raw counter
 * registers are zero'ed our and they again start counting if the counters are not disabled.
 */

/**
 * @brief Get the snapshot final-value register offsets for Mode B HWPM counter collection
 *
 * @param pHwpm         OBJHWPM pointer
 * @param pRegoffsets   Pointer to the array which will store the offsets
 *
 * @return The required size of the access map.
 */
NV_STATUS
hwpmGetShadowCounterRegOffsetsModeB_GA100
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvU32 *pRegOffsets
)
{
    NvU32 pmmSysBase = 0;

    if ((pRegOffsets == NULL) || (pHwpm == NULL))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    hwpmGetDeviceBaseAddress_HAL(pGpu, pHwpm, &pmmSysBase);
    pRegOffsets[NV90CC_CTRL_HWPM_COUNTER_ID_EVENTCNT]   = (NV_PERF_PMMSYS_EVENTCNT(0) - pmmSysBase);
    pRegOffsets[NV90CC_CTRL_HWPM_COUNTER_ID_TRIGGERCNT] = (NV_PERF_PMMSYS_TRIGGERCNT(0) - pmmSysBase);
    pRegOffsets[NV90CC_CTRL_HWPM_COUNTER_ID_THRESHCNT]  = (NV_PERF_PMMSYS_THRESHCNT(0) - pmmSysBase);
    pRegOffsets[NV90CC_CTRL_HWPM_COUNTER_ID_SAMPLECNT]  = (NV_PERF_PMMSYS_SAMPLECNT(0) - pmmSysBase);
    pRegOffsets[NV90CC_CTRL_HWPM_COUNTER_ID_ELAPSED]    = (NV_PERF_PMMSYS_ELAPSED(0) - pmmSysBase);

    return NV_OK;
}

/**
 * @brief Get the free running final value register offsets for Mode B HWPM counter collection
 *
 * @param pHwpm         OBJHWPM pointer
 * @param pRegoffsets   Pointer to the array which will store the offsets
 *
 * @return The required size of the access map.
 */
NV_STATUS
hwpmGetRawCounterRegOffsetsModeB_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NvU32 *pRegOffsets
)
{
    NvU32 pmmSysBase = 0;

    if ((pRegOffsets == NULL) || (pHwpm == NULL))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    hwpmGetDeviceBaseAddress_HAL(pGpu, pHwpm, &pmmSysBase);
    pRegOffsets[NV90CC_CTRL_HWPM_COUNTER_ID_EVENTCNT]   = (NV_PERF_PMMSYS_RAWCNT0(0) - pmmSysBase);
    pRegOffsets[NV90CC_CTRL_HWPM_COUNTER_ID_TRIGGERCNT] = (NV_PERF_PMMSYS_RAWCNT1(0) - pmmSysBase);
    pRegOffsets[NV90CC_CTRL_HWPM_COUNTER_ID_THRESHCNT]  = (NV_PERF_PMMSYS_RAWCNT2(0) - pmmSysBase);
    pRegOffsets[NV90CC_CTRL_HWPM_COUNTER_ID_SAMPLECNT]  = (NV_PERF_PMMSYS_RAWCNT3(0) - pmmSysBase);
    pRegOffsets[NV90CC_CTRL_HWPM_COUNTER_ID_ELAPSED]    = (NV_PERF_PMMSYS_CYCLECNT(0) - pmmSysBase);

    return NV_OK;
}

/**
 * @brief Get the STARTEXPERIMENT register offset for startexperiment trigger
 *
 * @param pHwpm         OBJHWPM pointer
 *
 * @return The required size of the access map.
 */
NvU32
hwpmGetStartExperimentDoItRegOffset_GA100
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm
)
{
    NvU32 pmmSysBase = 0;

    if (pHwpm == NULL)
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    hwpmGetDeviceBaseAddress_HAL(pGpu, pHwpm, &pmmSysBase);
    return (NV_PERF_PMMSYS_STARTEXPERIMENT(0) - pmmSysBase);
}

/**
 * @brief Get the RELEASESHADOWS register offset for startexperiment trigger
 *
 * @param pHwpm         OBJHWPM pointer
 *
 * @return The required size of the access map.
 */
NvU32
hwpmGetReleaseShadowsRegOffset_GA100
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm
)
{
    NvU32 pmmSysBase = 0;

    if (pHwpm == NULL)
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    hwpmGetDeviceBaseAddress_HAL(pGpu, pHwpm, &pmmSysBase);
    return (NV_PERF_PMMSYS_RELEASE(0) - pmmSysBase);
}

/**
 * @brief Check if address is a valid perfmon unicast offset.
 *
 * @param pGpu     OBJGPU pointer
 *
 * @param pHwpm    OBJHWPM pointer
 *
 * @param address  Address to evaluate
 *
 * @param isValidAddr  Is set to NV_TRUE if address is valid, NV_FALSE if not.
 *
 * @return NV_OK                   if no errors occurred during address search.
 *         NV_ERR_INVALID_STATE    if an internal RM error occurs.
 */
NV_STATUS
hwpmIsPerfmonUnicastAddr_GA100
(
    POBJGPU    pGpu,
    POBJHWPM   pHwpm,
    NvU32      address,
    NvBool     *isValidAddr
)
{
#if RMCFG_MODULE_ENABLED(GR)
    NvU32 baseAddress = 0;
    NvU32 numGpcs = 0;
    NvU32 numFbps = 0;
    NvU8 numSysPerfmons = 0;
    NvU8 numFbpPerfmons = 0;
    NvU8 numGpcPerfmons = 0;
    NvU32 chipletIdx = 0;
    NV_STATUS status = NV_OK;
    NvU32 pmmSysBase = 0;
    NvU32 pmmGpcBase = 0;

    MemorySystem *pMemorySystem = GPU_GET_MEMORY_SYSTEM(pGpu);
    Graphics *pGr  = GPU_GET_GR(pGpu);
    NvU32 chipletSysStride = grGetPmmsysPerChipletOffset_HAL(pGpu, pGr);
    NvU32 chipletFbpStride = grGetPmmfbpPerChipletOffset_HAL(pGpu, pGr);
    NvU32 chipletGpcStride = grGetPmmgpcPerChipletOffset_HAL(pGpu, pGr);

    *isValidAddr = NV_FALSE;
    numGpcs = grGetNumGPCs_HAL(pGpu, pGr);
    status = memsysGetFBPCount_HAL(pGpu, pMemorySystem, &numFbps);
    if (status != NV_OK)
    {
        return NV_ERR_INVALID_STATE;
    }

    hwpmGetDeviceBaseAddress_HAL(pGpu, pHwpm, &pmmSysBase);

    pmmGpcBase = hwpmGetPmmGpcBaseAddress_HAL(pGpu, pHwpm);
    NV_ASSERT_OR_RETURN(pmmGpcBase != 0, NV_ERR_NOT_SUPPORTED);

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        hwpmGetNumPerfmons_HAL(pGpu, pHwpm, &numSysPerfmons, &numFbpPerfmons, &numGpcPerfmons));

    address &= PMM_BASE_MASK;

    //  Is this a PMMGPC address?
    for (chipletIdx = 0; chipletIdx < numGpcs; chipletIdx++)
    {
        baseAddress = pmmGpcBase + (chipletIdx * chipletGpcStride);
        if (((address - baseAddress) / NV_PERF_PMMGPC_PERDOMAIN_OFFSET) < numGpcPerfmons)
        {
            *isValidAddr = NV_TRUE;
            return NV_OK;
        }
    }

    // Is this is a PMMFBP address?
    for (chipletIdx = 0; chipletIdx < numFbps; chipletIdx++)
    {
        baseAddress = DRF_BASE(NV_PERF_PMMFBP) + (chipletIdx * chipletFbpStride);
        if (((address - baseAddress) / NV_PERF_PMMFBP_PERDOMAIN_OFFSET) < numFbpPerfmons)
        {
            *isValidAddr = NV_TRUE;
            return NV_OK;
        }
    }

    // Maybe it's a PMMSYS register..?
    for (chipletIdx = 0; chipletIdx < 1; chipletIdx++)
    {
        baseAddress = pmmSysBase + (chipletIdx * chipletSysStride);
        if (((address - baseAddress) / NV_PERF_PMMSYS_PERDOMAIN_OFFSET) < numSysPerfmons)
        {
            *isValidAddr = NV_TRUE;
            return NV_OK;
        }
    }
#else
    *isValidAddr = NV_FALSE;
#endif // RMCFG_MODULE_ENABLED(GR)
    return NV_OK;
}

NV_STATUS
hwpmPmaStreamEnable_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf,
    NvBool bEnable,
    NvU32 pmaChIdx
)
{
    NV_STATUS status = NV_OK;
    NV2080_CTRL_GPU_REG_OP regOps[NV_HWPM_PMA_STREAM_ENABLE_REGOPS_COUNT] = {{0}};
    NvU32 val = 0;
    NvU32 i;

    if (bEnable)
    {
        val = DRF_DEF(_PERF, _PMASYS_CHANNEL_CONTROL_USER, _STREAM, _ENABLE);
    }
    else
    {
        val = DRF_DEF(_PERF, _PMASYS_CHANNEL_CONTROL_USER, _STREAM, _DISABLE);
    }

    i = 0;
    regOps[i].regOffset = NV_PERF_PMASYS_CHANNEL_CONTROL_USER(pmaChIdx);
    regOps[i].regOp = NV2080_CTRL_GPU_REG_OP_WRITE_32;
    regOps[i].regType = pProf->regOpType[HWPM_REGISTER_TYPE_HWPM_PMA_TRIGGER];
    regOps[i].regAndNMaskLo = DRF_SHIFTMASK(NV_PERF_PMASYS_CHANNEL_CONTROL_USER_STREAM);
    regOps[i].regValueLo = val;
    i++;
    NV_ASSERT(i == NV_HWPM_PMA_STREAM_ENABLE_REGOPS_COUNT);

    status = profilerBaseExecRegopsInternal(pProf, pGpu, pHwpm, regOps, i);
    if (status != NV_OK)
    {
        return status;
    }
    return status;
}

NV_STATUS
hwpmPmaStreamBindRecordBuffer_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf,
    NvU64 vaddr,
    NvU32 size,
    NvU32 pmaChIdx
)
{
    NV_STATUS status = NV_OK;
    NV2080_CTRL_GPU_REG_OP regOps[NV_HWPM_BIND_RECORD_BUFFER_REGOPS_COUNT] = {{0}};
    NvU32 loVirtAddr;
    NvU32 hiVirtAddr;
    NvU32 outsize;
    NvU32 i;

    loVirtAddr = NvU64_LO32(vaddr);
    hiVirtAddr = NvU64_HI32(vaddr);

    outsize = size >> DRF_SHIFT(NV_PERF_PMASYS_CHANNEL_OUTSIZE_NUMBYTES);
    loVirtAddr = loVirtAddr >> DRF_SHIFT(NV_PERF_PMASYS_CHANNEL_OUTBASE_PTR);
    hiVirtAddr = hiVirtAddr >> DRF_SHIFT(NV_PERF_PMASYS_CHANNEL_OUTBASEUPPER_PTR);

    i = 0;
    regOps[i].regOffset = NV_PERF_PMASYS_CHANNEL_OUTBASE(pmaChIdx);
    regOps[i].regOp = NV2080_CTRL_GPU_REG_OP_WRITE_32;
    regOps[i].regType = pProf->regOpType[HWPM_REGISTER_TYPE_HWPM_PMA_CHANNEL];
    regOps[i].regAndNMaskLo = ~0;
    regOps[i].regValueLo = DRF_NUM( _PERF, _PMASYS_CHANNEL_OUTBASE, _PTR, loVirtAddr);
    i++;

    regOps[i].regOffset = NV_PERF_PMASYS_CHANNEL_OUTBASEUPPER(pmaChIdx);
    regOps[i].regOp = NV2080_CTRL_GPU_REG_OP_WRITE_32;
    regOps[i].regType = pProf->regOpType[HWPM_REGISTER_TYPE_HWPM_PMA_CHANNEL];
    regOps[i].regAndNMaskLo = ~0;
    regOps[i].regValueLo = DRF_NUM( _PERF, _PMASYS_CHANNEL_OUTBASEUPPER, _PTR, hiVirtAddr);
    i++;

    regOps[i].regOffset = NV_PERF_PMASYS_CHANNEL_OUTSIZE(pmaChIdx);
    regOps[i].regOp = NV2080_CTRL_GPU_REG_OP_WRITE_32;
    regOps[i].regType = pProf->regOpType[HWPM_REGISTER_TYPE_HWPM_PMA_CHANNEL];
    regOps[i].regAndNMaskLo = ~0;
    regOps[i].regValueLo = DRF_NUM( _PERF, _PMASYS_CHANNEL_OUTSIZE, _NUMBYTES, outsize);
    i++;
    NV_ASSERT(i == NV_HWPM_BIND_RECORD_BUFFER_REGOPS_COUNT);

    status = profilerBaseExecRegopsInternal(pProf, pGpu, pHwpm, regOps, i);
    if (status != NV_OK)
    {
        return status;
    }
    return status;
}

NV_STATUS
hwpmPmaStreamBindMemBytesBuffer_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf,
    NvU64 vaddr,
    NvU32 pmaChIdx
)
{
    NV_STATUS status = NV_OK;
    NV2080_CTRL_GPU_REG_OP regOps[NV_HWPM_BIND_MEM_BYTES_BUFFER_REGOPS_COUNT] = {{0}};
    NvU32 loVirtAddr;
    NvU32 i;

    loVirtAddr = NvU64_LO32(vaddr);
    loVirtAddr = loVirtAddr >> DRF_SHIFT(NV_PERF_PMASYS_CHANNEL_MEM_BYTES_ADDR_PTR);

    i = 0;
    regOps[i].regOffset = NV_PERF_PMASYS_CHANNEL_MEM_BYTES_ADDR(pmaChIdx);
    regOps[i].regOp = NV2080_CTRL_GPU_REG_OP_WRITE_32;
    regOps[i].regType = pProf->regOpType[HWPM_REGISTER_TYPE_HWPM_PMA_CHANNEL];
    regOps[i].regAndNMaskLo = ~0;
    regOps[i].regValueLo = DRF_NUM(_PERF, _PMASYS_CHANNEL_MEM_BYTES_ADDR, _PTR, loVirtAddr);
    i++;
    NV_ASSERT(i == NV_HWPM_BIND_MEM_BYTES_BUFFER_REGOPS_COUNT);

    status = profilerBaseExecRegopsInternal(pProf, pGpu, pHwpm, regOps, i);
    if (status != NV_OK)
    {
        return status;
    }
    return status;
}

NV_STATUS
hwpmPmaStreamTriggerMemBytesStreaming_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf,
    NvU32 pmaChIdx
)
{
    NvU32 pmaControl = 0;

    pmaControl = GPU_REG_RD32(pGpu, NV_PERF_PMASYS_CHANNEL_CONTROL_USER(pmaChIdx));
    pmaControl = FLD_SET_DRF(_PERF, _PMASYS_CHANNEL_CONTROL_USER, _UPDATE_BYTES, _DOIT, pmaControl);

    NV_PRINTF(LEVEL_INFO, "(pmaControl: 0x%08x)\n", pmaControl);

    GPU_REG_WR32_UC(pGpu, NV_PERF_PMASYS_CHANNEL_CONTROL_USER(pmaChIdx), pmaControl);

    return NV_OK;
}

NV_STATUS
hwpmPmaStreamGetMemBytes_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf,
    NvU32 pmaChIdx,
    NvU32 *pMemBytes
)
{
    NV_STATUS status = NV_OK;
    NV2080_CTRL_GPU_REG_OP regOps[NV_HWPM_GET_MEM_BYTES_REGOPS_COUNT] = {{0}};
    NvU32 i;

    i = 0;
    regOps[i].regOffset = NV_PERF_PMASYS_CHANNEL_MEM_BYTES(pmaChIdx);
    regOps[i].regOp = NV2080_CTRL_GPU_REG_OP_READ_32;
    regOps[i].regType = pProf->regOpType[HWPM_REGISTER_TYPE_HWPM_PMA_CHANNEL];
    regOps[i].regAndNMaskLo = ~0;
    regOps[i].regValueLo = 0;
    i++;
    NV_ASSERT(i == NV_HWPM_GET_MEM_BYTES_REGOPS_COUNT);

    status = profilerBaseExecRegopsInternal(pProf, pGpu, pHwpm, regOps, i);
    if (status != NV_OK)
    {
        return status;
    }
    *pMemBytes = regOps[0].regValueLo;

    return status;
}

NV_STATUS
hwpmPmaStreamSetMemBytes_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf,
    NvU32 memBytes,
    NvU32 pmaChIdx
)
{
    NV_STATUS status = NV_OK;
    NV2080_CTRL_GPU_REG_OP regOps[NV_HWPM_SET_MEM_BYTES_REGOPS_COUNT] = {{0}};
    NvU32 i;

    i = 0;
    regOps[i].regOffset = NV_PERF_PMASYS_CHANNEL_MEM_BYTES(pmaChIdx);
    regOps[i].regOp = NV2080_CTRL_GPU_REG_OP_WRITE_32;
    regOps[i].regType = pProf->regOpType[HWPM_REGISTER_TYPE_HWPM_PMA_CHANNEL];
    regOps[i].regAndNMaskLo = ~0;
    regOps[i].regValueLo = memBytes;
    i++;
    NV_ASSERT(i == NV_HWPM_SET_MEM_BYTES_REGOPS_COUNT);

    status = profilerBaseExecRegopsInternal(pProf, pGpu, pHwpm, regOps, i);
    if (status != NV_OK)
    {
        return status;
    }

    return status;
}

NV_STATUS
hwpmPmaStreamMemBump_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NvU32 bytesConsumed,
    NvU32 pmaChIdx
)
{
    GPU_REG_WR32_UC(pGpu, NV_PERF_PMASYS_CHANNEL_MEM_BUMP(pmaChIdx), bytesConsumed);
    return NV_OK;
}

NV_STATUS
hwpmPmaStreamGetMemHead_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf,
    NvU32 pmaChIdx,
    NvU32 *pMemHead
)
{
    NV_STATUS status = NV_OK;
    NV2080_CTRL_GPU_REG_OP regOps[NV_HWPM_GET_MEM_HEAD_REGOPS_COUNT] = {{0}};
    NvU32 i;

    i = 0;
    regOps[i].regOffset = NV_PERF_PMASYS_CHANNEL_MEM_HEAD(pmaChIdx);
    regOps[i].regOp = NV2080_CTRL_GPU_REG_OP_READ_32;
    regOps[i].regType = pProf->regOpType[HWPM_REGISTER_TYPE_HWPM_PMA_CHANNEL];
    regOps[i].regAndNMaskLo = ~0;
    regOps[i].regValueLo = 0;
    i++;
    NV_ASSERT(i == NV_HWPM_GET_MEM_HEAD_REGOPS_COUNT);

    status = profilerBaseExecRegopsInternal(pProf, pGpu, pHwpm, regOps, i);
    if (status != NV_OK)
    {
        return status;
    }
    *pMemHead = regOps[0].regValueLo;

    return status;
}

static NvBool
_hwpmIsPmaIdle
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvU32    offset
)
{
    NvU32 val = GPU_REG_RD32(pGpu, offset);

    return (FLD_TEST_DRF(_PERF, _PMASYS, _ENGINESTATUS_RBUFEMPTY, _EMPTY, val) &&
            FLD_TEST_DRF(_PERF, _PMMSYS, _ENGINESTATUS_STATUS, _EMPTY, val));
}

static NV_STATUS
_hwpmPollForIdle
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvU32    offset,
    NvU32    waitTimeUs,
    NvBool (*_isUnitIdle)(POBJGPU, POBJHWPM, NvU32)
)
{
    NvU8 status = NV_OK;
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

/**
 * @brief Waits for PMA to be idle.
 *
 */
NV_STATUS
hwpmWaitForIdlePma_GA100
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvU32    pmaChIdx
)
{
    NV_STATUS status = NV_OK;
    status = _hwpmPollForIdle(pGpu, pHwpm, NV_PERF_PMASYS_ENGINESTATUS, 1000, _hwpmIsPmaIdle);
    if (status != NV_OK)
        goto hwpmWaitForIdlePma_EXIT;

hwpmWaitForIdlePma_EXIT:
    return status;
}


/**
 * @brief Gets the number of perfmons in SYS, FBP, and GPC chiplets.
 *
 */
NV_STATUS
hwpmGetNumPerfmons_GA100
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvU8 *pNumSysPerfmons,
    NvU8 *pNumFbpPerfmons,
    NvU8 *pNumGpcPerfmons
)
{
    if (pNumSysPerfmons != NULL)
    {
        *pNumSysPerfmons = NV_PERF_PMMSYS_CONTROL__SIZE_1;
    }
    if (pNumFbpPerfmons != NULL)
    {
        *pNumFbpPerfmons = NV_PERF_PMMFBP_CONTROL__SIZE_1;
    }
    if (pNumGpcPerfmons != NULL)
    {
        *pNumGpcPerfmons = NV_PERF_PMMGPC_CONTROL__SIZE_1;
    }

    return NV_OK;
}


static const NvU32 _hwpmSysPerfmonRegisters[] =
{
    NV_PERF_PMMSYS_SYS0_FT0_INPUTSEL(0),
    NV_PERF_PMMSYS_SYS0_FT1_INPUTSEL(0),
    NV_PERF_PMMSYS_SYS0_FT2_INPUTSEL(0),
    NV_PERF_PMMSYS_SYS0_FT3_INPUTSEL(0),
    NV_PERF_PMMSYS_SYS0_FT4_INPUTSEL(0),
    NV_PERF_PMMSYS_SYS0_FT5_INPUTSEL(0),
    NV_PERF_PMMSYS_SYS0_CNTR0_INC(0),
    NV_PERF_PMMSYS_SYS0_CNTR1_INC(0),
    NV_PERF_PMMSYS_SYS0_CNTR2_INC(0),
    NV_PERF_PMMSYS_SYS0_CNTR3_INC(0),
    NV_PERF_PMMSYS_SYS0_CNTR4_INC(0),
    NV_PERF_PMMSYS_SYS0_CNTR5_INC(0),
    NV_PERF_PMMSYS_SYS0_TRIG0_SEL(0),
    NV_PERF_PMMSYS_SYS0_TRIG0_OP(0),
    NV_PERF_PMMSYS_SYS0_TRIG1_SEL(0),
    NV_PERF_PMMSYS_SYS0_TRIG1_OP(0),
    NV_PERF_PMMSYS_SYS0_EVENT_SEL(0),
    NV_PERF_PMMSYS_SYS0_EVENT_OP(0),
    NV_PERF_PMMSYS_SYS0_SAMPLE_SEL(0),
    NV_PERF_PMMSYS_SYS0_SAMPLE_OP(0),
    NV_PERF_PMMSYS_SYS0_SETFLAG_OP(0),
    NV_PERF_PMMSYS_SYS0_CLRFLAG_OP(0),
    NV_PERF_PMMSYS_SYS0_SELECTMUX(0),
    NV_PERF_PMMSYS_SYS0_ENGINE_SEL(0),
    NV_PERF_PMMSYS_SYS0_ELAPSED(0),
    NV_PERF_PMMSYS_SYS0_MODEC5CNT(0),
    NV_PERF_PMMSYS_SYS0_CYCLECNT(0),
    NV_PERF_PMMSYS_SYS0_MODEC6CNT(0),
    NV_PERF_PMMSYS_SYS0_EVENTCNT(0),
    NV_PERF_PMMSYS_SYS0_DFD_CNT_UPPER(0),
    NV_PERF_PMMSYS_SYS0_THRESHCNT(0),
    NV_PERF_PMMSYS_SYS0_TRIGGERCNT(0),
    NV_PERF_PMMSYS_SYS0_SAMPLECNT(0),
    NV_PERF_PMMSYS_SYS0_OUTSTART(0),
    NV_PERF_PMMSYS_SYS0_THRESHOLD(0),
    NV_PERF_PMMSYS_SYS0_CONTROL(0),
    NV_PERF_PMMSYS_SYS0_RELEASE(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT0(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT1(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT2(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT3(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT4(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT5(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT6(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT7(0),
    NV_PERF_PMMSYS_SYS0_RAWSMPLCNT(0),
    NV_PERF_PMMSYS_SYS0_ENGINESTATUS(0),
    NV_PERF_PMMSYS_SYS0_WBSKEW0(0),
    NV_PERF_PMMSYS_SYS0_WBSKEW1(0),
    NV_PERF_PMMSYS_SYS0_WBSKEW2(0),
    NV_PERF_PMMSYS_SYS0_WBSKEW_CHAIN0(0),
    NV_PERF_PMMSYS_SYS0_WBSKEW_CHAIN1(0),
    NV_PERF_PMMSYS_SYS0_STARTEXPERIMENT(0),
    NV_PERF_PMMSYS_SYS0_CTXSW0(0),
    NV_PERF_PMMSYS_SYS0_CTXSW1(0),
    NV_PERF_PMMSYS_SYS0_WATCHBUSDEBUG(0),
    NV_PERF_PMMSYS_SYS0_DEBUG(0),
    NV_PERF_PMMSYS_SYS0_DAISY_DISABLE(0),
    NV_PERF_PMMSYS_SYS0_CRC(0),
    NV_PERF_PMMSYS_SYS0_CONTROLB(0),
    NV_PERF_PMMSYS_SYS0_ISDCTRL(0),
    NV_PERF_PMMSYS_SYS0_CONTROLC(0),
    NV_PERF_PMMSYS_SYS0_PERFMONID(0),
    NV_PERF_PMMSYS_SYS0_CTXSW2(0),
    NV_PERF_PMMSYS_SYS0_CTXSW3(0),
    NV_PERF_PMMSYS_SYS0_CTXSW4(0),
    NV_PERF_PMMSYS_SYS0_TOTAL_TRIG_RCV(0),
    NV_PERF_PMMSYS_SYS0_FLAG_BIT_TIMER(0),
    NV_PERF_PMMSYS_SYS0_CLAMP_CYA_CONTROL(0),
};

static const NvU32 _hwpmGpcPerfmonRegisters[] =
{
    NV_PERF_PMMGPC_GPCS_FT0_INPUTSEL(0),
    NV_PERF_PMMGPC_GPCS_FT1_INPUTSEL(0),
    NV_PERF_PMMGPC_GPCS_FT2_INPUTSEL(0),
    NV_PERF_PMMGPC_GPCS_FT3_INPUTSEL(0),
    NV_PERF_PMMGPC_GPCS_FT4_INPUTSEL(0),
    NV_PERF_PMMGPC_GPCS_FT5_INPUTSEL(0),
    NV_PERF_PMMGPC_GPCS_CNTR0_INC(0),
    NV_PERF_PMMGPC_GPCS_CNTR1_INC(0),
    NV_PERF_PMMGPC_GPCS_CNTR2_INC(0),
    NV_PERF_PMMGPC_GPCS_CNTR3_INC(0),
    NV_PERF_PMMGPC_GPCS_CNTR4_INC(0),
    NV_PERF_PMMGPC_GPCS_CNTR5_INC(0),
    NV_PERF_PMMGPC_GPCS_TRIG0_SEL(0),
    NV_PERF_PMMGPC_GPCS_TRIG0_OP(0),
    NV_PERF_PMMGPC_GPCS_TRIG1_SEL(0),
    NV_PERF_PMMGPC_GPCS_TRIG1_OP(0),
    NV_PERF_PMMGPC_GPCS_EVENT_SEL(0),
    NV_PERF_PMMGPC_GPCS_EVENT_OP(0),
    NV_PERF_PMMGPC_GPCS_SAMPLE_SEL(0),
    NV_PERF_PMMGPC_GPCS_SAMPLE_OP(0),
    NV_PERF_PMMGPC_GPCS_SETFLAG_OP(0),
    NV_PERF_PMMGPC_GPCS_CLRFLAG_OP(0),
    NV_PERF_PMMGPC_GPCS_SELECTMUX(0),
    NV_PERF_PMMGPC_GPCS_ENGINE_SEL(0),
    NV_PERF_PMMGPC_GPCS_ELAPSED(0),
    NV_PERF_PMMGPC_GPCS_MODEC5CNT(0),
    NV_PERF_PMMGPC_GPCS_CYCLECNT(0),
    NV_PERF_PMMGPC_GPCS_MODEC6CNT(0),
    NV_PERF_PMMGPC_GPCS_EVENTCNT(0),
    NV_PERF_PMMGPC_GPCS_DFD_CNT_UPPER(0),
    NV_PERF_PMMGPC_GPCS_THRESHCNT(0),
    NV_PERF_PMMGPC_GPCS_TRIGGERCNT(0),
    NV_PERF_PMMGPC_GPCS_SAMPLECNT(0),
    NV_PERF_PMMGPC_GPCS_OUTSTART(0),
    NV_PERF_PMMGPC_GPCS_THRESHOLD(0),
    NV_PERF_PMMGPC_GPCS_CONTROL(0),
    NV_PERF_PMMGPC_GPCS_RELEASE(0),
    NV_PERF_PMMGPC_GPCS_RAWCNT0(0),
    NV_PERF_PMMGPC_GPCS_RAWCNT1(0),
    NV_PERF_PMMGPC_GPCS_RAWCNT2(0),
    NV_PERF_PMMGPC_GPCS_RAWCNT3(0),
    NV_PERF_PMMGPC_GPCS_RAWCNT4(0),
    NV_PERF_PMMGPC_GPCS_RAWCNT5(0),
    NV_PERF_PMMGPC_GPCS_RAWCNT6(0),
    NV_PERF_PMMGPC_GPCS_RAWCNT7(0),
    NV_PERF_PMMGPC_GPCS_RAWSMPLCNT(0),
    NV_PERF_PMMGPC_GPCS_ENGINESTATUS(0),
    NV_PERF_PMMGPC_GPCS_WBSKEW0(0),
    NV_PERF_PMMGPC_GPCS_WBSKEW1(0),
    NV_PERF_PMMGPC_GPCS_WBSKEW2(0),
    NV_PERF_PMMGPC_GPCS_WBSKEW_CHAIN0(0),
    NV_PERF_PMMGPC_GPCS_WBSKEW_CHAIN1(0),
    NV_PERF_PMMGPC_GPCS_STARTEXPERIMENT(0),
    NV_PERF_PMMGPC_GPCS_CTXSW0(0),
    NV_PERF_PMMGPC_GPCS_CTXSW1(0),
    NV_PERF_PMMGPC_GPCS_WATCHBUSDEBUG(0),
    NV_PERF_PMMGPC_GPCS_DEBUG(0),
    NV_PERF_PMMGPC_GPCS_DAISY_DISABLE(0),
    NV_PERF_PMMGPC_GPCS_CRC(0),
    NV_PERF_PMMGPC_GPCS_CONTROLB(0),
    NV_PERF_PMMGPC_GPCS_ISDCTRL(0),
    NV_PERF_PMMGPC_GPCS_CONTROLC(0),
    NV_PERF_PMMGPC_GPCS_PERFMONID(0),
    NV_PERF_PMMGPC_GPCS_CTXSW2(0),
    NV_PERF_PMMGPC_GPCS_CTXSW3(0),
    NV_PERF_PMMGPC_GPCS_CTXSW4(0),
    NV_PERF_PMMGPC_GPCS_TOTAL_TRIG_RCV(0),
    NV_PERF_PMMGPC_GPCS_FLAG_BIT_TIMER(0),
    NV_PERF_PMMGPC_GPCS_CLAMP_CYA_CONTROL(0),
};

static const NvU32 _hwpmFbpPerfmonRegisters[] =
{
    NV_PERF_PMMFBP_FBPS_FT0_INPUTSEL(0),
    NV_PERF_PMMFBP_FBPS_FT1_INPUTSEL(0),
    NV_PERF_PMMFBP_FBPS_FT2_INPUTSEL(0),
    NV_PERF_PMMFBP_FBPS_FT3_INPUTSEL(0),
    NV_PERF_PMMFBP_FBPS_FT4_INPUTSEL(0),
    NV_PERF_PMMFBP_FBPS_FT5_INPUTSEL(0),
    NV_PERF_PMMFBP_FBPS_CNTR0_INC(0),
    NV_PERF_PMMFBP_FBPS_CNTR1_INC(0),
    NV_PERF_PMMFBP_FBPS_CNTR2_INC(0),
    NV_PERF_PMMFBP_FBPS_CNTR3_INC(0),
    NV_PERF_PMMFBP_FBPS_CNTR4_INC(0),
    NV_PERF_PMMFBP_FBPS_CNTR5_INC(0),
    NV_PERF_PMMFBP_FBPS_TRIG0_SEL(0),
    NV_PERF_PMMFBP_FBPS_TRIG0_OP(0),
    NV_PERF_PMMFBP_FBPS_TRIG1_SEL(0),
    NV_PERF_PMMFBP_FBPS_TRIG1_OP(0),
    NV_PERF_PMMFBP_FBPS_EVENT_SEL(0),
    NV_PERF_PMMFBP_FBPS_EVENT_OP(0),
    NV_PERF_PMMFBP_FBPS_SAMPLE_SEL(0),
    NV_PERF_PMMFBP_FBPS_SAMPLE_OP(0),
    NV_PERF_PMMFBP_FBPS_SETFLAG_OP(0),
    NV_PERF_PMMFBP_FBPS_CLRFLAG_OP(0),
    NV_PERF_PMMFBP_FBPS_SELECTMUX(0),
    NV_PERF_PMMFBP_FBPS_ENGINE_SEL(0),
    NV_PERF_PMMFBP_FBPS_ELAPSED(0),
    NV_PERF_PMMFBP_FBPS_MODEC5CNT(0),
    NV_PERF_PMMFBP_FBPS_CYCLECNT(0),
    NV_PERF_PMMFBP_FBPS_MODEC6CNT(0),
    NV_PERF_PMMFBP_FBPS_EVENTCNT(0),
    NV_PERF_PMMFBP_FBPS_DFD_CNT_UPPER(0),
    NV_PERF_PMMFBP_FBPS_THRESHCNT(0),
    NV_PERF_PMMFBP_FBPS_TRIGGERCNT(0),
    NV_PERF_PMMFBP_FBPS_SAMPLECNT(0),
    NV_PERF_PMMFBP_FBPS_OUTSTART(0),
    NV_PERF_PMMFBP_FBPS_THRESHOLD(0),
    NV_PERF_PMMFBP_FBPS_CONTROL(0),
    NV_PERF_PMMFBP_FBPS_RELEASE(0),
    NV_PERF_PMMFBP_FBPS_RAWCNT0(0),
    NV_PERF_PMMFBP_FBPS_RAWCNT1(0),
    NV_PERF_PMMFBP_FBPS_RAWCNT2(0),
    NV_PERF_PMMFBP_FBPS_RAWCNT3(0),
    NV_PERF_PMMFBP_FBPS_RAWCNT4(0),
    NV_PERF_PMMFBP_FBPS_RAWCNT5(0),
    NV_PERF_PMMFBP_FBPS_RAWCNT6(0),
    NV_PERF_PMMFBP_FBPS_RAWCNT7(0),
    NV_PERF_PMMFBP_FBPS_RAWSMPLCNT(0),
    NV_PERF_PMMFBP_FBPS_ENGINESTATUS(0),
    NV_PERF_PMMFBP_FBPS_WBSKEW0(0),
    NV_PERF_PMMFBP_FBPS_WBSKEW1(0),
    NV_PERF_PMMFBP_FBPS_WBSKEW2(0),
    NV_PERF_PMMFBP_FBPS_WBSKEW_CHAIN0(0),
    NV_PERF_PMMFBP_FBPS_WBSKEW_CHAIN1(0),
    NV_PERF_PMMFBP_FBPS_STARTEXPERIMENT(0),
    NV_PERF_PMMFBP_FBPS_CTXSW0(0),
    NV_PERF_PMMFBP_FBPS_CTXSW1(0),
    NV_PERF_PMMFBP_FBPS_WATCHBUSDEBUG(0),
    NV_PERF_PMMFBP_FBPS_DEBUG(0),
    NV_PERF_PMMFBP_FBPS_DAISY_DISABLE(0),
    NV_PERF_PMMFBP_FBPS_CRC(0),
    NV_PERF_PMMFBP_FBPS_CONTROLB(0),
    NV_PERF_PMMFBP_FBPS_ISDCTRL(0),
    NV_PERF_PMMFBP_FBPS_CONTROLC(0),
    NV_PERF_PMMFBP_FBPS_PERFMONID(0),
    NV_PERF_PMMFBP_FBPS_CTXSW2(0),
    NV_PERF_PMMFBP_FBPS_CTXSW3(0),
    NV_PERF_PMMFBP_FBPS_CTXSW4(0),
    NV_PERF_PMMFBP_FBPS_TOTAL_TRIG_RCV(0),
    NV_PERF_PMMFBP_FBPS_FLAG_BIT_TIMER(0),
    NV_PERF_PMMFBP_FBPS_CLAMP_CYA_CONTROL(0),
};

/**
 * @brief Initializes all the registers of entire perfmon system.
 *
 */
NV_STATUS
hwpmInitPmmRegisters_GA100
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf
)
{
    NvU32 chipletSysStride;
    NvU32 chipletFbpStride;
    NvU32 chipletGpcStride;
    NvU8 numSysPerfmons = 0;
    NvU8 numFbpPerfmons = 0;
    NvU8 numGpcPerfmons = 0;
    NvU32 val = 0;
    NvU32 i = 0;

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        hwpmGetPmmChipletStrides_HAL(pGpu, pHwpm, &chipletSysStride, &chipletFbpStride, &chipletGpcStride));

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        hwpmGetNumPerfmons_HAL(pGpu, pHwpm, &numSysPerfmons, &numFbpPerfmons, &numGpcPerfmons));

    for (i = 0; i < NV_ARRAY_ELEMENTS(_hwpmSysPerfmonRegisters); i++)
    {
        hwpmSetPmmRegister_HAL(pGpu, pHwpm, _hwpmSysPerfmonRegisters[i], 0, 1, chipletSysStride, numSysPerfmons);
    }
    for (i = 0; i < NV_ARRAY_ELEMENTS(_hwpmFbpPerfmonRegisters); i++)
    {
        hwpmSetPmmRegister_HAL(pGpu, pHwpm, _hwpmFbpPerfmonRegisters[i], 0, 1, chipletFbpStride, numFbpPerfmons);
    }
    for (i = 0; i < NV_ARRAY_ELEMENTS(_hwpmGpcPerfmonRegisters); i++)
    {
        hwpmSetPmmRegister_HAL(pGpu, pHwpm, _hwpmGpcPerfmonRegisters[i], 0, 1, chipletGpcStride, numGpcPerfmons);
    }

    // skip membar needs to be disabled for pcie reordering
    val = GPU_REG_RD32(pGpu, NV_PERF_PMASYS_CHANNEL_CONFIG_SECURE(0));
    val = FLD_SET_DRF(_PERF, _PMASYS_CHANNEL_CONFIG_SECURE, _MBU_CYA_SMB, _DISABLE, val);
    GPU_REG_WR32_UC(pGpu, NV_PERF_PMASYS_CHANNEL_CONFIG_SECURE(0), val);

    // Make sure all the writes to all the chiplets are finished.
    gpuIssuePriFence_HAL(pGpu, GPU_PRI_FENCE_TARGET_ALL);

    return NV_OK;
}

/**
 * @brief Disables all perfmons.
 *
 */
NV_STATUS
hwpmDisableAllPerfmons_GA100
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf
)
{
    NvU32 chipletSysStride;
    NvU32 chipletFbpStride;
    NvU32 chipletGpcStride;
    NvU8 numSysPerfmons = 0;
    NvU8 numFbpPerfmons = 0;
    NvU8 numGpcPerfmons = 0;

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        hwpmGetPmmChipletStrides_HAL(pGpu, pHwpm, &chipletSysStride, &chipletFbpStride, &chipletGpcStride));

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        hwpmGetNumPerfmons_HAL(pGpu, pHwpm, &numSysPerfmons, &numFbpPerfmons, &numGpcPerfmons));

    hwpmSetPmmRegister_HAL(pGpu, pHwpm, NV_PERF_PMMSYS_CONTROL(0), 0, 1, chipletSysStride, numSysPerfmons);
    hwpmSetPmmRegister_HAL(pGpu, pHwpm, NV_PERF_PMMFBP_FBPS_CONTROL(0), 0, 1, chipletFbpStride, numFbpPerfmons);
    hwpmSetPmmRegister_HAL(pGpu, pHwpm, NV_PERF_PMMGPC_GPCS_CONTROL(0), 0, 1, chipletGpcStride, numGpcPerfmons);

    // Make sure all the writes to all the chiplets are finished.
    gpuIssuePriFence_HAL(pGpu, GPU_PRI_FENCE_TARGET_ALL);

    return NV_OK;
}

/**
 * @brief Disables PMA legacy mode.
 *
 */
NV_STATUS
hwpmDisablePmaLegacyMode_GA100
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvBool bDisable
)
{
    if (bDisable)
        GPU_REG_WR32_UC(pGpu, NV_PERF_PMASYS_CONTROLREG, NV_PERF_PMASYS_CONTROLREG_LEGACY_MODE_DISABLE);
    else
        GPU_REG_WR32_UC(pGpu, NV_PERF_PMASYS_CONTROLREG, NV_PERF_PMASYS_CONTROLREG_LEGACY_MODE_ENABLE);

    return NV_OK;
}

/*!
 * @brief Checks if the required register offset is syspipe perfmux in PGRAPH range.
 */
NvBool
hwpmIsRegOffsetSysPipePerfmux_GA100
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvU32 regOffset
)
{
    NvBool bSyspipePmOffset;

    // Check if required offset falls within PGRAPH range
    if (regOffset < DRF_BASE(NV_PGRAPH) || regOffset > DRF_EXTENT(NV_PGRAPH))
        return NV_FALSE;

    bSyspipePmOffset = NV_FALSE;
    switch(regOffset)
    {
        case NV_PGRAPH_PRI_CWD_PM:
        case NV_PGRAPH_PRI_SKED_PM:
        case NV_PGRAPH_PRI_FE_PERFMON:
        case NV_PGRAPH_PRI_FE_PERFMON_SYS2A:
        case NV_PGRAPH_PRI_FE_PERFMON_SYS2B:
        {
            bSyspipePmOffset = NV_TRUE;
            break;
        }
        default:
        {
            bSyspipePmOffset = NV_FALSE;
            break;
        }
    }

    return bSyspipePmOffset;
}

NV_STATUS
hwpmGetPmmChipletStrides_GA100
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvU32 *pSysChipletStride,
    NvU32 *pFbpChipletStride,
    NvU32 *pGpcChipletStride
)
{

    if (pSysChipletStride != NULL)
    {
        *pSysChipletStride = DRF_SIZE(NV_PERF_PMMSYS);
    }

    if (pFbpChipletStride != NULL)
    {
        *pFbpChipletStride = DRF_SIZE(NV_PERF_PMMFBP);
    }

    if (pGpcChipletStride != NULL)
    {
        *pGpcChipletStride = DRF_SIZE(NV_PERF_PMMGPC);
    }

    return NV_OK;
}

NV_STATUS
hwpmGetPmmRouterStride_GA100
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvU32 *pSysRouterStride,
    NvU32 *pFbpRouterStride,
    NvU32 *pGpcRouterStride
)
{
    if (pSysRouterStride != NULL)
    {
        *pSysRouterStride = DRF_SIZE(NV_PERF_PMMSYSROUTER);
    }

    if (pFbpRouterStride != NULL)
    {
        *pFbpRouterStride = DRF_SIZE(NV_PERF_PMMFBPROUTER);
    }

    if (pGpcRouterStride != NULL)
    {
        *pGpcRouterStride = DRF_SIZE(NV_PERF_PMMGPCROUTER);
    }

    return NV_OK;
}

NV_STATUS
hwpmGetPmmRouterBaseAddress_GA100
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvU32 *pSysRouterBase,
    NvU32 *pFbpRouterBase,
    NvU32 *pGpcRouterBase
)
{
    if (pSysRouterBase != NULL)
    {
        *pSysRouterBase = DRF_BASE(NV_PERF_PMMSYSROUTER);
    }

    if (pFbpRouterBase != NULL)
    {
        *pFbpRouterBase = DRF_BASE(NV_PERF_PMMFBPROUTER);
    }

    if (pGpcRouterBase != NULL)
    {
        *pGpcRouterBase = DRF_BASE(NV_PERF_PMMGPCROUTER);
    }

    return NV_OK;
}

NV_STATUS
hwpmGetPmmChipletBaseAddress_GA100
(
    POBJGPU  pGpu,
    POBJHWPM pHwpm,
    NvU32 *pSysChipletBase,
    NvU32 *pFbpChipletBase,
    NvU32 *pGpcChipletBase
)
{

    if (pSysChipletBase != NULL)
    {
        *pSysChipletBase = DRF_BASE(NV_PERF_PMMSYS);
    }

    if (pFbpChipletBase != NULL)
    {
        *pFbpChipletBase = DRF_BASE(NV_PERF_PMMFBP);
    }

    if (pGpcChipletBase != NULL)
    {
        *pGpcChipletBase = DRF_BASE(NV_PERF_PMMGPC);
    }

    return NV_OK;
}


/**
 * @brief Enable/Disable PM trigger for a GR engine.
 *
 */
NV_STATUS
hwpmEnablePmTriggerForGrEngine_GA100
(
    OBJGPU *pGpu,
    OBJHWPM *pHwpm,
    NvU32 grPhysIdx,
    NvU32 cmdSliceIdx,
    NvBool bEnable
)
{
    NvU32 secureMaskVal;
    NvU32 grStart = DRF_BASE(NV_PERF_PMASYS_TRIGGER_MASK_SECURE0_ENGINE_GR);

    NV_ASSERT_OR_RETURN(grPhysIdx < KGRMGR_MAX_GR, NV_ERR_INVALID_ARGUMENT);
    secureMaskVal = GPU_REG_RD32(pGpu, NV_PERF_PMASYS_TRIGGER_MASK_SECURE0);
    if (bEnable)
    {
        secureMaskVal |= NVBIT(grStart + grPhysIdx);
    }
    else
    {
        secureMaskVal &= ~NVBIT(grStart + grPhysIdx);
    }

    NV_PRINTF(LEVEL_INFO, "NV_PERF_PMASYS_TRIGGER_MASK_SECURE0: 0x%08x\n", secureMaskVal);
    GPU_REG_WR32_UC(pGpu, NV_PERF_PMASYS_TRIGGER_MASK_SECURE0, secureMaskVal);

    return NV_OK;
}

/**
 * @brief Enable/Disable PM trigger for HWPM engine.
 *
 */
NV_STATUS
hwpmEnablePmTriggerForHwpmEngine_GA100
(
    OBJGPU *pGpu,
    OBJHWPM *pHwpm,
    NvU32 cmdSliceIdx,
    NvBool bEnable
)
{
    NvU32 secureMaskVal = GPU_REG_RD32(pGpu, NV_PERF_PMASYS_TRIGGER_MASK_SECURE1);
    if (bEnable)
    {
        secureMaskVal |= DRF_SHIFTMASK(NV_PERF_PMASYS_TRIGGER_MASK_SECURE1_ENGINE_PMA);
    }
    else
    {
        secureMaskVal &= ~DRF_SHIFTMASK(NV_PERF_PMASYS_TRIGGER_MASK_SECURE1_ENGINE_PMA);
    }

    NV_PRINTF(LEVEL_INFO, "NV_PERF_PMASYS_TRIGGER_MASK_SECURE1: 0x%08x\n", secureMaskVal);
    GPU_REG_WR32_UC(pGpu, NV_PERF_PMASYS_TRIGGER_MASK_SECURE1, secureMaskVal);

    return NV_OK;
}

/**
 * @brief Enable/Disable PM trigger for all engines.
 *
 */
NV_STATUS
hwpmEnablePmTriggerForAllEngines_GA100
(
    OBJGPU  *pGpu,
    OBJHWPM *pHwpm,
    NvU32 cmdSliceIdx,
    NvBool bEnable
)
{
    NvU32 val = (bEnable) ? NV_U32_MAX : ~NV_U32_MAX;

    NV_PRINTF(LEVEL_INFO, "NV_PERF_PMASYS_TRIGGER_MASK_SECURE0: 0x%08x\n", val);
    NV_PRINTF(LEVEL_INFO, "NV_PERF_PMASYS_TRIGGER_MASK_SECURE1: 0x%08x\n", val);
    GPU_REG_WR32_UC(pGpu, NV_PERF_PMASYS_TRIGGER_MASK_SECURE0, val);
    GPU_REG_WR32_UC(pGpu, NV_PERF_PMASYS_TRIGGER_MASK_SECURE1, val);

    return NV_OK;
}

NV_STATUS
hwpmEnableHighSpeedStreaming_GA100
(
    OBJGPU *pGpu,
    OBJHWPM *pHwpm,
    NvBool bEnable
)
{
    NvU32 val;
    NvU32 secureMaskVal;
    
    val = bEnable ? NV_PERF_PMMSYSROUTER_GLOBAL_CNTRL_HS_STREAM_ENABLE_TRUE 
                  : NV_PERF_PMMSYSROUTER_GLOBAL_CNTRL_HS_STREAM_ENABLE_FALSE;

    secureMaskVal = GPU_REG_RD32(pGpu, NV_PERF_PMMSYSROUTER_GLOBAL_CNTRL);
    secureMaskVal = FLD_SET_DRF_NUM(_PERF, _PMMSYSROUTER_GLOBAL_CNTRL, _HS_STREAM_ENABLE, val, secureMaskVal);
    GPU_REG_WR32_UC(pGpu, NV_PERF_PMMSYSROUTER_GLOBAL_CNTRL, secureMaskVal);

    secureMaskVal = GPU_REG_RD32(pGpu, NV_PERF_PMMGPCROUTER_GLOBAL_CNTRL);
    secureMaskVal = FLD_SET_DRF_NUM(_PERF, _PMMGPCROUTER_GLOBAL_CNTRL, _HS_STREAM_ENABLE, val, secureMaskVal);
    GPU_REG_WR32_UC(pGpu, NV_PERF_PMMGPC_GPCSROUTER_GLOBAL_CNTRL, secureMaskVal);

    secureMaskVal = GPU_REG_RD32(pGpu, NV_PERF_PMMFBPROUTER_GLOBAL_CNTRL);
    secureMaskVal = FLD_SET_DRF_NUM(_PERF, _PMMFBPROUTER_GLOBAL_CNTRL, _HS_STREAM_ENABLE, val, secureMaskVal);
    GPU_REG_WR32_UC(pGpu, NV_PERF_PMMFBP_FBPSROUTER_GLOBAL_CNTRL, secureMaskVal);

    // Make sure all the writes to all the chiplets are finished.
    gpuIssuePriFence_HAL(pGpu, GPU_PRI_FENCE_TARGET_ALL);

    return NV_OK;
}

NV_STATUS
hwpmResetHighSpeedStreamingCredits_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf,
    NvU32 pmaChIdx
)
{
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);
    HWPM_INDEX_MAP_INFO *pMapInfo = NULL;
    const NvBool bMigProfiling = pProf->bSmcGpuPartitioningEnabled && !kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, pProf->hClient);
    NvU32 i;

    if (bMigProfiling)
    {
        pMapInfo = pProf->pMapInfo;
        NV_ASSERT_OR_RETURN(pMapInfo != NULL, NV_ERR_INVALID_STATE);
    }

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        _hwpmSetHighSpeedStreamingCredits_GA100(pGpu, pHwpm, pProf, NV_PERF_PMMSYSROUTER_HS_CONFIG_RM(0), 0));

    for (i = 0; i < pProf->numFbps; i++)
    {
        const NvU32 fbpPhysIdx = bMigProfiling ? pMapInfo->fbpMap.pElems[i] : i;
        if (fbpPhysIdx == HWPM_INVALID_INDEX)
        {
            continue;
        }
        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            _hwpmSetHighSpeedStreamingCredits_GA100(pGpu, pHwpm, pProf, NV_PERF_PMMFBPROUTER_HS_CONFIG_RM(fbpPhysIdx), 0));
    }

    for (i = 0; i < pProf->numGpcs; i++)
    {
        const NvU32 gpcPhysIdx = bMigProfiling ? pMapInfo->gpcMap.pElems[i] : i;
        if (gpcPhysIdx == HWPM_INVALID_INDEX)
        {
            continue;
        }
        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
            _hwpmSetHighSpeedStreamingCredits_GA100(pGpu, pHwpm, pProf, NV_PERF_PMMGPCROUTER_HS_CONFIG_RM(gpcPhysIdx), 0));
    }

    // Make sure all the writes to all the chiplets are finished.
    gpuIssuePriFence_HAL(pGpu, GPU_PRI_FENCE_TARGET_ALL);

    return NV_OK;
}

NV_STATUS
hwpmPmaStreamSriovSetGfid_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    NvU32 pmaChIdx,
    NvU32 gfid
)
{
    GPU_REG_WR32(pGpu, NV_PERF_PMASYS_CHANNEL_GFID(pmaChIdx),gfid);

    return NV_OK;
}

NV_STATUS
hwpmGetPerfmonNumInChplet_GA100
(
    POBJGPU pGpu, 
    POBJHWPM pHwpm, 
    NvU32 *pSysPerfmonNum,
    NvU32 *pFbpPerfmonNum, 
    NvU32 *pGpcPerfmonNum
)
{
    if (pSysPerfmonNum != NULL)
    {
        *pSysPerfmonNum = NV_PERF_PMMSYS_FT0_INPUTSEL__SIZE_1;
    }
    if (pFbpPerfmonNum != NULL)
    {
        *pFbpPerfmonNum = NV_PERF_PMMFBP_FT0_INPUTSEL__SIZE_1;
    } 
    if (pGpcPerfmonNum != NULL)
    {
        *pGpcPerfmonNum = NV_PERF_PMMGPC_FT0_INPUTSEL__SIZE_1;
    }

    return NV_OK;
}

static inline NV_STATUS
_hwpmSetHighSpeedStreamingCredits_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf,
    NvU32 offset,
    NvU32 numCredits
)
{
    NV_STATUS status;
    NvU32 mask;
    NvU32 regType;

    mask = DRF_MASK(NV_PERF_PMMSYSROUTER_HS_CONFIG_CREDITS);
    regType = HWPM_REGISTER_TYPE_HWPM_ROUTER;

    status = hwpmExecRegop(pGpu, pHwpm, pProf, regType, offset, numCredits, mask);
    if (status != NV_OK)
    {
        return status;
    }

    return status;
}

NV_STATUS
hwpmSetHighSpeedStreamingCredits_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf,
    NvU32 chipletKind,
    NvU32 pmaChIdx,
    NvU32 chipletIdx,
    NvU32 numCredits
)
{
    NV_STATUS status = NV_OK;

    switch (chipletKind)
    {
        case HWPM_PMM_CHIPLET_KIND_SYS:
        {
            status = _hwpmSetHighSpeedStreamingCredits_GA100(pGpu, pHwpm, pProf, NV_PERF_PMMSYSROUTER_HS_CONFIG_RM(0), numCredits);
            break;
        }
        case HWPM_PMM_CHIPLET_KIND_FBP:
        {
            status = _hwpmSetHighSpeedStreamingCredits_GA100(pGpu, pHwpm, pProf, NV_PERF_PMMFBPROUTER_HS_CONFIG_RM(chipletIdx), numCredits);
            break;
        }
        case HWPM_PMM_CHIPLET_KIND_GPC:
        {
            status = _hwpmSetHighSpeedStreamingCredits_GA100(pGpu, pHwpm, pProf, NV_PERF_PMMGPCROUTER_HS_CONFIG_RM(chipletIdx), numCredits);
            break;
        }
        default:
        {
            status = NV_ERR_INVALID_ARGUMENT;
            break;
        }
    }

    return status;
}

static inline NV_STATUS
_hwpmReadRegister
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf,
    NvU32 regType,
    NvU32 offset,
    NvU32 *pVal
)
{
    NV_STATUS status;
    NV2080_CTRL_GPU_REG_OP regOp = {0};

    regOp.regOffset = offset;
    regOp.regOp = NV2080_CTRL_GPU_REG_OP_READ_32;
    regOp.regType = pProf->regOpType[regType];
    regOp.regAndNMaskLo = NV_U32_MAX;

    status = profilerBaseExecRegopsInternal(pProf, pGpu, pHwpm, &regOp, 1);
    if (status != NV_OK)
    {
        return status;
    }
    *pVal = regOp.regValueLo;
    NV_PRINTF(LEVEL_INFO, "offset(0x%08x) : val(0x%08x)\n", offset, *pVal);
    return status;
}

static inline NV_STATUS
_hwpmGetHighSpeedStreamingCredits_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf,
    NvU32 offset,
    NvU32 *pNumCredits
)
{
    NvU32 hsConfigVal = 0;

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        _hwpmReadRegister(pGpu, pHwpm, pProf, HWPM_REGISTER_TYPE_HWPM_ROUTER, offset, &hsConfigVal));
    
    *pNumCredits = DRF_VAL(_PERF, _PMMSYSROUTER_HS_CONFIG, _CREDITS, hsConfigVal);
    return NV_OK;
}

NV_STATUS
hwpmGetHighSpeedStreamingCredits_GA100
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    ProfilerBase *pProf,
    NvU32 chipletKind,
    NvU32 pmaChIdx,
    NvU32 chipletIdx,
    NvU32 *pNumCredits
)
{
    NV_STATUS status = NV_OK;

    switch (chipletKind)
    {
        case HWPM_PMM_CHIPLET_KIND_SYS:
        {
            status = _hwpmGetHighSpeedStreamingCredits_GA100(pGpu, pHwpm, pProf, NV_PERF_PMMSYSROUTER_HS_CONFIG_RM(0), pNumCredits);
            break;
        }
        case HWPM_PMM_CHIPLET_KIND_FBP:
        {
            status = _hwpmGetHighSpeedStreamingCredits_GA100(pGpu, pHwpm, pProf, NV_PERF_PMMFBPROUTER_HS_CONFIG_RM(chipletIdx), pNumCredits);
            break;
        }
        case HWPM_PMM_CHIPLET_KIND_GPC:
        {
            status = _hwpmGetHighSpeedStreamingCredits_GA100(pGpu, pHwpm, pProf, NV_PERF_PMMGPCROUTER_HS_CONFIG_RM(chipletIdx), pNumCredits);
            break;
        }
        default:
        {
            status = NV_ERR_INVALID_ARGUMENT;
            break;
        }
    }
    return status;
}
