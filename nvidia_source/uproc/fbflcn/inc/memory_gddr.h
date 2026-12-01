/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2018-2021 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#ifndef MEMORY_GDDR_H
#define MEMORY_GDDR_H

#if (FBFALCONCFG_CHIP_ENABLED(TU10X))
#define NV_PFB_FBPA_FBIO_SPARE_VALUE_FORCE_MA_SDR                         7:7
#endif


#include "osptimer.h"
#include <nvtypes.h>
#include "nvuproc.h"
#include "config/fbfalcon-config.h"
#include "fbflcn_table_headers.h"

NvU32 GblDdrMode;
NvBool GblVrefTrackPerformedOnce;
typedef struct REGBOX {
NvU32 pfb_fbpa_fbio_spare;
NvU32 ptrim_fbpa_bcast_dll_cfg;     // delete?
NvU32 pfb_fbpa_fbio_cfg1;
NvU32 pfb_fbpa_fbio_cfg8;
NvU32 pfb_fbpa_fbio_cfg10;
NvU32 pfb_fbpa_fbio_cfg12;
NvU32 pfb_fbpa_cfg0;
NvU32 pfb_fbpa_n_cfg0;
NvU32 pfb_fbpa_fbio_cfg_pwrd;
NvU32 pfb_fbpa_fbio_ddllcal_ctrl;
NvU32 pfb_fbpa_fbio_ddllcal_ctrl1;
NvU32 pfb_fbpa_fbio_config5;
NvU32 pfb_fbpa_training_cmd_1;
NvU32 pfb_fbpa_fbio_byte_pad_ctrl2;
NvU32 pfb_fbpa_fbio_adr_ddll;
NvU32 pfb_fbpa_training_patram;
NvU32 pfb_fbpa_training_ctrl;
NvU32 pfb_fbpa_ltc_bandwidth_limiter;
NvU32 pfb_fbpa_generic_mrs;
NvU32 pfb_fbpa_generic_mrs1;
NvU32 pfb_fbpa_generic_mrs2;
NvU32 pfb_fbpa_generic_mrs3;
NvU32 pfb_fbpa_generic_mrs4;
NvU32 pfb_fbpa_generic_mrs5;
NvU32 pfb_fbpa_generic_mrs6;
NvU32 pfb_fbpa_generic_mrs7;
NvU32 pfb_fbpa_generic_mrs8;
NvU32 pfb_fbpa_generic_mrs10;
NvU32 pfb_fbpa_generic_mrs14;
NvU32 pfb_fbpa_timing1;
NvU32 pfb_fbpa_timing10;
NvU32 pfb_fbpa_timing11;
NvU32 pfb_fbpa_timing12;
#if (FBFALCONCFG_FEATURE_ENABLED(FBFALCONCORE_ADDITIONS_GA10X))
NvU32 pfb_fbpa_timing13;
NvU32 pfb_fbpa_timing24;
#endif
NvU32 pfb_fbpa_config0;
NvU32 pfb_fbpa_config1;
NvU32 pfb_fbpa_config2;
NvU32 pfb_fbpa_fbio_broadcast;
NvU32 gpio_fbvddq;
NvU32 pfb_fbpa_training_cmd0;
NvU32 pfb_fbpa_training_cmd1;
NvU32 pfb_fbpa_refctrl;
NvU32 pfb_fbpa_ref;
NvU32 pfb_fbpa_ptr_reset;
NvU32 pfb_fbpa_fbio_bg_vtt;
NvU32 pfb_fbpa_fbio_edc_tracking;
NvU32 pfb_fbio_cal_wck_vml;
NvU32 pfb_fbio_cal_clk_vml;
NvU32 pfb_fbpa_refmpll_cfg;
NvU32 pfb_fbpa_refmpll_cfg2;
NvU32 pfb_fbpa_refmpll_coeff;
NvU32 pfb_fbpa_refmpll_ssd0;
NvU32 pfb_fbpa_refmpll_ssd1;
NvU32 pfb_fbpa_fbio_refmpll_config;
NvU32 pfb_fbpa_drampll_cfg;
NvU32 pfb_fbpa_drampll_coeff;
NvU32 pfb_fbpa_fbio_drampll_config;
NvU32 pfb_fbpa_fbio_cmos_clk;
NvU32 pfb_fbpa_fbio_cfg_vttgen_vauxgen;
NvU32 pfb_fbpa_fbio_cfg_brick_vauxgen;
NvU32 pfb_fbpa_fbio_cmd_delay;
NvU32 pfb_fbpa_fbiotrng_subp0_wck;
NvU32 pfb_fbpa_fbiotrng_subp0_wckb;
NvU32 pfb_fbpa_fbiotrng_subp1_wck;
NvU32 pfb_fbpa_fbiotrng_subp1_wckb;
NvU32 pfb_fbpa_clk_ctrl;
NvU32 pfb_fbpa_fbiotrng_subo0_cmd_brlshft1;
NvU32 pfb_fbpa_nop;
NvU32 pfb_fbpa_fbio_edc_tracking_debug;
NvU32 pfb_fbpa_fbio_delay;
NvU32 pfb_fbpa_testcmd;
NvU32 pfb_fbpa_testcmd_ext;
NvU32 pfb_fbpa_testcmd_ext_1;
NvU32 pfb_fbpa_fbio_pwr_ctrl;
NvU32 pfb_fbpa_fbio_brlshft;
NvU32 pfb_fbpa_fbio_vref_tracking;
NvU32 pfb_fbpa_training_edc_ctrl;
NvU32 pfb_fbpa_fbio_calgroup_vttgen_vauxgen;
NvU32 pfb_fbpa_fbio_vtt_ctrl0;
NvU32 pfb_fbpa_fbio_vtt_ctrl1;
NvU32 pfb_fbpa_training_rw_periodic_ctrl;
NvU32 pfb_fbpa_training_ctrl2;
NvU32 pfb_fbio_delay_broadcast_misc1;
NvU32 pfb_fbpa_fbiotrng_subp0byte0_vref_code3;
NvU32 pfb_fbpa_fbio_subp0byte0_vref_tracking1;
NvU32 pfb_fbio_calmaster_cfg2;
NvU32 pfb_fbio_calmaster_cfg3;
NvU32 pfb_fbio_calmaster_rb;
NvU32 pfb_fbio_cml_clk2;
NvU32 pfb_fbio_calmaster_cfg;
#if (FBFALCONCFG_FEATURE_ENABLED(FBFALCONCORE_ADDITIONS_GA10X))
NvU32 pfb_fbio_misc_config;
NvU32 pfb_ptrim_fbio_mode_switch;
NvU32 pfb_ptrim_sys_fbio_cfg;
NvU32 pfb_fbio_ctrl_ser_priv;
NvU32 pfb_fbpa_training_rw_ldff_ctrl;
NvU32 pfb_fbpa_fbio_mddll_cntl;
NvU32 pfb_fbpa_dram_asr;
NvU32 pfb_fbpa_config12;
NvU32 pfb_fbpa_fbio_vtt_ctrl2;
NvU32 pfb_fbpa_fbio_edc_tracking1;
NvU32 pfb_fbpa_fbio_vref_tracking2;
NvU32 pfb_fbpa_fbio_intrpltr_offset;
NvU32 pfb_fbpa_sw_config;
NvU32 pfb_fbpa_fbiotrng_subp0byte0_vref_code3_perf_copy0;
NvU32 pfb_fbpa_fbiotrng_subp0byte0_vref_code3_perf_copy1;
NvU32 pfb_fbpa_fbiotrng_subp0byte0_vref_code3_perf_copy2;
NvU32 pfb_fbpa_fbiotrng_subp0byte0_vref_mid_code3;
NvU32 pfb_fbpa_fbiotrng_subp0byte0_vref_upper_code3;
NvU32 pfb_fbpa_fbiotrng_subp0_priv_cmd;
NvU32 pfb_fbpa_fbiotrng_subp1_priv_cmd;
NvU32 pfb_fbpa_fbio_wck_wclk_pad_ctrl;
#endif
} REGBOX;


