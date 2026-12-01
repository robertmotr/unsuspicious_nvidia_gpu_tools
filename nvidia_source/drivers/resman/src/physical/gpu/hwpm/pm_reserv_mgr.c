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
 * @file   objpmreservmgr.h
 * @brief  Reservation manager for PM systems.
 */

/* ------------------------ Includes --------------------------------------- */
#include "noprecomp.h"
#include "gpu/hwpm/hwpm.h"
#include "gpu/lpwr/lpwr.h"
#if RMCFG_MODULE_ENABLED(GRMGR)
#include "physical/gpu/gr/graphics_manager.h"
#endif
#include "gpu/hwpm/pm_reserv_mgr.h"
#include "kernel/gpu/mig_mgr/kernel_mig_manager.h"

/* ------------------------ Static Function Prototypes --------------------- */
static NvBool _isReservationAllowed(POBJPMRESERVMGR pPmReservMgr, PM_RESOURCE_TYPE type, PM_RESERVATION_SCOPE scope, NvU32 sliceIdx, NvU64 reservationId);
static NvBool _checkExistingReservation(POBJPMRESERVMGR pPmReservMgr, PM_RESOURCE_TYPE type, NvU32 sliceIdx, NvU64 reservationId);
static PM_RESERVATION * _getConflictingReservation(PM_RESERVATIONS_INSTANCE *pInstReservations, PM_RESERVATION_SCOPE reservationScope, PM_RESOURCE_TYPE type, NvU64 reservationId);

/* ------------------------ Public Functions  ------------------------------ */

static NvBool
_isDeviceReservationAllowedOnInstance
(
    POBJPMRESERVMGR pPmReservMgr,
    PM_RESOURCE_TYPE type,
    PM_RESERVATIONS_INSTANCE *pInstReservations
)
{
    //
    // Device reservations are only allowed if there are no other current
    // reservations (context or device) on this subdevice.
    //
    if (pInstReservations->reservationInfo[type].count > 0)
    {
        //
        // There's an existing reservation (either device or per-context)
        // on this subdevice.
        //
        return NV_FALSE;
    }
    return NV_TRUE;
}

static NvBool
_isContextReservationAllowedOnInstance
(
    POBJPMRESERVMGR pPmReservMgr,
    PM_RESOURCE_TYPE resourceType,
    PM_RESERVATIONS_INSTANCE *pInstReservations,
    NvU64 reservationId
)
{
    PNODE pReservationTree = pInstReservations->reservationInfo[resourceType].pReservationTree;
    PM_RESERVATION *pReservation = NULL;

    if (pReservationTree != NULL)
    {
        pReservation = pReservationTree->Data;
        if (pReservation &&
            (pReservation->scope == PM_RESERVATION_SCOPE_DEVICE))
        {
            return NV_FALSE;
        }
    }

    if (NV_OK == btreeSearch(reservationId, (PNODE *)&pReservation, pReservationTree))
    {
        // There's already a per-context reservation for this context
        return NV_FALSE;
    }

    return NV_TRUE;
}

static NvBool
_checkExistingReservation(POBJPMRESERVMGR pPmReservMgr, PM_RESOURCE_TYPE type, NvU32 sliceIdx, NvU64 reservationId)
{
    PM_RESERVATION *pReservation = NULL;
    PM_RESERVATIONS *pReservations = &pPmReservMgr->pmReservations;
    PNODE pReservationTree = NULL;
    
    pReservationTree = pReservations->pInstReservations[sliceIdx].reservationInfo[type].pReservationTree;

    if (pReservationTree != NULL)
    {
        if (NV_OK == btreeSearch(reservationId, (PNODE *)&pReservation, pReservationTree))
        {
            return NV_TRUE;
        }
    }

    return NV_FALSE;
}

