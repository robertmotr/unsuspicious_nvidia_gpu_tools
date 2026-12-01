/*
 * NVIDIA_COPYRIGHT_BEGIN
 *
 * Copyright 2020 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * NVIDIA_COPYRIGHT_END
 */

#include <string>
#include <vector>
#include "t23x/t234/nv_ref_dev_perf.h"
#include "tegra/include/tegradrf.h"
#include "tegra/include/logmacros.h"
#include "t234perfmux.h"
#include "t234hwpmctrl.h"


#define CLASS_NAME "T234HwpmCtrl"

namespace
{
    // Captured from //hw/nvmobile/diag/perf/pml_files/t234/pm_programming_guide.txt
    const vector<PerfmonDomainInfo> orinIpPerfmonDomainInfo =
    {
        // IP, perfmonIndexBase, perfmonsPerInstance, maxNumInstance
        {TegraIpType::VI,                 0, 1, 2},    // vi0, vi1
        {TegraIpType::ISP,                2, 1, 1},    // isp0
        {TegraIpType::VIC,                3, 1, 1},    // vica0
        {TegraIpType::OFA,                4, 1, 1},    // ofaa0
        {TegraIpType::PVA,                5, 3, 1},    // pvav0, pvav1, pvac0
        {TegraIpType::NVDLA,              8, 1, 2},    // nvdlab0, nvdlab1
        {TegraIpType::DISPLAY,           10, 1, 1},    // nvdisplay0
        {TegraIpType::PMA,               11, 1, 1},    // sys0
        {TegraIpType::MGBE,              12, 1, 4},    // mgbe0, mgbe1, mgbe2, mgbe3
        {TegraIpType::SCF,               16, 1, 1},    // scf0
        {TegraIpType::NVDEC,             17, 1, 1},    // nvdeca0
        {TegraIpType::NVENC,             18, 1, 1},    // nvenca0
        {TegraIpType::MSS_GPU_HUB,       19, 1, 1},    // mssnvlhsh0
        {TegraIpType::PCIE,              20, 1, 11},   // pcie[0-10]
        {TegraIpType::MSS_CHANNEL,       31, 4, 4},    // msschannelparta[0-3], msschannelpartb[0-3], msschannelpartc[0-3], msschannelpartd[0-3]
        {TegraIpType::MSS_ISO_NISO_HUBS, 47, 2, 1},    // msshub0, msshub1
        {TegraIpType::MSS_MCF,           49, 3, 1},    // mssmcfclient0, mssmcfmem0, mssmcfmem1
    };

    // Captured from https://p4viewer.nvidia.com/get/hw/nvmobile_t234/ip/perf/hwpm_soc/1.0/dvlib/pml_files/golden/pm_programming_guide.txt
    const vector<BitPostionInfo> orinBusInfo =
    {
        {"NVDLA", "PARTS0", 0x16},
        {"NVDLA", "PARTS1", 0x26},
        {"NVDLA", "PARTC0", 0x36},
        {"NVDLA", "PARTC1", 0x46},
        {"NVDLA", "PARTO", 0x56},
        {"NVDLA", "PARTR", 0x66},
    };

// FIXME: Import pm_signals.h
#define NV_PERF_PMMSYS_SYS0_SIGVAL_ZERO                                                   0
#define NV_PERF_PMMSYS_SYS0_SIGVAL_ONE                                                    1
#define NV_PERF_PMMSYS_SYS0_SIGVAL_PMA_TRIGGER                                            2

}

T234HwpmCtrl::T234HwpmCtrl()
{

}

T234HwpmCtrl::~T234HwpmCtrl()
{
    LOG_ENT();
    m_pSocHwpmDriver.reset();
    LOG_EXT();
}

RC T234HwpmCtrl::EnablePmaStreaming(const PmaConfigurationParams& Params)
{
    RC rc = OK;

    // Use new PMA registers
    UINT32 pmaControlReg = RF_NUM(NV_PERF_PMASYS_CONTROLREG_LEGACY_MODE, NV_PERF_PMASYS_CONTROLREG_LEGACY_MODE_DISABLE);
    CHECK_RC(RegWr(NV_PERF_PMASYS_CONTROLREG, pmaControlReg));

    UINT32 channelConfigUser = 0;
    if (Params.keepLatest)
    {
        channelConfigUser |= RF_NUM(NV_PERF_PMASYS_CHANNEL_CONFIG_USER_KEEP_LATEST, NV_PERF_PMASYS_CHANNEL_CONFIG_USER_KEEP_LATEST_ENABLE);
    }
    else
    {
        channelConfigUser |= RF_NUM(NV_PERF_PMASYS_CHANNEL_CONFIG_USER_KEEP_LATEST, NV_PERF_PMASYS_CHANNEL_CONFIG_USER_KEEP_LATEST_DISABLE);
    }

    CHECK_RC(RegWr(NV_PERF_PMASYS_CHANNEL_CONFIG_USER(0), channelConfigUser));

    // Enable MBU SMB
    UINT32 channelConfigSecure = 0
        | RF_NUM(NV_PERF_PMASYS_CHANNEL_CONFIG_SECURE_MBU_CYA_SMB, NV_PERF_PMASYS_CHANNEL_CONFIG_SECURE_MBU_CYA_SMB_DISABLE);

    CHECK_RC(RegWr(NV_PERF_PMASYS_CHANNEL_CONFIG_SECURE(0), channelConfigSecure));

    // Enable streaming (and reset FIFOs)
    UINT32 pmaControlUser = 0
        | RF_NUM(NV_PERF_PMASYS_CHANNEL_CONTROL_USER_STREAM, NV_PERF_PMASYS_CHANNEL_CONTROL_USER_STREAM_ENABLE)
        | RF_NUM(NV_PERF_PMASYS_CHANNEL_CONTROL_USER_MEMBUF_CLEAR_STATUS, NV_PERF_PMASYS_CHANNEL_CONTROL_USER_MEMBUF_CLEAR_STATUS_DOIT)
        | RF_NUM(NV_PERF_PMASYS_CHANNEL_CONTROL_USER_FLUSH_COALESCE_FIFO, NV_PERF_PMASYS_CHANNEL_CONTROL_USER_FLUSH_COALESCE_FIFO_DOIT)
        | RF_NUM(NV_PERF_PMASYS_CHANNEL_CONTROL_USER_RESET_DATA_FIFO, NV_PERF_PMASYS_CHANNEL_CONTROL_USER_RESET_DATA_FIFO_DOIT);

    CHECK_RC(RegWr(NV_PERF_PMASYS_CHANNEL_CONTROL_USER(0), pmaControlUser));
    return OK;
}


