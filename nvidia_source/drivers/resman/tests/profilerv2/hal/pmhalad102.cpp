/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2021 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */
#include "pmhal.h"

#include "ada/ad102/dev_perf.h"

using namespace PmHal;

NV_STATUS PmHalAD102::getSysPerfmonIndex(NvU32& index)
{
    index = 16;
    return NV_OK;
}

NV_STATUS PmHalAD102::getNumPerfmons(NvU32& numSysPerfmons, NvU32& numFbpPerfmons, NvU32& numGpcPerfmons)
{
    numSysPerfmons = NV_PERF_PMMSYS_CONTROL__SIZE_1; 
    numFbpPerfmons = NV_PERF_PMMFBP_CONTROL__SIZE_1; 
    numGpcPerfmons = NV_PERF_PMMGPC_CONTROL__SIZE_1; 
    return NV_OK;
}

bool PmHalAD102::isNvlinkPerfmonsPresent() 
{
    return true;
}

void PmHalAD102::getNvlinkPerfmonsRange(NvU32& start, NvU32& end)
{
    // end is end iterator, not final index
    start = 1;
    end = 14;
}