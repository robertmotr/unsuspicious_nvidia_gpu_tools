/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 1993-2022 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#include "gpu/mem_sys/mem_sys.h"
#include "gpu/mem_mgr/mem_mgr.h"
#include "core/hal.h"
#include "core/info_block.h"
#include "core/locks.h"
#include "core/thread_state.h"
#include "platform/platform.h"
#include "objseq.h"
#include "gpu/lpwr/lpwr.h"
#include "physical/gpu/nvlink/phys_nvlink.h"
#include "gpu/devinit/devinit.h"
#include "gpu_mgr/gpu_mgr.h"
#include "physical/gpu/rc/rc.h"
#include "nvRmReg.h"
#include "rmapi/rmapi.h"
#include "fermi/fermi_fb.h"
#include "fermi/fermi_bus.h"
#include "physmemsuballoc.h"
#include "resserv/resserv.h"
#include "gpu/device/device.h"
#include "gpu/subdevice/subdevice.h"
#include "kernel/gpu/intr/intr.h"
#include "virtualization/vgpu_mgr.h"
#ifdef USE_AMAPLIB
#include "amap_v1.h"
#endif

#include "ctrl/ctrl0041.h"
#include "ctrl/ctrl9096.h"

#include "class/cl003e.h"
#include "class/cl0040.h"
#include "class/cl0070.h"
#include "class/cl9096.h"

#include "vgpu/rpc.h"
#include "gpu/subdevice/subdevice_diag.h"

//
// https://wiki.nvidia.com/engwiki/index.php/VGPU_RPC_versioning/rpc_structures#File_including_order
//
#define RPC_STRUCTURES
#include "g_rpc-structures.h"
#undef RPC_STRUCTURES

NV_STATUS
memsysConstructEngine_IMPL(POBJGPU pGpu, MemorySystem *pMemorySystem, ENGDESCRIPTOR engDesc)
{
    NV_STATUS status;

    status = memsysConstructHal_HAL(pGpu, pMemorySystem);
    if (status != NV_OK)
        return status;

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR, (memsysConstructLtcApertures(pGpu, pMemorySystem)));

    pMemorySystem->pCurrentFbRamSettings = NULL;

    pMemorySystem->RamType = NV2080_CTRL_FB_INFO_RAM_TYPE_UNKNOWN;

    pMemorySystem->CalFailures.driveStrengthRiseCount = 0;
    pMemorySystem->CalFailures.driveStrengthFallCount = 0;
    pMemorySystem->CalFailures.driveStrengthTermCount = 0;
    pMemorySystem->CalFailures.slewStrengthRiseCount  = 0;
    pMemorySystem->CalFailures.slewStrengthFallCount  = 0;

    // Link training status has not yet been determined
    pMemorySystem->initialLinkTrainingState = initialLinkTrainingState_Unknown;

    // QUSE training status has not yet been determined
    pMemorySystem->quseTrainingState = quseTrainingState_Unknown;

    // WRITE training status has not yet been determined
    pMemorySystem->writeTrainingState = writeTrainingState_Unknown;

    pMemorySystem->fbCacheBypassModeEnabled = NV_FALSE;

    return NV_OK;
}

void
memsysDestruct_IMPL(MemorySystem *pMemorySystem)
{
    POBJGPU pGpu = ENG_GET_GPU(pMemorySystem);

    memsysDestructHal_HAL(pGpu, pMemorySystem);

    memsysDestructLtcApertures(pGpu, pMemorySystem);

    portMemFree(pMemorySystem->memoryTypeInfo.pMemInfoEntries);

    portMemFree(pMemorySystem->memoryPartitionInfo.pMemPartInfoEntries);
}

//
// memsysDllResetRequired
//
// Returns true if DLL is on.  A DLL reset should only be run when DLL is on.
//
NvBool
memsysDllResetRequired_IMPL(MemorySystem *pMemorySystem)
{
    if (IS_MEMORY_GDDR5_VARIANT(pMemorySystem->RamType) ||
        IS_MEMORY_HBM_VARIANT(pMemorySystem->RamType))
        return NV_FALSE;

    if (!pMemorySystem->pCurrentFbRamSettings)
        return NV_TRUE;

    if ((pMemorySystem->fbSettingFlags & NV_FBRAMSETTING_CHANGE_DLL) == 0)
        return NV_TRUE;

    return FLD_TEST_DRF(_FBRAMSETTING, _FLAGS, _DLL, _ON, pMemorySystem->pCurrentFbRamSettings->flags);
}

NvU32
memsysGetRamType_IMPL(MemorySystem *pMemorySystem)
{
    return pMemorySystem->RamType;
}

/*!
 * @brief Gets the compbit backing store post-divide base address
 */
NvU32
memsysGetCbcBase_IMPL(MemorySystem *pMemorySystem)
{
    return pMemorySystem->cbcBase;
}

/*!
 * @brief Fills in the AmapLib Configuration Parameters
 */
NV_STATUS
memsysGetAmapConfParams_IMPL
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    void         *pAmapConfParameters
)
{
    NV_STATUS              status           = NV_OK;
#ifdef USE_AMAPLIB
    FBDRAMPROPERTIES       dramProperties;
    MEMORY_SYSTEM_PRIVATE *pPrivate         = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    ConfParamsV1          *pAmapConfParams  = pAmapConfParameters;
    NvU32                  numFBPAPerFBP;

    portMemSet(&dramProperties, 0, sizeof(dramProperties));
    NV_ASSERT_OK_OR_RETURN(memsysGetDramProperties_HAL(pGpu, pMemorySystem, &dramProperties));

    pAmapConfParams->litter         = memsysGetAmapConfLitter_HAL(pMemorySystem);
    pAmapConfParams->numPartitions  = memsysGetActiveLTCCount_HAL(pGpu, pMemorySystem);
    pAmapConfParams->numSlices      = memsysGetLTSPerLTCCount_HAL(pGpu, pMemorySystem, LTC_INDEX_FOR_NONFS_LTS_COUNT);
    pAmapConfParams->numBanks       = dramProperties.numDramBanks;
    pAmapConfParams->numExtBanks    = memsysGetExtBanksCount_HAL(pGpu, pMemorySystem);
    pAmapConfParams->dramPageSize   = dramProperties.dramPageSize;

    //
    // For HBM, ECC is always denoted as "disabled" to AMAPLIB as it does not
    // affect address translation since ECC is sideband.
    //
    if (IS_MEMORY_HBM_VARIANT(pMemorySystem->RamType))
    {
        pAmapConfParams->isECCOn = NV_FALSE;
    }
    else
    {
        pAmapConfParams->isECCOn = pPrivate->fbpaEccStatus.enabled;
    }

    // Get the number of FBPAs per FBP.
    numFBPAPerFBP = memsysGetFBPAPerFBPCount_HAL(pGpu, pMemorySystem);
    if (numFBPAPerFBP == 2)
    {
        pAmapConfParams->b2PAsPerFb = NV_TRUE;
    }
    else
    {
        pAmapConfParams->b2PAsPerFb = NV_FALSE;
    }

    // For HBM, check the FBPA configured memory type in case the GPU is running HBM2 in HBM1 mode
    if (IS_MEMORY_HBM2(pMemorySystem->tableRamTypeFromDDRMode[pMemorySystem->ddrMode]) || IS_MEMORY_GDDR5X(pMemorySystem->RamType) ||
        IS_MEMORY_GDDR6(pMemorySystem->RamType) || IS_MEMORY_GDDR6X(pMemorySystem->RamType))
    {
        pAmapConfParams->numPseudoChannels = 2;
    }
    else if (IS_MEMORY_HBM3(pMemorySystem->RamType))
    {
        pAmapConfParams->numPseudoChannels = memsysGetChannelsPerFBPA_HAL(pMemorySystem);
    }
    else
    {
        pAmapConfParams->numPseudoChannels = 1;
    }
#endif
    return status;
}

