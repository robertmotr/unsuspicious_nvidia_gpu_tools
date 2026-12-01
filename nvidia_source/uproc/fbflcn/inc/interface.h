/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2016-2019 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#ifndef INTERFACE_H
#define INTERFACE_H

#include <nvmisc.h>
#include <nvtypes.h>
#include "fbflcn_defines.h"
#include "fbflcn_table.h"

#define FB_INIT_IFACE_APPVERSION_VALUE 0x0001


typedef struct
{
    NvU8    version;
    NvU8    headerSize;
    NvU8    entrySize;
    NvU8    entryCount;
} APPLICATION_INTERFACE_HEADER;


typedef struct
{
    NvU32   id;

// application ID define from  //sw/main/bios/core90/core/pmu/interface.h
#define APPLICATION_INTERFACE_ENTRY_ID_FB_INIT  0x0000000d

    NvU32   ptr;
} APPLICATION_INTERFACE_ENTRY;


// inti interface define from  //sw/main/bios/core90/core/pmu/interface.h
typedef struct
{
    NvU16   version;
    NvU16   structSize;
    NvU16   appVersion;
    NvU16   appFeatures;
} FBFLCN_INIT_INTERFACE;


#endif
