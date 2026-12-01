/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2014-2021 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#include "core/core.h"
#include "gpu/gpu.h"
#include "gpu/mem_sys/mem_sys.h"
#include "objfuse.h"
#include "gpu/vbios/bit.h"
#include "gpu/inforom/inforom.h"

#include "pascal/pascal_fb.h"

#include "gpu/mem_sys/mem_sys_partition.h"

#include "pascal/gp102/dev_fbpa_addendum.h"
#include "pascal/gp102/hwproject.h"

#ifdef USE_AMAPLIB
#include "amap_v1.h"
#endif

/*!
 * Get the logical LTC corresponding to the given physical FBPA / subpartition
 *
 * @param[in]   physicalFBPAIndex  Physical FBPA index
 * @param[in]   physicalSubPIndex  Physical SubP index (within an FBPA)
 * @param[out]  pLogicalLTCIndex   Logical LTC index
 * @param[out]  pbIsLTCFloorswept  Indicates whether the given physical FBPA /
 *                                 subpartition has a LTC floorswept
 *
 * @returns NV_OK on success
 *          Error otherwise
 */
NV_STATUS
memsysGetLTCForFBPA_GP102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         physicalFBPAIndex,
    NvU32         physicalSubPIndex,
    NvU32        *pLogicalLTCIndex,
    NvBool       *pbIsLTCFloorswept
)
{
    NvU32 numFBPAPerFBP;
    NvU32 numLTCPerFBP;
    NvU32 logicalLTCCount;
    NvU32 activeLTCCountForFBP;
    NvU8  physicalFBPIndex;
    NvU8  i;

    // Determine the physical FBP index based on the FBPA per FBP count.
    numFBPAPerFBP = memsysGetFBPAPerFBPCount_HAL(pGpu, pMemorySystem);
    NV_ASSERT_OR_RETURN(numFBPAPerFBP > 0, NV_ERR_GENERIC);

    // The physical FBPA index must be within 8 bits
    NV_ASSERT(physicalFBPAIndex <= NV_U8_MAX);
    physicalFBPIndex = (NvU8)(physicalFBPAIndex / numFBPAPerFBP);

    //
    // Count active LTCs per FBP. Do not yet include the FBP holding the
    // given physical FBPA.
    //
    logicalLTCCount = 0;
    for (i = 0; i < physicalFBPIndex; i++)
    {
        activeLTCCountForFBP = memsysGetActiveLTCsForFBP_HAL(pGpu, pMemorySystem, i);
        NUMSETBITS_32(activeLTCCountForFBP);

        logicalLTCCount += activeLTCCountForFBP;
    }

    activeLTCCountForFBP = memsysGetActiveLTCsForFBP_HAL(pGpu, pMemorySystem, physicalFBPIndex);
    NUMSETBITS_32(activeLTCCountForFBP);

    numLTCPerFBP = memsysGetLTCPerFBPCount_HAL(pGpu, pMemorySystem);
    if (activeLTCCountForFBP == numLTCPerFBP)
    {
        logicalLTCCount += (physicalSubPIndex + 1);
       *pbIsLTCFloorswept = NV_FALSE;
    }
    else
    {
        //
        // NOTE: There is an assumption here that there are at most 2 LTCs in
        // an FBPA.
        //
        NV_ASSERT(numLTCPerFBP == 2);
        if (memsysGetFBPAPerFBPCount_HAL(pGpu, pMemorySystem) != 1)
        {
            NV_ASSERT(memsysIsHalfFBPAEnabledForFBPA_HAL(pGpu, pMemorySystem, physicalFBPAIndex));
        }
        logicalLTCCount += 1;
       *pbIsLTCFloorswept = NV_TRUE;
    }

    NV_ASSERT_OR_RETURN(logicalLTCCount > 0, NV_ERR_GENERIC);
   *pLogicalLTCIndex = logicalLTCCount - 1;

    return NV_OK;
}

/*!
 * Get the physical FBPA / subpartition corresponding to the given logical LTC
 *
 * @param[in]   logicalLTCIndex    Logical LTC index
 * @param[in]   logicalSubPIndex   Logical SubP index (within an FBPA)
 * @param[out]  pPhysicalFBPAIndex Phyiscal FBPA index
 * @param[out]  pPhysicalSubPIndex Physical SubP index (within an FBPA)
 *
 * @returns NV_OK on success
 *          Error otherwise
 */