/*!
 * @brief Initializes chip dependent swizzle parameters
 *
 * @CbcSwizzleParamsV1 used here to fill in certain parameters.  However, the
 * caller is responsible for making sure all parameters are filled in
 * before using it.
 */
NV_STATUS
memsysGetCbcSwizzleParams_IMPL
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem,
    void         *pCbcSwizzleParameters
)
{
    NV_STATUS              status              = NV_OK;
#ifdef USE_AMAPLIB
    MEMORY_SYSTEM_PRIVATE *pPrivate            = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
    CbcSwizzleParamsV1    *pCbcSwizzleParams   = pCbcSwizzleParameters;

    pCbcSwizzleParams->cbcBaseAddress       = memsysGetCbcBase(pMemorySystem);
    pCbcSwizzleParams->compCacheLineSize    = memsysGetCompCacheLineSize_HAL(pMemorySystem);
    pCbcSwizzleParams->backingStoreStartPA  = pMemorySystem->compbitBackingActualBase;
    pCbcSwizzleParams->backingStoreAllocPA  = pPrivate->compbitBackingBase;
    pCbcSwizzleParams->backingStoreChunkOverfetch =
        memsysComprCachelineFetchAlignment_HAL(pGpu, pMemorySystem);
#endif
    return status;
}

/*!
 * @brief Run time check for Tiled Resource Compression
 * TODO: Move to PDB property.
 */
NvBool
memsysIsTrcEnabled_IMPL
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);

    return ((TRC_ENABLED_PLATFORM) &&
            (!pMemorySystem->bDisableCompbitBacking) &&
            (!(pPrivate->compbitBackingSize == 0)) &&
            (!IS_VIRTUAL(pGpu)) && (!IS_GSP_CLIENT(pGpu)) &&
            (!pGpu->getProperty(pGpu, PDB_PROP_GPU_BROKEN_FB)));
}

NvU32
memsysGetComprPageSize_IMPL(MemorySystem *pMemorySystem)
{
    return NVBIT32(memsysGetComprPageShift_HAL(pMemorySystem));
}

/*!
 * @brief Returns the ctag ids reserved for CBC line evictions.
 * @ref memsysReserveCbcEvictionCtags_HAL
 * @ref NV2080_CTRL_FB_GET_CTAGS_FOR_CBC_EVICTION_PARAMS
 */
NV_STATUS
memsysGetCtagsForCbcEviction_IMPL
(
    POBJGPU                                           pGpu,
    MemorySystem                                     *pMemorySystem,
    NV2080_CTRL_FB_GET_CTAGS_FOR_CBC_EVICTION_PARAMS *pParams
)
{
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);

    NV_ASSERT_OR_RETURN(NULL != pParams, NV_ERR_INVALID_PARAMETER);

    if ((NULL == pPrivate->pResvdCompTags) || (0 == pPrivate->numResvdCtags))
    {
        NV_PRINTF(LEVEL_ERROR, "Reserved ctags unavailable\n");
        NV_ASSERT_OR_RETURN(0, NV_ERR_INVALID_STATE);
    }

    if (pPrivate->numResvdCtags > NV2080_MAX_CTAGS_FOR_CBC_EVICTION)
    {
        NV_PRINTF(LEVEL_ERROR,
                  "Preponderance of reserved ctags 0x%x over array size in params 0x%x\n",
                  pPrivate->numResvdCtags, NV2080_MAX_CTAGS_FOR_CBC_EVICTION);
        NV_ASSERT_OR_RETURN(0, NV_ERR_OUT_OF_RANGE);
    }

    portMemCopy(pParams->pCompTags, NV2080_MAX_CTAGS_FOR_CBC_EVICTION * sizeof(NvU32),
                pPrivate->pResvdCompTags, pPrivate->numResvdCtags * sizeof(NvU32));
    pParams->numCompTags = pPrivate->numResvdCtags;

    return NV_OK;
}

/*!
 * @brief Pause capturing register writes into the GC6 IFR sequence to be
 *        replayed by IFR during GC6 exit.
 *        Pause is a SW only state for a sequencer variable which indicates
 *        the recording is stop for a while, and will be restarted later.
 *
 * The primary goals of this sequence are:
 * 1. Setup basic MMU virtual addressing for PMU.
 * 2. Bootstrap the RM-PMU bootloader located in FB.
 *
 * @returns NV_OK Sequence capturing has started successfully.
 * @returns NV_ERR_INVALID_STATE if sequence was not allocated or ready for capture.
 */
NV_STATUS
memsysGc6PauseBootstrapSeqCapture_IMPL
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    POBJSEQ         pSeq = GPU_GET_SEQ(pGpu);

    NV_ASSERT_OR_RETURN(pMemorySystem->pIfrGc6SeqScript != NULL, NV_ERR_INVALID_STATE);

    //
    // For pausing, we simply stop regwrite capture.
    // The sequence context is preserved.
    //
    NV_ASSERT_OK_OR_RETURN(seqCaptureStop(pGpu, pSeq));
    pMemorySystem->pIfrGc6SeqScript->curSeqState = SEQ_STATE_PAUSED;

    return NV_OK;
}

/*!
 * @brief Restart capturing register writes into the GC6 IFR sequence to be
 *        replayed by IFR during GC6 exit.
 *        Restart is a SW only state for a sequencer variable which indicates
 *        the recording is resumed from a previously paused state.
 *        The PAUSE state prevents from the sequencer variable been closed accidently
 *        which checks for OPEN state.
 *
 * The primary goals of this sequence are:
 * 1. Setup basic MMU virtual addressing for PMU.
 * 2. Bootstrap the RM-PMU bootloader located in FB.
 *
 * @returns NV_OK Sequence capturing has started successfully.
 * @returns NV_ERR_INVALID_STATE if sequence was not allocated or ready for capture.
 */
