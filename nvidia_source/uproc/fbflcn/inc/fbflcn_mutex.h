/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2016-2019 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#ifndef FBFLCN_MUTEX_H
#define FBFLCN_MUTEX_H

#include "fbflcn_defines.h"


#define MUTEX_REQ_TIMEOUT_NS 50000
//
// Mutex definition
//
// This can be switched to use either the PMGR mutex register or the fbfalcon mutex register
//

#define IEEE1500_MUTEX_INDEX            17
#define IEEE1500_MUTEX_REG              NV_PMGR_MUTEX_REG
#define IEEE1500_MUTEX_REG_SIZE         NV_PMGR_MUTEX_REG__SIZE_1
#define IEEE1500_MUTEX_REG_INITIAL_LOCK NV_PMGR_MUTEX_REG_VALUE_INITIAL_LOCK
#define IEEE1500_MUTEX_ID_RELEASE       NV_PMGR_MUTEX_ID_RELEASE
#define IEEE1500_MUTEX_ID_ACQUIRE       NV_PMGR_MUTEX_ID_ACQUIRE
#define IEEE1500_MUTEX_ID_ACQUIRE_VALUE_INIT       NV_PMGR_MUTEX_ID_ACQUIRE_VALUE_INIT
#define IEEE1500_MUTEX_ID_ACQUIRE_VALUE_NOT_AVAIL  NV_PMGR_MUTEX_ID_ACQUIRE_VALUE_NOT_AVAIL

typedef struct MUTEX_HANDLER
{
    NvU32 registerMutex;
    NvU32 registerIdRelease;
    NvU32 registerIdAcquire;
    NvU32 valueInitialLock;
    NvU32 valueAcquireInit;
    NvU32 valueAcquireNotAvailable;
} MUTEX_HANDLER;

/*
#define MUTEX_INDEX            0
#define MUTEX_REG              NV_CFBFALCON_MUTEX
#define MUTEX_REG_SIZE         NV_CFBFALCON_MUTEX__SIZE_1
#define MUTEX_REG_INITIAL_LOCK NV_CFBFALCON_MUTEX_VALUE_INITIAL_LOCK
#define MUTEX_ID_RELEASE       NV_CFBFALCON_MUTEX_ID_RELEASE
#define MUTEX_ID_ACQUIRE       NV_CFBFALCON_MUTEX_ID
#define MUTEX_ID_ACQUIRE_VALUE_INIT       NV_CFBFALCON_MUTEX_ID_VALUE_INIT
#define MUTEX_ID_ACQUIRE_VALUE_NOT_AVAIL  NV_CFBFALCON_MUTEX_ID_VALUE_NOT_AVAIL
*/

NV_STATUS mutexAcquireByIndex_GV100
(
        MUTEX_HANDLER* pMutex,
        NvU32  timeoutns,
        NvU8  *pToken
)
GCC_ATTRIB_SECTION("resident", "mutexAcquireByIndex_GV100");

NV_STATUS
mutexReleaseByIndex_GV100
(
        MUTEX_HANDLER* pMutex,
        NvU8  token
)
GCC_ATTRIB_SECTION("resident", "mutexReleaseByIndex_GV100");

#endif // FBFLCN_MUTEX_H
