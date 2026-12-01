/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2020-2022 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#include "ampere/ga102/dev_perf.h"
#include "ampere/ga102/dev_perf_addendum.h"
#include "gpu/hwpm/hwpm.h"
#include "ampere/ga102/pm_signals.h"
#include "gpu/hwpm/arch/ampere/hwpm_allow_lists_ga102.h"
#include "lib/base_utils.h"


#define HWPM_MAX_SYS_PERFMUXES_RANGES    4
#define HWPM_MAX_MEM_PERFMUXES_RANGES    8
#define HWPM_MAX_GR_PERFMUXES_RANGES     4

static NV_STATUS
_insertRangesInList
(
    const HWPM_REGISTER_RANGE **pRangesList,
    NvU32 *pRangesSizeList,
    NvU32 listSize,
    NvU32 *idxInList,
    const HWPM_REGISTER_RANGE *pRanges,
    const NvU32 rangesSize
)
{
    NV_ASSERT_OR_RETURN(*idxInList < listSize, NV_ERR_INVALID_STATE);

    pRangesList[*idxInList] = pRanges;
    pRangesSizeList[*idxInList] = rangesSize;
    (*idxInList)++;

    return NV_OK;
}

static NvU32 nvlinkPerfmuxesBaseOffsets[] =
{
    NV_NVLTLC_RX_LNK_DEBUG_MUX_CTRL,
    NV_NVLTLC_RX_LNK_DEBUG_MUX_SELECT,
    NV_NVLTLC_TX_LNK_DEBUG_MUX_CTRL,
    NV_NVLTLC_TX_LNK_DEBUG_MUX_SELECT,
};

static void
_createRangesFromRegisters(NvU32 *pRegsSorted, NvU32 numRegisters, NvU32 type, HWPM_REGISTER_RANGE *pRanges, NvU32 *numRanges)
{
    NvU32 i, k;
    for (i = 0, k = 0; i < numRegisters;)
    {
        NvU32 start = pRegsSorted[i];
        while ((++i < numRegisters) && (pRegsSorted[i] - pRegsSorted[i-1] == 4));
        pRanges[k].lo = start;
        pRanges[k].hi = pRegsSorted[i-1];
        pRanges[k].type = type;
        k++;
    }
    *numRanges = k;
    return;
}

static NvBool
_wlRegCompareLo
(
    void *first,
    void *second
)
{
    return (*(NvU32 *)first < *(NvU32 *)second);
}