extern REGBOX*  cur_reg;
extern REGBOX*  new_reg;


void gddr_pgm_ma2sdr(NvU32 force_ma2sdr)
    GCC_ATTRIB_SECTION("memory", "gddr_pgm_ma2sdr");

void gddr_training_qpop_offset(NvU32 *pqpop_offset)
    GCC_ATTRIB_SECTION("memory", "gddr_training_qpop_offset");

void gddr_setup_addr_tr(void)
    GCC_ATTRIB_SECTION("memory", "gddr_setup_addr_tr");

void gddr_start_addr_training(void)
    GCC_ATTRIB_SECTION("memory", "gddr_start_addr_training");

void gddr_wait_for_training_done(void)
    GCC_ATTRIB_SECTION("memory", "gddr_wait_for_training_done");

void gddr_flush_mrs_reg(void)
    GCC_ATTRIB_SECTION("memory", "gddr_flush_mrs_reg");

NvBool gddr_check_training_passed(void)
    GCC_ATTRIB_SECTION("memory", "gddr_check_training_passed");

NvBool gddr_addr_training(NvU32 DdrMode)
    GCC_ATTRIB_SECTION("memory", "gddr_addr_training");

void gddr_setup_edc_tracking(NvBool,EdcTrackingGainTable *myEdcTrackingGainTable)
    GCC_ATTRIB_SECTION("memory", "gddr_setup_edc_tracking");

void gddr_start_edc_tracking(NvBool,NvU32,NvU32, EdcTrackingGainTable * myEdcTrackingGainTable,FLCN_TIMESTAMP)
    GCC_ATTRIB_SECTION("memory", "gddr_start_edc_tracking");

void func_fbio_intrpltr_offsets(NvU32, NvU32)
    GCC_ATTRIB_SECTION("memory", "func_fbio_intrpltr_offsets");

void func_track_vref(NvU32 return_vref[TOTAL_DBI_BITS])
    GCC_ATTRIB_SECTION("memory", "func_track_vref");

#if (FBFALCONCFG_FEATURE_ENABLED(FBFALCONCORE_ADDITIONS_GA10X))

void func_save_vref_values(void)
    GCC_ATTRIB_SECTION("memory", "func_save_vref_values");

#endif

NvU32 unicast_rd(NvU32, NvU32);
NvU32 unicast_rd_offset(NvU32, NvU32, NvU32);
NvU32 unicast_wr_vref_dfe(NvU32, NvU32, NvU32,NvU32);
void gddr_pgm_trng_lower_subp(NvU32);


#endif //MEMORY_GDDR_H
