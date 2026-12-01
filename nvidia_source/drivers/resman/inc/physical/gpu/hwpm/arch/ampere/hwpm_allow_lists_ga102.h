/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2020-2022 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#ifndef _GA102_HWPMALLOWLISTS_H_
#define _GA102_HWPMALLOWLISTS_H_

#include "ampere/ga102/hwproject.h"
#include "ampere/ga102/dev_perf.h"
#include "ampere/ga102/ioctrl_discovery.h"
#include "ampere/ga102/dev_nvltlc_ip.h"
#include "ampere/ga102/dev_perf_addendum.h"

#include "ampere/ga102/user_access_map_pmm_bitvector.h"
#include "ampere/ga102/user_access_map_pmmrouter_bitvector.h"
#include "ampere/ga102/user_access_map_pma_channel_bitvector.h"
#include "ampere/ga102/user_access_map_pma_trigger_bitvector.h"
#include "ampere/ga102/user_access_map_smpc_bitvector.h"
#include "ampere/ga102/user_access_map_cau_bitvector.h"

static const HWPM_REGISTER_RANGE ltcUnicastPerfmuxes[] =
{
#define MEM_LTC_UNICAST
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_LTC_PERFMUX },
#include "ampere/ga102/user_access_map_mem_ltc_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef MEM_LTC_UNICAST
};

static const HWPM_REGISTER_RANGE ltcBroadcastPerfmuxes[] =
{
#define MEM_LTC_BROADCAST
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_LTC_PERFMUX },
#include "ampere/ga102/user_access_map_mem_ltc_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef MEM_LTC_BROADCAST
};

static const HWPM_REGISTER_RANGE fbpaUnicastPerfmuxes[] =
{
#define MEM_FBPA_UNICAST
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_FBPA_PERFMUX },
#include "ampere/ga102/user_access_map_mem_fbpa_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef MEM_FBPA_UNICAST
};

static const HWPM_REGISTER_RANGE fbpaBroadcastPerfmuxes[] =
{
#define MEM_FBPA_BROADCAST
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_FBPA_PERFMUX },
#include "ampere/ga102/user_access_map_mem_fbpa_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef MEM_FBPA_BROADCAST
};

static const HWPM_REGISTER_RANGE ropUnicastPerfmuxes[] =
{
#define ROP_UNICAST_FULL
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_ROP_PERFMUX },
#include "ampere/ga102/user_access_map_rop_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef ROP_UNICAST_FULL
};

static const HWPM_REGISTER_RANGE ropBroadcastPerfmuxes[] =
{
#define ROP_BROADCAST_FULL
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_ROP_PERFMUX },
#include "ampere/ga102/user_access_map_rop_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef ROP_BROADCAST_FULL
};

static const HWPM_REGISTER_RANGE ltsUnicastPerfmuxes[] =
{
#define MEM_LTC_LTS_UNICAST_FULL
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_LTS_PERFMUX },
#include "ampere/ga102/user_access_map_ltc_lts_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef MEM_LTC_LTS_UNICAST_FULL
};

static const HWPM_REGISTER_RANGE ltsBroadcastPerfmuxes[] =
{
#define MEM_LTC_LTS_BROADCAST_FULL
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_LTS_PERFMUX },
#include "ampere/ga102/user_access_map_ltc_lts_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef MEM_LTC_LTS_BROADCAST_FULL
};

static const HWPM_REGISTER_RANGE fbpaSubpUnicastPerfmuxes[] =
{
#define MEM_FBPA_SUBP_UNICAST_FULL
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_FBPA_SUBP_PERFMUX },
#include "ampere/ga102/user_access_map_fbpa_subp_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef MEM_FBPA_SUBP_UNICAST_FULL
};

static const HWPM_REGISTER_RANGE fbpaSubpBroadcastPerfmuxes[] =
{
#define MEM_FBPA_SUBP_BROADCAST_FULL
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_FBPA_SUBP_PERFMUX },
#include "ampere/ga102/user_access_map_fbpa_subp_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef MEM_FBPA_SUBP_BROADCAST_FULL
};

static const HWPM_REGISTER_RANGE gpcUnicastPerfmuxes[] =
{
#define GPC_UNICAST_FULL
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_GPC_PERFMUX },
#include "ampere/ga102/user_access_map_gpc_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef GPC_UNICAST_FULL
#define GPC_TPC_UNICAST_FULL
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_GPC_PERFMUX },
#include "ampere/ga102/user_access_map_gpc_tpc_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef GPC_TPC_UNICAST_FULL
#define GPC_PPC_UNICAST_FULL
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_GPC_PERFMUX },
#include "ampere/ga102/user_access_map_gpc_ppc_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef GPC_PPC_UNICAST_FULL
};