RC T234HwpmCtrl::SetupPma(const PmaConfigurationParams& Params)
{
    RC rc = OK;

    // Clear TRIGGER_STATUS to get rid of any stale PMA_TRIGGER state lingering from prior runs
    CHECK_RC(RegWr(NV_PERF_PMASYS_GPC_TRIGGER_STATUS, 0x0));
    CHECK_RC(RegWr(NV_PERF_PMASYS_FBP_TRIGGER_STATUS, 0x0));
    CHECK_RC(RegWr(NV_PERF_PMASYS_SYS_TRIGGER_STATUS, 0x0));
    CHECK_RC(RegWr(NV_PERF_PMASYS_GPC_TRIGGER_STATUSB, 0x0));
    CHECK_RC(RegWr(NV_PERF_PMASYS_FBP_TRIGGER_STATUSB, 0x0));
    CHECK_RC(RegWr(NV_PERF_PMASYS_SYS_TRIGGER_STATUSB, 0x0));
    CHECK_RC(RegWr(NV_PERF_PMASYS_GPC_TRIGGERCNT, 0x0));
    CHECK_RC(RegWr(NV_PERF_PMASYS_FBP_TRIGGERCNT, 0x0));
    CHECK_RC(RegWr(NV_PERF_PMASYS_SYS_TRIGGERCNT, 0x0));

    // Enable HS streaming and allocate credits (Necessary for SOC HWPM)
    const UINT32 enableHs = RF_NUM(NV_PERF_PMMSYSROUTER_GLOBAL_CNTRL_HS_STREAM_ENABLE, NV_PERF_PMMSYSROUTER_GLOBAL_CNTRL_HS_STREAM_ENABLE_TRUE);
    const UINT32 configCredits = RF_NUM(NV_PERF_PMMSYSROUTER_HS_CONFIG_CREDITS, 0xFF);  // FIXME: credit count must be queried!
    CHECK_RC(RegWr(NV_PERF_PMMSYSROUTER_GLOBAL_CNTRL, enableHs));
    CHECK_RC(RegWr(NV_PERF_PMMSYSROUTER_HS_CONFIG, configCredits));

    // Set up trigger modes and masks
    const UINT32 triggerConfig = 0
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_DLA0FALCON)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_DLA1FALCON)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_GPMA)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_ISPFALCON)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_MGBE0)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_MGBE1)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_MGBE2)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_MGBE3)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_NVDEC)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_NVDISPLAY)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_NVENC)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_OFA)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_PCIE0)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_PCIE1)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_PCIE10)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_PCIE2)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_PCIE3)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_PCIE4)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_PCIE5)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_PCIE6)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_PCIE7)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_PCIE8)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_PCIE9)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_PVA0)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_VI2FALCON)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_VIC)
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE_ENGINE_VIFALCON);
    const UINT32 triggerConfigB = 0
        | RF_SHIFTMASK(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODEB_ENGINE_PMA);

    // TODO: Add param to switch between TESLA/MIXED
    CHECK_RC(RegWr(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODE, triggerConfig));
    CHECK_RC(RegWr(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_TESLA_MODEB, triggerConfigB));
    CHECK_RC(RegWr(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_MIXED_MODE, 0x00000000));
    CHECK_RC(RegWr(NV_PERF_PMASYS_SYS_TRIGGER_CONFIG_MIXED_MODEB, 0x00000000));

    CHECK_RC(RegWr(NV_PERF_PMASYS_SYS_TRIGGER_START_MASK, triggerConfig));
    CHECK_RC(RegWr(NV_PERF_PMASYS_SYS_TRIGGER_START_MASKB, triggerConfigB));
    CHECK_RC(RegWr(NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASK, triggerConfig));
    CHECK_RC(RegWr(NV_PERF_PMASYS_SYS_TRIGGER_STOP_MASKB, triggerConfigB));

    CHECK_RC(RegWr(NV_PERF_PMASYS_TRIGGER_MASK_SECURE0, triggerConfig));
    CHECK_RC(RegWr(NV_PERF_PMASYS_TRIGGER_MASK_SECURE1, triggerConfigB));

    // TODO: Enable PMA pulse
    // We may need to take advantage of windowed mode, or add another function to "start pulse" as LOP does.

    // Enable PMA streaming
    CHECK_RC(EnablePmaStreaming(Params));

    // Enable PMMROUTER engine status for debugging
    const UINT32 routerEngineStatus = RF_NUM(NV_PERF_PMMSYSROUTER_ENGINESTATUS_ENABLE, NV_PERF_PMMSYSROUTER_ENGINESTATUS_ENABLE_OUT);
    CHECK_RC(RegWr(NV_PERF_PMMSYSROUTER_ENGINESTATUS, routerEngineStatus));

    return OK;
}

RC T234HwpmCtrl::ResetCYA(const UINT32 PerfmonIdx)
{
    RC rc;

    CHECK_RC(RegWr(NV_PERF_PMMSYS_CLAMP_CYA_CONTROL(PerfmonIdx), 0x0));
    CHECK_RC(RegWr(NV_PERF_PMMSYS_WBSKEW0(PerfmonIdx), 0x0));
    CHECK_RC(RegWr(NV_PERF_PMMSYS_WBSKEW1(PerfmonIdx), 0x0));
    CHECK_RC(RegWr(NV_PERF_PMMSYS_WBSKEW2(PerfmonIdx), 0x0));
    CHECK_RC(RegWr(NV_PERF_PMMSYS_WBSKEW_CHAIN0(PerfmonIdx), 0x0));
    CHECK_RC(RegWr(NV_PERF_PMMSYS_WBSKEW_CHAIN1(PerfmonIdx), 0x0));

    return OK;
}

RC T234HwpmCtrl::SetupPmm(const PmmConfigurationParams& Params)
{
    if (m_Mode == MODE_B)
        return SetupPmmModeB(Params);

    return SetupPmmStreaming(Params);
}

