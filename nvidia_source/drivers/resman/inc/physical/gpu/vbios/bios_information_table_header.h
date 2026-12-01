/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2021 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */
#ifndef _BIT_HEADER_H_
#define _BIT_HEADER_H_

#include "gpu/vbios/biostypes.h"

/*************************************************************************************************************\
*                                                                                                             *
*       Definitions of BIT header structures that are shared between VBIOS and DCB images                     *
*                                                                                                             *
\*************************************************************************************************************/

#if RMCFG_FEATURE_ENABLED(VBIOS_IMAGE)

#define BIT_HEADER_ID                     0xB8FF
#define BIT_HEADER_SIGNATURE              0x00544942  // "BIT\0"
#define BIT_HEADER_SIZE_OFFSET            8
#define BIT_HEADER_LATEST_KNOWN_VERSION   0x100

struct BIT_HEADER_V1_00
{
    bios_U016 Id;            // BMP=0x7FFF/BIT=0xB8FF
    bios_U032 Signature;     // 0x00544942 - BIT Data Structure Signature
    bios_U016 BCD_Version;   // BIT Version - 0x0100 for 1.00
    bios_U008 HeaderSize;    // This version is 12 bytes long
    bios_U008 TokenSize;     // This version has 6 byte long Tokens
    bios_U008 TokenEntries;  // Number of Entries
    bios_U008 HeaderChksum;  // 0 Checksum of the header
};
#define BIT_HEADER_V1_00_FMT "1w1d1w4b"
typedef struct BIT_HEADER_V1_00 BIT_HEADER_V1_00;

struct BIT_TOKEN_V1_00
{
    bios_U008 TokenId;
    bios_U008 DataVersion;
    bios_U016 DataSize;
    bios_U016 DataPtr;
};
#define BIT_TOKEN_V1_00_FMT "2b2w"
typedef struct BIT_TOKEN_V1_00 BIT_TOKEN_V1_00;

#define BIT_TOKEN_I2C_PTRS          0x32 // '2' I2C Script Pointers
#define BIT_TOKEN_DAC_PTRS          0x41 // 'A' DAC Data
#define BIT_TOKEN_BIOSDATA          0x42 // 'B' BIOS Data
#define BIT_TOKEN_CLOCK_PTRS        0x43 // 'C' Clock Script Pointers
#define BIT_TOKEN_DFP_PTRS          0x44 // 'D' DFP/Panel Data Pointers
#define BIT_TOKEN_EXTCHIP_PTRS      0x45 // 'E' TMDS Ext chip data (Onsemi)
#define BIT_TOKEN_NVINIT_PTRS       0x49 // 'I' Initialization Table Pointers
#define BIT_TOKEN_LVDS_PTRS         0x4C // 'L' LVDS Table Pointers
#define BIT_TOKEN_MEMORY_PTRS       0x4D // 'M' Memory Control/Programming Pointers
#define BIT_TOKEN_NOP               0x4E // 'N' No Operation
#define BIT_TOKEN_PERF_PTRS         0x50 // 'P' Performance Table Pointers
#define BIT_TOKEN_BRIDGE_FW_DATA    0x52 // 'R' Bridge Firmware Data Pointers
#define BIT_TOKEN_STRING_PTRS       0x53 // 'S' String Pointers
#define BIT_TOKEN_TMDS_PTRS         0x54 // 'T' TMDS Table Pointers
#define BIT_TOKEN_DISPLAY_PTRS      0x55 // 'U' Display Control/Programming Pointers
#define BIT_TOKEN_VIRTUAL_PTRS      0x56 // 'V' Virtual Field Pointers
#define BIT_TOKEN_BMP_BIOSDATA_OVL  0x62 // 'b' BMP BIOS Data Overlay
#define BIT_TOKEN_32BIT_PTRS        0x63 // 'c' 32-bit Pointer Data
#define BIT_TOKEN_DP_PTRS           0x64 // 'd' DP (Display Port) Table Pointers
#define BIT_TOKEN_INTERNAL_USE      0x69 // 'i' Internal Use Only Data
#define BIT_TOKEN_FALCON_DATA       0x70 // 'p' Falcon-related data and pointer
#define BIT_TOKEN_DSI_PTRS          0x73 // 's' DSI (Display Serial Interface) Table Pointers
#define BIT_TOKEN_MCP_SPECIFIC      0x6D // 'm' MCP specific data
#define BIT_TOKEN_MXM               0x78 // 'x' MXM Configuration Data
#define BIT_TOKEN_UEFI_DATA         0x75 // 'u' UEFI Configuration Data Bug 1589924

#endif // RMCFG_FEATURE_ENABLED(VBIOS_IMAGE)

#endif // _BIT_HEADER_H_