NV_STATUS
hwpmConstructNvlinkPerfmuxesAllowlistRanges_GA102
(
    POBJGPU    pGpu,
    POBJHWPM   pHwpm,
    HWPM_REGISTER_RANGE **ppRanges,
    NvU32      *pNumRanges
)
{
    const NvU32 numBroadcastRegisters = NV_SCAL_LITTER_NUM_IOCTRL; // one per ioctrl
    const NvU32 numUnicastRegisters = NV_SCAL_LITTER_NUM_NVLINK; // one per link
    const NvU32 numRegisters = NV_ARRAY_ELEMENTS32(nvlinkPerfmuxesBaseOffsets)*(numUnicastRegisters + numBroadcastRegisters);
    const NvU32 linkStride = NV_DISCOVERY_IOCTRL_UNICAST_0_SW_DEVICE_BASE_NVLTLC_1 - NV_DISCOVERY_IOCTRL_UNICAST_0_SW_DEVICE_BASE_NVLTLC_0;
    NvU32 *pNvlinkRegisters = NULL;
    NvU32 *pTmpBuffer = NULL;
    HWPM_REGISTER_RANGE *pRanges = NULL;
    NvU32 numRanges = 0;
    NvU32 i, j, k;
    NV_STATUS status = NV_OK;

    *ppRanges = NULL;
    *pNumRanges = 0;

    //
    // Since only IOCTRL_0 is defined, there isn't a way to get ioctrl stride.
    // Code below only works if there is a single ioctrl, so assert this.
    //
    ct_assert(NV_SCAL_LITTER_NUM_IOCTRL == 1);

    pNvlinkRegisters = portMemAllocNonPaged(numRegisters*sizeof(NvU32));
    if (pNvlinkRegisters == NULL)
    {
        status = NV_ERR_NO_MEMORY;
        goto exit;
    }
    portMemSet(pNvlinkRegisters, 0, numRegisters*sizeof(NvU32));

    pTmpBuffer = portMemAllocNonPaged(numRegisters*sizeof(NvU32));
    if (pTmpBuffer == NULL)
    {
        status = NV_ERR_NO_MEMORY;
        goto exit;
    }
    portMemSet(pTmpBuffer, 0, numRegisters*sizeof(NvU32));

    // alloc for as many ranges as numRegisters, as numRanges <= numRegisters
    pRanges = portMemAllocNonPaged(numRegisters*sizeof(HWPM_REGISTER_RANGE));
    if (pRanges == NULL)
    {
        status = NV_ERR_NO_MEMORY;
        goto exit;
    }
    portMemSet(pRanges, 0, numRegisters*sizeof(HWPM_REGISTER_RANGE));

    k = 0;
    for (i = 0; i < NV_ARRAY_ELEMENTS32(nvlinkPerfmuxesBaseOffsets); i++)
    {
        NvU32 offset = nvlinkPerfmuxesBaseOffsets[i];

        // NOTE: no loop over ioctrls as there is only 1 and ioctrl stride is not defined.
        {
            pNvlinkRegisters[k++] = NV_DISCOVERY_IOCTRL_UNICAST_0_SW_DEVICE_BASE_NVLTLC_MULTI + offset;
            for (j = 0; j < NV_NVL_NVLIPT_NUM_LINKS && k < numRegisters; j++)
            {
                 pNvlinkRegisters[k++] = NV_DISCOVERY_IOCTRL_UNICAST_0_SW_DEVICE_BASE_NVLTLC_0 + offset + j*linkStride;
            }
        }
    }
    if (numRegisters != k)
    {
        status = NV_ERR_INVALID_STATE;
        NV_PRINTF(LEVEL_ERROR, "Failed to create Nvlink allowlist: 0x%08x\n", status);
        goto exit;
    }

    nvMergeSort(pNvlinkRegisters, numRegisters, pTmpBuffer, sizeof(NvU32), _wlRegCompareLo);
    _createRangesFromRegisters(pNvlinkRegisters, numRegisters, HWPM_REGISTER_TYPE_NVLINK_PERFMUX,
         pRanges, &numRanges);

    *ppRanges = pRanges;
    *pNumRanges = numRanges;

exit:
    portMemFree(pNvlinkRegisters);
    portMemFree(pTmpBuffer);
    if (status != NV_OK)
    {
        portMemFree(pRanges);
    }

    return status;
}