RC T234HwpmCtrl::SetupPmmStreaming(const PmmConfigurationParams& Params)
{
    RC rc = OK;

    for (auto it = m_SocDevice.availablePerfmonIndices.begin(); it != m_SocDevice.availablePerfmonIndices.end(); it++)
    {
        const UINT32 perfmonIdx = *it;

        // Set ENGINE_SEL to pma_trigger
        CHECK_RC(RegWr(NV_PERF_PMMSYS_ENGINE_SEL(perfmonIdx), NV_PERF_PMMSYS_SYS0_SIGVAL_PMA_TRIGGER));

        // CONTROLB
        UINT32 controlB = 0;
        if (m_Mode == MODE_C)
        {
            controlB |= RF_NUM(NV_PERF_PMMSYS_CONTROLB_COUNTING_MODE, NV_PERF_PMMSYS_CONTROLB_COUNTING_MODE_LEGACY);
        }
        else
        {
            // Enable GCM for mode E
            controlB |= RF_NUM(NV_PERF_PMMSYS_CONTROLB_COUNTING_MODE, NV_PERF_PMMSYS_CONTROLB_COUNTING_MODE_GENERAL);
        }
        if (Params.enableLocalTriggering)
        {
            controlB |= RF_NUM(NV_PERF_PMMSYS_CONTROLB_PMLOCALTRIGA_EN, NV_PERF_PMMSYS_CONTROLB_PMLOCALTRIGA_EN_ENABLE);
            controlB |= RF_NUM(NV_PERF_PMMSYS_CONTROLB_PMLOCALTRIGB_EN, NV_PERF_PMMSYS_CONTROLB_PMLOCALTRIGB_EN_ENABLE);
        }

        CHECK_RC(RegWr(NV_PERF_PMMSYS_CONTROLB(perfmonIdx), controlB));

        // Reset CYA control
        CHECK_RC(ResetCYA(perfmonIdx));

        // Reset RAWCNT
        CHECK_RC(RegWr(NV_PERF_PMMSYS_RAWCNT0(perfmonIdx), 0x0));
        CHECK_RC(RegWr(NV_PERF_PMMSYS_RAWCNT1(perfmonIdx), 0x0));
        CHECK_RC(RegWr(NV_PERF_PMMSYS_RAWCNT2(perfmonIdx), 0x0));
        CHECK_RC(RegWr(NV_PERF_PMMSYS_RAWCNT3(perfmonIdx), 0x0));
        CHECK_RC(RegWr(NV_PERF_PMMSYS_RAWCNT4(perfmonIdx), 0x0));
        CHECK_RC(RegWr(NV_PERF_PMMSYS_RAWCNT5(perfmonIdx), 0x0));
        CHECK_RC(RegWr(NV_PERF_PMMSYS_RAWCNT6(perfmonIdx), 0x0));
        CHECK_RC(RegWr(NV_PERF_PMMSYS_RAWCNT7(perfmonIdx), 0x0));

        // Program counter inputs
        if (m_Mode == MODE_C)
        {
            UINT32 signalSel;
            if (Params.collectOne)
            {
                signalSel = 0
                    | RF_NUM(NV_PERF_PMMSYS_TRIG0_SEL_SEL0, NV_PERF_PMMSYS_SYS0_SIGVAL_ONE)
                    | RF_NUM(NV_PERF_PMMSYS_TRIG0_SEL_SEL1, NV_PERF_PMMSYS_SYS0_SIGVAL_ONE)
                    | RF_NUM(NV_PERF_PMMSYS_TRIG0_SEL_SEL2, NV_PERF_PMMSYS_SYS0_SIGVAL_ONE)
                    | RF_NUM(NV_PERF_PMMSYS_TRIG0_SEL_SEL3, NV_PERF_PMMSYS_SYS0_SIGVAL_ONE);
            }
            else
            {
                signalSel = 0
                    | RF_NUM(NV_PERF_PMMSYS_TRIG0_SEL_SEL0, NV_PERF_PMMSYS_SYS0_SIGVAL_ZERO)
                    | RF_NUM(NV_PERF_PMMSYS_TRIG0_SEL_SEL1, NV_PERF_PMMSYS_SYS0_SIGVAL_ZERO)
                    | RF_NUM(NV_PERF_PMMSYS_TRIG0_SEL_SEL2, NV_PERF_PMMSYS_SYS0_SIGVAL_ZERO)
                    | RF_NUM(NV_PERF_PMMSYS_TRIG0_SEL_SEL3, NV_PERF_PMMSYS_SYS0_SIGVAL_ZERO);
            }

            // Collect ONE or ZERO across all counters
            // Check pri_perf_pmm.ref for mode C programming details
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG0_SEL(perfmonIdx), signalSel));  // CNTR 1, 2, 3
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG0_OP(perfmonIdx), 0x0000AAAA));  // CNTR 0
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG1_SEL(perfmonIdx), signalSel));  // CNTR 5, 6, 7
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG1_OP(perfmonIdx), 0x0000AAAA));  // CNTR 4
            CHECK_RC(RegWr(NV_PERF_PMMSYS_EVENT_SEL(perfmonIdx), signalSel));  // CNTR 9, 10, 11
            CHECK_RC(RegWr(NV_PERF_PMMSYS_EVENT_OP(perfmonIdx), 0x0000AAAA));  // CNTR 8

            // Set sample strobe = PMA trigger
            UINT32 sampleSel = RF_NUM(NV_PERF_PMMSYS_SAMPLE_SEL_SEL3, NV_PERF_PMMSYS_SYS0_SIGVAL_PMA_TRIGGER);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_SAMPLE_SEL(perfmonIdx), sampleSel));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_SAMPLE_OP(perfmonIdx), 0x0000FF00));
        }
        else  // mode E
        {
            // SEL, OP, INPUTSEL registers are not used in this test
            // TODO: Should we configure 4 counters to observe different sources of ONE/TRUE signal?
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG0_SEL(perfmonIdx), 0x0));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG1_SEL(perfmonIdx), 0x0));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_EVENT_SEL(perfmonIdx), 0x0));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_SAMPLE_SEL(perfmonIdx), 0x0));

            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG0_OP(perfmonIdx), 0x0));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG1_OP(perfmonIdx), 0x0));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_EVENT_OP(perfmonIdx), 0x0));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_SAMPLE_OP(perfmonIdx), 0x0));

            CHECK_RC(RegWr(NV_PERF_PMMSYS_FT0_INPUTSEL(perfmonIdx), 0x0));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_FT1_INPUTSEL(perfmonIdx), 0x0));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_FT2_INPUTSEL(perfmonIdx), 0x0));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_FT3_INPUTSEL(perfmonIdx), 0x0));

            // Configure counters by INC
            const UINT32 signalSel = (Params.collectOne) ? 1 : 0;  // 0: false, 1: true on GCM reduced watchbus
            const UINT32 counterInc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCMASK, 0x1)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCBASE, signalSel)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR0_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCFN, NV_PERF_PMMSYS_CNTR0_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR0_INC(perfmonIdx), counterInc));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR1_INC(perfmonIdx), counterInc));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR2_INC(perfmonIdx), counterInc));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR3_INC(perfmonIdx), counterInc));
        }

        // Set Perfmon Id
        const UINT32 socPerfmonPrefix = 0x700;  // TODO: Temporary identifier
        const UINT32 perfmonId = perfmonIdx | socPerfmonPrefix;
        CHECK_RC(RegWr(NV_PERF_PMMSYS_PERFMONID(perfmonIdx), perfmonId));

        // Finally, program CONTROL register
        UINT32 pmmControl = 0
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_MODE, (Params.useModeC) ? NV_PERF_PMMSYS_CONTROL_MODE_C : NV_PERF_PMMSYS_CONTROL_MODE_E)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_ADDTOCTR, NV_PERF_PMMSYS_CONTROL_ADDTOCTR_INCR)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_CLEAR_EVENT_ONCE, NV_PERF_PMMSYS_CONTROL_CLEAR_EVENT_ONCE_DISABLE)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_EVENT_SYNC_MODE, NV_PERF_PMMSYS_CONTROL_EVENT_SYNC_MODE_LEVEL)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_FLAG_SYNC_MODE, NV_PERF_PMMSYS_CONTROL_FLAG_SYNC_MODE_LEVEL)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_MODEC_4X16_4X32, NV_PERF_PMMSYS_CONTROL_MODEC_4X16_4X32_DISABLE)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_CTXSW_MODE, NV_PERF_PMMSYS_CONTROL_CTXSW_MODE_DISABLED)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_TIMEBASE_CYCLES, NV_PERF_PMMSYS_CONTROL_TIMEBASE_CYCLES_DISABLED)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_SHADOW_STATE, NV_PERF_PMMSYS_CONTROL_SHADOW_STATE_INVALID)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_DRIVE_DEBUG_PORT, NV_PERF_PMMSYS_CONTROL_DRIVE_DEBUG_PORT_NORMAL)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_CTXSW_TIMER, NV_PERF_PMMSYS_CONTROL_CTXSW_TIMER_ENABLE)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_WBMASK, NV_PERF_PMMSYS_CONTROL_WBMASK_DISABLE);
        CHECK_RC(RegWr(NV_PERF_PMMSYS_CONTROL(perfmonIdx), pmmControl));
    }

    return OK;
}

