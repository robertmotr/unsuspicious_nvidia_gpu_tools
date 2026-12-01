/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2002-2010 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#if !defined(BIOSTYPES_H_FILE)
#define BIOSTYPES_H_FILE


/**************************************************************************************************************
*
*   Header: biostypes.h
*
*   Description:
*       Definitions of BIOS types defines used in parsing bios structures.
*
*   Revision History:
*
**************************************************************************************************************/

// We convert the bios data structures before they are used.  They are read from bios,
//   then each field is expanded into a 32 bit field into host byte order.
//   Each data structure has a format string below that describes its packed
//   layout in the rom.
//
// The format string looks like:
//
//    count defaults to 1
//    item is one of
//          b  (byte)
//          w  2 byte word
//          d  4 byte word
//
//  Eg: "1b3d"
//
//   means 1 byte field followed by 3 dword (32 bit) fields
//

#define bios_U008  NvU32
#define bios_U016  NvU32
#define bios_U032  NvU32
#define bios_S008  NvS32
#define bios_S016  NvS32
#define bios_S032  NvS32

#endif // BIOSTYPES_H_FILE
