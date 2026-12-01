/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2021 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */
#include <string.h>
#include "gtest/GtestUtil.h"
#include "rmapi/RmApiWrap.h"
#include "MemoryHelper.h"
#include "../fixtures/profilerv2testcommon.h"
#include "profilerv2environment.h"
#include "pmhal.h"
#include "Env.h"

#include "nvRmApi.h"
#include "nvmisc.h"
#include "class/clb0cc.h" // MAXWELL_PROFILER
#include "class/clb1cc.h" // MAXWELL_PROFILER_CONTEXT
#include "class/clb2cc.h" // MAXWELL_PROFILER_DEVICE

#include "ampere/ga100/pm_signals.h"
#include "ampere/ga100/hwproject.h"
#include "ampere/ga100/dev_bus.h"
#include "ampere/ga100/dev_perf.h"
#include "ampere/ga100/dev_pri_ringstation_sys.h"
#include "ampere/ga100/dev_smcarb.h"
#include "ampere/ga100/dev_ltc.h"
#include "ampere/ga100/dev_ctrl.h"
#include "ampere/ga100/dev_fb.h"
#include "ampere/ga100/dev_fbpa.h"
#include "ampere/ga100/dev_nv_xp.h"
#include "ampere/ga100/dev_xbar.h"
#include "ampere/ga100/dev_pwr_pri.h"
#include "ampere/ga100/ioctrl_discovery.h"
#include "ampere/ga100/dev_nvltlc_ip.h"
#include "ampere/ga100/dev_pri_ringstation_gpc.h"
#include "ampere/ga100/dev_perf_addendum.h"
#include "ampere/ga100/dev_graphics_nobundle.h"

#include "profilerv2environment.h"

#include "Logger.h"

#define NV_ARRAY_ELEMENTS32(x) ((sizeof(x)/sizeof((x)[0])))

using namespace MemoryHelper;
using namespace RmApi;
using namespace Log;
using namespace boost;
using namespace PmHal;

void PmHalGA100::getSysPerfmonProgramming(vector<NVB0CC_GPU_REG_OP>& beginPassRegops, NvU8 type, NvU16 perfmonId, NvU32 perfmonIdx, NvBool ctxsw)
{
    // engine_sel for pma trigger
    beginPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMMSYS_ENGINE_SEL(perfmonIdx), 0, NV_PERF_PMMSYS_SYS0_SIGVAL_PMA_TRIGGER, 0, 0xFFFFFFFF });

   // pmm control - mode, ctxsw, perfmonid etc.
    NvU32 pmmCtrlValue = 0
        | DRF_DEF(_PERF, _PMMSYS_CONTROL, _MODE,             _E)
        | DRF_DEF(_PERF, _PMMSYS_CONTROL, _ADDTOCTR,         _INCR)
        | DRF_DEF(_PERF, _PMMSYS_CONTROL, _CLEAR_EVENT_ONCE, _DISABLE)
        | DRF_DEF(_PERF, _PMMSYS_CONTROL, _EVENT_SYNC_MODE,  _LEVEL)
        | DRF_DEF(_PERF, _PMMSYS_CONTROL, _FLAG_SYNC_MODE,   _LEVEL)
        | DRF_DEF(_PERF, _PMMSYS_CONTROL, _MODEC_4X16_4X32,  _DISABLE)
        | ((ctxsw) ? DRF_DEF(_PERF, _PMMSYS_CONTROL, _CTXSW_MODE,       _ENABLED)
                  :  DRF_DEF(_PERF, _PMMSYS_CONTROL, _CTXSW_MODE,       _DISABLED))
        | DRF_DEF(_PERF, _PMMSYS_CONTROL, _TIMEBASE_CYCLES,  _DISABLED)
        | DRF_DEF(_PERF, _PMMSYS_CONTROL, _SHADOW_STATE,     _INVALID)
        | DRF_DEF(_PERF, _PMMSYS_CONTROL, _DRIVE_DEBUG_PORT, _NORMAL)
        | DRF_DEF(_PERF, _PMMSYS_CONTROL, _CTXSW_TIMER,      _ENABLE)
        | DRF_DEF(_PERF, _PMMSYS_CONTROL, _STATE,            _IDLE)
        | DRF_DEF(_PERF, _PMMSYS_CONTROL, _WBMASK,           _DISABLE);

    NvU32 pmmIdValue = 0;
    pmmIdValue = FLD_SET_DRF_NUM(_PERF, _PMMSYS_PERFMONID, _VAL, perfmonId, pmmIdValue);

    beginPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMMSYS_CONTROL(perfmonIdx), 0, pmmCtrlValue, 0, 0xFFFFFFFF });
    beginPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMMSYS_PERFMONID(perfmonIdx), 0, pmmIdValue, 0, 0xFFFFFFFF });

    return;
}

