/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2016-2019 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#ifndef FBFLCN_ACCESS_H
#define FBFLCN_ACCESS_H

/*!
 * @file   fbflcn_access.h
 * @brief  Implements access functions into a packed data structures where
 *         content fields might not be properly aligned to their size.
 *
 */

#include <nvmisc.h>
#include <nvtypes.h>
#include "nvuproc.h"
#include "config/fbfalcon-config.h"

//
// quick access macros to extrat content from packed data that can be referenced
// from a structure definition
//
#define TABLE_VAL(field) getData((NvU8*)(&field), (NvU8)sizeof(field))
#define TABLE_FORCE_VAL(field,data) forceData((NvU8*)(&field), (NvU8)sizeof(field), (data))
#define EXTRACT_TABLE(pSource,destination)  extractData ((NvU8*)(pSource),sizeof(destination),(NvU8*)(&destination));


//
// content access functions for packed and unaligned data
//
NvU32 getData(NvU8 *adr, NvU8 size)
    GCC_ATTRIB_SECTION("resident", "getData");

void forceData(NvU8 *adr, NvU8 size, NvU32 data)
    GCC_ATTRIB_SECTION("resident", "forceData");

void extractData(NvU8 *adr,NvU16 size, NvU8 *dest)
    GCC_ATTRIB_SECTION("resident", "extractData");



#endif //  FBFLCN_ACCESS_H