NV_STATUS
memsysGc6RestartBootstrapSeqCapture_IMPL
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    POBJSEQ pSeq = GPU_GET_SEQ(pGpu);

    NV_ASSERT_OR_RETURN(pMemorySystem->pIfrGc6SeqScript != NULL, NV_ERR_INVALID_STATE);

    if (pMemorySystem->pIfrGc6SeqScript->curSeqState != SEQ_STATE_PAUSED)
    {
        return NV_ERR_INVALID_STATE;
    }

    pMemorySystem->pIfrGc6SeqScript->curSeqState = SEQ_STATE_OPENED;

    // Apply the register filter and start capturing
    seqCaptureStart(pGpu, pSeq, pMemorySystem->pIfrGc6SeqScript, SEQ_CAPTURE_MODE_RECORDING_ONLY);

    // Set mode to write and capture.
    seqCaptureChangeMode(pGpu, pSeq, SEQ_CAPTURE_MODE_RECORDING_AND_REG_WRITES);

    return NV_OK;
}

/*!
 * @brief Start capturing register writes into the GC6 IFR sequence to be
 *        replayed by IFR during GC6 exit.
 *
 * The primary goals of this sequence are:
 * 1. Setup basic MMU virtual addressing for PMU.
 * 2. Bootstrap the RM-PMU bootloader located in FB.
 *
 * @returns NV_OK Sequence capturing has started successfully.
 * @returns NV_ERR_INVALID_STATE if sequence was not allocated or ready for capture.
 */
NV_STATUS
memsysGc6StartBootstrapSeqCapture_IMPL
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    POBJSEQ pSeq = GPU_GET_SEQ(pGpu);

    NV_ASSERT_OR_RETURN(pMemorySystem->pIfrGc6SeqScript != NULL, NV_ERR_INVALID_STATE);

    // Clear current sequence state if any.
    if (SEQ_STATE_IS_CLOSED(pMemorySystem->pIfrGc6SeqScript))
    {
        NV_ASSERT_OK_OR_RETURN(seqClear(pSeq, pMemorySystem->pIfrGc6SeqScript));
    }
    NV_ASSERT_OR_RETURN(SEQ_STATE_IS_CLEARED(pMemorySystem->pIfrGc6SeqScript), NV_ERR_INVALID_STATE);

    // Open sequence for writing.
    NV_ASSERT_OK_OR_RETURN(seqScriptOpen_SCRIPT(pMemorySystem->pIfrGc6SeqScript,
                                                SEQ_FLAGS_RUN_MODE_VIRTUAL |
                                                SEQ_FLAGS_PRE_PMU_BOOTSTRAP));

    // Start capturing registers.
    seqCaptureStart(pGpu, pSeq, pMemorySystem->pIfrGc6SeqScript, SEQ_CAPTURE_MODE_RECORDING_ONLY);

    // Read and capture MMU and page size controls.
    memsysSaveMmuAndPageSizeControls_HAL(pGpu, pMemorySystem);
    memsysRestoreMmuAndPageSizeControls_HAL(pGpu, pMemorySystem);

    // Set mode to write and capture.
    seqCaptureChangeMode(pGpu, pSeq, SEQ_CAPTURE_MODE_RECORDING_AND_REG_WRITES);

    return NV_OK;
}

/*!
 * @brief Stop capturing register writes into the GC6 IFR sequence.
 *
 * @returns NV_OK Sequence capturing has stopped successfully.
 * @returns NV_ERR_INVALID_STATE if sequence was not allocated or capturing.
 */
NV_STATUS
memsysGc6StopBootstrapSeqCapture_IMPL
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    POBJSEQ         pSeq = GPU_GET_SEQ(pGpu);
    Lpwr           *pLpwr;
    PGISLAND       *pPgIsland;

    NV_ASSERT_OR_RETURN(pMemorySystem->pIfrGc6SeqScript != NULL, NV_ERR_INVALID_STATE);

    // Stop regwrite capture.
    NV_ASSERT_OK_OR_RETURN(seqCaptureStop(pGpu, pSeq));

    // Insert STOP and close script.
    NV_ASSERT_OR_RETURN(SEQ_STATE_IS_OPENED(pMemorySystem->pIfrGc6SeqScript), NV_ERR_INVALID_STATE);
    seqScriptInsert_STOP(pMemorySystem->pIfrGc6SeqScript);
    NV_ASSERT_OK_OR_RETURN(seqScriptClose_SCRIPT(pMemorySystem->pIfrGc6SeqScript));

    // Save script to IFR GC6 context buffer.
    NV_ASSERT_OK_OR_RETURN(memsysSaveGc6CtxBuffer_HAL(pGpu, pMemorySystem));

    // Save script to BSI
    if (pGpu->getProperty(pGpu, PDB_PROP_GPU_GC6_ROM_SEQUENCE_ENABLED) &&
        pGpu->getProperty(pGpu, PDB_PROP_GPU_GC6_BSI_BOOTSTRAPS_PMU))
    {
        pLpwr = GPU_GET_LPWR(pGpu);
        if (pLpwr != NULL)
        {
            pPgIsland = pLpwr->pPgIsland;
            pgislandBSIRamCopyBootloaderScript_HAL(pGpu, pPgIsland);
        }
    }
    return NV_OK;
}

/*!
 * @brief Sets the kill pointer at a specific DRAM address
 *
 * Setting the kill ptr at a specific DRAM address, which causes ECC errors
 * for accesses to that address.  ECC errors will continue to trigger during
 * accesses to the address until the kill ptr is explicitly disabled.
 *
 * Only one kill pointer can be set at a time.  Setting a kill pointer will
 * clear the previously set kill pointer.
 *
 */
NV_STATUS
diagapiCtrlCmdFbEccSetKillPtr_IMPL
(
    DiagApi *pDiagApi,
    NV208F_CTRL_FB_ECC_SET_KILL_PTR_PARAMS *pParams
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pDiagApi);
    MemorySystem *pMemorySystem = GPU_GET_MEMORY_SYSTEM(pGpu);

    if (!memsysIsDramEccPrivWriteEnabled_HAL(pGpu, pMemorySystem))
    {
        return NV_ERR_INSUFFICIENT_PERMISSIONS;
    }

    return memsysEccSetWriteKill_HAL(pGpu, pMemorySystem, pParams->errorType, pParams->address, NV_TRUE);
}

/*
 * @brief Sets the write kill at a specific DRAM address
 *
 * Setting the write kill at a specific DRAM address causes the ECC
 * checkbits to not update during writes.  Unsetting the write kill
 * will cause the ECC checkits to behave normally and update during writes.
 *
 * Only one write kill can be set at a time.  Setting a write kill will
 * clear the previously set write kill.
 */
NV_STATUS
diagapiCtrlCmdFbEccSetWriteKill_IMPL
(
    DiagApi *pDiagApi,
    NV208F_CTRL_FB_ECC_SET_WRITE_KILL_PARAMS *pParams
)
{
    POBJGPU pGpu = GPU_RES_GET_GPU(pDiagApi);
    MemorySystem *pMemorySystem = GPU_GET_MEMORY_SYSTEM(pGpu);
    NV208F_CTRL_FB_ERROR_TYPE errorType = pParams->setWriteKill ?
        NV208F_CTRL_FB_ERROR_TYPE_CORRECTABLE : NV208F_CTRL_FB_ERROR_TYPE_NONE;

    return memsysEccSetWriteKill_HAL(pGpu, pMemorySystem, errorType, pParams->address, NV_FALSE);
}