NV_STATUS PmHalGA100::getHwpmLegacyRegopsWithExpectation(NvU8 op, NvU8 type, NvBool hwpmReserved, RegopsWithExpectations& regopsWithExpectations)
{
    NV_STATUS status = NV_OK;
    NvU32 regopStatus = (hwpmReserved) ? NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS : NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OFFSET;

    NvU32 sysPerfmonIndex;
    status = getSysPerfmonIndex(sysPerfmonIndex);

    RegOffsetWithExpectation offsetsWithExpectations[] =
    {
        {NV_PLTCG_LTC0_LTS0_MISC_LTC_LTS_PM,                        regopStatus },
        {NV_PERF_PMMSYS_TRIG0_SEL(0) + (0x200 * sysPerfmonIndex),   regopStatus }, // SMC_A perfmon to work under SMC/Non-SMC
    };

    for (int i = 0; i < sizeof(offsetsWithExpectations)/sizeof(RegOffsetWithExpectation); i++)
    {
        NVB0CC_GPU_REG_OP regop = 
            {
                op,
                type,
                0,
                0,
                0,
                0,
                offsetsWithExpectations[i].offset,
                0,
                0,
                0xFFFFFFFF,
                0xFFFFFFFF
            };
        regopsWithExpectations.regops.push_back(regop);
        regopsWithExpectations.expectations.push_back(offsetsWithExpectations[i].expectation);
    }

    return status;
}

NV_STATUS PmHalGA100::getBeginPassRegops(NvU8 type, NvU16 perfmonId, NvU32 perfmonIdx, vector<NVB0CC_GPU_REG_OP>& beginPassRegops, NvU32 pmaChIdx, NvBool ctxsw)
{
    NV_STATUS status = NV_OK;
    NvU32 triggerGlobal = 0
        | DRF_DEF(_PERF, _PMASYS_TRIGGER_GLOBAL, _ENABLE, _ENABLED);
    beginPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMASYS_TRIGGER_GLOBAL, 0, triggerGlobal, 0, 0xFFFFFFFF });

    if (ctxsw)
    {    
        NvU32 sysRouterEnableFreeze = 0
            | DRF_DEF(_PERF, _PMMSYSROUTER_GLOBAL_CNTRL, _ENABLE_FE2ALL_FREEZE, _TRUE);
        NvU32 sysRouterEnableFreezeMask = DRF_SHIFTMASK(NV_PERF_PMMSYSROUTER_GLOBAL_CNTRL_ENABLE_FE2ALL_FREEZE);
        beginPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMMSYSROUTER_GLOBAL_CNTRL, 0, sysRouterEnableFreeze, 0, sysRouterEnableFreezeMask });
    }

    beginPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE, 0, 0xFFFFFFFF, 0, 0xFFFFFFFF });
    beginPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODEB, 0, 0xFFFFFFFF, 0, 0xFFFFFFFF });

    beginPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0,   NV_PERF_PMASYS_SYS_TRIGGER_START_MASK, 0, 0xFFFFFFFF, 0, 0xFFFFFFFF });
    beginPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0,   NV_PERF_PMASYS_SYS_TRIGGER_START_MASKB, 0, 0, 0, 0xFFFFFFFF });
    beginPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0,   NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASK, 0, 0xFFFFFFFF, 0, 0xFFFFFFFF });
    beginPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0,   NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASKB, 0, 0, 0, 0xFFFFFFFF });

    //Program perfmon
    getSysPerfmonProgramming(beginPassRegops, type, perfmonId, perfmonIdx, ctxsw);

    // Enable stream
    NvU32 pmaStreamEnable = 0
        | DRF_DEF(_PERF, _PMASYS_CHANNEL_CONTROL_USER, _STREAM, _ENABLE)
        | DRF_DEF(_PERF, _PMASYS_CHANNEL_CONTROL_USER, _MEMBUF_CLEAR_STATUS, _DOIT);
    beginPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0,   NV_PERF_PMASYS_CHANNEL_CONTROL_USER(0), 0, pmaStreamEnable, 0, 0xFFFFFFFF });
    // enable trigger ctxsw mode
    NvU32 pmaCtxswConfig = 0
        | (ctxsw ? DRF_DEF(_PERF, _PMASYS_CTXSW_CONFIG_SECURE, _PMACTXSW_MODE, _ENABLE)
                 :  DRF_DEF(_PERF, _PMASYS_CTXSW_CONFIG_SECURE, _PMACTXSW_MODE, _DISABLE))
        | (ctxsw ? DRF_DEF(_PERF, _PMASYS_CTXSW_CONFIG_SECURE, _FE2ALL_CTXSW_FREEZE, _ENABLE)
                 : DRF_DEF(_PERF, _PMASYS_CTXSW_CONFIG_SECURE, _FE2ALL_CTXSW_FREEZE, _DISABLE));
    beginPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0,   NV_PERF_PMASYS_CTXSW_CONFIG_SECURE(0), 0, pmaCtxswConfig, 0, 0xFFFFFFFF });
    return status;
}