NV_STATUS
hwpmConstructPmAreaSysPerfmuxesAllowlist_GA102
(
    POBJGPU    pGpu,
    POBJHWPM   pHwpm,
    NvU32      swizzId,
    NvBool     bcRangesRequested,
    NvBool     *pValidRegTypes,
    HWPM_REGISTER_RANGE **ppRanges,
    NvU32      *pNumRanges
)
{
    const HWPM_REGISTER_RANGE *pRangesList[HWPM_MAX_SYS_PERFMUXES_RANGES] = { NULL };
    const HWPM_ALLOWLIST_CONFIG_PARAM *pSysMiscConfig;
    const HWPM_ALLOWLIST_CONFIG_PARAM *pSmcConfig;
    NvU32 rangesSize[HWPM_MAX_SYS_PERFMUXES_RANGES] = { 0 };
    HWPM_REGISTER_RANGE *pNvlinkRanges = NULL;
    NvU32 numNvlinkRanges = 0;
    HWPM_REGISTER_RANGE *pRanges = NULL;
    const HWPM_ALLOWLIST_CONFIG_PARAM * pAllowlistConfig;
    NvU32 numRanges = 0;
    NvU32 index;
    NvU32 i;
    NV_STATUS status;

    NV_ASSERT_OK_OR_RETURN(hwpmGetAllowlistConfig_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_SYS_MISC_PERFMUX, &pAllowlistConfig));
    pSysMiscConfig = &pAllowlistConfig[NV_PARTITION_TYPE_FULL];
    NV_ASSERT_OK_OR_RETURN(hwpmGetAllowlistConfig_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_SMC_PERFMUX, &pAllowlistConfig));
    pSmcConfig = &pAllowlistConfig[NV_PARTITION_TYPE_FULL];

    index = 0;
    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
        _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_SYS_PERFMUXES_RANGES, &index,
            pSysMiscConfig->ucRegList, pSysMiscConfig->ucRegCount),
        exit);

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
        _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_SYS_PERFMUXES_RANGES, &index,
            pSmcConfig->ucRegList, pSmcConfig->ucRegCount),
        exit);

    if (bcRangesRequested)
    {
        NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
            _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_SYS_PERFMUXES_RANGES, &index,
                pSysMiscConfig->bcRegList, pSysMiscConfig->bcRegCount),
            exit);
    }

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR, hwpmConstructNvlinkPerfmuxesAllowlistRanges_HAL(pGpu, pHwpm,
        &pNvlinkRanges, &numNvlinkRanges),
        exit);

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
        _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_SYS_PERFMUXES_RANGES, &index,
            pNvlinkRanges, numNvlinkRanges),
        exit);

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
        hwpmCreateMergedAndSortedRegisterRanges(pRangesList, rangesSize, index, &pRanges, &numRanges),
        exit);

    for (i = 0; i < HWPM_MAX_SYS_PERFMUXES_RANGES; i++)
    {
        if (pRangesList[i] != NULL)
        {
            const HWPM_REGISTER_RANGE *pRanges = pRangesList[i];
            NvU32 regType = pRanges[0].type;
            if (regType < HWPM_REGISTER_TYPE_COUNT)
                pValidRegTypes[regType] = NV_TRUE;
        }
    }
    *ppRanges = pRanges;
    *pNumRanges = numRanges;

exit:
    portMemFree(pNvlinkRanges);
    if (status != NV_OK)
    {
        portMemFree(pRanges);
    }
    return status;
}

NV_STATUS
hwpmConstructPmAreaGrPerfmuxesAllowlist_GA102
(
    POBJGPU    pGpu,
    POBJHWPM   pHwpm,
    NvU32      swizzId,
    NvBool     bcRangesRequested,
    NvBool     *pValidRegTypes,
    HWPM_REGISTER_RANGE **ppRanges,
    NvU32      *pNumRanges
)
{
    const HWPM_REGISTER_RANGE *pRangesList[HWPM_MAX_GR_PERFMUXES_RANGES] = { NULL };
    const HWPM_ALLOWLIST_CONFIG_PARAM *ropConfig;
    const HWPM_ALLOWLIST_CONFIG_PARAM *gpcConfig;
    NvU32 rangesSize[HWPM_MAX_GR_PERFMUXES_RANGES] = { 0 };
    HWPM_REGISTER_RANGE *pRanges = NULL;
    const HWPM_ALLOWLIST_CONFIG_PARAM * pAllowlistConfig;
    NvU32 numRanges = 0;
    NvU32 index;
    NvU32 i;
    NV_STATUS status;

    NV_ASSERT_OK_OR_RETURN(hwpmGetAllowlistConfig_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_GPC_PERFMUX, &pAllowlistConfig));
    gpcConfig = &pAllowlistConfig[NV_PARTITION_TYPE_FULL];
    NV_ASSERT_OK_OR_RETURN(hwpmGetAllowlistConfig_HAL(pGpu, pHwpm, HWPM_REGISTER_TYPE_ROP_PERFMUX, &pAllowlistConfig));
    ropConfig = &pAllowlistConfig[NV_PARTITION_TYPE_FULL];

    index = 0;
    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
        _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_GR_PERFMUXES_RANGES, &index,
            gpcConfig->ucRegList, gpcConfig->ucRegCount),
        exit);

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
        _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_GR_PERFMUXES_RANGES, &index,
            ropConfig->ucRegList, ropConfig->ucRegCount),
        exit);

    if (bcRangesRequested)
    {
        NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
            _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_GR_PERFMUXES_RANGES, &index,
                gpcConfig->bcRegList, gpcConfig->bcRegCount),
            exit);

        NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
            _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_GR_PERFMUXES_RANGES, &index,
                ropConfig->bcRegList, ropConfig->bcRegCount),
            exit);
    }

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR, 
        hwpmCreateMergedAndSortedRegisterRanges(pRangesList, rangesSize, index, &pRanges, &numRanges),
        exit);

    for (i = 0; i < HWPM_MAX_GR_PERFMUXES_RANGES; i++)
    {
        if (pRangesList[i] != NULL)
        {
            const HWPM_REGISTER_RANGE *pRanges = pRangesList[i];
            NvU32 regType = pRanges[0].type;
            if (regType < HWPM_REGISTER_TYPE_COUNT)
                pValidRegTypes[regType] = NV_TRUE;
        }
    }
    *ppRanges = pRanges;
    *pNumRanges = numRanges;