NV_STATUS
memsysConvertVirtualFbpaIndexToPhysical_IMPL
(
    POBJGPU pGpu,
    MemorySystem *pMemorySystem,
    NvU32 inputVirtualIndex,
    NvU32 *pPhysicalIndex
)
{
    NvU32 physIndex, virtIndex, partitionMask;

    memsysGetPartitionMask_HAL(pGpu, pMemorySystem, &partitionMask);

    if (inputVirtualIndex >= nvPopCount32(partitionMask))
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    physIndex = 0;
    virtIndex = 0;

    FOR_EACH_INDEX_IN_MASK(32, physIndex, partitionMask)
    {
        if (virtIndex != inputVirtualIndex)
        {
            virtIndex++;
        }
        else
        {
            break;
        }
    }
    FOR_EACH_INDEX_IN_MASK_END;

    *pPhysicalIndex = physIndex;

    return NV_OK;
}

/*!
 * @brief Handle sysmem NVLink/C2C, NUMA and ATS functionality
 *
 * @param[in] pGpu           OBJGPU pointer
 * @param[in] pMemorySystem  Memory System pointer
 *
 * @return  NV_OK on success
 */
NV_STATUS
memsysSetupCoherentCpuLink_IMPL
(
    POBJGPU       pGpu,
    MemorySystem *pMemorySystem
)
{
    if ((memsysInitAtsTargetAddressRangesUsingOsSuppliedValues_HAL(pGpu, pMemorySystem) == NV_OK) &&
        (memsysIsAtsLocalTargetAddressRangeValid_HAL(pGpu, pMemorySystem)))
    {
        NV_PRINTF(LEVEL_INFO, "ATS supported\n");

        pGpu->setProperty(pGpu, PDB_PROP_GPU_ATS_SUPPORTED, NV_TRUE);
#if !defined(NV_MODS)
        //
        // Disable MIG on platforms that support ATS over NVLink.
        // We don't support NVLink in MIG mode, therefore we disable MIG
        // for platforms where NVLink support is mandatory.
        //
        if (pGpu->getProperty(pGpu, PDB_PROP_GPU_MIG_SUPPORTED))
        {
            NV_PRINTF(LEVEL_INFO, "Overriding MIG mode to disable when ATS is supported\n");
            pGpu->setProperty(pGpu, PDB_PROP_GPU_MIG_SUPPORTED, NV_FALSE);
        }
#endif
    }

    pMemorySystem->bCoherentCpuLinkPresent = NV_TRUE;

    pMemorySystem->bCpuFirmwareEccInterruptHandlerReady = NV_TRUE;

    intrRouteFBInterruptsToSystemFirmware_HAL(pGpu, GPU_GET_INTR(pGpu), NV_TRUE);

    // Apply the Bug 200279966 WAR given the usage of NVLink SYSMEM.
    memsysConfigureSerializeAndCacheVolWar_HAL(pGpu, pMemorySystem, NV_TRUE);

    // Apply bug 2599376 WAR
    memsysBug2599376EarlyWriteAckWar_HAL(pGpu, pMemorySystem);
    return NV_OK;
}

/*!
 * @brief Teardown related to coherent cpu link
 *
 * @param[in] pGpu                 OBJGPU pointer
 * @param[in] pMemorySystem        Memory System pointer
 */
void
memsysTeardownCoherentCpuLink_IMPL
(
    POBJGPU            pGpu,
    MemorySystem      *pMemorySystem
)
{
    pMemorySystem->bCpuFirmwareEccInterruptHandlerReady = NV_FALSE;
    intrRouteFBInterruptsToSystemFirmware_HAL(pGpu, GPU_GET_INTR(pGpu), NV_FALSE);

    memsysSetLTCProbeFilterClean_HAL(pGpu, pMemorySystem);

    pMemorySystem->bCoherentCpuLinkPresent = NV_FALSE;
}


/**
 * @brief Setup ATS range registers for the peers (chiplib configs)
 *
 * @param[in] pGpu           OBJGPU pointer
 * @param[in] pMemorySystem  Memory System pointer
 *
 * @return  NV_OK on success
 */
NV_STATUS
memsysSetupAtsChiplibPeers_IMPL
(
    POBJGPU pGpu,
    MemorySystem *pMemorySystem
)
{
    NV_STATUS status = NV_OK;
    NvU32     addrSysPhys;
    NvU32     addrWidth;
    NvU32     mask;
    NvU32     maskWidth;
    NvU32     granularity;
    NvU32     peerId;

    for (peerId = 0; peerId < NVLINK_MAX_PEERS_SW; peerId++)
    {
        status = osGetAtsTargetAddressRange(pGpu,
                                            &addrSysPhys,
                                            &addrWidth,
                                            &mask,
                                            &maskWidth,
                                            &granularity,
                                            NV_TRUE,
                                            peerId);
        if (status != NV_OK)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "Failed to retrieve OS-supplied values from CPU model!\n");
            continue;
        }

        NV_PRINTF(LEVEL_INFO,
                  "For peer %d, status=0x%x, addrSysPhys=0x%X, "
                  "addrWidth=0x%X, mask=0x%X, maskWidth=0x%X, granularity=0x%X\n",
                  peerId, status, addrSysPhys, addrWidth, mask,
                  maskWidth, granularity);

        status = memsysSetAtsTargetAddressRange_HAL(pGpu,
                                                pMemorySystem,
                                                addrSysPhys,
                                                addrWidth,
                                                mask,
                                                maskWidth,
                                                granularity,
                                                NV_TRUE,
                                                peerId);
        if (status != NV_OK)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "Failed to flush OS-supplied values to HW!\n");
            NV_ASSERT(0);
            return status;
        }
    }

    return NV_OK;
}

/**
 * @brief Provides an opportunity to register some IntrService during intrStateInit.
 */
void
memsysRegisterIntrService_IMPL
(
    OBJGPU            *pGpu,
    MemorySystem      *pMemorySystem,
    IntrServiceRecord pRecords[MC_ENGINE_IDX_MAX]
)
{
    NvU16 engineIdx = MC_ENGINE_IDX_FB;

    NV_ASSERT(pRecords[engineIdx].pInterruptService == NULL);
    pRecords[engineIdx].pInterruptService = staticCast(pMemorySystem, IntrService);

    engineIdx = MC_ENGINE_IDX_FBHUB;

    NV_ASSERT(pRecords[engineIdx].pInterruptService == NULL);
    pRecords[engineIdx].pInterruptService = staticCast(pMemorySystem, IntrService);

    engineIdx = MC_ENGINE_IDX_LTC;

    NV_ASSERT(pRecords[engineIdx].pInterruptService == NULL);
    pRecords[engineIdx].pInterruptService = staticCast(pMemorySystem, IntrService);
}

/**
 * @brief Services the stall interrupt.
 *
 * @returns Zero, or any implementation-chosen nonzero value. If the same nonzero value is returned enough
 *          times the interrupt is considered stuck.
 */