NV_STATUS PmHalGA100::getTriggerCntRegops(NvU8 type, NvU32 perfmonIdx, NvU32 triggerCnt, vector<NVB0CC_GPU_REG_OP>& triggerCntRegops)
{
    NV_STATUS status = NV_OK;

    triggerCntRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMMSYS_TOTAL_TRIG_RCV(perfmonIdx), 0, triggerCnt, 0, 0xFFFFFFFF });

    return status;
}

NV_STATUS PmHalGA100::getEndPassRegops(NvU8 type, NvU32 perfmonIdx, vector<NVB0CC_GPU_REG_OP>& endPassRegops, NvU32 pmaChIdx)
{
    NV_STATUS status = NV_OK;

    endPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMASYS_TRIGGER_GLOBAL, 0, 0, 0, 0xFFFFFFFF });
    endPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE, 0, 0, 0, 0xFFFFFFFF });
    endPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODEB, 0, 0, 0, 0xFFFFFFFF });

    endPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMASYS_SYS_TRIGGER_STATUS, 0, 0, 0, 0xFFFFFFFF });
    endPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMASYS_SYS_TRIGGER_STATUSB, 0, 0, 0, 0xFFFFFFFF });
    endPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMASYS_SYS_TRIGGER_START_MASK, 0, 0, 0, 0xFFFFFFFF });
    endPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMASYS_SYS_TRIGGER_START_MASKB, 0, 0, 0, 0xFFFFFFFF });
    endPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASK, 0, 0, 0, 0xFFFFFFFF });
    endPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASKB, 0, 0, 0, 0xFFFFFFFF });
    endPassRegops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, type, 0, 0, 0, 0, NV_PERF_PMMSYS_CONTROL(perfmonIdx), 0, 0, 0, 0xFFFFFFFF });

    return status;
}