RC T234HwpmCtrl::SetEmptyTruthTables(const UINT32 PerfmonIdx)
{
    RC rc = OK;
    CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG0_OP(PerfmonIdx), 0x0));
    CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG1_OP(PerfmonIdx), 0x0));
    CHECK_RC(RegWr(NV_PERF_PMMSYS_EVENT_OP(PerfmonIdx), 0x0));
    CHECK_RC(RegWr(NV_PERF_PMMSYS_SAMPLE_OP(PerfmonIdx), 0x0));
    CHECK_RC(RegWr(NV_PERF_PMMSYS_FT0_INPUTSEL(PerfmonIdx), 0x0));
    CHECK_RC(RegWr(NV_PERF_PMMSYS_FT1_INPUTSEL(PerfmonIdx), 0x0));
    CHECK_RC(RegWr(NV_PERF_PMMSYS_FT2_INPUTSEL(PerfmonIdx), 0x0));
    CHECK_RC(RegWr(NV_PERF_PMMSYS_FT3_INPUTSEL(PerfmonIdx), 0x0));

    return OK;
}

RC T234HwpmCtrl::SetupPmmModeB(const PmmConfigurationParams& Params)
{
    RC rc = OK;
    LOG_ENT();

    for (auto it = m_SocDevice.availablePerfmonIndices.begin(); it != m_SocDevice.availablePerfmonIndices.end(); it++)
    {
        const UINT32 perfmonIdx = *it;
        //const UINT32 perfmonIdx = 3;  // vica0
        Printf(Tee::PriNormal, "SetupPMM perfmon index: 0x%x counter group:%s\n", perfmonIdx, Params.counterName.c_str());
        // Set ENGINE_SEL to pma_trigger
        CHECK_RC(RegWr(NV_PERF_PMMSYS_ENGINE_SEL(perfmonIdx), NV_PERF_PMMSYS_SYS0_SIGVAL_PMA_TRIGGER));

        // Enable GCM for mode E
        UINT32 controlB = 0
            | RF_NUM(NV_PERF_PMMSYS_CONTROLB_COUNTING_MODE, NV_PERF_PMMSYS_CONTROLB_COUNTING_MODE_GENERAL);
        CHECK_RC(RegWr(NV_PERF_PMMSYS_CONTROLB(perfmonIdx), controlB));

        // Set perfmon id
        const UINT32 socPerfmonPrefix = 0x700;  // TODO: Temporary identifier
        const UINT32 perfmonId = perfmonIdx | socPerfmonPrefix;
        CHECK_RC(RegWr(NV_PERF_PMMSYS_PERFMONID(perfmonIdx), perfmonId));

        if (Params.counterName == "true_false")
        {
            Printf(Tee::PriNormal, "true_false\n");
            // Reset CYA control
            CHECK_RC(ResetCYA(perfmonIdx));

            // Map 16-bit signals onto reduced watchbus by SEL
            CHECK_RC(RegWr(NV_PERF_PMMSYS_EVENT_SEL(perfmonIdx), 0x00000000));  // FALSE
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG0_SEL(perfmonIdx), 0x00000000));  // TRUE
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG1_SEL(perfmonIdx), 0x01010101));  // FALSE
            CHECK_RC(RegWr(NV_PERF_PMMSYS_SAMPLE_SEL(perfmonIdx), 0x01010101)); // TRUE

            // Do not use truth tables
            CHECK_RC(SetEmptyTruthTables(perfmonIdx));

            // Configure counters by INC
            const UINT32 counter0Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCMASK, 0x1)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCBASE, 0)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR0_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCFN, NV_PERF_PMMSYS_CNTR0_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR0_INC(perfmonIdx), counter0Inc)); // Reduced watchbus FALSE
            const UINT32 counter1Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_INCMASK, 0x1)
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_INCBASE, 1)
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR1_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_INCFN, NV_PERF_PMMSYS_CNTR1_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR1_INC(perfmonIdx), counter1Inc)); // Reduced watchbus TRUE
            const UINT32 counter2Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_INCMASK, 0xFF)
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_INCBASE, 2)
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR2_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_INCFN, NV_PERF_PMMSYS_CNTR2_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR2_INC(perfmonIdx), counter2Inc));  // General watchbus FALSE
            const UINT32 counter3Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_INCMASK, 0xFF)
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_INCBASE, 10)
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR3_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_INCFN, NV_PERF_PMMSYS_CNTR3_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR3_INC(perfmonIdx), counter3Inc));  // General watchbus TRUE
        }
        else if (m_SocDevice.name == "VIC" && Params.counterName == "static_pattern")
        {
            Printf(Tee::PriNormal, "VIC static_pattern\n");
            // TODO: Falcon perfmux NV_PVIC_FALCON_PMM does not have static pattern signals
            // Setting each bit to profile {0001} by vic2pm_static_pattern_0_1_group + vic2pm_static_pattern_1_1_group signals
            // Source: //hw/nvmobile/diag/perf/pml_files/t234/pm_programming_guide.txt
            UINT32 perfmuxSel = 0
                | RF_NUM(NV_PVIC_PERFMUX_CONTROL_PERFMUX_SEL, 0x7d)     // 1_1
                | RF_NUM(NV_PVIC_PERFMUX_CONTROL_PERFMUX_SEL1, 0x7c)    // 0_1
                | RF_NUM(NV_PVIC_PERFMUX_CONTROL_PERFMUX_SEL2, 0x7c)    // 0_1
                | RF_NUM(NV_PVIC_PERFMUX_CONTROL_PERFMUX_SEL3, 0x7c);   // 0_1
            CHECK_RC(RegWr(NV_ADDRESS_MAP_VIC_BASE + NV_PVIC_PERFMUX_CONTROL, perfmuxSel));
            CHECK_RC(RegWr(NV_ADDRESS_MAP_VIC_BASE + NV_PVIC_PERFMUX_CONTROL1, perfmuxSel));
            CHECK_RC(RegWr(NV_ADDRESS_MAP_VIC_BASE + NV_PVIC_PERFMUX_CONTROL2, perfmuxSel));
            CHECK_RC(RegWr(NV_ADDRESS_MAP_VIC_BASE + NV_PVIC_PERFMUX_CONTROL3, perfmuxSel));
            CHECK_RC(RegWr(NV_ADDRESS_MAP_VIC_BASE + NV_PVIC_PERFMUX_CONTROL_EN, 0
                | RF_NUM(NV_PVIC_PERFMUX_CONTROL_EN_BUSEN, NV_PVIC_PERFMUX_CONTROL_EN_BUSEN_ON)));

            // Reset CYA control
            CHECK_RC(ResetCYA(perfmonIdx));

            // Map 16-bit signals onto reduced watchbus by SEL
            CHECK_RC(RegWr(NV_PERF_PMMSYS_EVENT_SEL(perfmonIdx), 0x19181716));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG0_SEL(perfmonIdx), 0x1D1C1B1A));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG1_SEL(perfmonIdx), 0x21201F1E));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_SAMPLE_SEL(perfmonIdx), 0x25242322));

            // Do not use truth tables
            CHECK_RC(SetEmptyTruthTables(perfmonIdx));

            // Configure counters by INC
            const UINT32 counter0Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCMASK, 0xF)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCBASE, 2)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR0_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCFN, NV_PERF_PMMSYS_CNTR0_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR0_INC(perfmonIdx), counter0Inc));
            const UINT32 counter1Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_INCMASK, 0xF)
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_INCBASE, 6)
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR1_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_INCFN, NV_PERF_PMMSYS_CNTR1_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR1_INC(perfmonIdx), counter1Inc));
            const UINT32 counter2Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_INCMASK, 0xF)
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_INCBASE, 10)
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR2_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_INCFN, NV_PERF_PMMSYS_CNTR2_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR2_INC(perfmonIdx), counter2Inc));
            const UINT32 counter3Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_INCMASK, 0xF)
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_INCBASE, 14)
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR3_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_INCFN, NV_PERF_PMMSYS_CNTR3_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR3_INC(perfmonIdx), counter3Inc));
        }
        else if (m_SocDevice.name == "VIC" && Params.counterName == "mss_read_write")
        {
            Printf(Tee::PriNormal, "VIC mss_read_write\n");
            // Select MSS signals from watchbus
            // Source: //hw/nvmobile/diag/perf/pml_files/t234/pm_programming_guide.txt
            UINT32 perfmuxSel = 0
                | RF_NUM(NV_PVIC_PERFMUX_CONTROL_PERFMUX_SEL, 0x27)     // vic2pm_vic2mss_read_request
                | RF_NUM(NV_PVIC_PERFMUX_CONTROL_PERFMUX_SEL1, 0x28)    // vic2pm_vic2mss_read_response
                | RF_NUM(NV_PVIC_PERFMUX_CONTROL_PERFMUX_SEL2, 0x2d)    // vic2pm_vic2mss_write_request
                | RF_NUM(NV_PVIC_PERFMUX_CONTROL_PERFMUX_SEL3, 0x2e);   // vic2pm_vic2mss_write_response
            CHECK_RC(RegWr(NV_ADDRESS_MAP_VIC_BASE + NV_PVIC_PERFMUX_CONTROL, perfmuxSel));
            CHECK_RC(RegWr(NV_ADDRESS_MAP_VIC_BASE + NV_PVIC_PERFMUX_CONTROL1, 0x0));
            CHECK_RC(RegWr(NV_ADDRESS_MAP_VIC_BASE + NV_PVIC_PERFMUX_CONTROL2, 0x0));
            CHECK_RC(RegWr(NV_ADDRESS_MAP_VIC_BASE + NV_PVIC_PERFMUX_CONTROL3, 0x0));
            CHECK_RC(RegWr(NV_ADDRESS_MAP_VIC_BASE + NV_PVIC_PERFMUX_CONTROL_EN, 0
                | RF_NUM(NV_PVIC_PERFMUX_CONTROL_EN_BUSEN, NV_PVIC_PERFMUX_CONTROL_EN_BUSEN_ON)));

            // Reset CYA control
            CHECK_RC(ResetCYA(perfmonIdx));

            // Map 16-bit signals onto reduced watchbus by SEL
            CHECK_RC(RegWr(NV_PERF_PMMSYS_EVENT_SEL(perfmonIdx), 0x19181716));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG0_SEL(perfmonIdx), 0x1D1C1B1A));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG1_SEL(perfmonIdx), 0x21201F1E));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_SAMPLE_SEL(perfmonIdx), 0x25242322));

            // Do not use truth tables
            CHECK_RC(SetEmptyTruthTables(perfmonIdx));

            // Configure counters by INC
            const UINT32 counter0Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCMASK, 0x1)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCBASE, 2)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR0_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCFN, NV_PERF_PMMSYS_CNTR0_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR0_INC(perfmonIdx), counter0Inc));  // vic2pm_vic2mss_read_request
            const UINT32 counter1Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_INCMASK, 0xF)
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_INCBASE, 3)
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR1_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_INCFN, NV_PERF_PMMSYS_CNTR1_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR1_INC(perfmonIdx), counter1Inc));  // vic2pm_vic2mss_read_response
            const UINT32 counter2Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_INCMASK, 0xF)
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_INCBASE, 4)
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR2_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_INCFN, NV_PERF_PMMSYS_CNTR2_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR2_INC(perfmonIdx), counter2Inc));  // vic2pm_vic2mss_write_request
            const UINT32 counter3Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_INCMASK, 0xF)
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_INCBASE, 5)
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR3_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_INCFN, NV_PERF_PMMSYS_CNTR3_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR3_INC(perfmonIdx), counter3Inc));  // vic2pm_vic2mss_write_response
        }
        else
        {
            Printf(Tee::PriDebug, "Skip perfmux which is programmed by upper test (partinfo:%s)\n", Params.partInfo.c_str());
            // By default, MODS test would configure perfmux
           // Reset CYA control
            CHECK_RC(ResetCYA(perfmonIdx));

            // Map 16-bit signals onto reduced watchbus by SEL

            UINT32 eventSel = 0x19181716;
            UINT32 trig0Sel = 0x1D1C1B1A;
            UINT32 trig1Sel = 0x21201F1E;
            UINT32 sampleSel = 0x25242322;

            UINT08 signalLsb = 0x16;

            for (auto bitInfo : orinBusInfo)
            {
                if (bitInfo.deviceName == m_SocDevice.name && bitInfo.partInfo == Params.partInfo)
                {
                    Printf(Tee::PriDebug, "found: %s %s 0x%x\n", m_SocDevice.name.c_str(),
                                        bitInfo.partInfo.c_str(), bitInfo.lsbBitposition);

                    signalLsb = bitInfo.lsbBitposition;
                }
            }

            if (signalLsb != 0x16)
            {
                eventSel = ((signalLsb + 3) << 24) | ((signalLsb + 2) << 16)
                            | ((signalLsb + 1) << 8) | signalLsb;

                signalLsb += 4;
                trig0Sel = ((signalLsb + 3) << 24) | ((signalLsb + 2) << 16)
                            | ((signalLsb + 1) << 8) | signalLsb;

                signalLsb += 4;
                trig1Sel = ((signalLsb + 3) << 24) | ((signalLsb + 2) << 16)
                            | ((signalLsb + 1) << 8) | signalLsb;

                signalLsb += 4;
                sampleSel = ((signalLsb + 3) << 24) | ((signalLsb + 2) << 16)
                            | ((signalLsb + 1) << 8) | signalLsb;

                Printf(Tee::PriDebug, "eventsel: 0x%x trig0Sel: 0x%x trig1Sel:0x%x sampleSe: 0x%x\n",
                                        eventSel, trig0Sel, trig1Sel, sampleSel);
            }

            CHECK_RC(RegWr(NV_PERF_PMMSYS_EVENT_SEL(perfmonIdx), eventSel));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG0_SEL(perfmonIdx), trig0Sel));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_TRIG1_SEL(perfmonIdx), trig1Sel));
            CHECK_RC(RegWr(NV_PERF_PMMSYS_SAMPLE_SEL(perfmonIdx), sampleSel));

            // Do not use truth tables
            CHECK_RC(SetEmptyTruthTables(perfmonIdx));

            // Configure counters by INC
            const UINT32 counter0Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCMASK, 0x1)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCBASE, 2)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR0_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR0_INC_INCFN, NV_PERF_PMMSYS_CNTR0_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR0_INC(perfmonIdx), counter0Inc));
            const UINT32 counter1Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_INCMASK, 0x1)
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_INCBASE, 3)
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR1_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR1_INC_INCFN, NV_PERF_PMMSYS_CNTR1_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR1_INC(perfmonIdx), counter1Inc));
            const UINT32 counter2Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_INCMASK, 0x1)
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_INCBASE, 4)
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR2_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR2_INC_INCFN, NV_PERF_PMMSYS_CNTR2_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR2_INC(perfmonIdx), counter2Inc));
            const UINT32 counter3Inc = 0
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_INCMASK, 0x1)
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_INCBASE, 5)
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_FUNCSEL, NV_PERF_PMMSYS_CNTR3_INC_FUNCSEL_TRUE)
                | RF_NUM(NV_PERF_PMMSYS_CNTR3_INC_INCFN, NV_PERF_PMMSYS_CNTR3_INC_INCFN_NOP);
            CHECK_RC(RegWr(NV_PERF_PMMSYS_CNTR3_INC(perfmonIdx), counter3Inc));
        }

        // Finally, program CONTROL register
        UINT32 pmmControl = 0
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_MODE, NV_PERF_PMMSYS_CONTROL_MODE_B)  // Use mode B
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_ADDTOCTR, NV_PERF_PMMSYS_CONTROL_ADDTOCTR_INCR)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_CLEAR_EVENT_ONCE, NV_PERF_PMMSYS_CONTROL_CLEAR_EVENT_ONCE_DISABLE)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_EVENT_SYNC_MODE, NV_PERF_PMMSYS_CONTROL_EVENT_SYNC_MODE_LEVEL)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_FLAG_SYNC_MODE, NV_PERF_PMMSYS_CONTROL_FLAG_SYNC_MODE_LEVEL)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_MODEC_4X16_4X32, NV_PERF_PMMSYS_CONTROL_MODEC_4X16_4X32_DISABLE)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_CTXSW_MODE, NV_PERF_PMMSYS_CONTROL_CTXSW_MODE_DISABLED)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_TIMEBASE_CYCLES, NV_PERF_PMMSYS_CONTROL_TIMEBASE_CYCLES_DISABLED)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_SHADOW_STATE, NV_PERF_PMMSYS_CONTROL_SHADOW_STATE_INVALID)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_DRIVE_DEBUG_PORT, NV_PERF_PMMSYS_CONTROL_DRIVE_DEBUG_PORT_NORMAL)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_CTXSW_TIMER, NV_PERF_PMMSYS_CONTROL_CTXSW_TIMER_ENABLE)
            | RF_NUM(NV_PERF_PMMSYS_CONTROL_WBMASK, NV_PERF_PMMSYS_CONTROL_WBMASK_DISABLE);
        CHECK_RC(RegWr(NV_PERF_PMMSYS_CONTROL(perfmonIdx), pmmControl));
    }
    LOG_EXT();
    return OK;
}