NvU32
memsysServiceInterrupt_IMPL
(
    OBJGPU *pGpu,
    MemorySystem *pMemorySystem,
    IntrServiceServiceInterruptArguments *pParams
)
{
    Intr *pIntr = GPU_GET_INTR(pGpu);

    NV_ASSERT_OR_RETURN(pParams != NULL, 0);

    switch (pParams->engineIdx)
    {
        case MC_ENGINE_IDX_FB:
        {
            return memsysServiceFBPA_HAL(pGpu, pMemorySystem);
        }
        case MC_ENGINE_IDX_LTC:
        {
            return memsysServiceLTC_HAL(pGpu, pMemorySystem);
        }
        case MC_ENGINE_IDX_FBHUB:
        {
            NvU32 fbhubVector = intrGetVectorFromEngineId(pGpu, pIntr,
                                                            MC_ENGINE_IDX_FBHUB,
                                                            NV_FALSE);

            //
            // Bug 3285788: GSP-RM needs to clear ERR_CONT vectors in CPU-RM's tree.
            // Otherwise, once the interrupts happen once, they will stay pending
            // if they are pulse-based
            //
            intrClearCpuLeafVector_HAL(pGpu, pIntr, fbhubVector, NULL);

            return memsysServiceFbHub_HAL(pGpu, pMemorySystem);
        }
        default:
        {
            NV_ASSERT_FAILED("Invalid engineIdx");
            return 0;
        }
    }
}

/*!
 * @brief Convert partition local FBP Id to physical ID
 */
NV_STATUS
memsysGetPhysicalFBPIdFromLocal_PHYSICAL
(
    OBJGPU *pGpu,
    MemorySystem *pMemorySystem,
    NvU32 localId,
    NvU32 *pPhysId,
    KERNEL_MIG_GPU_INSTANCE *pKernelMIGGpuInstance
)
{
    NvU32 idx = 0;
    NvU32 setBitCount = 0;

    // Find the bit position of setbit at local index
    FOR_EACH_INDEX_IN_MASK(64, idx, pKernelMIGGpuInstance->pMIGGpuInstance->physFbpMask)
    {
        if (setBitCount == localId)
        {
            *pPhysId = idx;
            return NV_OK;
        }
        setBitCount++;
    }
    FOR_EACH_INDEX_IN_MASK_END

    return NV_ERR_INVALID_ARGUMENT;
}

/*!
 * @brief   get poisoned flag from a given MIG instance
 *
 * @param[IN]   pGpu
 * @param[IN]   pMemorySystem
 * @param[IN]   ref              MIG Instance reference
 */
NvBool
memsysIsMIGInstancePoisoned_IMPL
(
    OBJGPU *pGpu,
    MemorySystem *pMemorySystem,
    MIG_INSTANCE_REF ref
)
{
    MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);

    NV_ASSERT_OR_RETURN(ref.pKernelMIGGpuInstance!= NULL, NV_FALSE);
    NV_ASSERT_OR_RETURN(ref.pKernelMIGGpuInstance->pMIGGpuInstance != NULL, NV_FALSE);

    return ref.pKernelMIGGpuInstance->pMIGGpuInstance->bPartitionPoisoned ||   // GPU Instance level LTC poison flag
            pPrivate->bLtcPoisonError ||                                       // GPU level LTC poison flag.
            pPrivate->bFbHubPoisonError;                                       // GPU level FBHUB poison flag.
}

/*!
 * @brief   set poisoned flag for a given MIG instance
 *
 * @param[IN]   pGpu
 * @param[IN]   pMemorySystem
 * @param[IN]   ref             MIG instance reference
 */
void
memsysSetMIGInstancePoisoned_IMPL
(
    OBJGPU *pGpu,
    MemorySystem *pMemorySystem,
    MIG_INSTANCE_REF ref
)
{
    NV_ASSERT_OR_RETURN_VOID(ref.pKernelMIGGpuInstance != NULL);
    NV_ASSERT_OR_RETURN_VOID(ref.pKernelMIGGpuInstance->pMIGGpuInstance != NULL);
    ref.pKernelMIGGpuInstance->pMIGGpuInstance->bPartitionPoisoned = NV_TRUE;
}

/*!
 * @brief Create and return LTS mask for a specific partition
 *
 * @param[in] pGpu
 * @param[in] pMemorySystem
 * @param[in] swizzId
 * @param[in] pLtsMask              256 bit LTS mask provided in 32 bit array
 * @param[in/Out] pLtsMaskArrCount  Number of elements in LTS mask array
 */