NV_STATUS PmHalGA100::getPmaChannelState(SPtr<RmApi::Profilerv2>& profiler, NvU64& outbase, NvU32& outsize, NvU64& memByteAddr, NvBool& streamEnabled, NvU32& memBytes, NvU32& memHead, NvBool& pmaLegacyMode, NvU32 pmaChIdx)
{
    NV_STATUS status = NV_OK;
    vector<NV2080_CTRL_GPU_REG_OP> regops;
    NvU8 type = NV2080_CTRL_GPU_REG_OP_TYPE_GLOBAL;
    NvU8 op = NV2080_CTRL_GPU_REG_OP_READ_32;
    NvU32 pmaMisc = 0;
    
    vector<NvU32> offsets
    {
        NV_PERF_PMASYS_CHANNEL_OUTBASE(0),
        NV_PERF_PMASYS_CHANNEL_OUTBASEUPPER(0),
        NV_PERF_PMASYS_CHANNEL_OUTSIZE(0),
        NV_PERF_PMASYS_CHANNEL_MEM_BYTES_ADDR(0),
        NV_PERF_PMASYS_CHANNEL_CONTROL_USER(0),
        NV_PERF_PMASYS_CHANNEL_MEM_BYTES(0),
        NV_PERF_PMASYS_CHANNEL_MEM_HEAD(0),
        NV_PERF_PMASYS_CONTROLREG,
    };

    for (int i = 0; i < offsets.size(); i++)
    {
        NV2080_CTRL_GPU_REG_OP regop = 
            {
                op,
                type,
                0,
                0,
                0,
                0,
                offsets[i],
                0,
                0,
                0xFFFFFFFF,
                0xFFFFFFFF
            };
        regops.push_back(regop);
    }
    status = profiler->execRegopsLegacy(regops);
    if (status != NV_OK)
        return status;

    map<NvU32, NvU32> regOffsetValMap;
    for (int i = 0; i < offsets.size(); i++)
    {
        regOffsetValMap[regops[i].regOffset] = regops[i].regValueLo;
    }

    pmaMisc = regOffsetValMap[NV_PERF_PMASYS_CHANNEL_CONTROL_USER(0)];
    streamEnabled = FLD_TEST_DRF(_PERF, _PMASYS_CHANNEL_CONTROL_USER, _STREAM, _ENABLE, pmaMisc);
    pmaLegacyMode = FLD_TEST_DRF(_PERF, _PMASYS_CONTROLREG, _LEGACY_MODE, _ENABLE, regOffsetValMap[NV_PERF_PMASYS_CONTROLREG]);
    outsize = regOffsetValMap[NV_PERF_PMASYS_CHANNEL_OUTSIZE(0)];
    memHead = regOffsetValMap[NV_PERF_PMASYS_CHANNEL_MEM_HEAD(0)];
    memBytes = regOffsetValMap[NV_PERF_PMASYS_CHANNEL_MEM_BYTES(0)];
    outbase = ((NvU64) regOffsetValMap[NV_PERF_PMASYS_CHANNEL_OUTBASEUPPER(0)] << 32) | regOffsetValMap[NV_PERF_PMASYS_CHANNEL_OUTBASE(0)];
    memByteAddr = ((NvU64) regOffsetValMap[NV_PERF_PMASYS_CHANNEL_OUTBASEUPPER(0)] << 32) | regOffsetValMap[NV_PERF_PMASYS_CHANNEL_MEM_BYTES_ADDR(0)];

    return status;
}

NV_STATUS PmHalGA100::getRegopsUnalignedOffsetsWithExpectation(NvU8 op, NvU8 type, RegopsWithExpectations& regopsWithExpectations, NvU32 pmaChIdx)
{
    NV_STATUS status = NV_OK;
    NvU32 regopStatus = NV2080_CTRL_GPU_REG_OP_STATUS_INVALID_OFFSET;
    NvU32 regopStatusSuccess = NV2080_CTRL_GPU_REG_OP_STATUS_SUCCESS;

    RegOffsetWithExpectation offsetsWithExpectations[] =
    {
        {NV_PERF_PMMSYS_TRIG0_SEL(0)+1,             regopStatus },
        {NV_PERF_PMMFBP_FBP0_TRIG0_SEL(0)+2,        regopStatus },
        {NV_PERF_PMMGPC_GPC0_TRIG0_SEL(0),          regopStatusSuccess },
        {NV_PERF_PMMSYSROUTER_GLOBAL_CNTRL+2,       regopStatus },
        {NV_PERF_PMMFBP_FBP0ROUTER_GLOBAL_CNTRL,    regopStatusSuccess },
        {NV_PERF_PMMGPC_GPC0ROUTER_GLOBAL_CNTRL+3,  regopStatus },
        {NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASKB,    regopStatusSuccess },
    };

    for (int i = 0; i < sizeof(offsetsWithExpectations)/sizeof(RegOffsetWithExpectation); i++)
    {
        NVB0CC_GPU_REG_OP regop = 
            {
                op,
                type,
                0,
                0,
                0,
                0,
                offsetsWithExpectations[i].offset,
                0,
                0,
                0xFFFFFFFF,
                0xFFFFFFFF
            };
        regopsWithExpectations.regops.push_back(regop);
        regopsWithExpectations.expectations.push_back(offsetsWithExpectations[i].expectation);
    }

    return status;
}

NV_STATUS PmHalGA100::getSysPerfmonIndex(NvU32& index)
{
    index = 38; // SMC_A perfmon to work under SMC/Non-SMC
    return NV_OK;
}
            