exit:
    if (status != NV_OK)
    {
        portMemFree(pRanges);
    }
    return status;
}

NV_STATUS
hwpmConstructPmAreaMemPerfmuxesAllowlist_GA102
(
    POBJGPU    pGpu,
    POBJHWPM   pHwpm,
    NvU32      swizzId,
    NvBool     bcRangesRequested,
    NvBool     *pValidRegTypes,
    HWPM_REGISTER_RANGE **ppRanges,
    NvU32      *pNumRanges
)
{
    const HWPM_REGISTER_RANGE *pRangesList[HWPM_MAX_MEM_PERFMUXES_RANGES] = { NULL };
    NvU32 rangesSize[HWPM_MAX_MEM_PERFMUXES_RANGES] = { 0 };
    HWPM_REGISTER_RANGE *pRanges = NULL;
    NvU32 numRanges = 0;
    NvU32 index;
    NvU32 i;
    NV_STATUS status;

    index = 0;
    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
        _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_MEM_PERFMUXES_RANGES, &index,
            fbpaUnicastPerfmuxes, NV_ARRAY_ELEMENTS32(fbpaUnicastPerfmuxes)),
        exit);

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
        _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_MEM_PERFMUXES_RANGES, &index,
            ltcUnicastPerfmuxes, NV_ARRAY_ELEMENTS32(ltcUnicastPerfmuxes)),
        exit);

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
        _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_MEM_PERFMUXES_RANGES, &index,
            ltsUnicastPerfmuxes, NV_ARRAY_ELEMENTS32(ltsUnicastPerfmuxes)),
        exit);

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
        _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_MEM_PERFMUXES_RANGES, &index,
            fbpaSubpUnicastPerfmuxes, NV_ARRAY_ELEMENTS32(fbpaSubpUnicastPerfmuxes)),
        exit);

    if (bcRangesRequested)
    {
        NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
            _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_MEM_PERFMUXES_RANGES, &index,
                fbpaBroadcastPerfmuxes, NV_ARRAY_ELEMENTS32(fbpaBroadcastPerfmuxes)),
            exit);
        NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
            _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_MEM_PERFMUXES_RANGES, &index,
                ltcBroadcastPerfmuxes, NV_ARRAY_ELEMENTS32(ltcBroadcastPerfmuxes)),
            exit);
        NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
            _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_MEM_PERFMUXES_RANGES, &index,
                ltsBroadcastPerfmuxes, NV_ARRAY_ELEMENTS32(ltsBroadcastPerfmuxes)),
            exit);
        NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR,
            _insertRangesInList(pRangesList, rangesSize, HWPM_MAX_MEM_PERFMUXES_RANGES, &index,
                fbpaSubpBroadcastPerfmuxes, NV_ARRAY_ELEMENTS32(fbpaSubpBroadcastPerfmuxes)),
            exit);
    }

    status = hwpmCreateMergedAndSortedRegisterRanges(pRangesList, rangesSize, index, &pRanges, &numRanges);
    if (status != NV_OK)
    {
        goto exit;
    }

    for (i = 0; i < HWPM_MAX_MEM_PERFMUXES_RANGES; i++)
    {
        if (pRangesList[i] != NULL)
        {
            const HWPM_REGISTER_RANGE *pRanges = pRangesList[i];
            NvU32 regType = pRanges[0].type;
            if (regType < HWPM_REGISTER_TYPE_COUNT)
                pValidRegTypes[regType] = NV_TRUE;
        }
    }
    *ppRanges = pRanges;
    *pNumRanges = numRanges;

