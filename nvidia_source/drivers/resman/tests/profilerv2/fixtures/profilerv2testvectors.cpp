/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2021 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#include "gtest/gtest.h"
#include "Env.h"
#include "Logger.h"
#include "rmapi/RmApiWrap.h"
#include "../profilerapi/profilerv2.h"
#include "rmapi/AllocObjectHelper.h"

#include "nvRmApi.h"
#include "nvmisc.h"
#include "ctrl/ctrl2080.h"
#include "ctrl/ctrlb0cc.h"
#include "ctrl/ctrlb1cc.h"
#include "ctrl/ctrlb2cc.h"
#include "class/cl9097.h"
#include "class/cl0071.h"
#include "class/cl90f1.h"

#include "volta/gv100/dev_perf.h"
#include "volta/gv100/pm_signals.h"

#include "profilerv2testfixture.h"
#include "profilerv2environment.h"
#include "profilerv2testcommon.h"
#include "../hal/pmhal.h"
#include <future>

#if NVOS_IS_UNIX
#include "sys/mman.h"
#include "fcntl.h"
#endif

using namespace RmApi;
using namespace PmHal;
using namespace Log;

static inline void __validateRegopsWithFailure(RegopsWithExpectations regopsWithExpectations, NV_STATUS status, NVB0CC_REGOPS_MODE mode, NvBool allPassed);
static inline void __validateRegopsNoFailure(RegopsWithExpectations regopsWithExpectations, NV_STATUS status, NVB0CC_REGOPS_MODE mode, NvBool allPassed);

PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerMultipleConstruction_SAME_TYPE)
{
    ProfilingParams profilingParams = GetParam();

    Profilerv2SPtr profiler2;

    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    if (profilingParams.privLevel == USER_PRIV_LEVEL_ADMIN)
    {
        osRestoreAdminPrivileges();
    }

    try
    {
        profiler2 = std::make_shared<Profilerv2>(device, subdevice, gen->newObjectHandle());
    } 
    catch (const std::runtime_error& e)
    {
        log.write(e.what());
    }

    if (profilingParams.privLevel == USER_PRIV_LEVEL_ADMIN)
    {
        osDropAdminPrivileges();
    }
    ASSERT_TRUE(profiler2.get() == nullptr);
}

PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerApisSmokeTest)
{
    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    NvBool ctxsw = isHwpmCtxsw();
    NvBool pmaChannelCtxsw = NV_FALSE;

    // skip test on gpu pre GV100
    if (arch < NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100)
    {
        return;
    }

    NvU32 pmaChannelIdx;
    NvU64 sizePmaBuffer = 0x1000;
    PhysAllocParams allocParams = PhysAllocParams()
                                    .setLocation(PhysLocation::SysMem)
                                    .setCpuCaching(CpuCaching::Cached);
    SPtr<PhysMemory> physAllocPmaBuffer = std::make_shared<PhysMemory>(device, gen->newObjectHandle(), allocParams, sizePmaBuffer);

    NvU64 sizeMemBytesBuffer = 0x1000;
    PhysAllocParams allocParams2 = PhysAllocParams()
                                    .setLocation(PhysLocation::SysMem)
                                    .setUserReadOnly(true)
                                    .setCpuCaching(CpuCaching::Cached);
    SPtr<PhysMemory> physAllocMemBytesBuffer = std::make_shared<PhysMemory>(device, gen->newObjectHandle(), allocParams2, sizeMemBytesBuffer);


    {    
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->reserveHwpmLegacy(ctxsw));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->allocPmaStream(physAllocPmaBuffer->getObjectHandle(), sizePmaBuffer, physAllocMemBytesBuffer->getObjectHandle(), pmaChannelCtxsw, pmaChannelIdx));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());
    }

    {
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->unbind());
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->releaseHwpmLegacy());
    }
}

PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerApisPmaChannelReallocTest)
{
    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    NvBool ctxsw = isHwpmCtxsw();
    NvBool pmaChannelCtxsw = NV_FALSE;

    // skip test on gpu pre GV100
    if (arch < NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100)
    {
        return;
    }

    NvU32 pmaChannelIdx;
    NvU64 sizePmaBuffer = 0x1000;
    PhysAllocParams allocParams = PhysAllocParams()
                                    .setLocation(PhysLocation::SysMem)
                                    .setCpuCaching(CpuCaching::Cached);
    SPtr<PhysMemory> physAllocPmaBuffer = std::make_shared<PhysMemory>(device, gen->newObjectHandle(), allocParams, sizePmaBuffer);

    NvU64 sizeMemBytesBuffer = 0x1000;
    PhysAllocParams allocParams2 = PhysAllocParams()
                                    .setLocation(PhysLocation::SysMem)
                                    .setUserReadOnly(true)
                                    .setCpuCaching(CpuCaching::Cached);
    SPtr<PhysMemory> physAllocMemBytesBuffer = std::make_shared<PhysMemory>(device, gen->newObjectHandle(), allocParams2, sizeMemBytesBuffer);


    {    
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->reserveHwpmLegacy(ctxsw));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->allocPmaStream(physAllocPmaBuffer->getObjectHandle(), sizePmaBuffer, physAllocMemBytesBuffer->getObjectHandle(), pmaChannelCtxsw, pmaChannelIdx));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->freePmaStream(pmaChannelIdx));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->allocPmaStream(physAllocPmaBuffer->getObjectHandle(), sizePmaBuffer, physAllocMemBytesBuffer->getObjectHandle(), pmaChannelCtxsw, pmaChannelIdx));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());
    }

    {
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->unbind());
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->releaseHwpmLegacy());
    }
}


PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerHwpmLegacyRegopTest)
{
    NV_STATUS status;
    NvBool allPassed;
    RegopsWithExpectations regopsWithExpectations;

    ProfilingParams profilingParams = GetParam();

    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    NvBool ctxsw = isHwpmCtxsw();

    NvBool admin = NV_FALSE;
    if (profilingParams.privLevel == USER_PRIV_LEVEL_ADMIN)
    {
        admin = NV_TRUE;
    }

    // skip test on gpu pre GV100
    if (arch < NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100)
    {
        return;
    }

    {    
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->reserveHwpmLegacy(ctxsw));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());
    }

    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getHwpmLegacyRegopsWithExpectation(NV2080_CTRL_GPU_REG_OP_READ_32, regopType, NV_TRUE, regopsWithExpectations));
    status = profiler->execRegops(regopsWithExpectations.regops, mode, allPassed);
    if (partition && execPartition->m_description.m_ceCount < partition->m_description.m_ceCount)
    {
        __validateRegopsWithFailure(regopsWithExpectations, status, mode, allPassed);
    }
    else
    {
        __validateRegopsNoFailure(regopsWithExpectations, status, mode, allPassed);
    }

    // only do this test when ctxsw is on and client is not an admin.
    if (ctxsw && !admin)
    {
        regopsWithExpectations.regops.clear();
        regopsWithExpectations.expectations.clear();
        ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getWhitelistCtxswCombinationRegisters(regopsWithExpectations, ctxsw));
        status = profiler->execRegops(regopsWithExpectations.regops, mode, allPassed);
        __validateRegopsWithFailure(regopsWithExpectations, status, mode, allPassed);
    }
 
    {
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->unbind());
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->releaseHwpmLegacy());
    }
}