RC T234HwpmCtrl::TeardownPma()
{
    RC rc = OK;
    CHECK_RC(RegWr(NV_PERF_PMMSYSROUTER_GLOBAL_CNTRL, 0x0));
    CHECK_RC(RegWr(NV_PERF_PMMSYSROUTER_HS_CONFIG, 0x0));
    CHECK_RC(RegWr(NV_PERF_PMASYS_CHANNEL_CONTROL_USER(0), 0x0));
    return OK;
}

RC T234HwpmCtrl::TeardownPmm()
{
    RC rc = OK;
    // Disable PMMs and reset ENGINE_SELs
    const UINT32 pmmEngineSel = RF_NUM(NV_PERF_PMMSYS_ENGINE_SEL_START, 0xFF);  // ZERO
    for (auto it = m_SocDevice.availablePerfmonIndices.begin(); it != m_SocDevice.availablePerfmonIndices.end(); it++)
    {
        const UINT32 perfmonIdx = *it;
        CHECK_RC(RegWr(NV_PERF_PMMSYS_ENGINE_SEL(perfmonIdx), pmmEngineSel));
        CHECK_RC(RegWr(NV_PERF_PMMSYS_CONTROL(perfmonIdx), 0x0));
    }

    return OK;
}

RC T234HwpmCtrl::StartPmaPulse(const PmaConfigurationParams& Params)
{
    RC rc = OK;

    CHECK_RC(RegWr(NV_PERF_PMASYS_PULSE_TIMEBASESET, Params.pulseInterval));
    CHECK_RC(RegWr(NV_PERF_PMASYS_PULSE_TIMEBASECNT, 0x0));

    UINT32 pmaRecord = Params.enablePmaRecord ? NV_PERF_PMASYS_TRIGGER_CONFIG_USER_RECORD_STREAM_ENABLE : NV_PERF_PMASYS_TRIGGER_CONFIG_USER_RECORD_STREAM_DISABLE;
    UINT32 triggerConfigUser = 0
        | RF_NUM(NV_PERF_PMASYS_TRIGGER_CONFIG_USER_PMA_PULSE, NV_PERF_PMASYS_TRIGGER_CONFIG_USER_PMA_PULSE_ENABLE)
        | RF_NUM(NV_PERF_PMASYS_TRIGGER_CONFIG_USER_PMA_PULSE_WINDOW, NV_PERF_PMASYS_TRIGGER_CONFIG_USER_PMA_PULSE_WINDOW_FREERUN)
        | RF_NUM(NV_PERF_PMASYS_TRIGGER_CONFIG_USER_PMA_PULSE_SOURCE, NV_PERF_PMASYS_TRIGGER_CONFIG_USER_PMA_PULSE_SOURCE_INTERNAL)
        | RF_NUM(NV_PERF_PMASYS_TRIGGER_CONFIG_USER_PMA_PULSE_CNTR, NV_PERF_PMASYS_TRIGGER_CONFIG_USER_PMA_PULSE_CNTR_ONE)
        | RF_NUM(NV_PERF_PMASYS_TRIGGER_CONFIG_USER_RECORD_STREAM, pmaRecord);
    CHECK_RC(RegWr(NV_PERF_PMASYS_TRIGGER_CONFIG_USER(0), triggerConfigUser));

    return OK;
}