exit:
    if (status != NV_OK)
    {
        portMemFree(pRanges);
    }
    return status;
}

static NvU32
getPerfmonCount(const HWPM_PERFMON_INFO *pPerfmonInfo)
{
    NvU32 i;
    NvU32 numSpans;
    NvU32 numInstances;

    numSpans = pPerfmonInfo->numSpans;

    numInstances = 0;
    for (i = 0; i < numSpans; i++)
    {
        HWPM_PERFMON_SPAN_INFO span = pPerfmonInfo->pSpans[i];
        numInstances += span.numInstances;
    }

    return numInstances;
}

NV_STATUS 
hwpmGetPerfmonInfoArray_GA102
(
    POBJGPU pGpu, 
    POBJHWPM pHwpm, 
    const HWPM_PERFMON_INFO **ppArray,
    NvU32 *pNumArray
)
{
    NV_ASSERT_OR_RETURN(ppArray != NULL, NV_ERR_INVALID_ARGUMENT);
    NV_ASSERT_OR_RETURN(pNumArray != NULL, NV_ERR_INVALID_ARGUMENT);

    *ppArray = perfmonInfos;
    *pNumArray = NV_ARRAY_ELEMENTS32(perfmonInfos);

    return NV_OK;
}

NV_STATUS
hwpmConstructPerfmonsAllowlistRanges_GA102
(
    POBJGPU    pGpu,
    POBJHWPM   pHwpm,
    NvU32      swizzId,
    NvU32      numGpcs,
    NvBool     bcRangesRequested,
    HWPM_PERFMON_DOMAIN groupId,
    HWPM_REGISTER_TYPE rangeType,
    HWPM_REGISTER_RANGE **ppRanges,
    NvU32      *pNumRanges
)
{
    NvU32 numRanges = 0;
    HWPM_REGISTER_RANGE *pRanges = NULL;
    NvU32 i, j, k;
    NV_STATUS status = NV_OK;
    NvU32 numInstances = 0;
    const HWPM_PERFMON_INFO *pPerfmonInfo = NULL;
    NvU32 lo = 0;
    NvU32 hi = 0;
    NvU32 numChiplets = 0;
    NvU32 pmmStride = NV_PERF_PMMSYS_PERDOMAIN_OFFSET;
    NvU32 chipletStride = 0;

    NV_ASSERT_OR_RETURN((groupId < HWPM_PERFMON_DOMAIN_COUNT) && (groupId > HWPM_PERFMON_DOMAIN_INVALID), NV_ERR_INVALID_ARGUMENT);

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR, hwpmGetPerfmonInfo(pGpu, pHwpm, groupId, &pPerfmonInfo));

    switch(pPerfmonInfo->chipletKind)
    {
        case HWPM_PMM_CHIPLET_KIND_FBP:
        {
            lo = DRF_BASE(NV_PERF_PMMFBP);
            hi = DRF_BASE(NV_PERF_PMMFBP) + pmmStride;
            numChiplets = gpuGetLitterValues_HAL(pGpu, NV2080_CTRL_GR_INFO_INDEX_LITTER_NUM_FBPS);
            chipletStride = NV_PERF_PMMFBP_FBP1_CONTROL(0) - NV_PERF_PMMFBP_FBP0_CONTROL(0);
            pmmStride = NV_PERF_PMMFBP_PERDOMAIN_OFFSET;
            break;
        }
        case HWPM_PMM_CHIPLET_KIND_GPC:
        {
            lo = DRF_BASE(NV_PERF_PMMGPC);
            hi = DRF_BASE(NV_PERF_PMMGPC) + pmmStride;
            numChiplets = numGpcs;
            chipletStride = NV_PERF_PMMGPC_GPC1_CONTROL(0) - NV_PERF_PMMGPC_GPC0_CONTROL(0);
            pmmStride = NV_PERF_PMMGPC_PERDOMAIN_OFFSET;
            break;
        }
        case HWPM_PMM_CHIPLET_KIND_SYS:
        {
            lo = DRF_BASE(NV_PERF_PMMSYS);
            hi = DRF_BASE(NV_PERF_PMMSYS) + pmmStride;
            numChiplets = 1;
            chipletStride = 0;
            pmmStride = NV_PERF_PMMSYS_PERDOMAIN_OFFSET;
            break;
        }
        default:
        {
            status = NV_ERR_INVALID_ARGUMENT;
            goto exit;
        }

    }

    numInstances = getPerfmonCount(pPerfmonInfo);

    for (i = 0, j = 0; (i < pPerfmonInfo->numSpans) && (j < numInstances); i++)
    {
        j += pPerfmonInfo->pSpans[i].numInstances;
    }

    numRanges = i * numChiplets;
    NV_ASSERT_OR_ELSE(numRanges != 0, status = NV_ERR_INVALID_ARGUMENT; goto exit;);

    pRanges = portMemAllocNonPaged(numRanges*(sizeof(HWPM_REGISTER_RANGE)));
    if (pRanges == NULL)
    {
        status = NV_ERR_NO_MEMORY;
        goto exit;
    }

    k = 0;
    for (i = 0; i < numChiplets; i++)
    {
        NvU32 numInstancesProcessed = 0;
        for (j = 0; (j < pPerfmonInfo->numSpans) && (numInstancesProcessed < numInstances); j++)
        {
            NvU32 perfmonIndexStart = pPerfmonInfo->pSpans[j].startIndex;
            NvU32 remainingInstances = numInstances - numInstancesProcessed;
            remainingInstances = (remainingInstances < pPerfmonInfo->pSpans[j].numInstances) ? remainingInstances : pPerfmonInfo->pSpans[j].numInstances;
            NvU32 perfmonIndexEnd = perfmonIndexStart + remainingInstances - 1;
            pRanges[k].lo = lo + perfmonIndexStart*pmmStride + i*chipletStride;
            pRanges[k].hi = hi + perfmonIndexEnd*pmmStride + i*chipletStride - 4;
            pRanges[k].type = rangeType;
            numInstancesProcessed += pPerfmonInfo->pSpans[j].numInstances;
            k++;
        }
    }

    *ppRanges = pRanges;
    *pNumRanges = numRanges;