// HWPM regops should fail if HWPM reservation is not taken.
PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerHwpmLegacyReservationTest)
{
    NV_STATUS status;
    NvBool allPassed = NV_TRUE;
    RegopsWithExpectations regopsWithExpectations;
    ProfilingParams profilingParams = GetParam();

    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    if (arch < NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100)
    {
        return;
    }

    // skip test as device SMPC is supported post GV100
    if ((profilingParams.profilingType == PROFILING_TYPE_DEVICE) &&
        (arch == NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100))
    {
        return;
    }

    {    
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());
    }

    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getHwpmLegacyRegopsWithExpectation(NV2080_CTRL_GPU_REG_OP_READ_32, regopType, NV_FALSE, regopsWithExpectations));
    status = profiler->execRegops(regopsWithExpectations.regops, mode, allPassed);
    __validateRegopsWithFailure(regopsWithExpectations, status, mode, allPassed);

    {
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->unbind());
    }
}

// SMPC regops should fail if SMPC reservation is not taken.
PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerSmpcReservationTest)
{
    NV_STATUS status;
    NvBool allPassed = NV_FALSE;
    RegopsWithExpectations regopsWithExpectations;

    // skip test on gpu pre GV100
    if (arch < NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100)
    {
        return;
    }

    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    NvBool ctxsw = isHwpmCtxsw();

    {    
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->reserveHwpmLegacy(ctxsw));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());
    }

    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getSmpcRegopsWithExpectation(NV2080_CTRL_GPU_REG_OP_READ_32, regopType, NV_FALSE, regopsWithExpectations));
    status = profiler->execRegops(regopsWithExpectations.regops, mode, allPassed);
    log.write(format("%s: status=0x%x\n") % __FUNCTION__ % status);
    __validateRegopsWithFailure(regopsWithExpectations, status, mode, allPassed);
    
    {
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->unbind());
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->releaseHwpmLegacy());
    }
}

PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerSmpcRegopTest)
{
    NV_STATUS status;
    NvBool allPassed = NV_FALSE;
    RegopsWithExpectations regopsWithExpectations;
    ProfilingParams profilingParams = GetParam();

    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    NvBool ctxsw = isHwpmCtxsw();

    // skip test on gpu pre GV100
    if (arch < NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100)
    {
        return;
    }

    // skip test on Pre-Turing as device-level SMPC is supported starting Turing
    if ((profilingParams.profilingType == PROFILING_TYPE_DEVICE) &&
        (arch <= NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100))
    {
        return;
    }

    {    
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->reserveSmpc(ctxsw));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());
    }

    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getSmpcRegopsWithExpectation(NV2080_CTRL_GPU_REG_OP_READ_32, regopType, NV_TRUE, regopsWithExpectations));
    status = profiler->execRegops(regopsWithExpectations.regops, mode, allPassed);
    __validateRegopsNoFailure(regopsWithExpectations, status, mode, allPassed);

    {
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->unbind());
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->releaseSmpc());
    }
}

// All regops must fail when no reservation is taken
PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerReservationTest)
{
    NV_STATUS status;
    NvBool allPassed = NV_FALSE;
    RegopsWithExpectations regopsWithExpectations;

    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    {    
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());
    }

    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getSmpcRegopsWithExpectation(NV2080_CTRL_GPU_REG_OP_READ_32, regopType, NV_FALSE, regopsWithExpectations));
    status = profiler->execRegops(regopsWithExpectations.regops, mode, allPassed);
    log.write(format("%s: status=0x%x\n") % __FUNCTION__ % status);
    __validateRegopsWithFailure(regopsWithExpectations, status, mode, allPassed);
    
    {
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->unbind());
    }
}

PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerRegopsTestUnalignedOffset)
{
    NV_STATUS status;
    NvBool allPassed = NV_TRUE;
    RegopsWithExpectations regopsWithExpectations;

    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    NvBool ctxsw = isHwpmCtxsw();

    // skip test on gpu pre GV100
    if (arch < NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100)
    {
        return;
    }

    {    
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->reserveHwpmLegacy(ctxsw));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());
    }

    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getRegopsUnalignedOffsetsWithExpectation(NV2080_CTRL_GPU_REG_OP_READ_32, regopType, regopsWithExpectations, 0));
    status = profiler->execRegops(regopsWithExpectations.regops, mode, allPassed);
    __validateRegopsWithFailure(regopsWithExpectations, status, mode, allPassed);

    {
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->unbind());
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->releaseHwpmLegacy());
    }
}

static inline void __validateRegopsNoFailure(RegopsWithExpectations regopsWithExpectations, NV_STATUS status, NVB0CC_REGOPS_MODE mode, NvBool allPassed)
{
    ASSERT_NVOS_STATUS_SUCCEEDED(status);
    if (mode == NVB0CC_REGOPS_MODE_CONTINUE_ON_ERROR)
    {
        ASSERT_TRUE(allPassed);

        for (int i = 0; i < regopsWithExpectations.regops.size(); i++)
        {
            ASSERT_TRUE(regopsWithExpectations.regops[i].regStatus == regopsWithExpectations.expectations[i]);
        }
    }
} 

static inline void __validateRegopsWithFailure(RegopsWithExpectations regopsWithExpectations, NV_STATUS status, NVB0CC_REGOPS_MODE mode, NvBool allPassed)
{
    if (mode == NVB0CC_REGOPS_MODE_ALL_OR_NONE)
    {
        ASSERT_NVOS_STATUS_FAILED(status);
    }

    else
    {
        ASSERT_NVOS_STATUS_SUCCEEDED(status);
        ASSERT_TRUE(!allPassed);

        for (int i = 0; i < regopsWithExpectations.regops.size(); i++)
        {
            ASSERT_TRUE(regopsWithExpectations.regops[i].regStatus == regopsWithExpectations.expectations[i]);
        }
    }
} 

PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerValidatePmaProgramming)
{
    NvU64 outbase = 0; // pma va -- 40 bit
    NvU32 outsize = 0;
    NvU64 memByteAddr = 0; // pma va for mem byte addr -- 40 bit
    NvBool streamEnable = NV_FALSE;
    NvU32 memBytes = 0;
    NvU32 memHead = 0;
    NvBool pmaLegacyMode = NV_TRUE;
    NvU32 pmaChannelIdx = 0;

    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    // skip test on gpu pre GV100
    if (arch < NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100)
    {
        return;
    }

    ProfilingParams profilingParams = GetParam();
    if (profilingParams.privLevel != USER_PRIV_LEVEL_ADMIN)
    {
        return;
    }

    NvBool ctxsw = isHwpmCtxsw();

    NvBool pmaChannelCtxsw = NV_FALSE;

    NvU64 sizePmaBuffer = 0x100;
    PhysAllocParams allocParams = PhysAllocParams()
                                    .setLocation(PhysLocation::SysMem)
                                    .setCpuCaching(CpuCaching::Cached);
    SPtr<PhysMemory> physAllocPmaBuffer = std::make_shared<PhysMemory>(device, gen->newObjectHandle(), allocParams, sizePmaBuffer);

    NvU64 sizeMemBytesBuffer = 0x1000;
    PhysAllocParams allocParams2 = PhysAllocParams()
                                    .setLocation(PhysLocation::SysMem)
                                    .setUserReadOnly(true)
                                    .setCpuCaching(CpuCaching::Cached);
    SPtr<PhysMemory> physAllocMemBytesBuffer = std::make_shared<PhysMemory>(device, gen->newObjectHandle(), allocParams2, sizeMemBytesBuffer);

    {    
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->reserveHwpmLegacy(ctxsw));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->allocPmaStream(physAllocPmaBuffer->getObjectHandle(), sizePmaBuffer, physAllocMemBytesBuffer->getObjectHandle(), pmaChannelCtxsw, pmaChannelIdx));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());
    }

    if (arch >= NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GH100)
    {
        ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->programHsCredits(profiler, pmaChannelIdx, 8));
    }

    if (profilingParams.privLevel == USER_PRIV_LEVEL_ADMIN)
    {
        osRestoreAdminPrivileges();
    }
    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getPmaChannelState(profiler, outbase, outsize, memByteAddr, streamEnable, memBytes, memHead, pmaLegacyMode, pmaChannelIdx));
    if (profilingParams.privLevel == USER_PRIV_LEVEL_ADMIN)
    {
        osDropAdminPrivileges();
    }
    log.write(format("%s: outbase: 0x%08x outsize: %u memByteAddr: 0x%08x, memBytes: 0x%08x, memHead: 0x%08x streamEnable: %d\n")
        % __FUNCTION__ % outbase % outsize % memByteAddr % memBytes % memHead % (int)streamEnable);
    ASSERT_TRUE(outsize == sizePmaBuffer);
    ASSERT_TRUE(memBytes == 0);
    ASSERT_TRUE(memHead == 0);

    if (arch < NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GA100)
    {
        ASSERT_TRUE(pmaLegacyMode);
    }
    else
    {
        ASSERT_TRUE(!pmaLegacyMode); // ampere onwards pma must be in non-legacy mode
    }

    {
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->unbind());
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->releaseHwpmLegacy());
    }
}

PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerPmaStreamoutTest)
{
    void *pBuffer;
    RecordData* pRecords;
    NvU32 *pMemBytes;
    NvBool allPassed;
    NvU64 bytesAvailable = 0;
    NvU64 putPtrTmp = 0;
    NvU64 putPtr = 0;
    SPtr<PhysMemory> physAllocPmaBuffer;
    SPtr<CpuVirtMapping> cpuMappingPmaBuffer;
    SPtr<PhysMemory> physAllocMemBytesBuffer;
    SPtr<CpuVirtMapping> cpuMappingMemBytesBuffer;
    NvU32 pmaChannelIdx = 0;

    // skip test on gpu pre GV100
    if (arch < NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100)
    {
        return;
    }

    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    NvBool ctxsw = isHwpmCtxsw();

    const NvU64 sizePmaBuffer = 0x1000;
    const NvU64 sizeMemBytesBuffer = 0x1000;
    const NvU32 pmaRecordSize = 32;
    const NvU32 numTriggers = sizePmaBuffer / pmaRecordSize;
    ASSERT_EQ(sizePmaBuffer % pmaRecordSize, 0);

    SetupPmaBuffer(physAllocPmaBuffer, cpuMappingPmaBuffer, physAllocMemBytesBuffer, cpuMappingMemBytesBuffer, sizePmaBuffer, sizeMemBytesBuffer);
    SetupProfilerObject(physAllocPmaBuffer, physAllocMemBytesBuffer, pmaChannelIdx);

    pBuffer = cpuMappingPmaBuffer->getAddress();
    ASSERT_TRUE(pBuffer != NULL);
    memset(pBuffer, 0, sizePmaBuffer);
    pMemBytes = (NvU32 *)cpuMappingMemBytesBuffer->getAddress();

    ASSERT_EQ(0x0, *pMemBytes);

    if (arch >= NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GH100)
    {
        ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->programHsCredits(profiler, pmaChannelIdx, 8));
    }

    std::vector<NVB0CC_GPU_REG_OP> beginPassRegops;
    std::vector<NVB0CC_GPU_REG_OP> triggerCntRegops;
    const NvU16 perfmonId = 3;
    NvU32 perfmonIdx;
    NvU32 triggerCnt=0xdeadbeee;

    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getSysPerfmonIndex(perfmonIdx));
    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getBeginPassRegops(regopType, perfmonId, perfmonIdx, beginPassRegops, pmaChannelIdx, ctxsw));
    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getTriggerCntRegops(regopType, perfmonIdx, triggerCnt, triggerCntRegops));

    // set the programming
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegops(beginPassRegops, mode, allPassed));

    // set the trigger count
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegops(triggerCntRegops, mode, allPassed));

    // get current mem head
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, false, false, bytesAvailable, 0, true, putPtr));

    submitWorkWithPmTrigger();

    for (NvU32 i = 0; i < numTriggers; i++)
    {
        // process record buffer
        pRecords = (RecordData*)pBuffer;
        // log the record.
        {
            if (pRecords[i].perfmon_id != 0)
            {
                log.write(format("perfmon id=0x%x\n") % (NvU32)pRecords[i].perfmon_id);
                log.write(format("elapsed=0x%x\n") % (pRecords[i].elapsed &  0x000000ffffffffffull));
                log.write(format("triggerCnt=0x%x\n") % pRecords[i].zero2);
            }
        }
    }

    ASSERT_TRUE(pRecords[0].perfmon_id == perfmonId);

    bytesAvailable = 0;
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, true, true, bytesAvailable, 0, false, putPtrTmp));

    log.write(format("%s: memBytes before membump=0x%x\n") % __FUNCTION__ % bytesAvailable);
    ASSERT_TRUE(bytesAvailable == pmaRecordSize);
    ASSERT_EQ(pmaRecordSize, *pMemBytes);

    putPtrTmp = putPtr;
    // get the current mem_head
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, true, true, bytesAvailable, bytesAvailable, true, putPtr));
    log.write(format("%s: memBytes after membump=0x%x\n") % __FUNCTION__ % bytesAvailable);
    ASSERT_TRUE(bytesAvailable == 0);
    ASSERT_EQ(0, *pMemBytes);
    ASSERT_TRUE((putPtr - putPtrTmp) == pmaRecordSize);

    std::vector<NVB0CC_GPU_REG_OP> endPassRegops;
    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getEndPassRegops(regopType, perfmonIdx, endPassRegops, pmaChannelIdx));
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegops(endPassRegops, mode, allPassed));

    TeardownProfilerObject();
    TeardownPmaBuffer(physAllocPmaBuffer, cpuMappingPmaBuffer, physAllocMemBytesBuffer, cpuMappingMemBytesBuffer);
}