static NvBool
_isReservationAllowed(POBJPMRESERVMGR pPmReservMgr, PM_RESOURCE_TYPE type, PM_RESERVATION_SCOPE scope, NvU32 sliceIdx, NvU64 reservationId)
{
    NvBool bAllowed = NV_FALSE;
    PM_RESERVATIONS *pReservations = &pPmReservMgr->pmReservations;

    switch(scope)
    {
        case PM_RESERVATION_SCOPE_DEVICE:
        {
            bAllowed = _isDeviceReservationAllowedOnInstance(pPmReservMgr, type, &pReservations->pInstReservations[sliceIdx]);
            break;
        }
        case PM_RESERVATION_SCOPE_CONTEXT:
        {
            bAllowed = _isContextReservationAllowedOnInstance(pPmReservMgr, type, &pReservations->pInstReservations[sliceIdx], reservationId);
            break;
        }
        default:
        {
            break;
        }
    }

    return bAllowed;
}

NV_STATUS
pmReservMgrAddReservation_IMPL
(
    POBJPMRESERVMGR pPmReservMgr,
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    PM_RESERVATION_PARAMS *pParams
)
{
    NV_STATUS status = NV_OK;
    PM_RESERVATION_SCOPE reservationScope;
    NvU32 instance;
    NvU32 numSlices;
    NvU32 *pSliceIndices;
    PM_RESOURCE_TYPE resourceType;
    PM_RESOURCE_HELPER_FNS *pPmResourceHelperFns = pPmReservMgr->pmResourceHelperFns;

    NV_ASSERT_OR_RETURN((pParams != NULL), NV_ERR_INVALID_ARGUMENT);

    resourceType = pParams->resourceType;
    reservationScope = pParams->reservationScope;

    NV_ASSERT_OR_RETURN((resourceType < PM_RESOURCE_TYPE_COUNT), NV_ERR_INVALID_ARGUMENT);
    NV_ASSERT_OR_RETURN(((reservationScope == PM_RESERVATION_SCOPE_DEVICE) ||
                       (reservationScope == PM_RESERVATION_SCOPE_CONTEXT)),
                      NV_ERR_INVALID_ARGUMENT);

    if ((resourceType == PM_RESOURCE_TYPE_HWPM_LEGACY || resourceType == PM_RESOURCE_TYPE_SMPC) &&
         pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_DYNAMIC_SKIP_RESERVATION_CHECK))
    {
        NV_PRINTF(LEVEL_INFO, "Skipping HWPM/SMPC reservation request.\n");
        return NV_OK;
    }
   
    numSlices = pHwpm->maxPmaChannels; 

    pSliceIndices = portMemAllocNonPaged(sizeof(NvU32) * numSlices);
    NV_CHECK_OR_GOTO(LEVEL_ERROR, (pSliceIndices != NULL), exit);
    portMemSet(pSliceIndices, 0, sizeof(NvU32) * numSlices);

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR, 
        pPmResourceHelperFns[resourceType].getReservableSlices(pPmReservMgr, pGpu, pHwpm, pParams, pSliceIndices, &numSlices),
        exit);
 
    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR, 
        pPmResourceHelperFns[resourceType].reserve(pPmReservMgr, pGpu, pHwpm, pParams, pSliceIndices, numSlices, &instance),
        exit);

    pParams->resourceIdx = instance;
exit:
    portMemFree(pSliceIndices);
    return status;
}

static NV_STATUS
_getReservableSlicesDefault
(
    OBJPMRESERVMGR *pPmReservMgr,
    OBJGPU *pGpu,
    OBJHWPM *pHwpm, 
    PM_RESERVATION_PARAMS *pParams,
    NvU32 *pSliceIndices,
    NvU32 *pNumSlices
)
{
    const NvU32 maxSlices = *pNumSlices;
    const NvHandle hClient = pParams->hOwnerClient;
    GraphicsManager *pGrMgr = GPU_GET_GRMGR(pGpu);
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);
    const NvBool bSmcGpuPartitioningEnabled = IS_MIG_IN_USE(pGpu);
    NvU32 idx;
    NvU32 i;

    *pNumSlices = 0;
 
    NV_ASSERT_OR_RETURN((maxSlices >= 1), NV_ERR_INVALID_ARGUMENT);
 
    idx = 0;
    if (maxSlices == 1)
    {
        pSliceIndices[idx++] = 0;
    }
    else if (!bSmcGpuPartitioningEnabled || kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, hClient))
    {
        NV_ASSERT_OR_RETURN((maxSlices > KGRMGR_MAX_GR), NV_ERR_INVALID_ARGUMENT);

        for (i = 0; i < maxSlices; i++)
        {
            pSliceIndices[idx++] = i;
        }
    }
    else
    {
#if RMCFG_MODULE_ENABLED(GRMGR)
        MIG_INSTANCE_REF ref;
        NvU32 numGpcs;

        NV_ASSERT_OR_RETURN((maxSlices > KGRMGR_MAX_GR), NV_ERR_INVALID_ARGUMENT);

        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR, kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager, hClient, &ref));

        // reservation is taken on hwpm slices corresponding to their physical gpc
        numGpcs= ref.pMIGComputeInstance->resourceAllocation.gpcCount;
        for (i = 0; i < numGpcs; i++)
        {
            NvU32 logicalGpcIdx = i;
            NV_CHECK_OK_OR_RETURN(LEVEL_ERROR, grmgrGetPartitionLogicalGpcId(pGpu, pGrMgr, hClient, &logicalGpcIdx));
            pSliceIndices[idx++] = logicalGpcIdx;
        }