exit:
    if (status != NV_OK)
    {
        portMemFree(pRanges);
    }

    return status;
}

NV_STATUS
hwpmGetGrPerfmonDomains_GA102
(
    POBJGPU    pGpu,
    POBJHWPM   pHwpm,
    const HWPM_PERFMON_DOMAIN **ppHwpmGrDomains,
    NvU32      *pDomainCount
)
{
    static const HWPM_PERFMON_DOMAIN hwpmGrDomains[] = { HWPM_PERFMON_DOMAIN_GPC };

    NV_ASSERT_OR_RETURN(ppHwpmGrDomains != NULL, NV_ERR_INVALID_ARGUMENT);
    NV_ASSERT_OR_RETURN(pDomainCount != NULL, NV_ERR_INVALID_ARGUMENT);

    *ppHwpmGrDomains = hwpmGrDomains;
    *pDomainCount = NV_ARRAY_ELEMENTS(hwpmGrDomains);
    return NV_OK;
}

NV_STATUS
hwpmGetAllowlistConfig_GA102
(
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    HWPM_REGISTER_TYPE type,
    const HWPM_ALLOWLIST_CONFIG_PARAM** ppConfigs
)
{
    switch(type)
    {
        case HWPM_REGISTER_TYPE_SYS_MISC_PERFMUX:
            *ppConfigs = sysMiscConfigs;
            break;
        case HWPM_REGISTER_TYPE_GPC_PERFMUX:
            *ppConfigs = gpcConfigs;
            break;
        case HWPM_REGISTER_TYPE_ROP_PERFMUX:
            *ppConfigs = ropConfigs;
            break;
        case HWPM_REGISTER_TYPE_SMC_PERFMUX:
            *ppConfigs = smcConfigs;
            break;
        default:
            return NV_ERR_INVALID_ARGUMENT;
    }

    if (!(*ppConfigs))
    {
        return NV_ERR_INVALID_STATE;
    }

    return NV_OK;
}