static const HWPM_REGISTER_RANGE gpcBroadcastPerfmuxes[] =
{
#define GPC_BROADCAST_FULL
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_GPC_PERFMUX },
#include "ampere/ga102/user_access_map_gpc_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef GPC_BROADCAST_FULL
#define GPC_TPC_BROADCAST_FULL
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_GPC_PERFMUX },
#include "ampere/ga102/user_access_map_gpc_tpc_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef GPC_TPC_BROADCAST_FULL
#define GPC_PPC_BROADCAST_FULL
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_GPC_PERFMUX },
#include "ampere/ga102/user_access_map_gpc_ppc_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef GPC_PPC_BROADCAST_FULL
};

static const HWPM_REGISTER_RANGE sysExclusiveUnicastPerfmuxes[] =
{
#define SMC_UNICAST
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_SMC_PERFMUX },
#include "ampere/ga102/user_access_map_smc_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef SMC_UNICAST
};

static const HWPM_REGISTER_RANGE sysMiscDeviceUnicastPerfmuxes[] =
{
#define SYS_MISC_UNICAST
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_SYS_MISC_PERFMUX },
#include "ampere/ga102/user_access_map_sys_misc_device_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef SYS_MISC_UNICAST
};

static const HWPM_REGISTER_RANGE sysMiscDeviceBroadcastPerfmuxes[] =
{
#define SYS_MISC_BROADCAST
#define ACCESS_MAP_REGISTER_RANGE(start, end) { start, end, HWPM_REGISTER_TYPE_SYS_MISC_PERFMUX },
#include "ampere/ga102/user_access_map_sys_misc_device_regranges.h"
#undef ACCESS_MAP_REGISTER_RANGE
#undef SYS_MISC_BROADCAST
};

static const HWPM_ALLOWLIST_CONFIG_PARAM smcConfigs[NV_PARTITION_TYPE_COUNT] =
{
    // NV_PARTITION_TYPE_FULL,
    {
        sysExclusiveUnicastPerfmuxes,
        NV_ARRAY_ELEMENTS32(sysExclusiveUnicastPerfmuxes),
        NULL,   // bcRegList
        0,      // bcRegCount
        HWPM_REGISTER_TYPE_SMC_PERFMUX,
        NV_TRUE,
        NV_TRUE,
    },
    {0}, // NV_PARTITION_TYPE_HALF,
    {0}, // NV_PARTITION_TYPE_QUARTER,
    {0}  // NV_PARTITION_TYPE_EIGHTH,
};

static const HWPM_ALLOWLIST_CONFIG_PARAM sysMiscConfigs[NV_PARTITION_TYPE_COUNT] =
{
    // NV_PARTITION_TYPE_FULL,
    {
        sysMiscDeviceUnicastPerfmuxes,
        NV_ARRAY_ELEMENTS32(sysMiscDeviceUnicastPerfmuxes),
        sysMiscDeviceBroadcastPerfmuxes,
        NV_ARRAY_ELEMENTS32(sysMiscDeviceBroadcastPerfmuxes),
        HWPM_REGISTER_TYPE_SYS_MISC_PERFMUX,
        NV_TRUE,
        NV_TRUE,
    },
    {0}, // NV_PARTITION_TYPE_HALF,
    {0}, // NV_PARTITION_TYPE_QUARTER,
    {0}  // NV_PARTITION_TYPE_EIGHTH,
};

static const HWPM_ALLOWLIST_CONFIG_PARAM gpcConfigs[NV_PARTITION_TYPE_COUNT] =
{
    // NV_PARTITION_TYPE_FULL,
    {
        gpcUnicastPerfmuxes,
        NV_ARRAY_ELEMENTS32(gpcUnicastPerfmuxes),
        gpcBroadcastPerfmuxes,
        NV_ARRAY_ELEMENTS32(gpcBroadcastPerfmuxes),
        HWPM_REGISTER_TYPE_GPC_PERFMUX,
        NV_TRUE,
        NV_TRUE,
    },
    {0}, // NV_PARTITION_TYPE_HALF,
    {0}, // NV_PARTITION_TYPE_QUARTER,
    {0}  // NV_PARTITION_TYPE_EIGHTH,
};

