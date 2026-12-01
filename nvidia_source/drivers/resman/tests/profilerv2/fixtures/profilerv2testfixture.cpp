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
#include "rmapi/AllocObjectHelper.h"

#include "nvRmApi.h"
#include "nvmisc.h"
#include "ctrl/ctrl2080.h"
#include "ctrl/ctrlb0cc.h"
#include "ctrl/ctrlb1cc.h"
#include "ctrl/ctrlb2cc.h"
#include "class/cla097.h"
#include "class/cl90f1.h" 

#include "volta/gv100/dev_perf.h"
#include "volta/gv100/pm_signals.h"

#include "profilerv2testcommon.h"
#include "profilerv2testfixture.h"
#include "profilerv2environment.h"
#include "../hal/pmhal.h"
#include <chrono>
#include <thread>

using namespace boost;

void Profilerv2Fixture::SetUpTestCase()
{
}

void Profilerv2Fixture::TearDownTestCase()
{
}

void Profilerv2Fixture::SetUp()
{
    Profilerv2Environment *profilerv2Env = dynamic_cast<Profilerv2Environment *>(g_pEnv);
    auto& contexts = profilerv2Env->m_contexts;

    ProfilingParams profilingParams = GetParam();
    for(auto &context : contexts)
    {
        if (profilingParams.mode == REGOPS_MODE_CONTINUE_ON_ERROR)
        {
            context.mode = NVB0CC_REGOPS_MODE_CONTINUE_ON_ERROR;
        }
        else
        {
            context.mode = NVB0CC_REGOPS_MODE_ALL_OR_NONE;
        }

        if (profilingParams.profilingType == PROFILING_TYPE_CONTEXT_PM_DEVICE_CHANNEL && !context.partition)
        {
            context.regopType = NV2080_CTRL_GPU_REG_OP_TYPE_GR_CTX;
        }
        else
        {
            context.regopType = NV2080_CTRL_GPU_REG_OP_TYPE_GLOBAL;
        }

        if (profilingParams.privLevel == USER_PRIV_LEVEL_ADMIN)
        {
                osRestoreAdminPrivileges();
        }

        try
        {
            if (profilingParams.profilingType == PROFILING_TYPE_DEVICE)
            {
                context.profiler = std::make_shared<Profilerv2>(context.device, context.subdevice, context.gen->newObjectHandle());
            }
            else if (profilingParams.profilingType == PROFILING_TYPE_CONTEXT_PM_DEVICE_CHANNEL)
            {
                context.profiler = std::make_shared<Profilerv2>(context.device, context.subdevice, context.channel, true, context.gen->newObjectHandle());
            }
            else
            {
                log.write("Not a valid profiling type: Test aborting\n");
                FAIL();
            }
        }
        catch (const std::runtime_error& e)
        {
        log.write(e.what()); 
        }

        ASSERT_TRUE(context.profiler.get() != nullptr);

        context.pmHalPtr.reset(createPmHal(context.arch, context.impl)); 
        ASSERT_TRUE(context.pmHalPtr.get() != nullptr);
    }
    
    if (profilingParams.privLevel == USER_PRIV_LEVEL_ADMIN)
    {
        osDropAdminPrivileges();
    }
}

void Profilerv2Fixture::TearDown()
{
    Profilerv2Environment *profilerv2Env = dynamic_cast<Profilerv2Environment *>(g_pEnv);
    auto& contexts = profilerv2Env->m_contexts;
    for (auto& context : contexts)
    {
        context.profiler.reset();
    }
}

void BaseTestCase_Functor::submitWorkNoPmTrigger()
{
    pusher->setSubchannel(Subchannel::Compute);
    pusher->push1U(NV9097_SET_OBJECT, grClassEngineID);
    pusher->push1U(NV9097_SET_REPORT_SEMAPHORE_D,
            DRF_DEF(9097, _SET_REPORT_SEMAPHORE_D, _OPERATION, _TRAP));
    pusher->push1U(NVA097_WAIT_FOR_IDLE, 0);

    SPtr<IProgressMarkerImpl> marker = progress->mark(pusher, Subchannel::Compute, objClass);
    std::this_thread::sleep_for(std::chrono::nanoseconds(10));
    ASSERT_TRUE(progress->waitOn(marker));
}
void BaseTestCase_Functor::submitWorkWithPmTrigger()
{
    pusher->setSubchannel(Subchannel::Compute);
    pusher->push1U(NV9097_SET_OBJECT, grClassEngineID);
    pusher->push1U(NV9097_SET_REPORT_SEMAPHORE_D,
            DRF_DEF(9097, _SET_REPORT_SEMAPHORE_D, _OPERATION, _TRAP));
    pusher->push1U(NVA097_PM_TRIGGER, 0);
    pusher->push1U(NVA097_WAIT_FOR_IDLE, 0);

    SPtr<IProgressMarkerImpl> marker = progress->mark(pusher, Subchannel::Compute, objClass);
    std::this_thread::sleep_for(std::chrono::nanoseconds(10));
    ASSERT_TRUE(progress->waitOn(marker));
}