NV_STATUS
memsysGetPartitionLtsMask_IMPL
(
    OBJGPU       *pGpu,
    MemorySystem *pMemorySystem,
    NvU32         swizzId,
    NvU32        *pLtsMask,
    NvU32        *pLtsMaskArrCount
)
{
#if RMCFG_MODULE_ENABLED(FECS)
    NV_STATUS rmStatus = NV_OK;
    NvU32 maxLTSPerLTC = memsysGetLTSPerLTCCount_HAL(pGpu, pMemorySystem, LTC_INDEX_FOR_NONFS_LTS_COUNT);
    NvU32 numLTSPerLTC;
    NvU32 numMaxLTC = gpuGetLitterValues_HAL(pGpu, NV2080_CTRL_GR_INFO_INDEX_LITTER_NUM_LTCS);
    NvU32 numMaxLTSArrCount;
    NvU32 logicalLTSMask[FECS_PARTITION_LTS_MASK / NV_NBITS_IN_TYPE(NvU32)] = {0};
    NvU32 bitIdx = 0;
    NvU32 activeLtcCount = 0;
    NvU64 logicalLTCMask = 0;
    NvU64 sliceMask = 0;
    NvBool bLtsFSEnabled = pMemorySystem->getProperty(pMemorySystem, PDB_PROP_MEMSYS_LTS_FLOORSWEEPING_CAPABLE);
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    // Return early on systems where MIG is not supported
    if (!kmigmgrIsMIGSupported(pGpu, pKernelMIGManager))
    {
        return NV_OK;
    }

    NV_ASSERT_OR_RETURN(pLtsMask != NULL, NV_ERR_INVALID_ARGUMENT);
    NV_ASSERT_OR_RETURN((numMaxLTC != 0) && (maxLTSPerLTC != 0), NV_ERR_INVALID_STATE);
    numMaxLTSArrCount = ((numMaxLTC * maxLTSPerLTC) / NV_NBITS_IN_TYPE(NvU32));

    // Sanity check that mask should not be more than 256-bit
    NV_ASSERT_OR_RETURN((NV_ARRAY_ELEMENTS(logicalLTSMask) >= numMaxLTSArrCount) &&
                        (*pLtsMaskArrCount >= numMaxLTSArrCount),
                        NV_ERR_INVALID_STATE);

    // Memory partitioning check also covers MIGEnabled
    if (kmigmgrIsMIGMemPartitioningEnabled(pGpu, pKernelMIGManager) ||
        (IS_MIG_IN_USE(pGpu) && bLtsFSEnabled) )
    {
        rmStatus = NV_ERR_NOT_SUPPORTED;

#ifdef USE_AMAPLIB
        MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
        rmStatus = NV_OK;

        //
        // Create logical LTS mask consider all LTCs
        // On 0FB, the AMAPLib is not configured. So, skip if amaplib is not configured.
        //
        if (pPrivate->pAmapConf == NULL)
        {
            NV_PRINTF(LEVEL_ERROR,
                      "AMAP lib is not initialized. Cannot provide LTS masks\n");
            return NV_ERR_NOT_SUPPORTED;
        }

        // Get logical LTC slices mask and LTS mask and expand it
        getLtcMaskFromSwizidV1(pPrivate->pAmapConf, swizzId, (uint64_t *)&logicalLTCMask);

        NV_ASSERT_OR_RETURN(logicalLTCMask != 0, NV_ERR_INVALID_STATE);

        //
        // Get the non-floorsweeping aware LTS per LTC mask for the case that that LTS FS is not enabled
        // on the chip.
        //
        getSliceMaskFromSwizidV1(pPrivate->pAmapConf, swizzId, (uint64_t *)&sliceMask);

        FOR_EACH_INDEX_IN_MASK(64, bitIdx, logicalLTCMask)
        {
            NvU32 shift = (bitIdx * maxLTSPerLTC);

            // Grab LTS floorsweeping aware mask per LTC if the feature is enabled
            if (bLtsFSEnabled)
            {
                getSliceMaskFromSwizidPerLTCV1(pPrivate->pAmapConf, swizzId, bitIdx, (uint64_t *)&sliceMask);
            }

            NV_ASSERT_OR_RETURN((shift / NV_NBITS_IN_TYPE(NvU32) < NV_ARRAY_ELEMENTS(logicalLTSMask)),
                                NV_ERR_INVALID_STATE);
            logicalLTSMask[shift / NV_NBITS_IN_TYPE(NvU32)] |= (sliceMask << (shift % NV_NBITS_IN_TYPE(NvU32)));
        }
        FOR_EACH_INDEX_IN_MASK_END


#else
        return rmStatus;
#endif
    }
    else
    {
        // All LTCs and LTSs can be used with no MIG
        activeLtcCount = memsysGetActiveLTCCount_HAL(pGpu, pMemorySystem);
        NV_ASSERT_OR_RETURN(activeLtcCount < 32, NV_ERR_INVALID_STATE);
        logicalLTCMask = NVBIT32(activeLtcCount) - 1;

        NV_ASSERT_OR_RETURN(logicalLTCMask != 0, NV_ERR_INVALID_STATE);

        FOR_EACH_INDEX_IN_MASK(64, bitIdx, logicalLTCMask)
        {
            numLTSPerLTC = memsysGetLTSPerLTCCount_HAL(pGpu, pMemorySystem, bitIdx);
            sliceMask = NVBIT32(numLTSPerLTC) - 1;
            NV_ASSERT_OR_RETURN(sliceMask != 0, NV_ERR_INVALID_STATE);

            NvU32 shift = (bitIdx * maxLTSPerLTC);
            NV_ASSERT_OR_RETURN((shift / NV_NBITS_IN_TYPE(NvU32) < NV_ARRAY_ELEMENTS(logicalLTSMask)),
                                NV_ERR_INVALID_STATE);
            logicalLTSMask[shift / NV_NBITS_IN_TYPE(NvU32)] |= (sliceMask << (shift % NV_NBITS_IN_TYPE(NvU32)));
        }
        FOR_EACH_INDEX_IN_MASK_END
    }

    *pLtsMaskArrCount = numMaxLTSArrCount;
    portMemCopy(pLtsMask, sizeof(NvU32) * numMaxLTSArrCount,
                &logicalLTSMask[0], sizeof(NvU32) * numMaxLTSArrCount);

    return rmStatus;
#else
    return NV_ERR_NOT_SUPPORTED;
#endif
}

/*!
 * Helper function which returns the local LTC mask of a given FBP
 * in MIG case with valid partition subscription.
 * Invalid in legacy or no partition attribution.
 *
 * @param[in] pGpu
 * @param[in] pMemorySystem
 * @param[in] hClient
 * @param[in] fbpIndex Index of the FBP to get LTC info for
 * @param[out] pLtcEnMask mask of active LTCs for the given FBP
 */
NV_STATUS
memsysGetPartitionLTCsForFBP_IMPL
(
    OBJGPU       *pGpu,
    MemorySystem *pMemorySystem,
    NvHandle      hClient,
    NvU32         fbpIndex,
    NvU32        *pLtcEnMask
)
{
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);
    MIG_INSTANCE_REF ref;
    NvU32 physFbpIndex = 0;
    NvU32 numActiveLTCsPerFBP;
    NvU32 numLitterLTCsPerFBP;

    if (pLtcEnMask == NULL)
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    *pLtcEnMask = 0;

    if (!IS_MIG_ENABLED(pGpu) ||
        kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, hClient))
    {
        // This shouldn't be called with legacy or without attribution
        return NV_ERR_INVALID_STATE;
    }

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        kmigmgrGetInstanceRefFromClient(pGpu, pKernelMIGManager, hClient, &ref));

    // Fail invalid FBP index
    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        memsysGetPhysicalFBPIdFromLocal_HAL(pGpu, pMemorySystem, fbpIndex, &physFbpIndex, ref.pKernelMIGGpuInstance));

    numActiveLTCsPerFBP = nvPopCount32(memsysGetActiveLTCsForFBP_HAL(pGpu, pMemorySystem, physFbpIndex));
    numLitterLTCsPerFBP = gpuGetLitterValues_HAL(pGpu, NV2080_CTRL_GR_INFO_INDEX_LITTER_NUM_LTCS) /
                          gpuGetLitterValues_HAL(pGpu, NV2080_CTRL_GR_INFO_INDEX_LITTER_NUM_FBPS);

    // Make sure no LTC's are floorswept within a FBP.
    if (!IS_EMULATION(pGpu))
    {
        NV_ASSERT_OR_RETURN(numActiveLTCsPerFBP == numLitterLTCsPerFBP, NV_ERR_NOT_SUPPORTED);
    }
    else
    {
        NV_CHECK(LEVEL_WARNING, numActiveLTCsPerFBP == numLitterLTCsPerFBP);
    }

    *pLtcEnMask = (ref.pKernelMIGGpuInstance->pMIGGpuInstance->physLtcMask >> (physFbpIndex * numLitterLTCsPerFBP)) & (NVBIT32(numLitterLTCsPerFBP) - 1);

    // Return local IDs only
    *pLtcEnMask = NVBIT32(nvPopCount64(*pLtcEnMask)) - 1;

    return NV_OK;
}

/*!
 * Helper function which returns the physical LTC mask of a given FBP.
 * Note that the function doesn't return local mask but merely returns the relevant global physical mask.
 * Invalid in legacy or no partition attribution.
 *
 * @param[in] pGpu
 * @param[in] pMemorySystem
 * @param[in] hClient
 * @param[in] fbpIndex Index of the FBP to get LTC info for
 * @param[in] swizzId swizzId of the partition
 * @param[out] pLtcEnMask mask of active LTC for the given FBP
 */