/* 
 * Make sure HWPM system resets to INIT after a bind.
 */
PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerHwpmStateAfterBindTest)
{
    std::vector<NvU32> regs;
    std::vector<NV2080_CTRL_GPU_REG_OP> perfmonLegacyRegops;
    NvU32 val = 1;
    NvU32 i;
    NvBool allPassed = NV_FALSE;
    SPtr<CpuVirtMapping> cpuMappingMemBytesBuffer;
    SPtr<PhysMemory> physAllocPmaBuffer;
    SPtr<PhysMemory> physAllocMemBytesBuffer;
    SPtr<CpuVirtMapping> cpuMappingPmaBuffer;
    NvU32 pmaChannelIdx = 0;

    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    ProfilingParams profilingParams = GetParam();
    if (profilingParams.privLevel != USER_PRIV_LEVEL_ADMIN)
    {
        return;
    }

    const NvU32 pmaBufferSize = 0x1000;
    const NvU32 memBytesBufferSize = 0x1000;
    SetupPmaBuffer(physAllocPmaBuffer, cpuMappingPmaBuffer, physAllocMemBytesBuffer, cpuMappingMemBytesBuffer, pmaBufferSize, memBytesBufferSize);
    SetupProfilerObject(physAllocPmaBuffer, physAllocMemBytesBuffer, pmaChannelIdx);

    if (arch >= NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GH100)
    {
        ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->programHsCredits(profiler, pmaChannelIdx, 8));
    }

    pmHalPtr->getAllPerfmonRegisters(regs, partition);

    bool allCallsPassed = true;
    // initialize perfmons registers to a non-zero value;
    for (i = 0; i < regs.size();)
    {
        std::vector<NV2080_CTRL_GPU_REG_OP> perfmonB0CCRegops;
        NvU32 remainingRegops = static_cast<NvU32>(regs.size() - i);
        NvU32 numRegops = (remainingRegops < NVB0CC_REGOPS_MAX_COUNT) ? remainingRegops : NVB0CC_REGOPS_MAX_COUNT;
        for (NvU32 j = 0; j < numRegops; j++)
        {
            perfmonB0CCRegops.push_back({NV2080_CTRL_GPU_REG_OP_WRITE_32, regopType, 0, 0, 0, 0, regs[i], 0, val++, 0, 0xFFFFFFFF});
            perfmonLegacyRegops.push_back({NV2080_CTRL_GPU_REG_OP_READ_32, regopType, 0, 0, 0, 0, regs[i], 0, 0xFFFFFFFF, 0, 0xFFFFFFFF});
            i++;
        }
        NV_STATUS status = profiler->execRegops(perfmonB0CCRegops, mode, allPassed);
        if (status != NV_OK)
        {
            allCallsPassed = false;
        }
    }
    
    // If we don't have all the gpc's and ce's we expect some of the calls to fail
    if (partition && execPartition->m_description.m_ceCount < partition->m_description.m_ceCount)
    {
        ASSERT_FALSE(allCallsPassed);
    }
    else
    {
        ASSERT_TRUE(allCallsPassed);
    }

    TeardownProfilerObject();
    profiler.reset();

    // recreate profiler object
    {
        if (profilingParams.privLevel == USER_PRIV_LEVEL_ADMIN)
                osRestoreAdminPrivileges();
        if (profilingParams.profilingType == PROFILING_TYPE_DEVICE)
            profiler = std::make_shared<Profilerv2>(device, subdevice, gen->newObjectHandle());
        else if (profilingParams.profilingType == PROFILING_TYPE_CONTEXT_PM_DEVICE_CHANNEL)
            profiler = std::make_shared<Profilerv2>(device, subdevice, channel, true, gen->newObjectHandle());
        else {
            log.write("Not a valid profiling type: Test aborting\n");
            FAIL();
         }
    }

    SetupProfilerObject(physAllocPmaBuffer, physAllocMemBytesBuffer, pmaChannelIdx);

    osRestoreAdminPrivileges();
    if (regs.size() > 0)
    {
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegopsLegacy(perfmonLegacyRegops));
    }
    osDropAdminPrivileges();

    // Register has golden (non-zero) init value
    const NvU32 goldValueOffsMask =  NV_PERF_PMMSYS_SYS0_CTXSW1(0) & (0x200 - 1);
    NvBool allRegistersZero = NV_TRUE;
    for (i = 0; i < regs.size(); i++)
    {
        if (((perfmonLegacyRegops[i].regOffset & (0x200-1)) != goldValueOffsMask))
        {
            if (perfmonLegacyRegops[i].regValueLo != 0)
            {
                log.write(format("Register Non-Zero. Offset: %x, Value: %x\n") % __FUNCTION__  % perfmonLegacyRegops[i].regOffset % perfmonLegacyRegops[i].regValueLo);
                allRegistersZero = NV_FALSE;
            }
        }
    }
    ASSERT_TRUE(allRegistersZero);

    TeardownProfilerObject();
    TeardownPmaBuffer(physAllocPmaBuffer, cpuMappingPmaBuffer, physAllocMemBytesBuffer, cpuMappingMemBytesBuffer);
}

PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerHwpmPmaBufferFullTest)
{
    void *pBuffer;
    NvBool allPassed;
    NvU32 *pMemBytes;
    SPtr<CpuVirtMapping> cpuMappingMemBytesBuffer;
    SPtr<PhysMemory> physAllocPmaBuffer;
    SPtr<PhysMemory> physAllocMemBytesBuffer;
    SPtr<CpuVirtMapping> cpuMappingPmaBuffer;
    std::vector<NVB0CC_GPU_REG_OP> beginPassRegops;
    std::vector<NVB0CC_GPU_REG_OP> triggerCntRegops;
    const NvU16 perfmonId = 3;
    NvU32 perfmonIdx;
    const NvU32 triggerCnt=0xdeadbeee;
    NvU64 bytesAvailable = 0;
    NvU64 putPtrOld = 0;
    NvU64 putPtr = 0;
    NvU32 pmaChannelIdx = 0;

    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    NvBool ctxsw = isHwpmCtxsw();

    const NvU64 sizePmaBuffer = 0x1000;
    const NvU64 sizeMemBytesBuffer = 0x1000;
    const NvU32 pmaRecordSize = 32;
    SetupPmaBuffer(physAllocPmaBuffer, cpuMappingPmaBuffer, physAllocMemBytesBuffer, cpuMappingMemBytesBuffer, sizePmaBuffer, sizeMemBytesBuffer);
    SetupProfilerObject(physAllocPmaBuffer, physAllocMemBytesBuffer, pmaChannelIdx);

    if (arch >= NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GH100)
    {
        ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->programHsCredits(profiler, pmaChannelIdx, 8));
    }

    pBuffer = cpuMappingPmaBuffer->getAddress();
    ASSERT_TRUE(pBuffer != NULL);
    memset(pBuffer, 0, sizePmaBuffer);
 
    pMemBytes = (NvU32 *)cpuMappingMemBytesBuffer->getAddress();

    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getSysPerfmonIndex(perfmonIdx));
    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getBeginPassRegops(regopType, perfmonId, perfmonIdx, beginPassRegops, pmaChannelIdx, ctxsw));
    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getTriggerCntRegops(regopType, perfmonIdx, triggerCnt, triggerCntRegops));

    // set the programming
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegops(beginPassRegops, mode, allPassed));

    // set the trigger count
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegops(triggerCntRegops, mode, allPassed));

    // get current mem head
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, false, false, bytesAvailable, 0, true, putPtr));

    NvU64 numTriggers = (sizePmaBuffer / pmaRecordSize) + 1; // do enough triggers for buffer to overflow.
   
    log.write(format("%s: pmaBufferSize=0x%x, numTriggers=%x\n") % __FUNCTION__ % sizePmaBuffer % numTriggers);

    for (NvU64 i = 0; i < numTriggers; i++)
    {
        submitWorkWithPmTrigger();
    }

    {
        bytesAvailable = 0;
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, true, true, bytesAvailable, 0, false, putPtrOld));

        log.write(format("%s: memBytes before membump=0x%x\n") % __FUNCTION__ % bytesAvailable);
        ASSERT_EQ(bytesAvailable, sizePmaBuffer);
        ASSERT_EQ(bytesAvailable, *pMemBytes);

        // get the current mem_head
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, true, true, bytesAvailable, bytesAvailable, true, putPtr));
        log.write(format("%s: memBytes after membump=0x%x\n") % __FUNCTION__ % bytesAvailable);
        ASSERT_EQ(putPtr, 0);
    }

    bytesAvailable = 0;
    submitWorkWithPmTrigger();
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, true, true, bytesAvailable, 0, false, putPtrOld));
    ASSERT_EQ(bytesAvailable, 0);

    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->clearPmaChannelOverflowStatus(profiler, pmaChannelIdx));
    submitWorkWithPmTrigger();
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, true, true, bytesAvailable, 0, false, putPtrOld));
    ASSERT_EQ(bytesAvailable, 32);

    TeardownProfilerObject();
    TeardownPmaBuffer(physAllocPmaBuffer, cpuMappingPmaBuffer, physAllocMemBytesBuffer, cpuMappingMemBytesBuffer);
}

PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerPmaStreamWrapAroundTest)
{
    void *pBuffer;
    RecordData* pRecords;
    NvU32 *pMemBytes;
    NvBool allPassed;
    NvU64 bytesAvailable = 0;
    NvU64 putPtrOld = 0;
    NvU64 putPtr = 0;
    NvU32 pmaChannelIdx = 0;

    // skip test on gpu pre GV100
    if (arch < NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100)
    {
        return;
    }

    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    NvBool ctxsw = isHwpmCtxsw();
    NvBool pmaChannelCtxsw = NV_FALSE;

    const NvU64 sizePmaBuffer = 0x100;
    PhysAllocParams allocParams = PhysAllocParams()
                                    .setLocation(PhysLocation::SysMem)
                                    .setCpuCaching(CpuCaching::Cached);
    SPtr<PhysMemory> physAllocPmaBuffer = std::make_shared<PhysMemory>(device, gen->newObjectHandle(), allocParams, sizePmaBuffer);
    CpuMappingParams pmaBufferMapParams = CpuMappingParams().setAccess(Access::ReadWrite);

    SPtr<CpuVirtMapping> cpuMappingPmaBuffer = std::make_shared<CpuVirtMapping>(physAllocPmaBuffer, pmaBufferMapParams,
                                                     Range::byLength(0, sizePmaBuffer));

    pBuffer = cpuMappingPmaBuffer->getAddress();
    ASSERT_TRUE(pBuffer != NULL);
    memset(pBuffer, 0, sizePmaBuffer);
 
    const NvU64 sizeMemBytesBuffer = 0x1000;
    PhysAllocParams allocParams2 = PhysAllocParams()
                                    .setLocation(PhysLocation::SysMem)
                                    .setUserReadOnly(true)
                                    .setCpuCaching(CpuCaching::Cached);
    SPtr<PhysMemory> physAllocMemBytesBuffer = std::make_shared<PhysMemory>(device, gen->newObjectHandle(), allocParams2, sizeMemBytesBuffer);

    SPtr<CpuVirtMapping> cpuMappingMemBytesBuffer;
    CpuMappingParams memBytesBufferMapParams = CpuMappingParams().setAccess(Access::ReadOnly);
    cpuMappingMemBytesBuffer = std::make_shared<CpuVirtMapping>(physAllocMemBytesBuffer, memBytesBufferMapParams,
                                              Range::byLength(0, sizeMemBytesBuffer));

    pMemBytes = (NvU32 *)cpuMappingMemBytesBuffer->getAddress();

    {    
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->reserveHwpmLegacy(ctxsw));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->allocPmaStream(physAllocPmaBuffer->getObjectHandle(), sizePmaBuffer, physAllocMemBytesBuffer->getObjectHandle(), pmaChannelCtxsw, pmaChannelIdx));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());
    }

    if (arch >= NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GH100)
    {
        ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->programHsCredits(profiler, pmaChannelIdx, 8));
    }

    std::vector<NVB0CC_GPU_REG_OP> beginPassRegops;
    std::vector<NVB0CC_GPU_REG_OP> triggerCntRegops;
    const NvU16 perfmonId = 3;
    NvU32 perfmonIdx;
    NvU32 triggerCnt = 0xdeadbeee;

    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getSysPerfmonIndex(perfmonIdx));
    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getBeginPassRegops(regopType, perfmonId, perfmonIdx, beginPassRegops, pmaChannelIdx, ctxsw));
    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getTriggerCntRegops(regopType, perfmonIdx, triggerCnt, triggerCntRegops));

    // set the programming
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegops(beginPassRegops, mode, allPassed));

    // set the trigger count
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegops(triggerCntRegops, mode, allPassed));

    // get current mem head
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, false, false, bytesAvailable, 0, true, putPtr));

    const NvU32 pmaRecordSize = 32;
    const NvU32 numTriggers =  sizePmaBuffer / pmaRecordSize; // do enough triggers for one wrap around.
    const NvU32 maxTriggersBeforeWrapAround = numTriggers -1;
    ASSERT_EQ(sizePmaBuffer % pmaRecordSize, 0);
   
    log.write(format("%s: pmaBufferSize=0x%x, numTriggers=%x\n") % __FUNCTION__ % sizePmaBuffer % numTriggers);

    for (NvU32 i = 0; i < numTriggers; i++)
    {
        // simulate consuming the buffer before it overflows and wraps around.
        if (i == maxTriggersBeforeWrapAround)
        {
            bytesAvailable = 0;
            ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, true, true, bytesAvailable, 0, false, putPtrOld));

            log.write(format("%s: memBytes before membump=0x%x\n") % __FUNCTION__ % bytesAvailable);
            ASSERT_TRUE(bytesAvailable == sizePmaBuffer - pmaRecordSize);
            ASSERT_EQ(sizePmaBuffer - pmaRecordSize, *pMemBytes);

            // get the current mem_head
            ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, true, true, bytesAvailable, bytesAvailable, true, putPtr));
            log.write(format("%s: memBytes after membump=0x%x\n") % __FUNCTION__ % bytesAvailable);
        }
        submitWorkWithPmTrigger();
    }

    NvU32 numRecords = 0;
    pRecords = (RecordData*)pBuffer;
    for (NvU32 i = 0; i < numTriggers; i++)
    {
        // process record buffer
        pRecords = (RecordData*)pBuffer;
        // log the record.
        {
            if (pRecords[i].perfmon_id != 0)
            {
                log.write(format("perfmon id=0x%x\n") % (NvU32)pRecords[i].perfmon_id);
                log.write(format("elapsed=0x%x\n") % (pRecords[i].elapsed &  0x000000ffffffffffull));
                log.write(format("triggerCnt=0x%x\n") % pRecords[i].zero2);
                numRecords++;
            }
        }
    }

    ASSERT_TRUE(numRecords == sizePmaBuffer / pmaRecordSize);
    ASSERT_TRUE(pRecords[0].perfmon_id == perfmonId);

    bytesAvailable = 0;
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, true, true, bytesAvailable, 0, false, putPtrOld));

    log.write(format("%s: memBytes before membump=0x%x\n") % __FUNCTION__ % bytesAvailable);
    ASSERT_TRUE(bytesAvailable == pmaRecordSize);
    ASSERT_EQ(pmaRecordSize, *pMemBytes);

    putPtrOld = putPtr;
    // get the current mem_head
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, true, true, bytesAvailable, bytesAvailable, true, putPtr));
    log.write(format("%s: memBytes after membump=0x%x\n") % __FUNCTION__ % bytesAvailable);
    ASSERT_TRUE(bytesAvailable == 0);
    ASSERT_EQ(0, *pMemBytes);

    NvU32 newDataSize = 0;
    for (; putPtrOld != putPtr; putPtrOld += pmaRecordSize, putPtrOld %= sizePmaBuffer)
    {
        newDataSize += pmaRecordSize;
    }
    log.write(format("%s: putPtr (before membump) = 0x%x, putPtr (after membump) = 0x%x, new data size: 0x%x\n") % __FUNCTION__ % putPtrOld % putPtr % newDataSize);
    ASSERT_TRUE(newDataSize == pmaRecordSize);

    std::vector<NVB0CC_GPU_REG_OP> endPassRegops;
    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getEndPassRegops(regopType, perfmonIdx, endPassRegops, pmaChannelIdx));
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegops(endPassRegops, mode, allPassed));

    {
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->unbind());
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->releaseHwpmLegacy());
    }
}

PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, ProfilerPmaMmemoryRefcountingTest)
{
    void *pBuffer;
    RecordData* pRecords;
    NvBool allPassed;
    NvU64 bytesAvailable = 0;
    NvU64 putPtrTmp = 0;
    NvU64 putPtr = 0;
    NvU32 pmaChannelIdx;

    if (device->IsAPMSupported())
    {
        std::cout << "[  SKIPPED ] APM feature is enabled so this test is not supported  "<<std::endl;
        return;
    }

    // skip test on gpu pre GV100
    if (arch < NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100)
    {
        return;
    }

    NvBool ctxsw = isHwpmCtxsw();
    NvBool pmaChannelCtxsw = NV_FALSE;

    const NvU32 sizePmaBuffer = 0x1000;
    const NvU32 pmaRecordSize = 32;
    const NvU32 numTriggers = sizePmaBuffer / pmaRecordSize;
    ASSERT_EQ(sizePmaBuffer % pmaRecordSize, 0);

    PhysAllocParams allocParams = PhysAllocParams()
                                    .setLocation(PhysLocation::SysMem)
                                    .setCpuCaching(CpuCaching::Cached);
    SPtr<PhysMemory> physAllocPmaBuffer = std::make_shared<PhysMemory>(device, gen->newObjectHandle(), allocParams, sizePmaBuffer);
    CpuMappingParams pmaBufferMapParams = CpuMappingParams().setAccess(Access::ReadWrite);

    SPtr<CpuVirtMapping> cpuMappingPmaBuffer;
    cpuMappingPmaBuffer = std::make_shared<CpuVirtMapping>(physAllocPmaBuffer, pmaBufferMapParams,
                                              Range::byLength(0, sizePmaBuffer));

    pBuffer = cpuMappingPmaBuffer->getAddress();
    ASSERT_TRUE(pBuffer != NULL);
    memset(pBuffer, 0, sizePmaBuffer);
 
    std::vector<NVB0CC_GPU_REG_OP> beginPassRegops;
    std::vector<NVB0CC_GPU_REG_OP> triggerCntRegops;
    NvU16 perfmonId = 3;
    NvU32 perfmonIdx;
    NvU32 triggerCnt=0xdeadbeee;

    NvU64 sizeMemBytesBuffer = 0x1000;

    {
        PhysAllocParams allocParams2 = PhysAllocParams()
                                        .setLocation(PhysLocation::SysMem)
                                        .setUserReadOnly(true)
                                        .setCpuCaching(CpuCaching::Cached);
        SPtr<PhysMemory> physAllocMemBytesBuffer = std::make_shared<PhysMemory>(device, gen->newObjectHandle(), allocParams2, sizeMemBytesBuffer);

        {    
            ASSERT_NVOS_STATUS_SUCCEEDED(profiler->reserveHwpmLegacy(ctxsw));
            ASSERT_NVOS_STATUS_SUCCEEDED(profiler->allocPmaStream(physAllocPmaBuffer->getObjectHandle(), sizePmaBuffer, physAllocMemBytesBuffer->getObjectHandle(), pmaChannelCtxsw, pmaChannelIdx));
            ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());
        }

        if (arch >= NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GH100)
        {
            ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->programHsCredits(profiler, pmaChannelIdx, 8));
        }

        ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getSysPerfmonIndex(perfmonIdx));
        ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getBeginPassRegops(regopType, perfmonId, perfmonIdx, beginPassRegops, pmaChannelIdx, ctxsw));
        ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getTriggerCntRegops(regopType, perfmonIdx, triggerCnt, triggerCntRegops));

        // set the programming
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegops(beginPassRegops, mode, allPassed));

        // set the trigger count
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegops(triggerCntRegops, mode, allPassed));

        // get current mem head
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, false, false, bytesAvailable, 0, true, putPtr));

        submitWorkWithPmTrigger();
    }


    for (int i = 0; i < numTriggers; i++)
    {
        // process record buffer
        pRecords = (RecordData*)pBuffer;
        // log the record.
        {
            if (pRecords[i].perfmon_id != 0)
            {
                log.write(format("perfmon id=0x%x\n") % (NvU32)pRecords[i].perfmon_id);
                log.write(format("elapsed=0x%x\n") % (pRecords[i].elapsed &  0x000000ffffffffffull));
                log.write(format("triggerCnt=0x%x\n") % pRecords[i].zero2);
            }
        }
    }

    bytesAvailable = 0;
    NV_STATUS status = profiler->updateGetPut(pmaChannelIdx, true, true, bytesAvailable, 0, false, putPtrTmp);
    log.write(format("%s: status=0x%x\n") % __FUNCTION__ % status);
    ASSERT_TRUE(NV_OK != status);

    log.write(format("%s: memBytes before membump=0x%x\n") % __FUNCTION__ % bytesAvailable);

    putPtrTmp = putPtr;
    // get the current mem_head
    ASSERT_TRUE(NV_OK != profiler->updateGetPut(pmaChannelIdx, true, true, bytesAvailable, bytesAvailable, true, putPtr));
    log.write(format("%s: memBytes after membump=0x%x\n") % __FUNCTION__ % bytesAvailable);


    {
        ASSERT_TRUE(NV_OK != profiler->releaseHwpmLegacy());
    }
}

PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, DISABLED_BUG_3386459_POC_DmaToReadOnlyMemory)
{
#if NVOS_IS_UNIX
    NvBool allPassed;
    NvU64 bytesAvailable = 0;
    NvU64 putPtr = 0;
    NvU32 pmaChannelIdx;

    // skip test on gpu pre GV100
    if (arch < NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100)
    {
        return;
    }

    ProfilingParams profilingParams = GetParam();

    NvBool ctxsw = isHwpmCtxsw();
    NvBool pmaChannelCtxsw = NV_FALSE;

    std::vector<NVB0CC_GPU_REG_OP> beginPassRegops;
    std::vector<NVB0CC_GPU_REG_OP> triggerCntRegops;
    NvU16 perfmonId = 3;
    NvU32 perfmonIdx;
    NvU32 triggerCnt=0xdeadbeee;

    // Create a new file and write to it
    NvU64 sizePmaBuffer = 0x1000;
    char readOnlyFilePath[] = "/tmp/readOnlyFile";
    NvU64 readOnlyFileContents = 0xdeadbeefdeadbeef;
    if (access(readOnlyFilePath, F_OK) == 0)
    {
        // Delete file if it already exists (if test didn't exit cleanly before)
        ASSERT_TRUE(remove(readOnlyFilePath) == 0);
    }
    int fd = open(readOnlyFilePath,O_CREAT | O_RDWR, S_IRWXU);
    ASSERT_TRUE(fd >= 0);
    ASSERT_TRUE(write(fd, &readOnlyFileContents,sizeof(readOnlyFileContents)) == sizeof(readOnlyFileContents));
    ASSERT_TRUE(close(fd) == 0);
    // Change file permissions to read-only and mmap it to the buffer that allocPmaStream will take
    ASSERT_TRUE(chmod(readOnlyFilePath,S_IRUSR) == 0);
    fd = open(readOnlyFilePath,O_RDONLY);
    ASSERT_TRUE(fd >= 0);
    void *readOnlyAddr = mmap(NULL, sizePmaBuffer, PROT_READ, MAP_SHARED, fd, 0);
    ASSERT_TRUE(readOnlyAddr != (void *) -1);
    ASSERT_TRUE(close(fd) == 0);
    ASSERT_TRUE(*((NvU64*)readOnlyAddr) == readOnlyFileContents);
    if (profilingParams.privLevel != USER_PRIV_LEVEL_ADMIN)
    {
        ASSERT_TRUE(access(readOnlyFilePath, W_OK) != 0);
        ASSERT_TRUE(errno == EACCES); //The previous access command should have failed because of denied privilege
    }
    NvU32 hClient = device->getClientHandle();
    NvU32 hParent = device->getObjectHandle();
    NvU32 hPhysAllocPmaBuffer = gen->newObjectHandle();

    // Convert readOnlyAddr to a RM memory handle with DEVICE_READ_ONLY protection
    NvU32 allocMemoryFlags = DRF_DEF(OS02, _FLAGS, _MAPPING, _NO_MAP);
    NvU64 limit = sizePmaBuffer - 1;
    allocMemoryFlags = FLD_SET_DRF(OS02, _FLAGS, _LOCATION, _PCI, allocMemoryFlags);
    allocMemoryFlags = FLD_SET_DRF(OS02, _FLAGS, _PHYSICALITY, _NONCONTIGUOUS, allocMemoryFlags);
    allocMemoryFlags = FLD_SET_DRF(OS02, _FLAGS, _COHERENCY, _CACHED, allocMemoryFlags);
    allocMemoryFlags = FLD_SET_DRF(OS02, _FLAGS, _ALLOC_USER_READ_ONLY, _YES, allocMemoryFlags);
    ASSERT_NVOS_STATUS_SUCCEEDED(
        NvRmAllocMemory64(hClient,
                          hParent,
                          hPhysAllocPmaBuffer,
                          NV01_MEMORY_SYSTEM_OS_DESCRIPTOR,
                          allocMemoryFlags,
                          &readOnlyAddr,
                          &limit));

    NvU64 sizeMemBytesBuffer = 0x1000;
    PhysAllocParams allocParams = PhysAllocParams()
                                    .setLocation(PhysLocation::SysMem)
                                    .setUserReadOnly(true)
                                    .setCpuCaching(CpuCaching::Cached);
    SPtr<PhysMemory> physAllocMemBytesBuffer = std::make_shared<PhysMemory>(device, gen->newObjectHandle(), allocParams, sizeMemBytesBuffer);

    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->reserveHwpmLegacy(ctxsw));
    // This should fail, but it passes with GSP-RM enabled
    NV_STATUS status = profiler->allocPmaStream(hPhysAllocPmaBuffer, sizePmaBuffer, physAllocMemBytesBuffer->getObjectHandle(), pmaChannelCtxsw, pmaChannelIdx);
    if (status == NV_OK)
    {
        // allocPmaStream should have failed, but if it doesn't, keep going to see if we can write the RO memory
        EXPECT_NVOS_STATUS_FAILED(status);
    }
    else
    {
        return;
    }
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());

    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getSysPerfmonIndex(perfmonIdx));
    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getBeginPassRegops(regopType, perfmonId, perfmonIdx, beginPassRegops, pmaChannelIdx, ctxsw));
    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getTriggerCntRegops(regopType, perfmonIdx, triggerCnt, triggerCntRegops));

    // set the programming
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegops(beginPassRegops, mode, allPassed));

    // set the trigger count
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegops(triggerCntRegops, mode, allPassed));

    // get current mem head
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, false, false, bytesAvailable, 0, true, putPtr));

    // This should overwrite the pma buffer
    submitWorkWithPmTrigger();

    // If this check fails, the vulnerability has been detected
    NvBool overwriteSuccessful = (*((NvU64*)readOnlyAddr) != readOnlyFileContents);
    EXPECT_FALSE(overwriteSuccessful);
    if (overwriteSuccessful)
        std::cout << "WARNING: Write to read-only file was successful, vulnerability exists\n";

    EXPECT_TRUE(remove(readOnlyFilePath) == 0);