void BaseTestCase_Functor::SetupPmaBuffer(SPtr<PhysMemory>& physAllocPmaBuffer, SPtr<CpuVirtMapping>& cpuMappingPmaBuffer, SPtr<PhysMemory>& physAllocMemBytesBuffer, SPtr<CpuVirtMapping>& cpuMappingMemBytesBuffer, NvU64 sizePmaBuffer, NvU64 sizeMemBytesBuffer)
{
    PhysAllocParams allocParams = PhysAllocParams()
                                    .setLocation(PhysLocation::SysMem)
                                    .setCpuCaching(CpuCaching::Cached);
    physAllocPmaBuffer = std::make_shared<PhysMemory>(device, gen->newObjectHandle(), allocParams, sizePmaBuffer);
    CpuMappingParams pmaBufferMapParams = CpuMappingParams().setAccess(Access::ReadWrite);

    cpuMappingPmaBuffer = std::make_shared<CpuVirtMapping>(physAllocPmaBuffer, pmaBufferMapParams,
                                              Range::byLength(0, physAllocPmaBuffer->getSize()));

    PhysAllocParams allocParams2 = PhysAllocParams()
                                    .setLocation(PhysLocation::SysMem)
                                    .setUserReadOnly(true)
                                    .setCpuCaching(CpuCaching::Cached);
    physAllocMemBytesBuffer = std::make_shared<PhysMemory>(device, gen->newObjectHandle(), allocParams2, sizeMemBytesBuffer);

    CpuMappingParams memBytesBufferMapParams = CpuMappingParams().setAccess(Access::ReadOnly);
    cpuMappingMemBytesBuffer = std::make_shared<CpuVirtMapping>(physAllocMemBytesBuffer, memBytesBufferMapParams,
                                              Range::byLength(0, physAllocMemBytesBuffer->getSize()));

    return;
}

void BaseTestCase_Functor::TeardownPmaBuffer(SPtr<PhysMemory>& physAllocPmaBuffer, SPtr<CpuVirtMapping>& cpuMappingPmaBuffer, SPtr<PhysMemory>& physAllocMemBytesBuffer, SPtr<CpuVirtMapping>& cpuMappingMemBytesBuffer)
{
    cpuMappingPmaBuffer.reset();
    cpuMappingMemBytesBuffer.reset();
    physAllocPmaBuffer.reset();
    physAllocMemBytesBuffer.reset();
}

void BaseTestCase_Functor::SetupProfilerObject(SPtr<PhysMemory>& physAllocPmaBuffer, SPtr<PhysMemory>& physAllocMemBytesBuffer, NvU32& pmaChannelIdx)
{
    ProfilingParams profilingParams = GetParam();

    NvBool ctxsw = NV_FALSE;
    if (profilingParams.profilingType == PROFILING_TYPE_CONTEXT_PM_DEVICE_CHANNEL && !partition)
        ctxsw = NV_TRUE;

    NvBool pmaChannelCtxsw = NV_FALSE;

    {    
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->reserveHwpmLegacy(ctxsw));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->allocPmaStream(physAllocPmaBuffer->getObjectHandle(), physAllocPmaBuffer->getSize(), physAllocMemBytesBuffer->getObjectHandle(), pmaChannelCtxsw, pmaChannelIdx));
        ASSERT_NVOS_STATUS_SUCCEEDED(profiler->bind());
    }

    return;
}

void BaseTestCase_Functor::TeardownProfilerObject()
{
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->unbind());
    ASSERT_NVOS_STATUS_SUCCEEDED(profiler->releaseHwpmLegacy());
}

NvBool BaseTestCase_Functor::isHwpmCtxsw()
{
    if (params.profilingType == PROFILING_TYPE_CONTEXT_PM_DEVICE_CHANNEL && !partition)
    {
        return NV_TRUE;
    }
    return NV_FALSE;
}

static
std::string getTestNameString(testing::TestParamInfo<ProfilingParams> info)
{
    std::stringstream ss;
    std::string modeStr;
    std::string levelStr;
    std::string profilingTypeStr;
    ProfilingParams profParams = info.param;

    switch(profParams.mode)
    {
        case REGOPS_MODE_ALL_OR_NONE:
            modeStr = "ModeAllOrNone";
            break; 
       default:
            modeStr = "ModeUndefined";
            break; 
    }

    switch(profParams.privLevel)
    {
        case USER_PRIV_LEVEL_ADMIN:
            levelStr = "Admin";
            break; 
        case USER_PRIV_LEVEL_NON_ADMIN:
            levelStr = "NonAdmin";
            break; 
        default:
            levelStr = "LevelUndefined";
            break; 
    }

    switch(profParams.profilingType)
    {
        case PROFILING_TYPE_DEVICE:
            profilingTypeStr = "Device";
            break; 
        case PROFILING_TYPE_CONTEXT_PM_DEVICE_CHANNEL:
            profilingTypeStr = "ContextIsolated";
            break; 
        default:
            profilingTypeStr = "TypeUndefined";
            break; 
    }

    ss << profilingTypeStr  << "_"
        << levelStr << "_"
        << modeStr;

    return ss.str();
}

INSTANTIATE_TEST_CASE_P(
    ProfilerTests, Profilerv2Fixture,
    ::testing::Values(
        ProfilingParams(PROFILING_TYPE_CONTEXT_PM_DEVICE_CHANNEL, USER_PRIV_LEVEL_ADMIN, REGOPS_MODE_ALL_OR_NONE),
        ProfilingParams(PROFILING_TYPE_CONTEXT_PM_DEVICE_CHANNEL, USER_PRIV_LEVEL_NON_ADMIN, REGOPS_MODE_ALL_OR_NONE),
        ProfilingParams(PROFILING_TYPE_DEVICE, USER_PRIV_LEVEL_ADMIN, REGOPS_MODE_ALL_OR_NONE),
        ProfilingParams(PROFILING_TYPE_DEVICE, USER_PRIV_LEVEL_NON_ADMIN, REGOPS_MODE_ALL_OR_NONE)),
        getTestNameString);