static const NvU32 _hwpmSysPerfmonRegisters[] =
{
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
    NV_PERF_PMMSYS_SYS0_THRESHCNT(0),
    NV_PERF_PMMSYS_SYS0_TRIGGERCNT(0),
    NV_PERF_PMMSYS_SYS0_SAMPLECNT(0),
    NV_PERF_PMMSYS_SYS0_CONTROL(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT0(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT1(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT2(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT3(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT4(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT5(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT6(0),
    NV_PERF_PMMSYS_SYS0_RAWCNT7(0),
    NV_PERF_PMMSYS_SYS0_RAWSMPLCNT(0),
    NV_PERF_PMMSYS_SYS0_CTXSW0(0),
    NV_PERF_PMMSYS_SYS0_CTXSW1(0),
    NV_PERF_PMMSYS_SYS0_CONTROLB(0),
    NV_PERF_PMMSYS_SYS0_CONTROLC(0),
    NV_PERF_PMMSYS_SYS0_PERFMONID(0),
    NV_PERF_PMMSYS_SYS0_CTXSW2(0),
    NV_PERF_PMMSYS_SYS0_CTXSW3(0),
    NV_PERF_PMMSYS_SYS0_CTXSW4(0),
    NV_PERF_PMMSYS_SYS0_TOTAL_TRIG_RCV(0),
};

static const NvU32 _hwpmGpcPerfmonRegisters[] =
{
    NV_PERF_PMMGPC_GPC0_TRIG0_SEL(0),
    NV_PERF_PMMGPC_GPC0_TRIG0_OP(0),
    NV_PERF_PMMGPC_GPC0_TRIG1_SEL(0),
    NV_PERF_PMMGPC_GPC0_TRIG1_OP(0),
    NV_PERF_PMMGPC_GPC0_EVENT_SEL(0),
    NV_PERF_PMMGPC_GPC0_EVENT_OP(0),
    NV_PERF_PMMGPC_GPC0_SAMPLE_SEL(0),
    NV_PERF_PMMGPC_GPC0_SAMPLE_OP(0),
    NV_PERF_PMMGPC_GPC0_SETFLAG_OP(0),
    NV_PERF_PMMGPC_GPC0_CLRFLAG_OP(0),
    NV_PERF_PMMGPC_GPC0_SELECTMUX(0),
    NV_PERF_PMMGPC_GPC0_ENGINE_SEL(0),
    NV_PERF_PMMGPC_GPC0_ELAPSED(0),
    NV_PERF_PMMGPC_GPC0_MODEC5CNT(0),
    NV_PERF_PMMGPC_GPC0_CYCLECNT(0),
    NV_PERF_PMMGPC_GPC0_MODEC6CNT(0),
    NV_PERF_PMMGPC_GPC0_EVENTCNT(0),
    NV_PERF_PMMGPC_GPC0_THRESHCNT(0),
    NV_PERF_PMMGPC_GPC0_TRIGGERCNT(0),
    NV_PERF_PMMGPC_GPC0_SAMPLECNT(0),
    NV_PERF_PMMGPC_GPC0_CONTROL(0),
    NV_PERF_PMMGPC_GPC0_RAWCNT0(0),
    NV_PERF_PMMGPC_GPC0_RAWCNT1(0),
    NV_PERF_PMMGPC_GPC0_RAWCNT2(0),
    NV_PERF_PMMGPC_GPC0_RAWCNT3(0),
    NV_PERF_PMMGPC_GPC0_RAWCNT4(0),
    NV_PERF_PMMGPC_GPC0_RAWCNT5(0),
    NV_PERF_PMMGPC_GPC0_RAWCNT6(0),
    NV_PERF_PMMGPC_GPC0_RAWCNT7(0),
    NV_PERF_PMMGPC_GPC0_RAWSMPLCNT(0),
    NV_PERF_PMMGPC_GPC0_CTXSW0(0),
    NV_PERF_PMMGPC_GPC0_CTXSW1(0),
    NV_PERF_PMMGPC_GPC0_CONTROLB(0),
    NV_PERF_PMMGPC_GPC0_CONTROLC(0),
    NV_PERF_PMMGPC_GPC0_PERFMONID(0),
    NV_PERF_PMMGPC_GPC0_CTXSW2(0),
    NV_PERF_PMMGPC_GPC0_CTXSW3(0),
    NV_PERF_PMMGPC_GPC0_CTXSW4(0),
    NV_PERF_PMMGPC_GPC0_TOTAL_TRIG_RCV(0),
};

static const NvU32 _hwpmFbpPerfmonRegisters[] =
{
    NV_PERF_PMMFBP_FBP0_TRIG0_SEL(0),
    NV_PERF_PMMFBP_FBP0_TRIG0_OP(0),
    NV_PERF_PMMFBP_FBP0_TRIG1_SEL(0),
    NV_PERF_PMMFBP_FBP0_TRIG1_OP(0),
    NV_PERF_PMMFBP_FBP0_EVENT_SEL(0),
    NV_PERF_PMMFBP_FBP0_EVENT_OP(0),
    NV_PERF_PMMFBP_FBP0_SAMPLE_SEL(0),
    NV_PERF_PMMFBP_FBP0_SAMPLE_OP(0),
    NV_PERF_PMMFBP_FBP0_SETFLAG_OP(0),
    NV_PERF_PMMFBP_FBP0_CLRFLAG_OP(0),
    NV_PERF_PMMFBP_FBP0_SELECTMUX(0),
    NV_PERF_PMMFBP_FBP0_ENGINE_SEL(0),
    NV_PERF_PMMFBP_FBP0_ELAPSED(0),
    NV_PERF_PMMFBP_FBP0_MODEC5CNT(0),
    NV_PERF_PMMFBP_FBP0_CYCLECNT(0),
    NV_PERF_PMMFBP_FBP0_MODEC6CNT(0),
    NV_PERF_PMMFBP_FBP0_EVENTCNT(0),
    NV_PERF_PMMFBP_FBP0_THRESHCNT(0),
    NV_PERF_PMMFBP_FBP0_TRIGGERCNT(0),
    NV_PERF_PMMFBP_FBP0_SAMPLECNT(0),
    NV_PERF_PMMFBP_FBP0_CONTROL(0),
    NV_PERF_PMMFBP_FBP0_RAWCNT0(0),
    NV_PERF_PMMFBP_FBP0_RAWCNT1(0),
    NV_PERF_PMMFBP_FBP0_RAWCNT2(0),
    NV_PERF_PMMFBP_FBP0_RAWCNT3(0),
    NV_PERF_PMMFBP_FBP0_RAWCNT4(0),
    NV_PERF_PMMFBP_FBP0_RAWCNT5(0),
    NV_PERF_PMMFBP_FBP0_RAWCNT6(0),
    NV_PERF_PMMFBP_FBP0_RAWCNT7(0),
    NV_PERF_PMMFBP_FBP0_RAWSMPLCNT(0),
    NV_PERF_PMMFBP_FBP0_CTXSW0(0),
    NV_PERF_PMMFBP_FBP0_CTXSW1(0),
    NV_PERF_PMMFBP_FBP0_CONTROLB(0),
    NV_PERF_PMMFBP_FBP0_CONTROLC(0),
    NV_PERF_PMMFBP_FBP0_PERFMONID(0),
    NV_PERF_PMMFBP_FBP0_CTXSW2(0),
    NV_PERF_PMMFBP_FBP0_CTXSW3(0),
    NV_PERF_PMMFBP_FBP0_CTXSW4(0),
    NV_PERF_PMMFBP_FBP0_TOTAL_TRIG_RCV(0),
};

void PmHalGA100::_getAllPerfmonRegistersSmcEnabled(vector<NvU32>& regs, const SPtr<SmcPartition>& partition)
{
    NvU32 i;
    NvU32 j;
    NvU32 perfmonIdx = 0;
    std::vector<NvU32> FbpPerfmonIndices = constructPerfmonIndicesFromRanges(PmHalGA100::FbpRanges, partition->m_description.m_type);
    std::vector<NvU32> GpcPerfmonIndices = constructPerfmonIndicesFromRanges(PmHalGA100::GpcRanges, partition->m_description.m_type);
    std::vector<NvU32> SysPerfmonIndices = constructPerfmonIndicesFromRanges(PmHalGA100::SysRanges, partition->m_description.m_type);

    for (i = 0; i < NV_ARRAY_ELEMENTS32(_hwpmFbpPerfmonRegisters); i++)
    {
        for (j = 0; j < FbpPerfmonIndices.size(); j++)
        {
            perfmonIdx = FbpPerfmonIndices[j];
            regs.push_back(_hwpmFbpPerfmonRegisters[i] + 0x200 * perfmonIdx);
        }
    }
    for (i = 0; i < NV_ARRAY_ELEMENTS32(_hwpmGpcPerfmonRegisters); i++)
    {
        for (j = 0; j < GpcPerfmonIndices.size(); j++)
        {
            perfmonIdx = GpcPerfmonIndices[j];
            regs.push_back(_hwpmGpcPerfmonRegisters[i] + 0x200 * perfmonIdx);
        }
    }
    for (i = 0; i < NV_ARRAY_ELEMENTS32(_hwpmSysPerfmonRegisters); i++)
    {
        for (j = 0; j < SysPerfmonIndices.size(); j++)
        {   
            perfmonIdx = SysPerfmonIndices[j];
            regs.push_back(_hwpmSysPerfmonRegisters[i] + 0x200 * perfmonIdx);
        }
    }
}

void PmHalGA100::_getAllPerfmonRegistersSmcDisabled(vector<NvU32>& regs)
{
    NvU32 i;
    NvU32 j;
    NvU32 numSysPerfmons;
    NvU32 numGpcPerfmons;
    NvU32 numFbpPerfmons;

    getNumPerfmons(numSysPerfmons, numFbpPerfmons, numGpcPerfmons);
    for (i = 0; i < NV_ARRAY_ELEMENTS32(_hwpmFbpPerfmonRegisters); i++)
    {
        for (j = 0; j < numFbpPerfmons; j++)
        {
            regs.push_back(_hwpmFbpPerfmonRegisters[i] + 0x200*j);
        }
    }
    for (i = 0; i < NV_ARRAY_ELEMENTS32(_hwpmGpcPerfmonRegisters); i++)
    {
        for (j = 0; j < numGpcPerfmons; j++)
        {
            regs.push_back(_hwpmGpcPerfmonRegisters[i] + 0x200*j);
        }
    }
    for (i = 0; i < NV_ARRAY_ELEMENTS32(_hwpmSysPerfmonRegisters); i++)
    {
        NvU32 start;
        NvU32 end;
        getNvlinkPerfmonsRange(start, end);
        for (j = 0; j < start; j++)
        {
            regs.push_back(_hwpmSysPerfmonRegisters[i] + 0x200*j);
        }
        if (isNvlinkPerfmonsPresent())
        {
            for (j = start; j < end; j++)
            {
                regs.push_back(_hwpmSysPerfmonRegisters[i] + 0x200*j);
            }
        }
        for (j = end; j < numSysPerfmons; j++)
        {
            regs.push_back(_hwpmSysPerfmonRegisters[i] + 0x200*j);
        }
    }
}

void PmHalGA100::getAllPerfmonRegisters(vector<NvU32>& regs, const SPtr<SmcPartition>& partition)
{
    if (partition != nullptr)
    {
        _getAllPerfmonRegistersSmcEnabled(regs, partition);
    }
    else
    {
        _getAllPerfmonRegistersSmcDisabled(regs);
    }
}

NV_STATUS PmHalGA100::getPmaChannelOverflowStatus(SPtr<RmApi::Profilerv2>& profiler, NvBool& overflow)
{
    overflow = NV_FALSE;
    return NV_OK;
}

NV_STATUS PmHalGA100::clearPmaChannelOverflowStatus(SPtr<RmApi::Profilerv2>& profiler, NvU32 pmaChIdx)
{
    vector<NVB0CC_GPU_REG_OP> regops;
    NvBool allPassed = NV_FALSE;
    NvU32 pmaControlUser = 0
        | DRF_DEF(_PERF, _PMASYS_CHANNEL_CONTROL_USER, _MEMBUF_CLEAR_STATUS, _DOIT);

    regops.push_back({ NV2080_CTRL_GPU_REG_OP_WRITE_32, 0, 0, 0, 0, 0,   NV_PERF_PMASYS_CHANNEL_CONTROL_USER(0), 0, pmaControlUser, 0, DRF_SHIFTMASK(NV_PERF_PMASYS_CHANNEL_CONTROL_USER_MEMBUF_CLEAR_STATUS) });
    return profiler->execRegops(regops, NVB0CC_REGOPS_MODE_ALL_OR_NONE, allPassed);
}

NV_STATUS PmHalGA100::getNumPerfmons(NvU32& numSysPerfmons, NvU32& numFbpPerfmons, NvU32& numGpcPerfmons)
{
    numSysPerfmons = NV_PERF_PMMSYS_CONTROL__SIZE_1; 
    numFbpPerfmons = NV_PERF_PMMFBP_CONTROL__SIZE_1; 
    numGpcPerfmons = NV_PERF_PMMGPC_CONTROL__SIZE_1; 
    return NV_OK;
}

bool PmHalGA100::isNvlinkPerfmonsPresent() 
{
    return true;
}

void PmHalGA100::getNvlinkPerfmonsRange(NvU32& start, NvU32& end)
{
    // end is end iterator, not final index
    start = 6;
    end = 36;
}

static const NvU32 maxGpcPerfmons = NV_PERF_PMMGPC_CONTROL__SIZE_1;
std::vector<SmcPerfmonRange> PmHalGA100::GpcRanges
{
    {
        // HWPM_PERFMON_DOMAIN_GPC
        {
            maxGpcPerfmons, // FULL
            maxGpcPerfmons, // HALF
            maxGpcPerfmons, // QUARTER
            maxGpcPerfmons  // EIGHTH
        },
        {
            {0, 26}
        },
    },
};

static const NvU32 maxFbpaSubpPerfmons = NV_SCAL_LITTER_NUM_FBPA_PER_FBP * 2;
static const NvU32 maxLtsPerfmons = NV_SCAL_LITTER_NUM_LTC_PER_FBP * NV_SCAL_LITTER_NUM_SLICES_PER_LTC;
std::vector<SmcPerfmonRange> PmHalGA100::FbpRanges
{
    {
        // HWPM_PERFMON_DOMAIN_FBPA_SUBP
        {
            maxFbpaSubpPerfmons,        // FULL
            maxFbpaSubpPerfmons,        // HALF
            maxFbpaSubpPerfmons / 2,    // QUARTER
            maxFbpaSubpPerfmons / 4     // EIGHTH
        },
        {
            {2, 2},
            {5, 2}
        },
    },
    {
        // HWPM_PERFMON_DOMAIN_LTS
        {
            maxLtsPerfmons,        // FULL
            maxLtsPerfmons,        // HALF
            maxLtsPerfmons / 2,    // QUARTER
            maxLtsPerfmons / 4     // EIGHTH
        },
        {
            {7, 8}
        },
    },
};

static const NvU32 maxSmcaPerfmons = 1;
static const NvU32 maxSmcbPerfmons = 1;
std::vector<SmcPerfmonRange> PmHalGA100::SysRanges
{
    {
        // HWPM_PERFMON_DOMAIN_SMCA
        {
            maxSmcaPerfmons,    // FULL
            maxSmcaPerfmons,    // HALF
            maxSmcaPerfmons,    // QUARTER
            maxSmcaPerfmons     // EIGHTH
        }, 
        {
            {38, 1}
        },
    },
    {
        // HWPM_PERFMON_DOMAIN_SMCB
        {
            maxSmcbPerfmons,    // FULL
            maxSmcbPerfmons,    // HALF
            maxSmcbPerfmons,    // QUARTER
            maxSmcbPerfmons     // EIGHTH
        },
        {
            {46, 1}
        },
    },
};

std::vector<NvU32> PmHalGA100::constructPerfmonIndicesFromRanges(const std::vector<SmcPerfmonRange> &smcPerfmonRanges, PartitionType::Enum type)
{
    std::vector<NvU32> indices;

    // Convert PartitionType::Enum to its appropriate index in maxInstancesInPartition
    NvU32 partitionIdx = ((NvU32)type + 1) / 2;
    for (const auto &smcPerfmonRange : smcPerfmonRanges)
    {
        NvU32 maxPerfmons = smcPerfmonRange.maxInstancesInPartition[partitionIdx];
        NvU32 perfmonCount = 0;

        for (const std::pair<NvU32, NvU32> &range : smcPerfmonRange.ranges)
        {
            if (perfmonCount == maxPerfmons)
            {
                break;
            }

            for (NvU32 i = 0; i < range.second && perfmonCount < maxPerfmons; i++, perfmonCount++)
            {
                indices.push_back(range.first + i);
            }
        }
    }

    return indices;
}