/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2016-2019 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#ifndef FBFLCN_TIMER_H
#define FBFLCN_TIMER_H

/*!
 * @file    fbflcn_timer.h
 *          * To do - stefans: Short description about what this file is for*
 */

/* ------------------------ System includes --------------------------------- */
#include "fbflcn_defines.h"

/* ------------------------ Application includes ---------------------------- */
/* ------------------------- Type definitions ------------------------------- */
/* ------------------------ Function Prototypes ----------------------------- */
// Timer interrupt handler
NvU32 fbflcnTimerInterruptHandler(void);

#endif
