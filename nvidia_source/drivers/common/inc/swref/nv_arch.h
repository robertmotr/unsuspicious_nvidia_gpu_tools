/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2004-2022 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#ifndef NV_ARCH_H
#define NV_ARCH_H

// Please check whether the chip is defined in published/nv_arch.h before updating this file.
#include "published/nv_arch.h"

//
// Architecture constants.
//
#define GPU_ARCHITECTURE_HOPPER          GPU_ARCHITECTURE(_CLASSIC, 0x0180)
#define GPU_ARCHITECTURE_ADA             GPU_ARCHITECTURE(_CLASSIC, 0x0190)
#define GPU_ARCHITECTURE_BLACKWELL       GPU_ARCHITECTURE(_CLASSIC, 0x01A0)
#define GPU_ARCHITECTURE_G00X            GPU_ARCHITECTURE(_CLASSIC, 0x01E0)
#define GPU_ARCHITECTURE_IG00X           GPU_ARCHITECTURE(_CLASSIC, 0x01D0)


//
// Implementation constants.
// These must be unique within a single architecture.
//


#define GPU_IMPLEMENTATION_GA101         0x01
#define GPU_IMPLEMENTATION_GA10B         0x0B
#define GPU_IMPLEMENTATION_GA10F         0x0E
#define GPU_IMPLEMENTATION_GA11B         0x0C

#define GPU_IMPLEMENTATION_AD102         0x02
#define GPU_IMPLEMENTATION_AD103         0x03
#define GPU_IMPLEMENTATION_AD104         0x04
#define GPU_IMPLEMENTATION_AD106         0x06
#define GPU_IMPLEMENTATION_AD107         0x07
#define GPU_IMPLEMENTATION_AD10B         0x0B
#define GPU_IMPLEMENTATION_AD102F        0x0F

#define GPU_IMPLEMENTATION_GH100         0x00
#define GPU_IMPLEMENTATION_GH100_SOC     0x01
#define GPU_IMPLEMENTATION_GH202         0x02

#define GPU_IMPLEMENTATION_GB100         0x00
#define GPU_IMPLEMENTATION_GB102         0x02

#define GPU_IMPLEMENTATION_G000          0x00
#define GPU_IMPLEMENTATION_G000_SOC      0x01

#define GPU_IMPLEMENTATION_IG000         0x00

#define GPU_IMPLEMENTATION_T239          0x09
#define GPU_IMPLEMENTATION_T239D         0x0B

#endif // NV_ARCH_H