#endif // NVOS_IS_UNIX
}

PROFILERV2_MULTITHREADED_TEST_P(Profilerv2Fixture, DISABLED_BUG_3385378_POC_DmaToReadOnlyMemory)
{
#if NVOS_IS_UNIX
    NvBool allPassed;
    NvU64 bytesAvailable = 0;
    NvU64 putPtr = 0;
    NvU32 pmaChannelIdx;

    // skip test on gpu pre GV100
    if (arch < NV2080_CTRL_MC_ARCH_INFO_ARCHITECTURE_GV100)
    {
        return;
    }

    ProfilingParams profilingParams = GetParam();

    NvBool ctxsw = isHwpmCtxsw();
    NvBool pmaChannelCtxsw = NV_FALSE;

    std::vector<NVB0CC_GPU_REG_OP> beginPassRegops;
    std::vector<NVB0CC_GPU_REG_OP> triggerCntRegops;
    NvU16 perfmonId = 3;
    NvU32 perfmonIdx;
    NvU32 triggerCnt=0xdeadbeee;

    // Create a new file and write to it
    NvU64 sizePmaBuffer = 0x1000;
    char readOnlyFilePath[] = "/tmp/readOnlyFile";
    NvU64 readOnlyFileContents = 0xdeadbeefdeadbeef;
    if (access(readOnlyFilePath, F_OK) == 0)
    {
        // Delete file if it already exists (if test didn't exit cleanly before)
        ASSERT_TRUE(remove(readOnlyFilePath) == 0);
    }
    int fd = open(readOnlyFilePath,O_CREAT | O_RDWR, S_IRWXU);
    ASSERT_TRUE(fd >= 0);
    ASSERT_TRUE(write(fd, &readOnlyFileContents,sizeof(readOnlyFileContents)) == sizeof(readOnlyFileContents));
    ASSERT_TRUE(close(fd) == 0);
    // Change file permissions to read-only and mmap it to the buffer that allocPmaStream will take
    ASSERT_TRUE(chmod(readOnlyFilePath,S_IRUSR) == 0);
    fd = open(readOnlyFilePath,O_RDONLY);
    ASSERT_TRUE(fd >= 0);
    void *readOnlyAddr = mmap(NULL, sizePmaBuffer, PROT_READ, MAP_SHARED, fd, 0);
    ASSERT_TRUE(readOnlyAddr != (void *) -1);
    ASSERT_TRUE(close(fd) == 0);
    ASSERT_TRUE(*((NvU64*)readOnlyAddr) == readOnlyFileContents);
    if (profilingParams.privLevel != USER_PRIV_LEVEL_ADMIN)
    {
        ASSERT_TRUE(access(readOnlyFilePath, W_OK) != 0);
        ASSERT_TRUE(errno == EACCES); //The previous access command should have failed because of denied privilege
    }
    NvU32 hClient = device->getClientHandle();
    NvU32 hParent = device->getObjectHandle();
    NvU32 hPhysAllocPmaBuffer = gen->newObjectHandle();

    // Convert hPhysAllocPmaBuffer to a RM memory handle
    NVOS32_PARAMETERS allocParamsOsDesc = {0};
    allocParamsOsDesc.hRoot = hClient;
    allocParamsOsDesc.hObjectParent = hParent;
    allocParamsOsDesc.function = NVOS32_FUNCTION_ALLOC_OS_DESCRIPTOR;
    allocParamsOsDesc.data.AllocOsDesc.hMemory = hPhysAllocPmaBuffer;
    allocParamsOsDesc.data.AllocOsDesc.flags = NVOS32_ALLOC_FLAGS_USER_READ_ONLY;
    allocParamsOsDesc.data.AllocOsDesc.descriptor = (NvP64)readOnlyAddr;
    allocParamsOsDesc.data.AllocOsDesc.descriptorType = NVOS32_DESCRIPTOR_TYPE_VIRTUAL_ADDRESS;
    allocParamsOsDesc.data.AllocOsDesc.limit = sizePmaBuffer - 1;
    allocParamsOsDesc.data.AllocOsDesc.attr = FLD_SET_DRF(OS32, _ATTR, _LOCATION, _PCI, allocParamsOsDesc.data.AllocOsDesc.attr);
    allocParamsOsDesc.data.AllocOsDesc.attr = FLD_SET_DRF(OS32, _ATTR, _PHYSICALITY, _NONCONTIGUOUS, allocParamsOsDesc.data.AllocOsDesc.attr);
    allocParamsOsDesc.data.AllocOsDesc.attr = FLD_SET_DRF(OS32, _ATTR, _COHERENCY, _CACHED, allocParamsOsDesc.data.AllocOsDesc.attr);
    NV_STATUS status = (NvRmVidHeapControl(&allocParamsOsDesc));
    if (status == NV_OK)
    {
        // NvRmVidHeapControl should have failed, but if it didn't, continue to see if we can write to the RO memory
        EXPECT_NVOS_STATUS_FAILED(status);
    }
    else
    {
        return;
    }
    hPhysAllocPmaBuffer = allocParamsOsDesc.data.AllocOsDesc.hMemory;

    NvU64 sizeMemBytesBuffer = 0x1000;
    PhysAllocParams allocParams = PhysAllocParams()
                                    .setLocation(PhysLocation::SysMem)
                                    .setUserReadOnly(true)
                                    .setCpuCaching(CpuCaching::Cached);
    SPtr<PhysMemory> physAllocMemBytesBuffer = std::make_shared<PhysMemory>(device, gen->newObjectHandle(), allocParams, sizeMemBytesBuffer);

    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->reserveHwpmLegacy(ctxsw));
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->allocPmaStream(hPhysAllocPmaBuffer, sizePmaBuffer, physAllocMemBytesBuffer->getObjectHandle(), pmaChannelCtxsw, pmaChannelIdx));
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());

    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getSysPerfmonIndex(perfmonIdx));
    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getBeginPassRegops(regopType, perfmonId, perfmonIdx, beginPassRegops, pmaChannelIdx, ctxsw));
    ASSERT_NVOS_STATUS_SUCCEEDED(pmHalPtr->getTriggerCntRegops(regopType, perfmonIdx, triggerCnt, triggerCntRegops));

    // set the programming
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegops(beginPassRegops, mode, allPassed));

    // set the trigger count
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->execRegops(triggerCntRegops, mode, allPassed));

    // get current mem head
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->updateGetPut(pmaChannelIdx, false, false, bytesAvailable, 0, true, putPtr));

    // This should overwrite the pma buffer
    submitWorkWithPmTrigger();

    // If this check fails, the vulnerability has been detected
    NvBool overwriteSuccessful = (*((NvU64*)readOnlyAddr) != readOnlyFileContents);
    EXPECT_FALSE(overwriteSuccessful);
    if (overwriteSuccessful)
        std::cout << "WARNING: Write to read-only file was successful, vulnerability exists\n";

    EXPECT_TRUE(remove(readOnlyFilePath) == 0);
#endif // NVOS_IS_UNIX
}