#else
        return NV_ERR_NOT_SUPPORTED;
#endif
    }

    *pNumSlices = idx;
    return NV_OK;
}

//
// Takes the reservation at the applicable scope, by allocating
// and inserting an info node for tracking.
//
static NV_STATUS
_acquireSliceReservation
(
    OBJPMRESERVMGR *pPmReservMgr,
    OBJGPU *pGpu,
    OBJHWPM *pHwpm, 
    PM_RESERVATION_PARAMS *pParams,
    NvU32 sliceIdx
)
{
    Lpwr    *pLpwr    = GPU_GET_LPWR(pGpu);
    LpwrFsm *pLpwrFsm = LPWR_GET_LPWR_FSM_IFF(pLpwr);
    PM_RESERVATIONS *pReservations = &pPmReservMgr->pmReservations;
    PM_RESERVATION *pReservation;
    PM_RESOURCE_TYPE type = pParams->resourceType;
    NV_STATUS status;

    pReservation = portMemAllocNonPaged(sizeof(PM_RESERVATION));
    if (pReservation == NULL)
    {
        return NV_ERR_NO_MEMORY;
    }
    portMemSet(pReservation, 0, sizeof(*pReservation));

    pReservation->hOwnerClient  = pParams->hOwnerClient;
    pReservation->scope         = pParams->reservationScope;
    pReservation->node.Data     = pReservation;
    pReservation->node.keyStart = pParams->reservationId;
    pReservation->node.keyEnd   = pParams->reservationId;

    status = btreeInsert(&pReservation->node,
                         &(pReservations->pInstReservations[sliceIdx].reservationInfo[type].pReservationTree));
    if (status != NV_OK)
    {
        portMemFree(pReservation);
        return status;
    }

    // Disable TPC-PG before reserving perfmon
    if ((pLpwr != NULL) &&
        (pLpwrFsm != NULL))
    {
        // Disable TPC-PG
        if (lpwrFsmCtrlIsSupported(pGpu, pLpwrFsm, RM_PMU_LPWR_CTRL_ID_GR_PG) &&
            pLpwr->getProperty(pLpwr, PDB_PROP_LPWR_GR_WAR_PERFMON_SUPPORTED_DEF))
        {
            lpwrFsmCtrlSwDisable(pGpu, pLpwrFsm, RM_PMU_LPWR_CTRL_ID_GR_PG,
                                 LPWR_FSM_CTRL_EN_DIS_REASON_ID_COUNTER);
        }
    }

    pReservations->pInstReservations[sliceIdx].reservationInfo[type].count++;
    NV_PRINTF(LEVEL_INFO, "reserving resource(type: %u, id: 0x%llu) count: %u\n", type, pParams->reservationId, pReservations->pInstReservations[sliceIdx].reservationInfo[type].count);

    return status;
}

