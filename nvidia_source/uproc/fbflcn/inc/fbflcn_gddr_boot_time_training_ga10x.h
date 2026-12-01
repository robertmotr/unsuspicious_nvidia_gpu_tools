/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2016-2019 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#ifndef FBFLCN_GDDR_BOOT_TIME_TRAINING_GA10X
#define FBFLCN_GDDR_BOOT_TIME_TRAINING_GA10X

#include "fbflcn_defines.h"
#include "memory.h"

extern NvBool gbl_en_fb_mclk_sw;

// MRS register fields define
//#define NV_PFB_FBPA_GENERIC_MRS_ADR_HBM_RDBI    0:0

//Define functions here that need to be used globally
void func_setup_g6_addr_tr (void);

NvU32 doBootTimeTraining (void);

// export functions used in the training data loading and recovery in the mclk switch binary
NvU32 unicast_wr_vref_dfe (
        NvU32 priv_addr,
        NvU32 partition,
        NvU32 subp,
        NvU32 byte);
void func_program_hybrid_opt_in_fbio (
        NvU32 opt_hybrid_dq[TOTAL_DQ_BITS],
        NvU32 opt_hybrid_dbi[TOTAL_DBI_BITS],
        NvU32 opt_hybrid_edc[TOTAL_DBI_BITS],
        NvU32 edc_en);
void func_program_optimal_vref_fbio(
        NvU32 opt_hybrid_dq[TOTAL_DQ_BITS],
        NvU32 opt_hybrid_dbi[TOTAL_DBI_BITS],
        NvU32 opt_hybrid_edc[TOTAL_DBI_BITS],
        NvU32 edc_en);
void func_program_hybrid_opt_in_dram(
        NvU32 opt_hybrid_dq[32],
        NvU32 dq,
        NvU32 dbi,
        NvS8 offset);
void func_program_vref_in_dram(
        NvU32 opt_hybrid_dq[0],
        NvU32 dq,
        NvU32 dbi,
        NvS8 offset);


#endif // FBFLCN_GDDR_BOOT_TIME_TRAINING_GA10X