NV_STATUS
memsysProfilerMonGetPartitionLTCsForFBP_IMPL
(
    OBJGPU       *pGpu,
    MemorySystem *pMemorySystem,
    NvHandle      hClient,
    NvU32         fbpIndex,
    NvU32         swizzId,
    NvU32        *pLtcEnMask
)
{
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);
    NvU32 ltcPerFbpCount;
    NvU64 mask;
    KERNEL_MIG_GPU_INSTANCE *pKernelMIGGpuInstance = NULL;

    if (pLtcEnMask == NULL)
    {
        return NV_ERR_INVALID_ARGUMENT;
    }

    *pLtcEnMask = 0;

    // Check if device profiling is enabled
    if (!IS_MIG_ENABLED(pGpu) ||
        !kmigmgrIsClientUsingDeviceProfiling(pGpu, pKernelMIGManager, hClient))
    {
        NV_PRINTF(LEVEL_ERROR, "This API is not supported when device profiling is disabled, use NV2080_CTRL_FB_FS_INFO_LTC_MASK instead\n");
        return NV_ERR_NOT_SUPPORTED;
    }

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
                          kmigmgrGetGPUInstanceInfo(pGpu, pKernelMIGManager, swizzId, &pKernelMIGGpuInstance));
    // Fail invalid FBP index
    NV_CHECK_OR_RETURN(LEVEL_SILENT, pKernelMIGGpuInstance->pMIGGpuInstance->physFbpMask & NVBIT64(fbpIndex), NV_ERR_INVALID_ARGUMENT);

    ltcPerFbpCount = memsysGetLTCPerFBPCount_HAL(pGpu, pMemorySystem);
    mask = NVBIT64(ltcPerFbpCount) - 1;
    *pLtcEnMask = ((pKernelMIGGpuInstance->pMIGGpuInstance->physLtcMask >> (fbpIndex * ltcPerFbpCount)) & mask);

    return NV_OK;
}

/*!
 * @brief Get SwizzId from ltc partition and ltc slice if SMC memory
 * partitioning is enabled.
 *
 * @param[in]  pGpu
 * @param[in]  pMemorySystem
 * @param[in]  ltc           The Logical LTC targetted
 * @param[in]  slice         The slice within that LTC targetted
 * @param[out] pSwizzId      SwizzId is returned in this
 */
NV_STATUS
memsysGetSwizzIdFromLtcSlice_IMPL
(
    OBJGPU *pGpu,
    MemorySystem *pMemorySystem,
    NvU32 ltc,
    NvU32 slice,
    NvU32 *pSwizzId
)
{
    KernelMIGManager *pKernelMIGManager = GPU_GET_KERNEL_MIG_MANAGER(pGpu);

    *pSwizzId = KMIGMGR_SWIZZID_INVALID;

    //
    // SwizzId is non-zero only when memory partitioning is enabled.
    // This check is required, since Amaplib API getSwizidFromL2Location()
    // returns only non-zero swizzId's.
    //
    if (kmigmgrIsMIGMemPartitioningEnabled(pGpu, pKernelMIGManager))
    {
#ifdef USE_AMAPLIB
        MEMORY_SYSTEM_PRIVATE *pPrivate = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);
        MemParamsV1 memParams = {0};
        XbarParamsV1 xbarParams = {0};

        // On 0FB, the AMAPLib is not configured. So, cannot retrieve swizzId using Amaplib.
        NV_ASSERT_OR_RETURN(pPrivate->pAmapConf != NULL, NV_ERR_INVALID_STATE);

        // AMAPLib expects logical LTC index
        xbarParams.partition = ltc;
        xbarParams.slice = slice;
        memParams.aperture = APERTURE_LOCAL;

        // Get SMC Partition ID from Logical LTC, Slice
        *pSwizzId = getSwizidFromL2Location(pPrivate->pAmapConf, &memParams, &xbarParams);
#endif
        NV_ASSERT_OR_RETURN((*pSwizzId != KMIGMGR_SWIZZID_INVALID), NV_ERR_INVALID_STATE);
    }
    else if (IS_MIG_IN_USE(pGpu))
    {
        // Return 0 as GPU partitioning is on and no memory partitioning i.e. swizziD-0
        *pSwizzId = 0;
    }

    return NV_OK;
}

/*!
 * @brief Convert partition local LTC Id to physical ID
 */
NV_STATUS
memsysGetPhysicalLTCIdFromLocal_PHYSICAL
(
    OBJGPU *pGpu,
    MemorySystem *pMemorySystem,
    NvU32 localId,
    NvU32 *pPhysId,
    KERNEL_MIG_GPU_INSTANCE *pKernelMIGGpuInstance
)
{
    NvU32 idx = 0;
    NvU32 setBitCount = 0;

    // Find the bit position of setbit at local index
    FOR_EACH_INDEX_IN_MASK(64, idx, pKernelMIGGpuInstance->pMIGGpuInstance->physLtcMask)
    {
        if (setBitCount == localId)
        {
            *pPhysId = idx;
            return NV_OK;
        }
        setBitCount++;
    }
    FOR_EACH_INDEX_IN_MASK_END
    return NV_ERR_INVALID_ARGUMENT;
}

NvBool
memsysIsZbcTableReferenced_IMPL
(
    OBJGPU           *pGpu,
    MemorySystem     *pMemorySystem
)
{
    if (pMemorySystem->bPfZbcSurfacesExist || pMemorySystem->zbcObjects != 0)
        return NV_TRUE;

#if RMCFG_MODULE_ENABLED(VGPUMGR) && (!RMCFG_FEATURE_ENABLED(VGPU_GSP_PLUGIN_OFFLOAD) || !RMCFG_FEATURE_ENABLED(KERNEL_RM))
    {
        OBJVGPUMGR    *pVgpuMgr     = SYS_GET_VGPUMGR(SYS_GET_INSTANCE());
        NvU32          pgpuIndex;

        if (vgpuMgrGetPgpuIndex(pVgpuMgr, pGpu->gpuId, &pgpuIndex) == NV_OK)
        {
            PHYS_GPU_INFO    *pPhysGpuInfo = &pVgpuMgr->pgpuInfo[pgpuIndex];
            HOST_VGPU_DEVICE *pHostVgpuDevice;

            for (pHostVgpuDevice = listHead(&(pPhysGpuInfo->listHostVgpuDeviceHead));
                 pHostVgpuDevice != NULL;
                 pHostVgpuDevice = listNext(&(pPhysGpuInfo->listHostVgpuDeviceHead), pHostVgpuDevice))
            {
                if (pHostVgpuDevice->bZbcSurfacesExist)
                    return NV_TRUE;
            }
        }
    }
#endif

    return NV_FALSE;
}