static NV_STATUS
_reserveSlice
(
    OBJPMRESERVMGR *pPmReservMgr,
    OBJGPU *pGpu,
    OBJHWPM *pHwpm, 
    PM_RESERVATION_PARAMS *pParams,
    NvU32 *pSliceIndices,
    NvU32 numSlices,
    NvU32 *pInstance
)
{
    NvU32 sliceIdx;
    NvBool sliceFound;
    NvU32 i;
    PM_RESOURCE_TYPE type = pParams->resourceType;
    NvU64 reservationId = pParams->reservationId;
    PM_RESERVATION_SCOPE scope = pParams->reservationScope;

    sliceIdx = pSliceIndices[0];
    sliceFound = NV_FALSE;
    for (i = 0; i < numSlices && !sliceFound; i++)
    {
        sliceIdx = pSliceIndices[i];
        sliceFound = _isReservationAllowed(pPmReservMgr, type, scope, sliceIdx, reservationId);
    }

    NV_CHECK_OR_RETURN(LEVEL_ERROR, sliceFound, NV_ERR_STATE_IN_USE);

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR, _acquireSliceReservation(pPmReservMgr, pGpu, pHwpm, pParams, sliceIdx));

    *pInstance = sliceIdx;

    return NV_OK;
}


static NV_STATUS
_reserveAllSlices
(
    OBJPMRESERVMGR *pPmReservMgr,
    OBJGPU *pGpu,
    OBJHWPM *pHwpm, 
    PM_RESERVATION_PARAMS *pParams,
    NvU32 *pSliceIndices,
    NvU32 numSlices,
    NvU32 *pInstance
)
{
    NvU32 i;
    NvU32 sliceIdx;
    NvBool sliceAllowed;
    PM_RESOURCE_TYPE type = pParams->resourceType;
    NvU64 reservationId = pParams->reservationId;
    PM_RESERVATION_SCOPE scope = pParams->reservationScope;

    for (i = 0; i < numSlices; i++)
    {
        sliceIdx = pSliceIndices[i];
        sliceAllowed = _isReservationAllowed(pPmReservMgr, type, scope, sliceIdx, reservationId);
        NV_CHECK_OR_RETURN(LEVEL_ERROR, sliceAllowed, NV_ERR_STATE_IN_USE);
    }

    for (i = 0; i < numSlices; i++)
    {
        sliceIdx = pSliceIndices[i];
        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR, _acquireSliceReservation(pPmReservMgr, pGpu, pHwpm, pParams, sliceIdx));
    }

    *pInstance = 0;

    return NV_OK;
}

static NV_STATUS
_releaseSliceReservation
(
    OBJPMRESERVMGR *pPmReservMgr,
    OBJGPU *pGpu,
    OBJHWPM *pHwpm, 
    PM_RESERVATION_PARAMS *pParams,
    NvU32 sliceIdx
)
{
    Lpwr    *pLpwr    = GPU_GET_LPWR(pGpu);
    LpwrFsm *pLpwrFsm = LPWR_GET_LPWR_FSM_IFF(pLpwr);
    NV_STATUS status;
    PNODE *ppReservationTree;
    PM_RESERVATIONS *pReservations = NULL;
    PM_RESERVATION *pReservation;
    PM_RESOURCE_TYPE type = pParams->resourceType;
    NvU64 reservationId = pParams->reservationId;

    pReservations = &pPmReservMgr->pmReservations;
    ppReservationTree = &pReservations->pInstReservations[sliceIdx].reservationInfo[type].pReservationTree;
    status = btreeSearch(reservationId, (PNODE *)&pReservation, *ppReservationTree);
    if (status != NV_OK)
    {
        // This should never happen
        NV_ASSERT(0);
    }

    status = btreeUnlink(&pReservation->node, ppReservationTree);
    if (status != NV_OK)
    {
        // This should never happen
        NV_ASSERT(0);
    }
    else
    {
        portMemFree(pReservation);
        pReservations->pInstReservations[sliceIdx].reservationInfo[type].count--;
        NV_PRINTF(LEVEL_INFO, "unreserving resource(type: %u, id: 0x%llx) count: %u\n", type, reservationId, pReservations->pInstReservations[sliceIdx].reservationInfo[type].count);

        // Enable TPC-PG after releasing perfmon reservation.
        if ((pLpwr != NULL) &&
            (pLpwrFsm != NULL))
        {
            // Enable TPC-PG (ELPG)
            if (lpwrFsmCtrlIsSupported(pGpu, pLpwrFsm, RM_PMU_LPWR_CTRL_ID_GR_PG) &&
                pLpwr->getProperty(pLpwr, PDB_PROP_LPWR_GR_WAR_PERFMON_SUPPORTED_DEF))
            {
                lpwrFsmCtrlSwEnable(pGpu, pLpwrFsm, RM_PMU_LPWR_CTRL_ID_GR_PG,
                                    LPWR_FSM_CTRL_EN_DIS_REASON_ID_COUNTER);
            }
        }
    }

    return status;
}