NV_STATUS
memsysGetPhysicalFBPAForLogicalLTC_GP102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    NvU32         logicalLTCIndex,
    NvU32         logicalSubPIndex,
    NvU32        *pPhysicalFBPAIndex,
    NvU32        *pPhysicalSubPIndex
)
{
    NvU32  logicalLTCCount;
    NvU32  activeLTCCountForFBP;
    NvU32  activeFBPMask;
    NvU8   i;
    NvBool bIsHalfFBPAEnabledForFBPA;

    // Get the active FBP bitmask.
    activeFBPMask = memsysGetActiveFBPs_HAL(pGpu, pMemorySystem);
    NV_ASSERT(activeFBPMask != 0);

    //
    // Determine the logical count of LTCs needed to reach the given logical
    // LTC index.
    //
    logicalLTCCount = logicalLTCIndex + 1;

    //
    // Retrieve the FBP mask. For each FBP, count the number of active LTCs in
    // order to determine the physical FBP index that encompasses the given
    // logical LTC index.
    //
    for (i = 0; ((NvU32)NVBIT(i)) <= activeFBPMask; i++)
    {
        //
        // Skip over floorswept FBPs.
        //
        // Floorswept FBPs should have all their LTCs floorswept.
        //
        if (!(activeFBPMask & NVBIT(i)))
        {
            NV_ASSERT(memsysGetActiveLTCsForFBP_HAL(pGpu, pMemorySystem, i) == 0);
            continue;
        }

        //
        // Get the FBP's active LTC count.
        //
        // memsysGetActiveLTCsforFBP_HAL returns a bitmask of active LTCs for the
        // given FBP, but NUMSETBIT_32 converts that value into the count of
        // bits set in the mask.
        //
        activeLTCCountForFBP = memsysGetActiveLTCsForFBP_HAL(pGpu, pMemorySystem, i);
        NUMSETBITS_32(activeLTCCountForFBP);

        //
        // Skip over FBPs that have all of its LTCs floorswept.
        //
        // This should not happen because if an FBP's LTCs are floorswept, the
        // FBP should ideally also be floorswept. But still accounting for it...
        //
        if (!activeLTCCountForFBP)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "FBP %d is not floorswept but it has 0 LTCs!\n", i);
            NV_ASSERT(0);
            continue;
        }

        //
        // Determine if the number of active LTCs in this FBP is greater than
        // or equal to the remaining count of LTCs needed to reach the given
        // logical LTC index.
        //
        if (activeLTCCountForFBP >= logicalLTCCount)
        {
            //
            // NOTE: There is an assumption here that there is a 1:1 mapping of
            // FBPAs to FBPs. This is not the case for all GPUs.
            //
            // The physical FBPA index is equal to the physical FBP index
            // encompassing the given logical LTC index.
            //
            NV_ASSERT(memsysGetFBPAPerFBPCount_HAL(pGpu, pMemorySystem) == 1);

           *pPhysicalFBPAIndex = i;

            //
            // NOTE: There is an assumption below that there is a 1:1 mapping
            // of LTCs to SubPs. This is not the case for all GPUs.
            //


            bIsHalfFBPAEnabledForFBPA = memsysIsHalfFBPAEnabledForFBPA_HAL(pGpu, pMemorySystem, i);
            if (bIsHalfFBPAEnabledForFBPA)
            {
                //
                // On Half-FBPA configurations, physical SubP 1 is the only
                // enabled subpartition.
                //
                *pPhysicalSubPIndex = 1;
            }
            else
            {
                //
                // The physical SubP index is equal to the count of LTCs left to
                // reach the given logical LTC index, minus one.
                //
               *pPhysicalSubPIndex = logicalLTCCount - 1;
            }

            // The given logical LTC index has been reached.
            logicalLTCCount   = 0;
            break;
        }

        logicalLTCCount -= activeLTCCountForFBP;
    }
    NV_ASSERT(logicalLTCCount == 0);

    return NV_OK;
}

/*!
 * Checks if the given configurations is a balanced config or not
 *
 * @returns NV_TRUE if it is a balanced Config
 *          NV_FALSE if it is not a balanced Config
 */
NvBool
memsysIsBalancedConfigEnabled_GP102
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    NvBool    bEnabled = NV_TRUE;
    NvU32     idx;
    NvU32     activeFBPMask = memsysGetActiveFBPs_HAL(pGpu, pMemorySystem);

    NV_ASSERT(activeFBPMask != 0);

    if (memsysIsHalfFBPAEnabledForActiveFBPA_HAL(pGpu, pMemorySystem))
    {
        return NV_FALSE;
    }

    FOR_EACH_INDEX_IN_MASK(32, idx, activeFBPMask)
    {
        if (nvPopCount32(memsysGetActiveLTCsForFBP_HAL(pGpu, pMemorySystem, idx)) == 1)
        {
            continue;
        }
        else
        {
            bEnabled = NV_FALSE;
        }
    }
    FOR_EACH_INDEX_IN_MASK_END

    return bEnabled;
}