RC T234HwpmCtrl::GetPmaStatus(UINT32& PmaTimeBaseCnt)
{
    RC rc = OK;
    UINT32 value = 0;
    CHECK_RC(RegRd(NV_PERF_PMASYS_PULSE_TIMEBASECNT, &value));
    PmaTimeBaseCnt= value;
    return OK;
}

RC T234HwpmCtrl::EndPmaPulse()
{
    return RegWr(NV_PERF_PMASYS_TRIGGER_CONFIG_USER(0), 0x0);
}

RC T234HwpmCtrl::IssuePmaTrigger(const UINT32 NumTriggers)
{
    RC rc = OK;

    UINT32 pmaGlobalTrigger = 0
        | RF_NUM(NV_PERF_PMASYS_TRIGGER_GLOBAL_MANUAL_START, NV_PERF_PMASYS_TRIGGER_GLOBAL_MANUAL_START_PULSE)
        | RF_NUM(NV_PERF_PMASYS_TRIGGER_GLOBAL_TESLA_TRIGGER_MODE_GPC, NV_PERF_PMASYS_TRIGGER_GLOBAL_TESLA_TRIGGER_MODE_GPC_ENABLE)
        | RF_NUM(NV_PERF_PMASYS_TRIGGER_GLOBAL_TESLA_TRIGGER_MODE_FBP, NV_PERF_PMASYS_TRIGGER_GLOBAL_TESLA_TRIGGER_MODE_FBP_ENABLE)
        | RF_NUM(NV_PERF_PMASYS_TRIGGER_GLOBAL_TESLA_TRIGGER_MODE_SYS, NV_PERF_PMASYS_TRIGGER_GLOBAL_TESLA_TRIGGER_MODE_SYS_ENABLE);

    for (UINT32 ii = 0; ii < NumTriggers; ii++)
    {
        CHECK_RC(RegWr(NV_PERF_PMASYS_TRIGGER_GLOBAL, pmaGlobalTrigger));
    }

    return OK;
}