static NV_STATUS
_releaseAllReservedSlices
(
    OBJPMRESERVMGR *pPmReservMgr,
    OBJGPU *pGpu,
    OBJHWPM *pHwpm, 
    PM_RESERVATION_PARAMS *pParams,
    NvU32 *pSliceIndices,
    NvU32 numSlices
)
{
    NvU32 i;
    NvU32 sliceIdx;
    NV_STATUS status = NV_OK;
    PM_RESOURCE_TYPE type = pParams->resourceType;
    NvU64 reservationId = pParams->reservationId;

    // check all slices have the reservation
    for (i = 0; i < numSlices; i++)
    {
        NvBool sliceReserved;
        sliceIdx = pSliceIndices[i];
        sliceReserved = _checkExistingReservation(pPmReservMgr, type, sliceIdx, reservationId);
        NV_CHECK_OR_RETURN(LEVEL_ERROR, sliceReserved, NV_ERR_INVALID_REQUEST);
    }

    // release reservation from all the slices
    for (i = 0; i < numSlices; i++)
    {
        sliceIdx = pSliceIndices[i];
        NV_CHECK_OK_OR_CAPTURE_FIRST_ERROR(status, LEVEL_ERROR,
            _releaseSliceReservation(pPmReservMgr, pGpu, pHwpm, pParams, sliceIdx));
    }

    return status;
}

static NV_STATUS
_releaseReservedSlice
(
    OBJPMRESERVMGR *pPmReservMgr,
    OBJGPU *pGpu,
    OBJHWPM *pHwpm, 
    PM_RESERVATION_PARAMS *pParams,
    NvU32 *pSliceIndices,
    NvU32 numSlices
)
{
    NvBool sliceReserved;
    NV_STATUS status = NV_OK;
    NvU32 sliceIdx = pParams->resourceIdx;
    PM_RESOURCE_TYPE resourceType = pParams->resourceType;
    NvU64 reservationId = pParams->reservationId;

    sliceReserved = _checkExistingReservation(pPmReservMgr, resourceType, sliceIdx, reservationId);
    NV_CHECK_OR_RETURN(LEVEL_ERROR, sliceReserved, NV_ERR_INVALID_REQUEST);

    NV_CHECK_OK_OR_CAPTURE_FIRST_ERROR(status, LEVEL_ERROR,
        _releaseSliceReservation(pPmReservMgr, pGpu, pHwpm, pParams, sliceIdx));

    return status;
}