static const HWPM_ALLOWLIST_CONFIG_PARAM ropConfigs[NV_PARTITION_TYPE_COUNT] =
{
    // NV_PARTITION_TYPE_FULL,
    {
        ropUnicastPerfmuxes,
        NV_ARRAY_ELEMENTS32(ropUnicastPerfmuxes),
        ropBroadcastPerfmuxes,
        NV_ARRAY_ELEMENTS32(ropBroadcastPerfmuxes),
        HWPM_REGISTER_TYPE_ROP_PERFMUX,
        NV_TRUE,
        NV_TRUE,
    },
    {0}, // NV_PARTITION_TYPE_HALF,
    {0}, // NV_PARTITION_TYPE_QUARTER,
    {0}  // NV_PARTITION_TYPE_EIGHTH,
};

/*
 * Perfmon spans (see @ref HWPM_PERFMON_SPAN_INFO) are filled using
 * //hw/tools/pmlsplitter/chips/ga102/pm_programming guide.txt
 */
static const HWPM_PERFMON_SPAN_INFO perfmonSpanInfoFbp[] =
{
    { 0,  1 }
};
static const HWPM_PERFMON_SPAN_INFO perfmonSpanInfoFbpa[] =
{
    { 1,  1 },
};
static const HWPM_PERFMON_SPAN_INFO perfmonSpanInfoFbpaSubp[] =
{
    { 2,  2 },
};
static const HWPM_PERFMON_SPAN_INFO perfmonSpanInfoLts[] =
{
    { 4,  8 }
};
// On GA10x+, ROP was moved into GPC.
static const HWPM_PERFMON_SPAN_INFO perfmonSpanInfoGpc[] =
{
    { 0,  22 }
};
static const HWPM_PERFMON_SPAN_INFO perfmonSpanInfoSmca[] =
{
    { 15, 1 }
};
static const HWPM_PERFMON_SPAN_INFO perfmonSpanInfoSmcb[] =
{
    { 16, 1 }
};
static const HWPM_PERFMON_SPAN_INFO perfmonSpanInfoNvlink[] =
{
    { 1,  12 }
};
static const HWPM_PERFMON_SPAN_INFO perfmonSpanInfoSysMisc[] =
{
    { 0,  1 },
    { 13, 2 },
    { 17, 4 },
};

static const HWPM_PERFMON_INFO perfmonInfos[] =
{
  //{ domainGroup,                   spans[],                 numSpans,                                     chipletKind                   }
    { HWPM_PERFMON_DOMAIN_INVALID,   NULL,                    0,                                            HWPM_PMM_CHIPLET_KIND_INVALID },
    { HWPM_PERFMON_DOMAIN_GPC,       perfmonSpanInfoGpc,      NV_ARRAY_ELEMENTS32(perfmonSpanInfoGpc),      HWPM_PMM_CHIPLET_KIND_GPC     },
    { HWPM_PERFMON_DOMAIN_SMCA,      perfmonSpanInfoSmca,     NV_ARRAY_ELEMENTS32(perfmonSpanInfoSmca),     HWPM_PMM_CHIPLET_KIND_SYS     },
    { HWPM_PERFMON_DOMAIN_SMCB,      perfmonSpanInfoSmcb,     NV_ARRAY_ELEMENTS32(perfmonSpanInfoSmcb),     HWPM_PMM_CHIPLET_KIND_SYS     },
    { HWPM_PERFMON_DOMAIN_FBP,       perfmonSpanInfoFbp,      NV_ARRAY_ELEMENTS32(perfmonSpanInfoFbp),      HWPM_PMM_CHIPLET_KIND_FBP     },
    { HWPM_PERFMON_DOMAIN_FBPA,      perfmonSpanInfoFbpa,     NV_ARRAY_ELEMENTS32(perfmonSpanInfoFbpa),     HWPM_PMM_CHIPLET_KIND_FBP     },
    { HWPM_PERFMON_DOMAIN_LTS,       perfmonSpanInfoLts,      NV_ARRAY_ELEMENTS32(perfmonSpanInfoLts),      HWPM_PMM_CHIPLET_KIND_FBP     },
    { HWPM_PERFMON_DOMAIN_FBPA_SUBP, perfmonSpanInfoFbpaSubp, NV_ARRAY_ELEMENTS32(perfmonSpanInfoFbpaSubp), HWPM_PMM_CHIPLET_KIND_FBP     },
    { HWPM_PERFMON_DOMAIN_NVLINK,    perfmonSpanInfoNvlink,   NV_ARRAY_ELEMENTS32(perfmonSpanInfoNvlink),   HWPM_PMM_CHIPLET_KIND_SYS     },
    { HWPM_PERFMON_DOMAIN_SYS_MISC,  perfmonSpanInfoSysMisc,  NV_ARRAY_ELEMENTS32(perfmonSpanInfoSysMisc),  HWPM_PMM_CHIPLET_KIND_SYS     },
};

#endif // _GA102_HWPMALLOWLISTS_H_