void
memsysFlushZBCTableIfRequired_IMPL
(
    OBJGPU           *pGpu,
    MemorySystem     *pMemorySystem
)
{
    MEMORY_SYSTEM_PRIVATE *pPrivate         = MEMORY_SYSTEM_GET_PRIVATE(pMemorySystem);

    NV_PRINTF(LEVEL_INFO, "color idx=0x%x, 0x%x, depth idx=0x%x, 0x%x, stencil idx=0x%x, 0x%x\n",
              pPrivate->maxIndexDefaultColor, pPrivate->maxIndexUsedColor,
              pPrivate->maxIndexDefaultDepth, pPrivate->maxIndexUsedDepth,
              pPrivate->maxIndexDefaultStencil, pPrivate->maxIndexUsedStencil);

    //
    // Only flush ZBC store when zbcObjects and zbcSurfaces are all freed and
    // if there is any ZBC entry got added to the ZBC store
    //
    if (memsysIsZbcTableReferenced(pGpu, pMemorySystem))
        return;

    if (pPrivate->maxIndexUsedColor   <= pPrivate->maxIndexDefaultColor &&
        pPrivate->maxIndexUsedDepth   <= pPrivate->maxIndexDefaultDepth &&
        pPrivate->maxIndexUsedStencil <= pPrivate->maxIndexDefaultStencil)
    {
        return;
    }

    NV_ASSERT_OK(memsysFlushZBCTable_HAL(pGpu, pMemorySystem, NV_FALSE));
}

/*!
 * Initializes base and stride values for LTC (unicast + broadcast) apertures
 * based on arch specific values.
 *
 * @param[in] pGpu          pointer for OBJGPU instance.
 * @param[in] pMemorySystem pointer for MemorySystem instance
 * @return NV_ERR_NOT_SUPPORTED when called for an unsupported arch or in CPU-RM.
 */
static NV_STATUS
_memsysInitLtcApertures
(
    OBJGPU *pGpu,
    MemorySystem *pMemorySystem
)
{
    NvU32 ltcIndex;
    NvU32 ltcBase;
    NvU32 ltcsBase;
    NvU32 ltcStride;

    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR,
        memsysGetLtcApertureInfo_HAL(pGpu, pMemorySystem, &ltcBase, &ltcsBase, &ltcStride));

    // Initialize the broadcast aperture.
    NV_CHECK_OK_OR_RETURN(LEVEL_ERROR, ioaccessInitIOAperture(&pMemorySystem->pLtcApertures[pMemorySystem->ltcApertureCount - 1],
        pGpu->pIOApertures[DEVICE_INDEX_GPU], NULL, ltcsBase, ltcStride));

    // Initialize unicast apertures.
    for (ltcIndex = 0; ltcIndex < (pMemorySystem->ltcApertureCount - 1); ltcIndex++)
    {
        NV_CHECK_OK_OR_RETURN(LEVEL_ERROR, ioaccessInitIOAperture(&(pMemorySystem->pLtcApertures[ltcIndex]),
            pGpu->pIOApertures[DEVICE_INDEX_GPU], NULL, ltcBase, ltcStride));

        ltcBase += ltcStride;
    }

    return NV_OK;
}

/*!
 * Allocates and initializes LTC Apertures.
 *
 * @param[in] pGpu          pointer for OBJGPU instance.
 * @param[in] pMemorySystem pointer for MemorySystem instance.
 * @return NV_ERR_NO_MEMORY     if memory allocation fails,
 *         NV_ERR_NOT_SUPPORTED if called for an unsupported arch.
 *         NV_OK upon success.
 */
NV_STATUS memsysConstructLtcApertures_IMPL
(
    OBJGPU *pGpu,
    MemorySystem *pMemorySystem
)
{
    IO_APERTURE *pLtcApertures;

    //
    // Count will include unicast apertures and the broadcast aperture - the extra 1 is for broadcast.
    // TODO: lkishore/akshatam: extend this logic to account for floorsweeping as well and consider corner cases.
    //
    pMemorySystem->ltcApertureCount = gpuGetLitterValues_HAL(pGpu, NV2080_CTRL_GR_INFO_INDEX_LITTER_NUM_LTCS) + 1;

    //
    // Allocate LTC IO Apertures
    //
    // for eg., For a gpu with 24 LTCs, the number of apertures created will be 25 which
    // includes the broadcast register aperture. It can be visualized as below -
    //
    // +----------+-------+--------+--------+--------+---------+-------+---------------+
    // | Aperture | LTC0  |  LTC1  |  LTC2  |  LTC3  | ....... | LTC23 | LTCS broadcast|
    // +----------+-------+--------+--------+--------+---------+-------+---------------+
    // | Index    | 0     | 1      | 2      | 3      | ....... | 23    | 24            |
    // +----------+-------+--------+--------+--------+---------+-------+---------------+
    //
    pLtcApertures = portMemAllocNonPaged(sizeof(*pLtcApertures) * pMemorySystem->ltcApertureCount);
    NV_CHECK_OR_RETURN(LEVEL_ERROR, pLtcApertures != NULL, NV_ERR_NO_MEMORY);
    portMemSet(pLtcApertures, 0, sizeof(*pLtcApertures) * pMemorySystem->ltcApertureCount);

    pMemorySystem->pLtcApertures = pLtcApertures;

    return _memsysInitLtcApertures(pGpu, pMemorySystem);
}

/*!
 * Accessor for LTC apertures.
 *
 * @param[in] pGpu          pointer for OBJGPU instance.
 * @param[in] pMemorySystem pointer for MemorySystem instance.
 * @param[in] ltcIndex      Index of the required aperture, values can be [0-n] or LTC_BROADCAST_INDEX.
 * @param[out] pLtcAperture pointer to the aperture.
 * @return NV_ERR_OBJECT_NOT_FOUND for an invalid index,
 *         NV_OK upon success.
 */
NV_STATUS memsysGetLtcAperture_IMPL
(
    OBJGPU *pGpu,
    MemorySystem *pMemorySystem,
    NvU32 ltcIndex,
    IO_APERTURE **pLtcAperture
)
{
    // Broadcast aperture is always the last element in the array.
    NvU32 bcApertureIndex = pMemorySystem->ltcApertureCount - 1;

    NV_ASSERT_OR_RETURN(pMemorySystem->pLtcApertures != NULL, NV_ERR_INVALID_STATE);

    // Check if it's one of the unicast indices
    if (ltcIndex < bcApertureIndex)
    {
        *pLtcAperture = &pMemorySystem->pLtcApertures[ltcIndex];
    }
    // Or a broadcast index...
    else if (ltcIndex == LTC_BROADCAST_INDEX)
    {
        *pLtcAperture = &pMemorySystem->pLtcApertures[bcApertureIndex];
    }
    else
    {
        NV_ASSERT(ltcIndex < pMemorySystem->ltcApertureCount);
        return NV_ERR_OBJECT_NOT_FOUND;
    }

    return NV_OK;
}

/*!
 * Releases the memory for LTC apertures.
 *
 * @param[in] pGpu          pointer for OBJGPU instance.
 * @param[in] pMemorySystem pointer for MemorySystem instance.
 */
void memsysDestructLtcApertures_IMPL(OBJGPU *pGpu, MemorySystem *pMemorySystem)
{
    portMemFree(pMemorySystem->pLtcApertures);
    pMemorySystem->pLtcApertures = NULL;
    pMemorySystem->ltcApertureCount = 0;
}