NV_STATUS
pmReservMgrRemoveReservation_IMPL
(
    POBJPMRESERVMGR pPmReservMgr,
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    PM_RESERVATION_PARAMS *pParams
)
{
    PM_RESERVATIONS *pReservations = NULL;
    NvU32 *pSliceIndices = NULL;
    NV_STATUS status = NV_OK;
    NvU32 numSlices;
    NvU32 inst;
    PM_RESOURCE_TYPE resourceType;
    PM_RESOURCE_HELPER_FNS *pPmResourceHelperFns = pPmReservMgr->pmResourceHelperFns;

    NV_ASSERT_OR_RETURN((pParams != NULL), NV_ERR_INVALID_ARGUMENT);

    resourceType = pParams->resourceType;
    inst = pParams->resourceIdx;

    NV_ASSERT_OR_RETURN((resourceType < PM_RESOURCE_TYPE_COUNT), NV_ERR_INVALID_ARGUMENT);

    pReservations = &pPmReservMgr->pmReservations;
    NV_ASSERT_OR_RETURN((pReservations != NULL), NV_ERR_INVALID_STATE);
    NV_ASSERT_OR_RETURN((inst < pReservations->numInstances), NV_ERR_INVALID_ARGUMENT);

    if ((resourceType == PM_RESOURCE_TYPE_HWPM_LEGACY || resourceType == PM_RESOURCE_TYPE_SMPC) &&
         pHwpm->getProperty(pHwpm, PDB_PROP_HWPM_DYNAMIC_SKIP_RESERVATION_CHECK))
    {
        NV_PRINTF(LEVEL_INFO, "HWPM/SMPC reservation was skipped.\n");
        return NV_OK;
    }
    
    numSlices = pHwpm->maxPmaChannels; 
    
    pSliceIndices = portMemAllocNonPaged(sizeof(NvU32) * numSlices);
    NV_CHECK_OR_GOTO(LEVEL_ERROR, (pSliceIndices != NULL), exit);
    portMemSet(pSliceIndices, 0, sizeof(NvU32) * numSlices);

    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR, 
        pPmResourceHelperFns[resourceType].getReservableSlices(pPmReservMgr, pGpu, pHwpm, pParams, pSliceIndices, &numSlices),
        exit);
 
    NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR, 
        pPmResourceHelperFns[resourceType].release(pPmReservMgr, pGpu, pHwpm, pParams, pSliceIndices, numSlices),
        exit);

exit:
    portMemFree(pSliceIndices);
    return status;
}

static PM_RESERVATION *
_getConflictingReservation
(
    PM_RESERVATIONS_INSTANCE *pInstReservations,
    PM_RESERVATION_SCOPE reservationScope,
    PM_RESOURCE_TYPE type,
    NvU64 reservationId
)
{
    PM_RESERVATION *pReservation = NULL;
    PNODE pReservationTree = pInstReservations->reservationInfo[type].pReservationTree;

    // Start with "any" reservation
    if (pReservationTree != NULL)
    {
        pReservation = pReservationTree->Data;
    }

    //
    // 1. If there's no reservation, there's nothing to do.
    // 2. If the reservation is device, use that reservation regardless of the
    //    requested scope.
    // 3. If there is a reservation and the caller wants device scope, it will
    //    either get the device reservation (the one and only node of the
    //    tree) or any per-context reservation.
    // 4. If there is a reservation, the caller wants per-context scope, and
    //    the reservation is not device, find the per-context reservation for
    //    the requested context, if it exists.
    //
    if ((pReservation != NULL) &&
        (pReservation->scope != PM_RESERVATION_SCOPE_DEVICE) &&
        (reservationScope != PM_RESERVATION_SCOPE_DEVICE))
    {
        (void)btreeSearch(reservationId, (PNODE *)&pReservation,
                          &pReservation->node);
    }

    return pReservation;
}

NV_STATUS
pmReservMgrGetReservationConflictInfo_IMPL
(
    POBJPMRESERVMGR pPmReservMgr,
    POBJGPU pGpu,
    POBJHWPM pHwpm,
    PM_RESERVATION_PARAMS *pParams
)
{
    PM_RESERVATIONS *pReservations = NULL;
    PM_RESERVATIONS_INSTANCE *pInstReservations;
    PM_RESERVATION *pReservation = NULL;
    NvU64 reservationId;
    PM_RESOURCE_TYPE type;
    PM_RESERVATION_SCOPE reservationScope;

    NV_ASSERT_OR_RETURN((pParams != NULL), NV_ERR_INVALID_ARGUMENT);

    type = pParams->resourceType;
    reservationId = pParams->reservationId;
    reservationScope = pParams->reservationScope;

    // this api is supported only for HWPM_LEGACY
    NV_ASSERT_OR_RETURN((type == PM_RESOURCE_TYPE_HWPM_LEGACY), NV_ERR_INVALID_ARGUMENT);
    NV_ASSERT_OR_RETURN(((reservationScope == PM_RESERVATION_SCOPE_DEVICE) ||
                       (reservationScope == PM_RESERVATION_SCOPE_CONTEXT)),
                      NV_ERR_INVALID_ARGUMENT);

    pReservations = &pPmReservMgr->pmReservations;
    NV_ASSERT_OR_RETURN((pReservations != NULL), NV_ERR_INVALID_STATE);

    pInstReservations = &pReservations->pInstReservations[0];
    pReservation = _getConflictingReservation(pInstReservations, reservationScope, type, reservationId);

    if (pReservation != NULL)
    {
        pParams->hOwnerClient = pReservation->hOwnerClient;
        pParams->reservationScope = pReservation->scope;
        pParams->count = pInstReservations->reservationInfo[type].count;
    }
    return NV_OK;
}