RC T234HwpmCtrl::GetPerfmonIdx(const TegraIpType InputIp, UINT32& StartIdx, UINT32& EndIdx, UINT32 InstanceIndex)
{
    for (UINT32 ii = 0; ii < orinIpPerfmonDomainInfo.size(); ii++)
    {
        if (orinIpPerfmonDomainInfo[ii].ip == InputIp)
        {
            // TODO: Consider IP floorsweeping from NvSocDevice
            StartIdx = orinIpPerfmonDomainInfo[ii].perfmonIndexBase + orinIpPerfmonDomainInfo[ii].perfmonsPerInstance * InstanceIndex;
            EndIdx = StartIdx + orinIpPerfmonDomainInfo[ii].perfmonsPerInstance;
            return OK;
        }
    }

    Printf(Tee::PriError, "failed on GetPerfmonIdx ip: 0x%x\n", InputIp);
    return RC::INVALID_INPUT;
}

RC T234HwpmCtrl::HarvestCounters(vector<CounterData>& CounterDataVector, const TegraIpType Ip, UINT32 InstanceIndex)
{
    RC rc = OK;
    UINT32 startIdx, endIdx;

    CHECK_RC(CheckInstanceIndex(Ip, InstanceIndex));
    CHECK_RC(GetPerfmonIdx(Ip, startIdx, endIdx, InstanceIndex));

    UINT32 readValue = 0;

    CounterDataVector.clear();
    for (UINT32 perfmonIdx = startIdx; perfmonIdx < endIdx; perfmonIdx++)
    {
        CounterData counterData = {};
        counterData.perfmonIdx = perfmonIdx;
        CHECK_RC(RegRd(NV_PERF_PMMSYS_EVENTCNT(perfmonIdx), &readValue));
        counterData.event = readValue;
        CHECK_RC(RegRd(NV_PERF_PMMSYS_TRIGGERCNT(perfmonIdx), &readValue));
        counterData.trig0 = readValue;
        CHECK_RC(RegRd(NV_PERF_PMMSYS_THRESHCNT(perfmonIdx), &readValue));
        counterData.trig1 = readValue;
        CHECK_RC(RegRd(NV_PERF_PMMSYS_SAMPLECNT(perfmonIdx), &readValue));
        counterData.sample = readValue;
        CHECK_RC(RegRd(NV_PERF_PMMSYS_ELAPSED(perfmonIdx), &readValue));
        counterData.elapsed = readValue;

    Printf(Tee::PriDebug,"Pmm index: 0x%x,"
           "event: 0x%x, trig0: 0x%x, trig1:0x%x, sample:0x%x, elapse:0x%x",
           counterData.perfmonIdx, counterData.event, counterData.trig0, counterData.trig1,
           counterData.sample, counterData.elapsed);

        CounterDataVector.push_back(counterData);
    }
    return OK;
}

