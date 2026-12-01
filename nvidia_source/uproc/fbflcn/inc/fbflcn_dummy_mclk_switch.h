/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2021-2022 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#ifndef FBFLCN_DUMMY_MCLK_SWITCH_H
#define FBFLCN_DUMMY_MCLK_SWITCH_H


#include "fbflcn_defines.h"
#include <nvtypes.h>
#include "nvuproc.h"
#include "config/fbfalcon-config.h"

NvU32 doDummyMclkSwitch(NvU16 targetFreqMHz);

#endif