static void
_pmReservMgrFreeReservations
(
    POBJPMRESERVMGR pPmReservMgr,
    POBJGPU pGpu,
    POBJHWPM pHwpm
)
{
    if (pPmReservMgr->pmReservations.pInstReservations != NULL)
    {
        portMemFree(pPmReservMgr->pmReservations.pInstReservations);
        pPmReservMgr->pmReservations.pInstReservations = NULL;
        pPmReservMgr->pmReservations.numInstances = 0;
    }
}

NV_STATUS
pmReservMgrInit_IMPL
(
    POBJPMRESERVMGR pPmReservMgr,
    POBJGPU pGpu,
    POBJHWPM pHwpm
)
{
    NvU32 type;
    NvU32 numInstances;
    NV_STATUS status = NV_OK;
    PM_RESERVATIONS_INSTANCE *pInstReservations = NULL;
    PM_RESOURCE_HELPER_FNS *pPmResourceHelperFns = pPmReservMgr->pmResourceHelperFns;

   NV_CHECK_OK_OR_GOTO(status, LEVEL_ERROR, 
       hwpmGetMaxPmaChannels_HAL(pGpu, pHwpm, &numInstances),
       exit);

    for (type = 0; type < PM_RESOURCE_TYPE_COUNT; type++)
    {
        pPmResourceHelperFns[type].getReservableSlices = _getReservableSlicesDefault;
        pPmResourceHelperFns[type].reserve = _reserveAllSlices; 
        pPmResourceHelperFns[type].release = _releaseAllReservedSlices; 
    }

    // Gpus that have more than single pma stream, a different reservation scheme is needed. 
    if (numInstances > 1)
    {
        pPmResourceHelperFns[PM_RESOURCE_TYPE_PMA_STREAM].reserve = _reserveSlice; 
        pPmResourceHelperFns[PM_RESOURCE_TYPE_PMA_STREAM].release = _releaseReservedSlice; 
    }
 
    pInstReservations = portMemAllocNonPaged(sizeof(PM_RESERVATIONS_INSTANCE) * numInstances);
    NV_CHECK_OR_GOTO(LEVEL_ERROR, (pInstReservations != NULL), exit);
    portMemSet(pInstReservations, 0, sizeof(PM_RESERVATIONS_INSTANCE) * numInstances);

    pPmReservMgr->pmReservations.pInstReservations = pInstReservations;
    pPmReservMgr->pmReservations.numInstances = numInstances;

exit:
    if (status != NV_OK)
    {
        for (type = 0; type < PM_RESOURCE_TYPE_COUNT; type++)
        {
            pPmResourceHelperFns[type].getReservableSlices = NULL;
            pPmResourceHelperFns[type].reserve = NULL; 
            pPmResourceHelperFns[type].release = NULL; 
        }
        _pmReservMgrFreeReservations(pPmReservMgr, pGpu, pHwpm);
    }
    return status;
}

void
pmReservMgrDestroy_IMPL
(
    POBJPMRESERVMGR pPmReservMgr,
    POBJGPU pGpu,
    POBJHWPM pHwpm
)
{
    NvU32 type;
    PM_RESOURCE_HELPER_FNS *pPmResourceHelperFns = pPmReservMgr->pmResourceHelperFns;

    for (type = 0; type < PM_RESOURCE_TYPE_COUNT; type++)
    {
        pPmResourceHelperFns[type].getReservableSlices = NULL;
        pPmResourceHelperFns[type].reserve = NULL; 
        pPmResourceHelperFns[type].release = NULL; 
    }

    _pmReservMgrFreeReservations(pPmReservMgr, pGpu, pHwpm);
    return;
}