RC T234HwpmCtrl::PrintRegisters()
{
    RC rc = OK;

    UINT32 readValue = 0;

    CHECK_RC(RegRd(NV_PERF_PMASYS_CHANNEL_CONTROL_USER(0), &readValue));
    Printf(Tee::PriNormal,"NV_PERF_PMASYS_CHANNEL_CONTROL_USER = %08x\n", readValue);
    CHECK_RC(RegRd(NV_PERF_PMASYS_SYS_TRIGGERCNT, &readValue));
    Printf(Tee::PriNormal,"NV_PERF_PMASYS_SYS_TRIGGERCNT  = %08x\n", readValue);
    CHECK_RC(RegRd(NV_PERF_PMASYS_ENGINESTATUS, &readValue));
    Printf(Tee::PriNormal,"NV_PERF_PMASYS_ENGINESTATUS  = %08x\n", readValue);
    CHECK_RC(RegRd(NV_PERF_PMASYS_CHANNEL_OUTBASE(0), &readValue));
    Printf(Tee::PriNormal,"NV_PERF_PMASYS_CHANNEL_OUTBASE(0)  = %08x\n", readValue);
    CHECK_RC(RegRd(NV_PERF_PMASYS_CHANNEL_OUTBASEUPPER(0), &readValue));
    Printf(Tee::PriNormal,"NV_PERF_PMASYS_CHANNEL_OUTBASEUPPER(0)  = %08x\n", readValue);
    CHECK_RC(RegRd(NV_PERF_PMASYS_CHANNEL_OUTSIZE(0), &readValue));
    Printf(Tee::PriNormal,"NV_PERF_PMASYS_CHANNEL_OUTSIZE(0)  = %08x\n", readValue);
    CHECK_RC(RegRd(NV_PERF_PMASYS_CHANNEL_MEM_BYTES_ADDR(0), &readValue));
    Printf(Tee::PriNormal,"NV_PERF_PMASYS_CHANNEL_MEM_BYTES_ADDR(0)  = %08x\n", readValue);
    CHECK_RC(RegRd(NV_PERF_PMASYS_CHANNEL_MEM_BLOCK(0), &readValue));
    Printf(Tee::PriNormal,"NV_PERF_PMASYS_CHANNEL_MEM_BLOCK(0)  = %08x\n", readValue);
    CHECK_RC(RegRd(NV_PERF_PMASYS_CHANNEL_MEM_BYTES(0), &readValue));
    Printf(Tee::PriNormal,"NV_PERF_PMASYS_CHANNEL_MEM_BYTES(0)  = %08x\n", readValue);
    CHECK_RC(RegRd(NV_PERF_PMASYS_HS_DEBUG, &readValue));
    Printf(Tee::PriNormal,"NV_PERF_PMASYS_HS_DEBUG  = %08x\n", readValue);
    CHECK_RC(RegRd(NV_PERF_PMASYS_CHANNEL_CONFIG_SECURE(0), &readValue));
    Printf(Tee::PriNormal,"NV_PERF_PMASYS_CHANNEL_CONFIG_SECURE(0)  = %08x\n", readValue);
    CHECK_RC(RegRd(NV_PERF_PMASYS_CHANNEL_STATUS_SECURE(0), &readValue));
    Printf(Tee::PriNormal,"NV_PERF_PMASYS_CHANNEL_STATUS_SECURE(0)  = %08x\n", readValue);

    CHECK_RC(RegRd(NV_PERF_PMMSYS_SYS0ROUTER_GLOBAL_PMMTRIGGERCNT, &readValue));
    Printf(Tee::PriNormal,"NV_PERF_PMMSYS_SYS0ROUTER_GLOBAL_PMMTRIGGERCNT  = %08x\n\n", readValue);

    for (auto it = m_SocDevice.availablePerfmonIndices.begin(); it != m_SocDevice.availablePerfmonIndices.end(); it++)
    {
        const UINT32 perfmonIdx = *it;

        Printf(Tee::PriNormal,"Perfmon index: 0x%x\n", perfmonIdx);
        CHECK_RC(RegRd(NV_PERF_PMMSYS_CONTROL(perfmonIdx), &readValue));
        Printf(Tee::PriNormal,"NV_PERF_PMMSYS_CONTROL = %08x\n", readValue);
        CHECK_RC(RegRd(NV_PERF_PMMSYS_ENGINESTATUS(perfmonIdx), &readValue));
        Printf(Tee::PriNormal,"NV_PERF_PMMSYS_ENGINESTATUS = %08x\n", readValue);
        CHECK_RC(RegRd(NV_PERF_PMMSYS_PERFMONID(perfmonIdx), &readValue));
        Printf(Tee::PriNormal,"NV_PERF_PMMSYS_PERFMONID = %08x\n", readValue);
        CHECK_RC(RegRd(NV_PERF_PMMSYS_TOTAL_TRIG_RCV(perfmonIdx), &readValue));
        Printf(Tee::PriNormal,"NV_PERF_PMMSYS_TOTAL_TRIG_RCV = %08x\n", readValue);

        CHECK_RC(RegRd(NV_PERF_PMMSYS_EVENTCNT(perfmonIdx), &readValue));
        Printf(Tee::PriNormal,"NV_PERF_PMMSYS_EVENTCNT = %08x\n", readValue);
        CHECK_RC(RegRd(NV_PERF_PMMSYS_TRIGGERCNT(perfmonIdx), &readValue));
        Printf(Tee::PriNormal,"NV_PERF_PMMSYS_TRIGGERCNT = %08x\n", readValue);
        CHECK_RC(RegRd(NV_PERF_PMMSYS_THRESHCNT(perfmonIdx), &readValue));
        Printf(Tee::PriNormal,"NV_PERF_PMMSYS_THRESHCNT = %08x\n", readValue);
        CHECK_RC(RegRd(NV_PERF_PMMSYS_SAMPLECNT(perfmonIdx), &readValue));
        Printf(Tee::PriNormal,"NV_PERF_PMMSYS_SAMPLECNT = %08x\n", readValue);
        CHECK_RC(RegRd(NV_PERF_PMMSYS_ELAPSED(perfmonIdx), &readValue));
        Printf(Tee::PriNormal,"NV_PERF_PMMSYS_ELAPSED = %08x\n", readValue);
    }
    return OK;
}

RC T234HwpmCtrl::InitPerfmonInfo()
{
    // Initialize availablePerfmonIndices
    m_SocDevice.availablePerfmonIndices.clear();
    for (UINT32 domainInfoIdx = 0; domainInfoIdx < orinIpPerfmonDomainInfo.size(); domainInfoIdx++)
    {
        const PerfmonDomainInfo& domainInfo = orinIpPerfmonDomainInfo[domainInfoIdx];
        const UINT32 ipEnMask = m_SocDevice.ipEnMask[domainInfo.ip];

        for (UINT32 instanceIdx = 0; instanceIdx < domainInfo.maxNumInstance; instanceIdx++)
        {
            if (!(ipEnMask >> instanceIdx & 0x1))
            {
                // Skip floorswept IP instances
                continue;
            }

            for (UINT32 perfmonInInstanceIdx = 0; perfmonInInstanceIdx < domainInfo.perfmonsPerInstance; perfmonInInstanceIdx++)
            {
                const UINT32 perfmonIdx = domainInfo.perfmonIndexBase + domainInfo.perfmonsPerInstance * instanceIdx + perfmonInInstanceIdx;
                m_SocDevice.availablePerfmonIndices.push_back(perfmonIdx);
                Printf(Tee::PriNormal, "pmm index: 0x%x\n", perfmonIdx);
                m_SocDevice.numAvailablePerfmons++;
            }
        }
    }
    return OK;
}

RC T234HwpmCtrl::CheckInstanceIndex(TegraIpType Ip, UINT32 Index)
{
    UINT32 maxInstance = orinIpPerfmonDomainInfo[Ip].maxNumInstance;
    if (Index >= maxInstance)
    {
        Printf(Tee::PriError, "Index 0x%x should be less than MaxInstance 0x%x\n", Index, maxInstance);
        return RC::BAD_PARAMETER;
    }
    return OK;
}