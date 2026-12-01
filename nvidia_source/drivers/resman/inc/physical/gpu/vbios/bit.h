/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 1999-2021 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */
#ifndef _BIT_H_
#define _BIT_H_

#include "gpu/vbios/biostypes.h"
#include "gpu/vbios/bios_information_table_header.h"

#if RMCFG_FEATURE_ENABLED(VBIOS_IMAGE)
/**************************************************************************************************************
*
*   Header: bit.h
*
*   Description:
*       Definitions of BIOS BIT structures as defined starting in Core 5
*
**************************************************************************************************************/

// BIT_TOKEN_I2C_PTRS          0x32 // '2' I2C Script Pointers
struct BIT_DATA_I2C_V1
{
    bios_U016 I2CScripts;             // Pointer to the I2C Scripts table
    bios_U016 ExtHwMonInit;           // Pointer to an I2C script to init an external monitor.
};
#define BIT_DATA_I2C_V1_FMT "2w"
typedef struct BIT_DATA_I2C_V1 BIT_DATA_I2C_V1;


// BIT_TOKEN_BIOSDATA          0x42 // 'B' BIOS Data
struct BIT_DATA_BIOSDATA_V1
{
    bios_U032 Version;                // BIOS Binary Version Ex. 5.40.00.01.12 = 0x05400001
    bios_U008 OemVersion;             // OEM Version Number  Ex. 5.40.00.01.12 = 0x12
                                      // OEM can override the two fields above
    bios_U008 Checksum;               // Filled by MakeVGA
    bios_U016 Int15CallbacksPost;     //
    bios_U016 Int15CallbacksSystem;   //
    bios_U016 BoardId;                //
    bios_U016 FrameCount;             // Frame count for signon message delay
    bios_U008 BiosmodDate[8];         // '00/00/04' Date BIOSMod was last run
};
#define BIT_DATA_BIOSDATA_V1_FMT "1d2b4w8b"
typedef struct BIT_DATA_BIOSDATA_V1 BIT_DATA_BIOSDATA_V1;


// BIT_TOKEN_BIOSDATA          0x42 // 'B' BIOS Data
struct BIT_DATA_BIOSDATA_V2
{
    bios_U032 Version;                // BIOS Binary Version Ex. 5.40.00.01.12 = 0x05400001
    bios_U008 OemVersion;             // OEM Version Number  Ex. 5.40.00.01.12 = 0x12
                                      // OEM can override the two fields above
    bios_U008 Checksum;               // Filled by MakeVGA
    bios_U016 Int15CallbacksPost;     //
    bios_U016 Int15CallbacksSystem;   //
    bios_U016 FrameCount;             // Frame count for signon message delay
    bios_U032 H264AndHEVCCapablities; // Flag for H264/HEVC decode/encode based on OEM (Bug 2947446)
                                      // [0:0] - H264 decode disable
                                      // [1:1] - H264 encode disable
                                      // [2:2] - HEVC decode disable
                                      // [3:3] - HEVC encode disable
                                      // [4:4] - Region 1 disable
                                      // [5:5] - Region 2 disable
                                      // [6:6] - Region 3 disable
                                      // [7:7] - Region 4 disable
                                      // [8:10] - OEM 1-7
                                      // [31:11] - Reserved
    bios_U008 reserved[4];            // Reserved

    bios_U008 PostMaxNumHeads;        // Max # of Heads to boot at POST
                                      // Valid at token sizes >= 21 bytes
    bios_U008 TurboCacheReporting;    // TurboCache memory reporting strategy
                                      // Valid at token sizes >= 22 bytes
                                      // see objvbios.h for enumerants
    bios_U008 hScaleFactor;           // Horizontal scale factor
    bios_U008 vScaleFactor;           // Vertical scale factor
    bios_U016 DataRangeTablePtr;      // Pointer to array of pointers to where all data in
                                      // the image is located that the resman or EFI needs.
    bios_U016 ROMPackPtr;             // Pointer to any run-time ROM packs(NULL if none)
    bios_U016 AppliedROMPacksPtr;     // Pointer to list of indexes of applied run-time ROM packs
    bios_U008 AppliedROMPackMax;      // Maximum number of stored indexes in list pointed to by AppliedROMPacksPtr
    bios_U008 AppliedROMPackCount;    // Count of applied run-time ROM packs
    bios_U008 ModuleMapExternal0;     // ModuleMapExternal0 byte.
                                      // Bit 0 - Underflow Reporting
                                      // Bit 1 - Coproc Build
                                      // Bit 2 - PMU PBI Access
                                      // Bit 3 - IFR-PMU GC6 Exit
                                      // Bit 4 - FB Clamp and Memory SR Exit
};
#define BIT_DATA_BIOSDATA_V2_FMT            "1d2b3w1d4b1b"
#define BIT_DATA_BIOSDATA_V2_SIZE_22_FMT    "1d2b3w1d4b1b1b"
#define BIT_DATA_BIOSDATA_V2_SIZE_28_FMT    "1d2b3w1d4b4b2w"
#define BIT_DATA_BIOSDATA_V2_SIZE_33_FMT    "1d2b3w1d4b4b3w3b"
typedef struct BIT_DATA_BIOSDATA_V2 BIT_DATA_BIOSDATA_V2;

#define BIT_DATA_BIOSDATA_V2_SIZE_20                20
#define BIT_DATA_BIOSDATA_V2_SIZE_21                21
#define BIT_DATA_BIOSDATA_V2_SIZE_22                22
#define BIT_DATA_BIOSDATA_V2_SIZE_28                28
#define BIT_DATA_BIOSDATA_V2_SIZE_33                33

#define NV_BIT_BIOSDATA_VERSION_CORE                                  31:24
#define NV_BIT_BIOSDATA_VERSION_CORE_5                           0x00000005
#define NV_BIT_BIOSDATA_VERSION_CORE_6                           0x00000006
#define NV_BIT_BIOSDATA_MAJOR_VERSION_CORE                            31:28
#define NV_BIT_BIOSDATA_MAJOR_VERSION_CORE_8                     0x00000008
#define NV_BIT_BIOSDATA_MINOR_VERSION_CORE                            27:24
#define NV_BIT_BIOSDATA_MINOR_VERSION_CORE_4                     0x00000004
#define NV_BIT_BIOSDATA_VERSION_GPU                                   23:16
#define NV_BIT_BIOSDATA_VERSION_MAJOR                                  15:8
#define NV_BIT_BIOSDATA_VERSION_MINOR                                   7:0


#define BIT_INT15_POST_CALLBACK_GET_PANEL_ID        0x0001 // Get Panel ID
#define BIT_INT15_POST_CALLBACK_GET_TV_FORMAT       0x0002 // Get TV Format (NTSC/PAL/NTSC-J/etc)
#define BIT_INT15_POST_CALLBACK_GET_BOOT_DEVICE     0x0004 // Get Boot Device
#define BIT_INT15_POST_CALLBACK_GET_PANEL_SCALING   0x0008 // Get Panel Expansion/Centering
#define BIT_INT15_POST_CALLBACK_PERFORM_POST        0x0010 // Perform POST Complete Callback
#define BIT_INT15_POST_CALLBACK_GET_RAM_CONFIG      0x0020 // Get RAM Configuration (OEM Specific - should be obsolete)
#define BIT_INT15_POST_CALLBACK_GET_TV_CONNECTOR    0x0040 // Get TV Output Format (SVIDEO/Composite/etc)
#define BIT_INT15_POST_CALLBACK_OEM_EXT_INIT        0x0080 // OEM External Initialization

#define BIT_INT15_SYSTEM_CALLBACK_DPMS_BYPASS       0x0001 // Make DPMS Bypass Callback
#define BIT_INT15_SYSTEM_CALLBACK_TV_FORMAT_BYPASS  0x0002 // Make TV Format Selection Bypass Callback (NTSC/PAL/etc)
#define BIT_INT15_SYSTEM_CALLBACK_SS_BYPASS         0x0004 // Make Spread Spectrum Setting Bypass Callback
#define BIT_INT15_SYSTEM_CALLBACK_DISPSWITCH_BYPASS 0x0008 // Make Display Switch Bypass Callback
#define BIT_INT15_SYSTEM_CALLBACK_DEVCONTROL_BYPASS 0x0010 // Make Device Control Setting Bypass Callback
#define BIT_INT15_SYSTEM_CALLBACK_DDC_BYPASS        0x0020 // Make DDC Call Bypass Callback
#define BIT_INT15_SYSTEM_CALLBACK_FPCENTERBYPASS    0x0040 // if set, VBE 4F14.8XXX call will call SBIOS.
                                                           // if not set, VBIOS will not call SBIOS and do the work itself.

#define NV_BIT_BIOSDATA_MODULE_MAP_EXTERNAL_IFR_PMU_GC6EXIT              3:3
#define NV_BIT_BIOSDATA_MODULE_MAP_EXTERNAL_IFR_PMU_GC6EXIT_UNSUPPORTED 0x00
#define NV_BIT_BIOSDATA_MODULE_MAP_EXTERNAL_IFR_PMU_GC6EXIT_SUPPORTED   0x01
#define NV_BIT_BIOSDATA_MODULE_MAP_EXTERNAL_FB_CLAMP                     4:4
#define NV_BIT_BIOSDATA_MODULE_MAP_EXTERNAL_FB_CLAMP_UNSUPPORTED        0x00
#define NV_BIT_BIOSDATA_MODULE_MAP_EXTERNAL_FB_CLAMP_SUPPORTED          0x01

#define NV_BIT_BIOSDATA_VIDEO_H264_DECODE                       0:0
#define NV_BIT_BIOSDATA_VIDEO_H264_DECODE_ENABLE                0x00
#define NV_BIT_BIOSDATA_VIDEO_H264_DECODE_DISABLE               0x01
#define NV_BIT_BIOSDATA_VIDEO_H264_ENCODE                       1:1
#define NV_BIT_BIOSDATA_VIDEO_H264_ENCODE_ENABLE                0x00
#define NV_BIT_BIOSDATA_VIDEO_H264_ENCODE_DISABLE               0x01
#define NV_BIT_BIOSDATA_VIDEO_HEVC_DECODE                       2:2
#define NV_BIT_BIOSDATA_VIDEO_HEVC_DECODE_ENABLE                0x00
#define NV_BIT_BIOSDATA_VIDEO_HEVC_DECODE_DISABLE               0x01
#define NV_BIT_BIOSDATA_VIDEO_HEVC_ENCODE                       3:3
#define NV_BIT_BIOSDATA_VIDEO_HEVC_ENCODE_ENABLE                0x00
#define NV_BIT_BIOSDATA_VIDEO_HEVC_ENCODE_DISABLE               0x01
#define NV_BIT_BIOSDATA_VIDEO_REGION1                           4:4
#define NV_BIT_BIOSDATA_VIDEO_REGION1_ENABLE                    0x01
#define NV_BIT_BIOSDATA_VIDEO_REGION1_DISABLE                   0x00
#define NV_BIT_BIOSDATA_VIDEO_REGION2                           5:5
#define NV_BIT_BIOSDATA_VIDEO_REGION2_ENABLE                    0x01
#define NV_BIT_BIOSDATA_VIDEO_REGION2_DISABLE                   0x00
#define NV_BIT_BIOSDATA_VIDEO_REGION3                           6:6
#define NV_BIT_BIOSDATA_VIDEO_REGION3_ENABLE                    0x01
#define NV_BIT_BIOSDATA_VIDEO_REGION3_DISABLE                   0x00
#define NV_BIT_BIOSDATA_VIDEO_REGION4                           7:7
#define NV_BIT_BIOSDATA_VIDEO_REGION4_ENABLE                    0x01
#define NV_BIT_BIOSDATA_VIDEO_REGION4_DISABLE                   0x00
#define NV_BIT_BIOSDATA_VIDEO_OEM                               10:8
#define NV_BIT_BIOSDATA_VIDEO_OEM_NONE                          0x00
#define NV_BIT_BIOSDATA_VIDEO_OEM_LENOVO                        0x01

// BIT_TOKEN_DAC_PTRS          0x41 // 'A' DAC Data
struct BIT_DATA_DAC_PTRS_V1
{
    bios_U016 DacDataHeader;
    bios_U008 DACFlags;                   // DAC Flags
                                          // Bit 0 - DAC Sleep Mode Support (via NV_PDISP_DAC_TEST)
                                          //     0 = Not Supported
                                          //     1 = Supported
                                          //   Bit [1:7] - Reserved for future flags
                                          //     Now all 0
};
#define BIT_DATA_DAC_PTRS_V1_FMT "1w"
#define BIT_DATA_DAC_PTRS_V1_2_FMT "1w1b"
typedef struct BIT_DATA_DAC_PTRS_V1 BIT_DATA_DAC_PTRS_V1;

#define NV_BIT_DACFLAGS_SLEEP_MODE                     0:0
#define NV_BIT_DACFLAGS_SLEEP_MODE_SUPPORTED             1
#define NV_BIT_DACFLAGS_SLEEP_MODE_UNSUPPORTED           0

struct BIT_DATA_DAC_ENTRY_V1
{
    bios_U032 TestpointData;
};

struct BIT_DATA_DAC_DATA_V1
{
    bios_U008 Version;      // Default is 0x10 for Version 1.0
    bios_U008 HeaderSize;   // Default is 4, sizeof (BIT_DATA_DAC_DATA_V1)
    bios_U008 EntrySize;    // Default is 4, sizeof (BIT_DATA_DAC_ENTRY_V1)
    bios_U008 EntryCount;   // Default is 2, numof  (BIT_DATA_DAC_ENTRY_V1)
};
#define BIT_DATA_DAC_DATA_V1_FMT "1b1b1b1b"

// BIT_TOKEN_CLOCK_PTRS        0x43 // 'C' Clock Script Pointers
struct BIT_DATA_CLOCK_PTRS_V1
{
    bios_U032 PllRegTablePtr;         // Pointer to table of PLL registers.
    bios_U032 ClockScript;            // Pointer to script to run after changing clocks
    bios_U016 MinMaxPLLVCOPtr;        // Pointer to 2 stage PLL Min/Max VCA value
    bios_U016 ClockFreqTablePtr;      // Pointer to fixed clock frequency table
    bios_U016 FifoTablePtr;           // Pointer to DAC/CRTC fifo settings table
    bios_U016 NoiseAwarePllTablePtr;  // Pointer to Noise-aware Pll table
};
#define BIT_DATA_CLOCK_PTRS_VERSION_1         0x1
#define BIT_DATA_CLOCK_PTRS_V1_SIZE_14_FMT "2d3w"
#define BIT_DATA_CLOCK_PTRS_V1_SIZE_16_FMT "2d4w"
typedef struct BIT_DATA_CLOCK_PTRS_V1 BIT_DATA_CLOCK_PTRS_V1;

typedef struct
{
    bios_U032 PllInfoTablePtr;          //<! Pointer to PLL Info Table
    bios_U032 VBEModePCLKTablePtr;      //<! Pointer to VBE Mode PCLK Table table - VBIOS only, unused by RM
    bios_U032 ClocksTablePtr;           //<! Pointer to Clocks Table
    bios_U032 ClockProgrammingTablePtr; //<! Pointer to Clock Programming Table
    bios_U032 NAFLLTablePtr;            //<! Pointer to NAFLL Table
    bios_U032 ADCTablePtr;              //<! Pointer to ADC Table
    bios_U032 FreqControllerTablePtr;   //<! Pointer to Frequency Controller Table
    bios_U032 ClockEnumerationTablePtr; //<! Pointer to Clock Enumeration Table
    bios_U032 ClockPropRegimeTablePtr;  //<! Pointer to Clock Propagation Regime Table
    bios_U032 ClockPropTopTablePtr;     //<! Pointer to Clock Propagation Topology Table
    bios_U032 ClockPropTopRelTablePtr;  //<! Pointer to Clock Propagation Topology Relationship Table
}  BIT_DATA_CLOCK_PTRS_V2;
#define BIT_DATA_CLOCK_PTRS_VERSION_2                                        0x2
#define BIT_DATA_CLOCK_PTRS_V2_SIZE_24                                       24
#define BIT_DATA_CLOCK_PTRS_V2_SIZE_24_FMT                                  "6d"
#define BIT_DATA_CLOCK_PTRS_V2_SIZE_28                                       28
#define BIT_DATA_CLOCK_PTRS_V2_SIZE_28_FMT                                  "7d"
#define BIT_DATA_CLOCK_PTRS_V2_SIZE_32                                       32
#define BIT_DATA_CLOCK_PTRS_V2_SIZE_32_FMT                                  "8d"
#define BIT_DATA_CLOCK_PTRS_V2_SIZE_44                                       44
#define BIT_DATA_CLOCK_PTRS_V2_SIZE_44_FMT                                  "11d"

// BIT_TOKEN_NVINIT_PTRS       0x49 // 'I' Initialization Table Pointers
struct BIT_DATA_NVINIT_PTRS_V1
{
   bios_U016 InitScriptTablePtr;      // Init script table pointer
   bios_U016 MacroIndexTablePtr;      // Macro index table pointer
   bios_U016 MacroTablePtr;           // Macro table pointer
   bios_U016 ConditionTablePtr;       // Condition table pointer
   bios_U016 IoConditionTablePtr;     // IO Condition table pointer
   bios_U016 IoFlagConditionTablePtr; // IO Flag Condition table pointer
   bios_U016 InitFunctionTablePtr;    // Init Function table pointer
   bios_U016 VBIOSPrivateTablePtr;    // VBIOS private table pointer
   bios_U016 DataArraysTablePtr;      // Data arrays table pointer
   bios_U016 PCIESettingsScriptPtr;   // PCI-E settings script pointer
   bios_U016 DevinitTablesPtr;        // Pointer to tables required by Devinit opcodes
   bios_U016 DevinitTablesSize;       // Size of tables required by Devinit opcodes
   bios_U016 BootScriptsPtr;          // Pointer to Devinit Boot Scripts
   bios_U016 BootScriptsSize;         // Size of Devinit Boot Scripts
   bios_U016 NvlinkConfigDataPtr;     // Pointer to NVLink Config Data
};
#define BIT_DATA_NVINIT_PTRS_V1_14_FMT "7w"
#define BIT_DATA_NVINIT_PTRS_V1_18_FMT "9w"
#define BIT_DATA_NVINIT_PTRS_V1_20_FMT "10w"
#define BIT_DATA_NVINIT_PTRS_V1_28_FMT "14w"
#define BIT_DATA_NVINIT_PTRS_V1_30_FMT "15w"
typedef struct BIT_DATA_NVINIT_PTRS_V1 BIT_DATA_NVINIT_PTRS_V1;

// BIT_TOKEN_MEMORY_PTRS       0x4D // 'M' Memory Control/Programming Pointers
struct BIT_DATA_MEMORY_PTRS_V1
{
   bios_U016 MemResetTablePtr;        // Memory reset script
   bios_U008 MemStrapDataCount;       // Memory Strap Data Count
   bios_U016 MemStrapXlatTblPtr;      // Pointer to Memory Strap Translation table
   bios_U016 MemDataVrefOnScript;     // Offset to data vref on script.
   bios_U016 MemDQSVrefOnScript;      // Offset to DQS vref on script.
   bios_U016 MemDLCellOnScript;       // Offset to DLCELL on script.
   bios_U016 MemDLCellOffScript;      // Offset to DLCELL off script.
};
#define BIT_DATA_MEMORY_PTRS_V1_2_FMT "1w"
#define BIT_DATA_MEMORY_PTRS_V1_5_FMT "1w1b1w"
#define BIT_DATA_MEMORY_PTRS_V1_9_FMT "1w1b3w"
#define BIT_DATA_MEMORY_PTRS_V1_13_FMT "1w1b5w"
typedef struct BIT_DATA_MEMORY_PTRS_V1 BIT_DATA_MEMORY_PTRS_V1;

struct BIT_DATA_MEMORY_PTRS_V2
{
   bios_U008 MemStrapDataCount;       // Memory Strap Data Count
   bios_U016 MemStrapXlatTblPtr;      // Pointer to Memory Strap Translation table
   bios_U016 MemInfoTblPtr;           // Offset to memory information table pointer
   bios_U032 MemTrainingTblPtr;       // Offset to the memory training table header
   bios_U032 MemTrainingPattTblPtr;   // Offset to the memory training pattern table
   bios_U032 MemPartInfoTblPtr;       // Offset to memory Partition information table pointer
};
#define BIT_DATA_MEMORY_PTRS_V2_SZ_13_FMT "1b2w2d"
#define BIT_DATA_MEMORY_PTRS_V2_SZ_15_FMT "1b2w2d1w"
typedef struct BIT_DATA_MEMORY_PTRS_V2 BIT_DATA_MEMORY_PTRS_V2;


// BIT_TOKEN_NOP               0x4E // 'N' No Operation
// No structure defined here.


// BIT_TOKEN_PERF_PTRS         0x50 // 'P' Performance Table Pointers
struct BIT_DATA_PERF_PTRS_V1_22
{
   bios_U032 PerfTablePtr;            // Pointer to performance tables
   bios_U032 MemTweakTablePtr;        // Pointer to Memory Tweak table
                                      // (Part of performance tables)
   bios_U032 DrvSlwParms;             // Pointer to drive/slew tables
                                      // (Part of performance tables)
   bios_U032 MinMaxTempCntlPtr;       // Board Temp control limits
   bios_U032 VoltageGPIOTablePtr;     // GPIO Voltage Select table pointer
   bios_U008 AgpClk;                  // AGP Clock (in Mhz) used for PCI-E bus speed
   bios_U032 PerfNvClkTablePtr;       // Pointer to NvClk table
                                      // (Part of performance tables)
};
#define BIT_DATA_PERF_PTRS_V1_FMT    "5d"
#define BIT_DATA_PERF_PTRS_V1_21_FMT "5d1b"
#define BIT_DATA_PERF_PTRS_V1_22_FMT "5d1b1d"
typedef struct BIT_DATA_PERF_PTRS_V1_22 BIT_DATA_PERF_PTRS_V1_22;


struct BIT_DATA_PERF_PTRS_V2
{
    bios_U032 PerfTablePtr;             // Pointer to Performance Table
    bios_U032 MemClockTablePtr;         // Pointer to Performance Memory Clock Table
    bios_U032 MemTweakTablePtr;         // Pointer to Performance Memory Tweak Table
    bios_U032 PowerControlTblPtr;       // Pointer to Power Control Table
    bios_U032 ThermalControlTblPtr;     // Pointer to Thermal Control Policy Table
    bios_U032 ThermalDeviceTblPtr;      // Pointer to Thermal Device Table
    bios_U032 ThermalCoolerTblPtr;      // Pointer to Thermal Control Coolers Table
    bios_U032 SettingsScriptPtr;        // Pointer to Performance Settings Script
    bios_U032 VoltageDescTblPtr;        // Pointer to Voltage Descriptor Table (VDT) or
                                        //     Continuous Virtual Binning (CVB) Table.
    bios_U032 SpbSensorParamTblPtr;     // Pointer to Spb Sensor Parameters Table
    bios_U032 PowerSensorsTblPtr;       // Pointer to Power Sensors Table
    bios_U032 PowerCappingTblPtr;       // Pointer to Power Capping Table
    bios_U032 PstateClkRangeTblPtr;     // Pointer to P-state Clock Range Table
    bios_U032 VoltageFreqTblPtr;        // Pointer to Voltage Frequency (VF) Table
    bios_U032 VirtualPStateTblPtr;      // Pointer to Virtual P-state Table
    bios_U032 PowerTopologyTblPtr;      // Pointer to Power Topology Table
    bios_U032 PowerEquationTblPtr;      // Pointer to Power Equation Table
    bios_U032 PerfTestSpecTblPtr;       // Pointer to Performance Test Specifications Table
    bios_U032 ThermalChannelTblPtr;     // Pointer to Thermal Channel Table
    bios_U032 ThermalAdjustmentTblPtr;  // Pointer to Thermal Adjustment Table
    bios_U032 ThermalPolicyTblPtr;      // Pointer to Thermal Policy Table
    bios_U032 PstateMclkFreqTblPtr;     // Pointer to Pstate Mclk Frequency Table
    bios_U032 FanCoolerTblPtr;          // Pointer to Fan Cooler Table
    bios_U032 FanPolicyTblPtr;          // Pointer to Fan Policy Table
    bios_U032 DIDT_TblPtr;              // Pointer to DI/DT Table
    bios_U032 FanTestTblPtr;            // Pointer to Fan Test Table
    bios_U032 VoltageRailTblPtr;        // Pointer to Voltage Rail Table
    bios_U032 VoltageDeviceTblPtr;      // Pointer to Voltage Device Table
    bios_U032 VoltagePolicyTblPtr;      // Pointer to Voltage Policy Table
    bios_U032 LpwrIdxTablePtr;          // Pointer to LPWR Index Table
    bios_U032 LpwrPcieTablePtr;         // Pointer to LPWR PCIe Table
    bios_U032 LpwrPciePlatformTablePtr; // Pointer to LPWR PCIe-Platform Table
    bios_U032 LpwrGrTablePtr;           // Pointer to LPWR GR Table
    bios_U032 LpwrMsTablePtr;           // Pointer to LPWR MSCG Table
    bios_U032 LpwrDiTablePtr;           // Pointer to LPWR DI Table
    bios_U032 LpwrGc6TablePtr;          // Pointer to LPWR GC6 Table
    bios_U032 LpwrPsiTablePtr;          // Pointer to LPWR PSI Table
    bios_U032 ThermalMonitorTblPtr;     // Pointer to Thermal Monitor Table
    bios_U032 OverclockingTblPtr;       // Pointer to Overclocking Table
    bios_U032 LpwrNvlinkTablePtr;       // Pointer to LPWR Nvlink Table
    bios_U032 PerfCfSensorTablePtr;     // Pointer to PERF_CF Sensor Table
    bios_U032 PerfCfTopologyTablePtr;   // Pointer to PERF_CF Topology Table
    bios_U032 PerfCfControllerTablePtr; // Pointer to PERF_CF Controller Table
    bios_U032 PerfCfPolicyTablePtr;     // Pointer to PERF_CF Policy Table
    bios_U032 IllumDeviceTablePtr;      // Pointer to ILLUM_DEVICE Table
    bios_U032 IllumZoneTablePtr;        // Pointer to ILLUM_ZONE Table
    bios_U032 PerfCfPwrModelTablePtr;   // Pointer to PERF_CF Pwr Model Table
    bios_U032 LpwrApTablePtr;           // Pointer to LPWR AP Table
    bios_U032 LpwrGcOffTablePtr;        // Pointer to LPWR GCOFF Table
    bios_U032 NneVarsTablePtr;          // Pointer to NNE_VARS Table
    bios_U032 NneLayersTablePtr;        // Pointer to NNE_LAYERS Table
    bios_U032 NneDescsTablePtr;         // Pointer to NNE_DESCS Table
    bios_U032 PerfCfPmSensorTablePtr;   // Pointer to PERF_CF PM Sensor Table
    bios_U032 LpwrGrRgTablePtr;         // Pointer to LPWR GR-RG Table
    bios_U032 LpwrEiTablePtr;           // Pointer to LPWR EI Table
    bios_U032 FanArbiterTblPtr;         // Pointer to Fan Arbiter Table
    bios_U032 FanAcousticsQualTblPtr;   // Pointer to Fan Acoustics Qual Table
    bios_U032 ThermalPolicyOvrdTblPtr;  // Pointer to Thermal Policy Override Table
    bios_U032 LpwrDifrTablePtr;         // Pointer to LPWR Difr Table
};
#define BIT_DATA_PERF_PTRS_V2_SIZE_28_FMT    "7d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_32_FMT    "8d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_36_FMT    "9d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_40_FMT    "10d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_48_FMT    "12d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_56_FMT    "14d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_60_FMT    "15d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_68_FMT    "17d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_72_FMT    "18d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_80_FMT    "20d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_84_FMT    "21d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_88_FMT    "22d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_96_FMT    "24d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_100_FMT   "25d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_104_FMT   "26d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_116_FMT   "29d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_148_FMT   "37d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_152_FMT   "38d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_156_FMT   "39d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_160_FMT   "40d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_176_FMT   "44d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_184_FMT   "46d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_188_FMT   "47d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_192_FMT   "48d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_196_FMT   "49d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_208_FMT   "52d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_212_FMT   "53d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_216_FMT   "54d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_220_FMT   "55d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_224_FMT   "56d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_228_FMT   "57d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_232_FMT   "58d"
#define BIT_DATA_PERF_PTRS_V2_SIZE_236_FMT   "59d"

typedef struct BIT_DATA_PERF_PTRS_V2 BIT_DATA_PERF_PTRS_V2;


#define BIT_SPB_SENSOR_PARAM_TABLE_HEADER_V1_FMT "3b"
typedef struct {
    bios_U008  Version;         // version
    bios_U008  HeaderSize;      // size of this header in bytes
    bios_U008  DataSize;        // size of data following header in bytes
} BIT_SPB_SENSOR_PARAM_TABLE_HEADER_V1, *PBIT_SPB_SENSOR_PARAM_TABLE_HEADER_V1;

#define BIT_SPB_SENSOR_PARAM_TABLE_DATA_V1_FMT "2d1w"
typedef struct
{
    bios_U032 Param1;           // parameter 1
    bios_U032 Param2;           // parameter 2
    bios_U016 Param3;           // parameter 3
} BIT_SPB_SENSOR_PARAM_TABLE_DATA_V1, *PBIT_SPB_SENSOR_PARAM_TABLE_DATA_V1;

// Voltage Frequency Table Header 1.x
//
// The Voltage Frequency Table Header is pointed at by the VoltageFreqTblPtr
// field in the BIOS Information Tokens (BIT) BIT_PERF_PTRS structure.  The
// Voltage Frequency Table starts with a header, followed immediately by an
// array of entries.
//
// The Voltage Frequency Table specifies the Voltage Descriptor Table (VDT)
// index, clock source, and target clock granularity for ranges of clock
// frequencies. It is part of the P-state 2.0 mechanism that fine-tunes power
// and performance by decoupling GPC clock and core voltage from the P-state.
// Bug 820114.
//
// https://wiki.nvidia.com/engwiki/index.php/Resman/PState/Data_Tables/Voltage_Frequency_Table/1.0_Spec
//
#define VOLTAGE_FREQ_HEADER_1X_FMT_SIZE_2  "2b"
#define VOLTAGE_FREQ_HEADER_1X_SIZE_2      0x02
#define VOLTAGE_FREQ_HEADER_1X_FMT_SIZE_6  "6b"
#define VOLTAGE_FREQ_HEADER_1X_SIZE_6      0x06
#define VOLTAGE_FREQ_HEADER_1X_FMT_SIZE_7  "7b"
#define VOLTAGE_FREQ_HEADER_1X_SIZE_7      0x07
#define VOLTAGE_FREQ_HEADER_1X_FMT_SIZE_9  "9b"
#define VOLTAGE_FREQ_HEADER_1X_SIZE_9      0x09

typedef struct
{
    bios_U008 Version;                  // Version
    bios_U008 HeaderSize;               // Size of header
    bios_U008 IndexSize;                // Size of each index in bytes
    bios_U008 IndexCount;               // Number of index entries
    bios_U008 EntrySize;                // Size of each entry in bytes
    bios_U008 EntryCount;               // Number of entries
    bios_U008 Flags;                    // Flags

//
// Index of the first Voltage Frequency Table Entry that will be applied based
// on pixel clock frequency, if SLI is enabled
//
    bios_U008 SliPixelClockFirstIndex;

//
// Index of the last Voltage Frequency Table Entry that will be applied based
// on pixel clock frequency, if SLI is enabled
//
    bios_U008 SliPixelClockLastIndex;
} VOLTAGE_FREQ_HEADER_1X;

#define VOLTAGE_FREQ_HEADER_1X_FLAGS_USE_VF_INDEX_OC_DATA     0:0
#define VOLTAGE_FREQ_HEADER_1X_FLAGS_USE_VF_INDEX_OC_DATA_YES   1
#define VOLTAGE_FREQ_HEADER_1X_FLAGS_USE_VF_INDEX_OC_DATA_NO    0

// Voltage Frequency Table Index 1.x
//
#define VOLTAGE_FREQ_INDEX_1X_FMT_SIZE_4          "1w2b"
#define VOLTAGE_FREQ_INDEX_1X_SIZE_4                0x04
#define VOLTAGE_FREQ_INDEX_1X_FMT_SIZE_8        "1w2b2w"
#define VOLTAGE_FREQ_INDEX_1X_SIZE_8                0x08

typedef struct
{
    bios_U016 Key;                  // Record key.
    bios_U008 FirstIndex;           // Index of first entry in  the logical table.
    bios_U008 LastIndex;            // Index of last entry in  the logical table.
    bios_U016 FreqRangeMinMHz;      // Lower limit of frequency range.
    bios_U016 FreqRangeMaxMHz;      // Upper limit of frequency range.
} VOLTAGE_FREQ_INDEX_1X;

#define VOLTAGE_FREQ_INDEX_1X_KEY_DOMAIN             4:0
#define VOLTAGE_FREQ_INDEX_1X_KEY_DOMAIN_SKIP       0x10

#define VOLTAGE_FREQ_INDEX_1X_KEY_PSTATE             9:5


// Voltage Frequency Table Entry 1.x
//
#define VOLTAGE_FREQ_ENTRY_1X_FMT_SIZE_5  "1w3b"

typedef struct
{
    bios_U016 MaxFreqMHz;           // Maximum frequency in the range.
    bios_U008 FreqStepSize;         // Frequency step size in MHz.
    bios_U008 Flags;                // Flags.
    bios_U008 VoltageIndex;         // Index of volatge in CVB or VDT table.
} VOLTAGE_FREQ_ENTRY_1X;

#define VOLTAGE_FREQ_ENTRY_1X_STEP_SIZE_NONE           0
#define VOLTAGE_FREQ_ENTRY_1X_STEP_SIZE_ALL            1

#define VOLTAGE_FREQ_ENTRY_1X_FLAGS_CLKSRC           1:0
#define VOLTAGE_FREQ_ENTRY_1X_FLAGS_CLKSRC_AUTO        0
#define VOLTAGE_FREQ_ENTRY_1X_FLAGS_CLKSRC_PLL         1
#define VOLTAGE_FREQ_ENTRY_1X_FLAGS_CLKSRC_ONESRC      2

// Virtual P-state Table Header 1.x
//
// The Virtual Pstate Table Header is pointed at by the VirtualPstateTblPtr
// field in the BIOS Information Tokens (BIT) BIT_PERF_PTRS structure.  The
// Virtual P-state Table starts with a header, followed immediately by an
// array of entries.
//
// The Virtual P-state (vP-state) Table maps discreet points on the
// Voltage/Frequency curve to vP-states (formerly known as F-states).  When
// clients provide a virtual P-state, resman will do a lookup into the vP-state
// table.  These vP-states are typically used as caps, and can be used by
// clients, including the GPS temperature controller and AC/Battery power
// capping controls.
// Bug 863079.
//
// https://wiki.nvidia.com/engwiki/index.php/Resman/PState/Data_Tables/VPState_Table/1.0_Spec
//
#define VPSTATE_HEADER_1X_VERSION  0x10
#define VPSTATE_HEADER_1X_0_FMT    "2b"
#define VPSTATE_HEADER_1X_0_SIZE   2

#define VPSTATE_HEADER_1X_1_FMT    "16b"
#define VPSTATE_HEADER_1X_1_SIZE   16

#define VPSTATE_HEADER_1X_2_FMT    "18b"
#define VPSTATE_HEADER_1X_2_SIZE   18

#define VPSTATE_HEADER_1X_3_FMT    "20b"
#define VPSTATE_HEADER_1X_3_SIZE   20

//
// Flags is one byte which is defined below, and it should be calculated into
// header size though we don't use this variable.
//
#define VPSTATE_HEADER_1X_4_FMT    "21b"
#define VPSTATE_HEADER_1X_4_SIZE   21

#define VPSTATE_HEADER_1X_5_FMT    "22b"
#define VPSTATE_HEADER_1X_5_SIZE   22

#define VPSTATE_HEADER_1X_6_FMT    "23b"
#define VPSTATE_HEADER_1X_6_SIZE   23

#define VPSTATE_HEADER_1X_7_FMT    "24b"
#define VPSTATE_HEADER_1X_7_SIZE   24

#define     VBIOS_VPSTATE_TABLE_INDEX_MAX   (sizeof(struct _vpIndex)/sizeof(bios_U008))   //14
typedef struct
{
    bios_U008 Version;                  // Version
    bios_U008 HeaderSize;               // Size of header
    bios_U008 BaseEntrySize;            // Size of each entry in bytes,
                                        //  not including the domain frequencies.
    bios_U008 DomainFreqSize;           // Size of each domain frequency sub-record in bytes.
    bios_U008 DomainFreqCount;          // Number of Virtual P-state Domain Frequencies allocated.
    bios_U008 EntryCount;               // Number of Virtual P-state Table Entries.
    struct _vpIndex {
        bios_U008 D2_VPstateIdx;            // vP-state index for 0xD2 state.
        bios_U008 D3_VPstateIdx;            // vP-state index for 0xD3 state.
        bios_U008 D4_VPstateIdx;            // vP-state index for 0xD4 state.
        bios_U008 D5_VPstateIdx;            // vP-state index for 0xD5 state.
        bios_U008 OverCur_VPstateIdx;       // Fastest vP-state when brick/aux over-current event occurs.
        bios_U008 VRHOT_VPstateIdx;         // Fastest vP-state when GPU voltage regulator over-temperature event occurs.
        bios_U008 MaxBatt_VPstateIdx;       // Fastest vP-state index available for battery.
        bios_U008 MaxSLI_VPstateIdx;        // Fastest vP-state index available for SLI mode.
        bios_U008 MaxThermSus_VPstateIdx;   // Fastest thermally sustainable vP-state index.
        bios_U008 Boost_VPstateIdx;         // vP-state to use for 3D boost and sudden increase in utilization.
        bios_U008 TurboBoost_VPstateIdx;    // vP-state to use for displaying turbo boost clocks to the user.
        bios_U008 RatedTDP_VPstateIdx;      // vP-state index for Rated TDP.
        bios_U008 SlowdownPwr_VPstateIdx;   // vP-state index for Slowdown Power Threshold.
        bios_U008 MidPoint_VPstateIdx;      // vP-state index for Mid-Point.
        bios_U008 Flags;                    // vP-state header flags byte
        bios_U008 Inflection_VPstateIdx;    // vP-state index for power policy inflection point.
        bios_U008 FullDeflect_VPstateIdx;   // vP-state index for power policy full deflection point.
        bios_U008 MaxCustomerBoost_VPstateIdx;   // vP-state to use for setting customer max limit on auto-boost mode.
    } vpIndex;
} VPSTATE_HEADER_1X, *PVPSTATE_HEADER_1X;

#define VBIOS_VPSTATE_IDX_SKIP                      0xFF

// Virtual P-state Table Entry 1.x
//
#define VPSTATE_ENTRY_1X_0_FMT       "1b2w"
#define VPSTATE_ENTRY_1X_0_SIZE      5

typedef struct
{
    bios_U008 Pstate;               // P-state associateed with this vP-state.
    bios_U016 ReqPower10mW;         // Maximum power required for this vP-state.
    bios_U016 ReqSlowdownPower10mW; // Maximum power required for this vP-state when slowdown is on.
} VPSTATE_ENTRY_1X;

#define VPSTATE_ENTRY_1X_PSTATE_PSTATE               4:0
#define VPSTATE_ENTRY_1X_PSTATE_SKIP                0x10

// Virtual P-state Domain Frequency Entry 1.x
//
#define VPSTATE_DOM_FREQ_ENTRY_1X_0_FMT     "1w"
#define VPSTATE_DOM_FREQ_ENTRY_1X_0_SIZE    2

typedef struct
{
    bios_U016 FreqMHz;              // Domain frequency in MHz.
} VPSTATE_DOM_FREQ_ENTRY_1X;

#define VPSTATE_DOM_FREQ_ENTRY_1X_FREQ_SKIP            0

//
// Virtual Pstate table header 2.x.
// The Virtual Pstate Table 2.x is introduced with Pstate 3.0.
//
// https://wiki.nvidia.com/engwiki/index.php/AVFS/VBIOS_Changes_and_Proposals#Vpstate_Table_2.0
//
#define VPSTATE_HEADER_2X_VERSION  0x20

#define VPSTATE_HEADER_2X_FMT_SIZE_11 "11b"
#define VPSTATE_HEADER_2X_SIZE_11     0x0B

#define VPSTATE_HEADER_2X_FMT_SIZE_12 "12b"
#define VPSTATE_HEADER_2X_SIZE_12     0x0C

#define VPSTATE_HEADER_2X_FMT_SIZE_16 "16b"
#define VPSTATE_HEADER_2X_SIZE_16     0x10

#define VPSTATE_HEADER_2X_FMT_SIZE_18 "18b"
#define VPSTATE_HEADER_2X_SIZE_18     0x12

#define VPSTATE_HEADER_2X_FMT_SIZE_19 "19b"
#define VPSTATE_HEADER_2X_SIZE_19     0x13

#define VPSTATE_HEADER_2X_FMT_SIZE_21 "21b"
#define VPSTATE_HEADER_2X_SIZE_21     0x15U

typedef struct
{
    bios_U008       Version;
    bios_U008       HeaderSize;
    bios_U008       BaseEntrySize;
    bios_U008       BaseEntryCount;
    bios_U008       ClockEntrySize;
    bios_U008       ClockEntryCount;
    bios_U008       Boost_VPstateIdx;
    bios_U008       TurboBoost_VPstateIdx;
    bios_U008       RatedTDP_VPstateIdx;
    bios_U008       IMP_VPstateIdxFirst;
    bios_U008       IMP_VPstateIdxLast;
    bios_U008       MaxCustomerBoost_VPstateIdx;
    bios_U008       VRHOT_VPstateIdx;                    // Fastest vP-state when GPU voltage regulator over-temperature event occurs.
    bios_U008       MaxBatt_VPstateIdx;                  // Fastest vP-state index available for battery.
    bios_U008       Inflection0_VPstateIdx;              // vP-state index for power policy inflection point 0.
    bios_U008       FullDeflect_VPstateIdx;              // vP-state index for power policy full deflection point.
    bios_U008       Inflection1_VPstateIdx;              // vP-state index for power policy inflection point 1.
    bios_U008       Inflection2_VPstateIdx;              // vP-state index for power policy inflection point 2.
    bios_U008       WhisperMode_VPstateIdx;              // vP-state to cap for WhisperMode.
    bios_U008       Dlppm1xEstimationMinimum_VPstateIdx; // vP-state indicating minimum clocks at which DLPPM_1X can estimate
    bios_U008       Dlppc1xSearchMinimum_VPstateIdx;     // vP-state indicating minimum clocks that DLPPC_1X can search
} VPSTATE_HEADER_2X, *PVPSTATE_HEADER_2X;

// Format indicating Pstate field in VPstate Entry 2x.
#define VPSTATE_ENTRY_2X_0_BASE_ENTRY_FMT     "1b"
#define VPSTATE_ENTRY_2X_0_BASE_ENTRY_SIZE    1

// Format indicating one clock entry in VPstate Entry 2x.
#define VPSTATE_ENTRY_2X_0_CLK_ENTRY_FMT  "1d"
#define VPSTATE_ENTRY_2X_0_CLK_ENTRY_SIZE 4

#define VPSTATE_ENTRY_2X_0_CLK_ENTRY_TARGET_FREQ_MASK   13:0
#define VPSTATE_ENTRY_2X_0_CLK_ENTRY_MIN_EFF_FREQ_MASK  27:14

typedef struct
{
    bios_U008       Pstate;
} VPSTATE_ENTRY_2X_BASE_ENTRY;

typedef struct
{
    //
    // Data field for a clock domain. Use _TARGET_FREQ_MASK and
    // _MIN_EFF_FREQ_MASK to get target frequency and minimum
    // effective frequency clock value.
    //
    bios_U032       Freq;
} VPSTATE_ENTRY_2X_CLK_ENTRY;

// BIT_TOKEN_BRIDGE_FW_DATA    0x52 // 'R' Bridge Firmware Data Pointers
typedef struct
{
    bios_U032 Version;                 // Firmware Binary Version
    bios_U008 OEMVersion;              // Firmware OEM Version Number
    bios_U016 ImageLength;             // Firmware Image Length in increments
                                       // of 512 bytes
    bios_U008 BiosmodDate[8];          // '00/00/04' Date BIOSMod was last run
    bios_U032 Flags;                   // [0] - Build:
                                       // 0 = Release, 1 = Engineering
                                       // [1] - I2C Master
                                       // 0 = Master, 1 = Non-master
#define NV_BIT_FW_FLAGS_I2C__MASK                                    0xFFFFFFFD
#define NV_BIT_FW_FLAGS_I2C_MASTER                                   0x00000000
#define NV_BIT_FW_FLAGS_I2C_NOT_MASTER                               0x00000002
} BIT_BRIDGE_FW_DATA_V1, *PBIT_BRIDGE_FW_DATA_V1;
#define BIT_BRIDGE_FW_DATA_V1_FMT "1d1b1w8b1d"

// BIT_TOKEN_STRING_PTRS       0x53 // 'S' String Pointers
struct BIT_DATA_STRING_PTRS_V1
{
    bios_U016 SignonMsgPtr;           // Signon Message Pointer
    bios_U008 SizeSignonMsg;          // Maximum length of signon message

    bios_U016 OEMString;              // OEM String to identify graphics
                                      // controller chip or product family (20)
    bios_U008 SizeOEMString;          // Maximum length of OEM string

    bios_U016 OEMVendorName;          // Name of the vendor that produced the
                                      // display controller board product (35)
    bios_U008 SizeVendorName;         // Maximum length of OEM Vendor Name

    bios_U016 OEMProductName;         // Product name of the controller board (35)
    bios_U008 SizeProductName;        // Maximum length of OEM Product Name

    bios_U016 OEMProductRev;          // Revision of manufacturing level of the
                                      // display controller board (30)
    bios_U008 SizeProductRev;         // Maximum length of OEM Product Revision
};
#define BIT_DATA_STRING_PTRS_V1_FMT "1w1b1w1b1w1b1w1b1w1b"
typedef struct BIT_DATA_STRING_PTRS_V1 BIT_DATA_STRING_PTRS_V1;


struct BIT_DATA_STRING_PTRS_V2
{
    bios_U016 SignonMsgPtr;           // Signon Message Pointer
    bios_U008 SizeSignonMsg;          // Maximum length of signon message

    bios_U016 VersionString;          // Pointer to the "Version x.xx" string
    bios_U008 SizeVersionString;      // Maximum length of the version string

    bios_U016 CopyrightString;        // Copyright String
    bios_U008 SizeCopyrightString;    // Maximum length of copyright string

    bios_U016 OEMString;              // OEM String to identify graphics
                                      // controller chip or product family (20)
    bios_U008 SizeOEMString;          // Maximum length of OEM string

    bios_U016 OEMVendorName;          // Name of the vendor that produced the
                                      // display controller board product (35)
    bios_U008 SizeVendorName;         // Maximum length of OEM Vendor Name

    bios_U016 OEMProductName;         // Product name of the controller board (35)
    bios_U008 SizeProductName;        // Maximum length of OEM Product Name

    bios_U016 OEMProductRev;          // Revision of manufacturing level of the
                                      // display controller board (30)
    bios_U008 SizeProductRev;         // Maximum length of OEM Product Revision
};
#define BIT_DATA_STRING_PTRS_V2_FMT "1w1b1w1b1w1b1w1b1w1b1w1b1w1b"
typedef struct BIT_DATA_STRING_PTRS_V2 BIT_DATA_STRING_PTRS_V2;

// BIT_TOKEN_VIRTUAL_PTRS      0x56 // 'V' Virtual Field Pointers
struct BIT_DATA_VIRTUAL_PTRS_V1
{
   bios_U016 VFieldTablePtr;              // Virtual Strap Field Table Pointer
   bios_U016 VFieldRegTablePtr;           // Virtual Strap Field Register
   bios_U016 TranslateTablePtr;           // Pointer to XLAT table so virtual
                                          // straps can be sparse.
};
#define BIT_DATA_VIRTUAL_PTRS_V1_FMT "3w"
typedef struct BIT_DATA_VIRTUAL_PTRS_V1 BIT_DATA_VIRTUAL_PTRS_V1;



// BIT_TOKEN_BMP_BIOSDATA_OVL  0x62 // 'b' BMP BIOS Data Overlay
struct BIT_DATA_BMP_BIOSDATA_PTRS_V0
{
    bios_U008 BIOS_Checksum;            // Checksum byte for BIOS
    bios_U008 BIOS_Features;            // BIOS Feature Byte (bitfields)
    bios_U032 BIOS_Version;             // BIOS Version in BCD (Major/Minor/Sub)
    bios_U032 Reserved0[12];

    bios_U008 BMP_OEMRevision;          // OEM Version Number (00 = Generic)

    bios_U032 Reserved1[22];
    bios_U008 Reserved2[3];

    bios_U016 BMP_BoardID;                  // New to 5.27.
};
#define BIT_DATA_BMP_BIOSDATA_PTRS_V0_FMT "2b13d1b22d3b1w"
typedef struct BIT_DATA_BMP_BIOSDATA_PTRS_V0 BIT_DATA_BMP_BIOSDATA_PTRS_V0;




//#define BIT_TOKEN_32BIT_PTRS        0x63 // 'c' 32-bit Pointer Data

// No structures to define here

//#define BIT_TOKEN_INTERNAL_USE      0x69 // 'i' Internal Use Only Data
struct BIT_DATA_INTERNAL_USE_V1
{
    bios_U032 Version;                // BIOS Binary Version Ex. 5.40.00.01.12 = 0x05400001
    bios_U008 OemVersion;             // OEM Version Number  Ex. 5.40.00.01.12 = 0x12
                                      // OEM cannot override the two fields above
    bios_U016 Features;               // BIOS Compiled Features
    bios_U032 P4MagicNumber;          // Perforce Checkin Number of release.
};
#define BIT_DATA_INTERNAL_USE_V1_FMT "1d1b1w1d"
typedef struct BIT_DATA_INTERNAL_USE_V1 BIT_DATA_INTERNAL_USE_V1;

struct BIT_DATA_INTERNAL_USE_V2
{
    bios_U032 Version;                // BIOS Binary Version Ex. 5.40.00.01.12 = 0x05400001
    bios_U008 OemVersion;             // OEM Version Number  Ex. 5.40.00.01.12 = 0x12
                                      // OEM cannot override the two fields above
    bios_U016 Features;               // BIOS Compiled Features
    bios_U032 P4MagicNumber;          // Perforce Checkin Number of release.
    bios_U016 BoardId;                // Board identifier for the specific board that
                                      // the BIOS is built on. This field is utilized
                                      // by NVIDIA utilities.
};
#define BIT_DATA_INTERNAL_USE_V2_FMT "1d1b1w1d1w"
typedef struct BIT_DATA_INTERNAL_USE_V2 BIT_DATA_INTERNAL_USE_V2;

struct BIT_DATA_INTERNAL_USE_V2_33
{
    bios_U032 Version;                // BIOS Binary Version Ex. 5.40.00.01.12 = 0x05400001
    bios_U008 OemVersion;             // OEM Version Number  Ex. 5.40.00.01.12 = 0x12
                                      // OEM cannot override the two fields above
    bios_U016 Features;               // BIOS Compiled Features
    bios_U032 P4MagicNumber;          // Perforce Checkin Number of release.
    bios_U016 BoardId;                // Board identifier for the specific board that
                                      // the BIOS is built on. This field is utilized
                                      // by NVIDIA utilities.
    bios_U016 DACDataPtr;             // Pointer to DAC related data
    bios_U008 bBuildDate[8];          // VBIOS Build Date
    bios_U016 bGPUDevID;              // GPU Device ID
    bios_U032 bFlag1;                 // Internal Flag 1
    bios_U032 bFlag2;                 // Internal Flag 2

};
#define BIT_DATA_INTERNAL_USE_V2_33_FMT "1d1b1w1d2w8b1w2d"
typedef struct BIT_DATA_INTERNAL_USE_V2_33 BIT_DATA_INTERNAL_USE_V2_33;

struct BIT_DATA_INTERNAL_USE_V2_38
{
    bios_U032 Version;                // BIOS Binary Version Ex. 5.40.00.01.12 = 0x05400001
    bios_U008 OemVersion;             // OEM Version Number  Ex. 5.40.00.01.12 = 0x12
                                      // OEM cannot override the two fields above
    bios_U016 Features;               // BIOS Compiled Features
    bios_U032 P4MagicNumber;          // Perforce Checkin Number of release.
    bios_U016 BoardId;                // Board identifier for the specific board that
                                      // the BIOS is built on. This field is utilized
                                      // by NVIDIA utilities.
    bios_U016 DACDataPtr;             // Pointer to DAC related data
    bios_U008 bBuildDate[8];          // VBIOS Build Date
    bios_U016 bGPUDevID;              // GPU Device ID
    bios_U032 bFlag1;                 // Internal Flag 1
    bios_U032 bFlag2;                 // Internal Flag 2
    bios_U016 bPresvrTbl;             // Preservation Table Pointer
    bios_U008 bNVFlashID;             // NVFlash rev ID
    bios_U008 bHierarchyID;           // Position in a board hierarchy
    bios_U008 bFlag3;                 // Internal Flag 3

};
#define BIT_DATA_INTERNAL_USE_V2_38_FMT "1d1b1w1d2w8b1w2d1w3b"
typedef struct BIT_DATA_INTERNAL_USE_V2_38 BIT_DATA_INTERNAL_USE_V2_38;


struct BIT_DATA_INTERNAL_USE_V2_44
{
    bios_U032 Version;                // BIOS Binary Version Ex. 5.40.00.01.12 = 0x05400001
    bios_U008 OemVersion;             // OEM Version Number  Ex. 5.40.00.01.12 = 0x12
                                      // OEM cannot override the two fields above
    bios_U016 Features;               // BIOS Compiled Features
    bios_U032 P4MagicNumber;          // Perforce Checkin Number of release.
    bios_U016 BoardId;                // Board identifier for the specific board that
                                      // the BIOS is built on. This field is utilized
                                      // by NVIDIA utilities.
    bios_U016 DACDataPtr;             // Pointer to DAC related data
    bios_U008 bBuildDate[8];          // VBIOS Build Date
    bios_U016 bGPUDevID;              // GPU Device ID
    bios_U032 bFlag1;                 // Internal Flag 1
    bios_U032 bFlag2;                 // Internal Flag 2
    bios_U016 bPresvrTbl;             // Preservation Table Pointer
    bios_U008 bNVFlashID;             // NVFlash rev ID
    bios_U008 bHierarchyID;           // Position in a board hierarchy
    bios_U008 bFlag3;                 // Internal Flag 3
    bios_U016 wAlternateDeviceID;     // Alternate device ID for nvflash to match this image with
                                      //(0 for none)
    bios_U032 KDABufferPtr;           // Pointer to KDA Buffer

};
#define BIT_DATA_INTERNAL_USE_V2_44_FMT "1d1b1w1d2w8b1w2d1w3b1w1d"
typedef struct BIT_DATA_INTERNAL_USE_V2_44 BIT_DATA_INTERNAL_USE_V2_44;

struct BIT_DATA_INTERNAL_USE_V2_48
{
    bios_U032 Version;                // BIOS Binary Version Ex. 5.40.00.01.12 = 0x05400001
    bios_U008 OemVersion;             // OEM Version Number  Ex. 5.40.00.01.12 = 0x12
                                      // OEM cannot override the two fields above
    bios_U016 Features;               // BIOS Compiled Features
    bios_U032 P4MagicNumber;          // Perforce Checkin Number of release.
    bios_U016 BoardId;                // Board identifier for the specific board that
                                      // the BIOS is built on. This field is utilized
                                      // by NVIDIA utilities.
    bios_U016 DACDataPtr;             // Pointer to DAC related data
    bios_U008 bBuildDate[8];          // VBIOS Build Date
    bios_U016 bGPUDevID;              // GPU Device ID
    bios_U032 bFlag1;                 // Internal Flag 1
    bios_U032 bFlag2;                 // Internal Flag 2
    bios_U016 bPresvrTbl;             // Preservation Table Pointer
    bios_U008 bNVFlashID;             // NVFlash rev ID
    bios_U008 bHierarchyID;           // Position in a board hierarchy
    bios_U008 bFlag3;                 // Internal Flag 3

    bios_U016 wAlternateDeviceID;
    bios_U032 bKDABuffer;             // Pointer to the KDA Buffer
    bios_U032 bFlag4;                 // HCLK Max Limit (if set)
};
#define BIT_DATA_INTERNAL_USE_V2_48_FMT "1d1b1w1d2w8b1w2d1w3b1w2d"
typedef struct BIT_DATA_INTERNAL_USE_V2_48 BIT_DATA_INTERNAL_USE_V2_48;

struct BIT_DATA_INTERNAL_USE_V2_65
{
    bios_U032 Version;                // BIOS Binary Version Ex. 5.40.00.01.12 = 0x05400001
    bios_U008 OemVersion;             // OEM Version Number  Ex. 5.40.00.01.12 = 0x12
                                      // OEM cannot override the two fields above
    bios_U016 Features;               // BIOS Compiled Features
    bios_U032 P4MagicNumber;          // Perforce Checkin Number of release.
    bios_U016 BoardId;                // Board identifier for the specific board that
                                      // the BIOS is built on. This field is utilized
                                      // by NVIDIA utilities.
    bios_U016 DACDataPtr;             // Pointer to DAC related data
    bios_U008 bBuildDate[8];          // VBIOS Build Date
    bios_U016 bGPUDevID;              // GPU Device ID
    bios_U032 bFlag1;                 // Internal Flag 1
    bios_U032 bFlag2;                 // Internal Flag 2
    bios_U016 bPresvrTbl;             // Preservation Table Pointer
    bios_U008 bNVFlashID;             // NVFlash rev ID
    bios_U008 bHierarchyID;           // Position in a board hierarchy
    bios_U008 bFlag3;                 // Internal Flag 3

    bios_U016 wAlternateDeviceID;
    bios_U032 bKDABuffer;             // Pointer to the KDA Buffer
    bios_U032 bFlag4;                 // HCLK Max Limit (if set)

    bios_U008 sNVChipSKU[3];             // NV Chip SKU Number
    bios_U008 sNVChipSKUMod;          // NV Chip SKU Modifier
    bios_U008 sNVProject[4];             // NV Project (Board) Number
    bios_U008 sNVProjectSKU[4];          // NV Project (Board) SKU Number
    bios_U008 sNVCDP[5];                 // Collaborative Design Project Number

};
#define BIT_DATA_INTERNAL_USE_V2_65_FMT "1d1b1w1d2w8b1w2d1w3b1w2d17b"
typedef struct BIT_DATA_INTERNAL_USE_V2_65 BIT_DATA_INTERNAL_USE_V2_65;

struct BIT_DATA_INTERNAL_USE_V2_66
{
    bios_U032 Version;                // BIOS Binary Version Ex. 5.40.00.01.12 = 0x05400001
    bios_U008 OemVersion;             // OEM Version Number  Ex. 5.40.00.01.12 = 0x12
                                      // OEM cannot override the two fields above
    bios_U016 Features;               // BIOS Compiled Features
    bios_U032 P4MagicNumber;          // Perforce Checkin Number of release.
    bios_U016 BoardId;                // Board identifier for the specific board that
                                      // the BIOS is built on. This field is utilized
                                      // by NVIDIA utilities.
    bios_U016 DACDataPtr;             // Pointer to DAC related data
    bios_U008 bBuildDate[8];          // VBIOS Build Date
    bios_U016 bGPUDevID;              // GPU Device ID
    bios_U032 bFlag1;                 // Internal Flag 1
    bios_U032 bFlag2;                 // Internal Flag 2
    bios_U016 bPresvrTbl;             // Preservation Table Pointer
    bios_U008 bNVFlashID;             // NVFlash rev ID
    bios_U008 bHierarchyID;           // Position in a board hierarchy
    bios_U008 bFlag3;                 // Internal Flag 3

    bios_U016 wAlternateDeviceID;
    bios_U032 bKDABuffer;             // Pointer to the KDA Buffer
    bios_U032 bFlag4;                 // HCLK Max Limit (if set)

    bios_U008 sNVChipSKU[3];             // NV Chip SKU Number
    bios_U008 sNVChipSKUMod;             // NV Chip SKU Modifier
    bios_U008 sNVProject[4];             // NV Project (Board) Number
    bios_U008 sNVProjectSKU[4];          // NV Project (Board) SKU Number
    bios_U008 sNVCDP[5];                 // Collaborative Design Project Number
    bios_U008 sNVProjectSKUMod;          // NV Project (Board) SKU Modifier

};
#define BIT_DATA_INTERNAL_USE_V2_66_FMT "1d1b1w1d2w8b1w2d1w3b1w2d18b"
typedef struct BIT_DATA_INTERNAL_USE_V2_66 BIT_DATA_INTERNAL_USE_V2_66;

struct BIT_DATA_INTERNAL_USE_V2_67
{
    bios_U032 Version;                // BIOS Binary Version Ex. 5.40.00.01.12 = 0x05400001
    bios_U008 OemVersion;             // OEM Version Number  Ex. 5.40.00.01.12 = 0x12
                                      // OEM cannot override the two fields above
    bios_U016 Features;               // BIOS Compiled Features
    bios_U032 P4MagicNumber;          // Perforce Checkin Number of release.
    bios_U016 BoardId;                // Board identifier for the specific board that
                                      // the BIOS is built on. This field is utilized
                                      // by NVIDIA utilities.
    bios_U016 DACDataPtr;             // Pointer to DAC related data
    bios_U008 bBuildDate[8];          // VBIOS Build Date
    bios_U016 bGPUDevID;              // GPU Device ID
    bios_U032 bFlag1;                 // Internal Flag 1
    bios_U032 bFlag2;                 // Internal Flag 2
    bios_U016 bPresvrTbl;             // Preservation Table Pointer
    bios_U008 bNVFlashID;             // NVFlash rev ID
    bios_U008 bHierarchyID;           // Position in a board hierarchy
    bios_U008 bFlag3;                 // Internal Flag 3

    bios_U016 wAlternateDeviceID;
    bios_U032 bKDABuffer;             // Pointer to the KDA Buffer
    bios_U032 bFlag4;                 // HCLK Max Limit (if set)

    bios_U008 sNVChipSKU[3];             // NV Chip SKU Number
    bios_U008 sNVChipSKUMod;             // NV Chip SKU Modifier
    bios_U008 sNVProject[4];             // NV Project (Board) Number
    bios_U008 sNVProjectSKU[4];          // NV Project (Board) SKU Number
    bios_U008 sNVCDP[5];                 // Collaborative Design Project Number
    bios_U008 sNVProjectSKUMod;          // NV Project (Board) SKU Modifier
    bios_U008 bNVBusinessCycle;          // NV Business cycle information

};
#define BIT_DATA_INTERNAL_USE_V2_67_FMT "1d1b1w1d2w8b1w2d1w3b1w2d19b"
typedef struct BIT_DATA_INTERNAL_USE_V2_67 BIT_DATA_INTERNAL_USE_V2_67;

struct BIT_DATA_INTERNAL_USE_V2_68
{
    bios_U032 Version;                // BIOS Binary Version Ex. 5.40.00.01.12 = 0x05400001
    bios_U008 OemVersion;             // OEM Version Number  Ex. 5.40.00.01.12 = 0x12
                                      // OEM cannot override the two fields above
    bios_U016 Features;               // BIOS Compiled Features
    bios_U032 P4MagicNumber;          // Perforce Checkin Number of release.
    bios_U016 BoardId;                // Board identifier for the specific board that
                                      // the BIOS is built on. This field is utilized
                                      // by NVIDIA utilities.
    bios_U016 DACDataPtr;             // Pointer to DAC related data
    bios_U008 bBuildDate[8];          // VBIOS Build Date
    bios_U016 bGPUDevID;              // GPU Device ID
    bios_U032 bFlag1;                 // Internal Flag 1
    bios_U032 bFlag2;                 // Internal Flag 2
    bios_U016 bPresvrTbl;             // Preservation Table Pointer
    bios_U008 bNVFlashID;             // NVFlash rev ID
    bios_U008 bHierarchyID;           // Position in a board hierarchy
    bios_U008 bFlag3;                 // Internal Flag 3

    bios_U016 wAlternateDeviceID;
    bios_U032 bKDABuffer;             // Pointer to the KDA Buffer
    bios_U032 bFlag4;                 // HCLK Max Limit (if set)

    bios_U008 sNVChipSKU[3];             // NV Chip SKU Number
    bios_U008 sNVChipSKUMod;             // NV Chip SKU Modifier
    bios_U008 sNVProject[4];             // NV Project (Board) Number
    bios_U008 sNVProjectSKU[4];          // NV Project (Board) SKU Number
    bios_U008 sNVCDP[5];                 // Collaborative Design Project Number
    bios_U008 sNVProjectSKUMod;          // NV Project (Board) SKU Modifier
    bios_U008 bNVBusinessCycle;          // NV Business cycle information
    bios_U008 bFlag5;                    // Internal Flag 5

};
#define BIT_DATA_INTERNAL_USE_V2_68_FMT "1d1b1w1d2w8b1w2d1w3b1w2d20b"
typedef struct BIT_DATA_INTERNAL_USE_V2_68 BIT_DATA_INTERNAL_USE_V2_68;

struct BIT_DATA_INTERNAL_USE_V2_70
{
    bios_U032 Version;                // BIOS Binary Version Ex. 5.40.00.01.12 = 0x05400001
    bios_U008 OemVersion;             // OEM Version Number  Ex. 5.40.00.01.12 = 0x12
                                      // OEM cannot override the two fields above
    bios_U016 Features;               // BIOS Compiled Features
    bios_U032 P4MagicNumber;          // Perforce Checkin Number of release.
    bios_U016 BoardId;                // Board identifier for the specific board that
                                      // the BIOS is built on. This field is utilized
                                      // by NVIDIA utilities.
    bios_U016 DACDataPtr;             // Pointer to DAC related data
    bios_U008 bBuildDate[8];          // VBIOS Build Date
    bios_U016 bGPUDevID;              // GPU Device ID
    bios_U032 bFlag1;                 // Internal Flag 1
    bios_U032 bFlag2;                 // Internal Flag 2
    bios_U016 bPresvrTbl;             // Preservation Table Pointer
    bios_U008 bNVFlashID;             // NVFlash rev ID
    bios_U008 bHierarchyID;           // Position in a board hierarchy
    bios_U008 bFlag3;                 // Internal Flag 3

    bios_U016 wAlternateDeviceID;
    bios_U032 bKDABuffer;             // Pointer to the KDA Buffer
    bios_U032 bFlag4;                 // HCLK Max Limit (if set)

    bios_U008 sNVChipSKU[3];             // NV Chip SKU Number
    bios_U008 sNVChipSKUMod;             // NV Chip SKU Modifier
    bios_U008 sNVProject[4];             // NV Project (Board) Number
    bios_U008 sNVProjectSKU[4];          // NV Project (Board) SKU Number
    bios_U008 sNVCDP[5];                 // Collaborative Design Project Number
    bios_U008 sNVProjectSKUMod;          // NV Project (Board) SKU Modifier
    bios_U008 bNVBusinessCycle;          // NV Business cycle information
    bios_U008 bFlag5;                    // Internal Flag 5
    bios_U008 bCertFlag;                 // Cert Flag
    bios_U008 bFlag6;                    // Internal Flag 6
};
#define BIT_DATA_INTERNAL_USE_V2_70_FMT "1d1b1w1d2w8b1w2d1w3b1w2d22b"
typedef struct BIT_DATA_INTERNAL_USE_V2_70 BIT_DATA_INTERNAL_USE_V2_70;

/*!
 * Size of Vbios build GUID from BIT structure
 */
#define VBIOS_BUILD_GUID_SIZE                16

struct BIT_DATA_INTERNAL_USE_V2_96
{
    bios_U032 Version;                // BIOS Binary Version Ex. 5.40.00.01.12 = 0x05400001
    bios_U008 OemVersion;             // OEM Version Number  Ex. 5.40.00.01.12 = 0x12
                                      // OEM cannot override the two fields above
    bios_U016 Features;               // BIOS Compiled Features
    bios_U032 P4MagicNumber;          // Perforce Checkin Number of release.
    bios_U016 BoardId;                // Board identifier for the specific board that
                                      // the BIOS is built on. This field is utilized
                                      // by NVIDIA utilities.
    bios_U016 DACDataPtr;             // Pointer to DAC related data
    bios_U008 bBuildDate[8];          // VBIOS Build Date
    bios_U016 bGPUDevID;              // GPU Device ID
    bios_U032 bFlag1;                 // Internal Flag 1
    bios_U032 bFlag2;                 // Internal Flag 2
    bios_U016 bPresvrTbl;             // Preservation Table Pointer
    bios_U008 bNVFlashID;             // NVFlash rev ID
    bios_U008 bHierarchyID;           // Position in a board hierarchy
    bios_U008 bFlag3;                 // Internal Flag 3

    bios_U016 wAlternateDeviceID;
    bios_U032 bKDABuffer;             // Pointer to the KDA Buffer
    bios_U032 bFlag4;                 // HCLK Max Limit (if set)

    bios_U008 sNVChipSKU[3];                    // NV Chip SKU Number
    bios_U008 sNVChipSKUMod;                    // NV Chip SKU Modifier
    bios_U008 sNVProject[4];                    // NV Project (Board) Number
    bios_U008 sNVProjectSKU[4];                 // NV Project (Board) SKU Number
    bios_U008 sNVCDP[5];                        // Collaborative Design Project Number
    bios_U008 sNVProjectSKUMod;                 // NV Project (Board) SKU Modifier
    bios_U008 bNVBusinessCycle;                 // NV Business cycle information
    bios_U008 bFlag5;                           // Internal Flag 5
    bios_U008 bCertFlag;                        // Cert Flag
    bios_U008 bFlag6;                           // Internal Flag 6

    bios_U016 alternateBoardId;                 // Alternate Board ID for NVFLASH to match image with
    bios_U008 buildGuid[VBIOS_BUILD_GUID_SIZE]; // Build-Time GUID
    bios_U032 pDevidOverrideListPtr;            // Pointer to DevID Override List

    bios_U016 minimumNetlistRev;                // The minimum value required in NV_PBUS_EMULATION_REV0
    bios_U008 minimumRmRevlockLvl;              // The minimum RM revlock level required for use with this VBIOS
    bios_U008 currentVbiosRevlockLvl;           // The revlock level of this VBIOS
};
#define BIT_DATA_INTERNAL_USE_V2_96_FMT "1d1b1w1d2w8b1w2d1w3b1w2d22b1w16b1d1w2b"
typedef struct BIT_DATA_INTERNAL_USE_V2_96 BIT_DATA_INTERNAL_USE_V2_96;

#define BIT_DATA_INTERNAL_USE_V2_SIZE_13                13
#define BIT_DATA_INTERNAL_USE_V2_SIZE_33                33
#define BIT_DATA_INTERNAL_USE_V2_SIZE_38                38
#define BIT_DATA_INTERNAL_USE_V2_SIZE_44                44
#define BIT_DATA_INTERNAL_USE_V2_SIZE_48                48
#define BIT_DATA_INTERNAL_USE_V2_SIZE_65                65
#define BIT_DATA_INTERNAL_USE_V2_SIZE_66                66
#define BIT_DATA_INTERNAL_USE_V2_SIZE_67                67
#define BIT_DATA_INTERNAL_USE_V2_SIZE_68                68
#define BIT_DATA_INTERNAL_USE_V2_SIZE_70                70
#define BIT_DATA_INTERNAL_USE_V2_SIZE_96                96

#define NV_BIT_DATA_INTERNAL_V2_BFLAG3                               7:0
#define NV_BIT_DATA_INTERNAL_V2_BFLAG3_COMPUTE_ONLY                 0x02
#define NV_BIT_DATA_INTERNAL_V2_BFLAG3_ECC_DEFAULT_SETTING_ENABLED  0x08
#define NV_BIT_DATA_INTERNAL_V2_BFLAG3_VBIOS_TYPE_BIGVBIOS          0x10
#define NV_BIT_DATA_INTERNAL_V2_BFLAG3_GDDR5_EDC_ENABLED            0x40
#define NV_BIT_DATA_INTERNAL_V2_BFLAG3_GDDR5_EDC_REPLAY_ENABLED     0x80

// From https://wiki.nvidia.com/engwiki/index.php/VBIOS/Data_Structures/BIT#BIT_INTERNAL_USE_ONLY_.28Version_2.29
#define NV_BIT_DATA_INTERNAL_V2_BFLAG5                               7:0
#define NV_BIT_DATA_INTERNAL_V2_BFLAG5_SKU_SUPPORTS_ECC             0x01
#define NV_BIT_DATA_INTERNAL_V2_BFLAG5_EDISON                       0x04
#define NV_BIT_DATA_INTERNAL_V2_BFLAG5_SLT                          0x08
#define NV_BIT_DATA_INTERNAL_V2_BFLAG5_SMB                          0x10

// defines for GPU Operation modes
#define NV_BIT_DATA_INTERNAL_V2_BFLAG5_SKU_OPERATION_MODE_CONFIGURABLE        1:1
#define NV_BIT_DATA_INTERNAL_V2_BFLAG5_SKU_OPERATION_MODE_CONFIGURABLE_OFF    0x00
#define NV_BIT_DATA_INTERNAL_V2_BFLAG5_SKU_OPERATION_MODE_CONFIGURABLE_ON     0x01
#define NV_BIT_DATA_INTERNAL_V2_BFLAG5_DEFAULT_OPERATION_MODE            7:5
#define NV_BIT_DATA_INTERNAL_V2_BFLAG5_DEFAULT_OPERATION_MODE_A          0x00
#define NV_BIT_DATA_INTERNAL_V2_BFLAG5_DEFAULT_OPERATION_MODE_B          0x01
#define NV_BIT_DATA_INTERNAL_V2_BFLAG5_DEFAULT_OPERATION_MODE_C          0x02
#define NV_BIT_DATA_INTERNAL_V2_BFLAG5_DEFAULT_OPERATION_MODE_D          0x03
#define NV_BIT_DATA_INTERNAL_V2_BFLAG5_DEFAULT_OPERATION_MODE_E          0x04

// defines for GC6 Type
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6                                       7:0
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_GC6_TYPE                              3:0
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_GC6_TYPE_NONE                         0x00
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_GC6_TYPE_EC                           0x01  // GC6 EC Sequenced
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_GC6_TYPE_IS                           0x02  // GC6 Island Seqeunced
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_GC6_TYPE_IS_SP                        0x03  // GC6 Island Sequenced + Split rail FB
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_LOCKED_CLOCKS_MODE                    5:4
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_LOCKED_CLOCKS_MODE_SUPPORTED          4:4
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_LOCKED_CLOCKS_MODE_SUPPORTED_DISABLED 0x00
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_LOCKED_CLOCKS_MODE_SUPPORTED_ENABLED  0x01
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_LOCKED_CLOCKS_MODE_ENABLED            5:5
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_LOCKED_CLOCKS_MODE_ENABLED_NO         0x00
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_LOCKED_CLOCKS_MODE_ENABLED_YES        0x01
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_WS_FEATURE_OVERRIDE                   6:6
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_WS_FEATURE_OVERRIDE_NO                0x00
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_WS_FEATURE_OVERRIDE_YES               0x01
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_REDUCE_MINING_PERF                    7:7
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_REDUCE_MINING_PERF_NO                 0x00
#define NV_BIT_DATA_INTERNAL_V2_BFLAG6_REDUCE_MINING_PERF_YES                0x01

#define BIT_FEATURES_MOBILE_BIOS         0x0010 // This is a Mobile BIOS (currently always set if panel code included)
// Once there was DFP and TV bits here.  But those were always set and Ian and Mark K. suggested that we
// remove the defines so that we can use them for something else later.  So, while these bits are available
// for Core5, they were never used.  So, I'm pulling them.  For core 6, those bits are not defined.
#define BIT_FEATURES_8X14_FONTS_INCLUDED 0x0080 // 8x14 Fonts are included
#define BIT_FEATURES_FONTS_COMPRESSED    0x0100 // Fonts are compressed


// Note book Business cycle information found in bNVBusinessCycle above.
#define BIT_DATA_INTERNAL_BUSINESS_CYCLE_NV11X                      11
#define BIT_DATA_INTERNAL_BUSINESS_CYCLE_NV12X                      12
#define BIT_DATA_INTERNAL_BUSINESS_CYCLE_NV13X                      13
#define BIT_DATA_INTERNAL_BUSINESS_CYCLE_NV14X                      14
#define BIT_DATA_INTERNAL_BUSINESS_CYCLE_NV14X_REFRESH              20
#define BIT_DATA_INTERNAL_BUSINESS_CYCLE_NV14X_LATE_REFRESH         21

//#define BIT_TOKEN_FALCON_DATA             0x70 // 'p' Falcon-related data and pointers
typedef struct
{
    bios_U032 FalconUcodeTablePtr;      // Pointer to Falcon Ucode Table
} BIT_DATA_FALCON_DATA_V2;

#define BIT_DATA_FALCON_DATA_V2_4_FMT       "1d"
#define BIT_DATA_FALCON_DATA_V2_SIZE_4      4

// Version 1.0 of Falcon Ucode Table Structure
typedef struct
{
    bios_U008 Version;                  // Falcon Ucode table version (0x01)
    bios_U008 HeaderSize;               // Size of Ucode Tbl Header in bytes(6)
    bios_U008 EntrySize;                // Size of Ucode Tbl Entry in Bytes(6)
    bios_U008 EntryCount;               // Number of table Entries
    bios_U008 DescVersion;              // Version of Falcon Ucode Descriptor
    bios_U008 DescSize;                 // Size of Falcon Ucode Descriptor
} FALCON_UCODE_TABLE_HDR_V1;

#define FALCON_UCODE_TABLE_HDR_V1_VERSION   1
#define FALCON_UCODE_TABLE_HDR_V1_SIZE_6    6
#define FALCON_UCODE_TABLE_HDR_V1_6_FMT     "6b"

// Version 1.0 of Falcon Ucode Table Entry
typedef struct
{
    bios_U008 ApplicationID;            // ID of application implemented by ucode image
    bios_U008 TargetID;                 // ID of Falcon Instance targeted by ucode image
    bios_U032 DescPtr;                  // Pointer to Falcon Ucode Descriptor
} FALCON_UCODE_TABLE_ENTRY_V1;

#define FALCON_UCODE_TABLE_ENTRY_V1_VERSION             1
#define FALCON_UCODE_TABLE_ENTRY_V1_SIZE_6              6
#define FALCON_UCODE_TABLE_ENTRY_V1_6_FMT               "2b1d"

#define NV_BIT_FALCON_UCODE_ENTRY_UCODEID_VAL                               5:0

#define FALCON_UCODE_ENTRY_APPID_NONE                   0x00
#define FALCON_UCODE_ENTRY_APPID_PRE_OS                 0x01
#define FALCON_UCODE_ENTRY_APPID_GC6_DEVINIT_ENGINE     0x02
#define FALCON_UCODE_ENTRY_APPID_GC6_DEVINIT_COMPACTION 0x03
#define FALCON_UCODE_ENTRY_APPID_PRIMARY_DEVINIT_ENGINE 0x04
#define FALCON_UCODE_ENTRY_APPID_FIRMWARE_SEC_LIC       0x05
#define FALCON_UCODE_ENTRY_APPID_DEVINIT_RESERVED       0x06
#define FALCON_UCODE_ENTRY_APPID_LS_UDE                 0x08
#define FALCON_UCODE_ENTRY_APPID_HULK                   0x09
#define FALCON_UCODE_ENTRY_APPID_DEVINIT_FMC            0x13
#define FALCON_UCODE_ENTRY_APPID_POSTLTSSM              0x14

// IDs for HS ucodes that only support debug-fused parts
#define FALCON_UCODE_ENTRY_APPID_GC6_DEVINIT_ENGINE_DBG         0x42
#define FALCON_UCODE_ENTRY_APPID_GC6_DEVINIT_COMPACTION_DBG     0x43
#define FALCON_UCODE_ENTRY_APPID_FWSEC_DBG                      0x45
#define FALCON_UCODE_ENTRY_APPID_HULK_DBG                       0x49

// IDs for HS ucodes that only support prod-fused parts
#define FALCON_UCODE_ENTRY_APPID_GC6_DEVINIT_ENGINE_PROD        0x82
#define FALCON_UCODE_ENTRY_APPID_GC6_DEVINIT_COMPACTION_PROD    0x83
#define FALCON_UCODE_ENTRY_APPID_FWSEC_PROD                     0x85
#define FALCON_UCODE_ENTRY_APPID_HULK_PROD                      0x89

#define NV_BIT_FALCON_UCODE_ENTRY_UCODEID_PRODMODE                          6:6
#define NV_BIT_FALCON_UCODE_ENTRY_UCODEID_PRODMODE_SUPPORTED                0
#define NV_BIT_FALCON_UCODE_ENTRY_UCODEID_PRODMODE_UNSUPPORTED              1
#define NV_BIT_FALCON_UCODE_ENTRY_UCODEID_DBGMODE                           7:7
#define NV_BIT_FALCON_UCODE_ENTRY_UCODEID_DBGMODE_SUPPORTED                 0
#define NV_BIT_FALCON_UCODE_ENTRY_UCODEID_DBGMODE_UNSUPPORTED               1

#define FALCON_UCODE_ENTRY_TARGETID_NONE                0x00
#define FALCON_UCODE_ENTRY_TARGETID_PMU                 0x01
#define FALCON_UCODE_ENTRY_TARGETID_DPU                 0x02
#define FALCON_UCODE_ENTRY_TARGETID_FECS                0x03
#define FALCON_UCODE_ENTRY_TARGETID_RESERVED            0x04

// Version 1.0 of Falcon Ucode Descriptor
// check https://wiki.nvidia.com/engwiki/index.php/VBIOS/Falcon_Ucode/Data_Structures/Falcon_Ucode_Descriptor/Spec_V1
// for description

#define NV_BIT_FALCON_UCODE_DESC_HEADER_VDESC_FLAGS_VERSION                0:0
#define NV_BIT_FALCON_UCODE_DESC_HEADER_VDESC_FLAGS_VERSION_UNAVAILABLE    0x00
#define NV_BIT_FALCON_UCODE_DESC_HEADER_VDESC_FLAGS_VERSION_AVAILABLE      0x01

#define NV_BIT_FALCON_UCODE_DESC_HEADER_VDESC_FLAGS_RESERVED               1:1
#define NV_BIT_FALCON_UCODE_DESC_HEADER_VDESC_FLAGS_ENCRYPTED              2:2
#define NV_BIT_FALCON_UCODE_DESC_HEADER_VDESC_RESERVED                     7:3

#define NV_BIT_FALCON_UCODE_DESC_HEADER_VDESC_VERSION                      15:8
#define NV_BIT_FALCON_UCODE_DESC_HEADER_VDESC_VERSION_V1                   0x01
#define NV_BIT_FALCON_UCODE_DESC_HEADER_VDESC_VERSION_V2                   0x02
#define NV_BIT_FALCON_UCODE_DESC_HEADER_VDESC_VERSION_V3                   0x03
#define NV_BIT_FALCON_UCODE_DESC_HEADER_VDESC_VERSION_V4                   0x04

#define NV_BIT_FALCON_UCODE_DESC_HEADER_VDESC_SIZE                         31:16
typedef struct
{
    bios_U032 vDesc;              // Composed of FLAGS/VERSION/SIZE
} FALCON_UCODE_DESC_HEADER;
#define FALCON_UCODE_DESC_HEADER_FORMAT                      "1d"

typedef struct
{
    union _VerInd
    {
        FALCON_UCODE_DESC_HEADER Hdr;   // Header struct
        bios_U032 StoredSize;           // Size of stored data (Please read the wiki to find why StoredSize is here)
    } HdrSzUn ;                         // Header and Size union
    bios_U032 UncompressedSize;         // Size of uncompressed ucode image
    bios_U032 VirtualEntry;             // Code Entry Point
    bios_U032 InterfaceOffset;          // DMEM address to App Interface Table
    bios_U032 IMEMPhysBase;             // Physical Addr at which to load IMEM segment
    bios_U032 IMEMLoadSize;             // Size of data to load into IMEM
    bios_U032 IMEMVirtBase;             // Virtual Address of IMEM segment to load
    bios_U032 IMEMSecBase;              // Virtual Address of secure IMEM segment
    bios_U032 IMEMSecSize;              // Size of secure IMEM segment
    bios_U032 DMEMOffset;               // Offset into store (uncompressed) image at
                                        // which DMEM starts
    bios_U032 DMEMPhysBase;             // Physical Address at which to load DMEM segment
    bios_U032 DMEMLoadSize;             // Size of data to load into DMEM
} FALCON_UCODE_DESC_V1;

// Version 2.0 of Falcon Ucode Descriptor
// check https://wiki.nvidia.com/engwiki/index.php/VBIOS/Data_Structures/Falcon_Ucode/Falcon_Ucode_Descriptor/Spec_V2
// for description

typedef struct
{
    FALCON_UCODE_DESC_HEADER Hdr;       // Header struct
    bios_U032 StoredSize;               // Size of stored data
    bios_U032 UncompressedSize;         // Size of uncompressed ucode image
    bios_U032 VirtualEntry;             // Code Entry Point
    bios_U032 InterfaceOffset;          // DMEM address to App Interface Table
    bios_U032 IMEMPhysBase;             // Physical Addr at which to load IMEM segment
    bios_U032 IMEMLoadSize;             // Size of data to load into IMEM
    bios_U032 IMEMVirtBase;             // Virtual Address of IMEM segment to load
    bios_U032 IMEMSecBase;              // Virtual Address of secure IMEM segment
    bios_U032 IMEMSecSize;              // Size of secure IMEM segment
    bios_U032 DMEMOffset;               // Offset into store (uncompressed) image at
                                        // which DMEM starts
    bios_U032 DMEMPhysBase;             // Physical Address at which to load DMEM segment
    bios_U032 DMEMLoadSize;             // Size of data to load into DMEM
    bios_U032 altIMEMLoadSize;          // Size of code to load into IMEM
    bios_U032 altDMEMLoadSize;          // Size of data to load into DMEM
} FALCON_UCODE_DESC_V2;

//
// Version 3.0 of Falcon Ucode Descriptor.
// https://wiki.nvidia.com/engwiki/index.php/VBIOS/Data_Structures/Falcon_Ucode/Falcon_Ucode_Descriptor/Spec_V3#Falcon_Ucode_Descriptor_Structure
// Above link has more deatils
//
#define BCRT30_RSA3K_SIG_SIZE 384
typedef struct {
    FALCON_UCODE_DESC_HEADER Hdr;        // Header struct
    bios_U032 StoredSize;                // Size of stored data
    bios_U032 PKCDataOffset;             // DMEM address for copying signature
    bios_U032 InterfaceOffset;           // DMEM address to App Interface Table
    bios_U032 IMEMPhysBase;              // Physical Addr at which to load IMEM segment
    bios_U032 IMEMLoadSize;              // Size of data to load into IMEM
    bios_U032 IMEMVirtBase;              // Virtual Address of IMEM segment to load
    bios_U032 DMEMPhysBase;              // Physical Address at which to load DMEM segment
    bios_U032 DMEMLoadSize;              // Size of data to load into DMEM
    bios_U016 EngineIdMask;              // Mask to be programmed to bootrom
    bios_U008 UcodeId;                   // Ucode Id that needs to be programmed bootrom
    bios_U008 SignatureCount;            // Numbers of signatures present after fixed fields
    bios_U016 SignatureVersions;         // Used for picking correct signature.
    bios_U016 Reserved;
} FALCON_UCODE_DESC_V3;

//
// Version 4.0 of Falcon Ucode Descriptor.
// https://confluence.nvidia.com/display/GFW/uCode+Descriptor+V4
// Above link has more details
//
typedef struct {
    FALCON_UCODE_DESC_HEADER Hdr;        // Header struct
    bios_U032 StoredSize;                // Size of stored data
    bios_U032 IMEMTargetOffset;          // Target offset for start of IMEM segment
    bios_U032 IMEMLoadSize;              // Size of data to load into IMEM
    bios_U032 DMEMTargetOffset;          // Target offset for start of DMEM segment
    bios_U032 DMEMLoadSize;              // Size of data to load into DMEM
    bios_U008 UcodeId;                   // Ucode Id that needs to be programmed bootrom
    bios_U008 UcodeVer;                  // Ucode Id that needs to be programmed bootrom
    bios_U016 PayloadDataEntryCount;     // The number of payload entries following this descriptor
    bios_U016 PayloadDataEntrySize;      // The size of each entry
} FALCON_UCODE_DESC_V4;

// Union of all descriptors
typedef union
{
    FALCON_UCODE_DESC_V1  v1;
    FALCON_UCODE_DESC_V2  v2;
    FALCON_UCODE_DESC_V3  v3;
    FALCON_UCODE_DESC_V4  v4;
} FALCON_UCODE_DESC_UNION;

#define FALCON_UCODE_DESC_V1_SIZE_48    48
#define FALCON_UCODE_DESC_V1_48_FMT     "12d"
#define FALCON_UCODE_DESC_V2_SIZE_60    60
#define FALCON_UCODE_DESC_V2_60_FMT     "15d"
#define FALCON_UCODE_DESC_V3_SIZE_44    44
#define FALCON_UCODE_DESC_V3_44_FMT     "9d1w2b2w"
#define FALCON_UCODE_DESC_V4_SIZE_30    30
#define FALCON_UCODE_DESC_V4_30_FMT     "6d2b2w"

//
// The Payload Data following the PostLTSSM ucode descriptor
// https://confluence.nvidia.com/display/GFW/Payload+Data
// 
typedef struct {
    bios_U008 dirtId;
    bios_U032 devinitTableROMOffset;
    bios_U032 devinitTableDMEMOffset;
    bios_U032 devinitTableSize;
    bios_U008 reserved[3];
    bios_U032 devinitTableMaxSize;
} POSTLTSSM_PAYLOAD_ENTRY_DEVINIT_TABLE_DATA;

//see /gfw/sw/main/bios/common/cert20/data_id_reference_table.h
#define POSTLTSSM_PAYLOAD_ENTRY_DEVINIT_TABLE_DATA_DIRTID 0x35

typedef struct {
    bios_U008 dirtId;
    bios_U032 devinitDMEMDataROMOffset;
    bios_U032 devinitDMEMDataDMEMOffset;
    bios_U032 devinitDMEMDataSize;
    bios_U008 reserved[3];
    bios_U032 devinitDMEMMaxDataSize;
} POSTLTSSM_PAYLOAD_ENTRY_DEVINIT_DMEM_DATA;

//TODO: This value has not yet been determined
//#define POSTLTSSM_PAYLOAD_ENTRY_DEVINIT_DMEM_DATA_DIRTID

#define POSTLTSSM_PAYLOAD_ENTRY_SIZE 20
#define POSTLTSSM_PAYLOAD_ENTRY_FMT  "1b3d3b1d"

//
// Version 1.0 of Falcon Ucode Application Interface Header
// https://wiki.nvidia.com/engwiki/index.php/VBIOS/Data_Structures/Falcon_Ucode/Application_Interface_Table/Spec_V1
//
typedef struct
{
    NvU8 version;                       // Header version
    NvU8 headerSize;                    // Header size
    NvU8 entrySize;                     // Application interface entry size
    NvU8 entryCount;                    // Number of entries
} FALCON_APPLICATION_INTERFACE_HEADER_V1, *PFALCON_APPLICATION_INTERFACE_HEADER_V1;

//
// Version 1.0 of Falcon Ucode Application Interface Entry
// https://wiki.nvidia.com/engwiki/index.php/VBIOS/Data_Structures/Falcon_Ucode/Application_Interface_Table/Spec_V1
//
#define FALCON_APPLICATION_INTERFACE_ENTRY_ID_NONE           (0x0)
#define FALCON_APPLICATION_INTERFACE_ENTRY_ID_DEVINIT_ENG    (0x1)
#define FALCON_APPLICATION_INTERFACE_ENTRY_ID_DEVINIT_COMP   (0x2)
#define FALCON_APPLICATION_INTERFACE_ENTRY_ID_DEVINIT_WAR    (0x3)
#define FALCON_APPLICATION_INTERFACE_ENTRY_ID_DMEMMAPPER     (0x4)
#define FALCON_APPLICATION_INTERFACE_ENTRY_ID_MULTI_FALCON   (0x5)
typedef struct
{
    NvU32 id;                           // Application interface entry ID
    NvU32 dmemOffset;                   // Application interface entry offset
} FALCON_APPLICATION_INTERFACE_ENTRY_V1, *PFALCON_APPLICATION_INTERFACE_ENTRY_V1;

//
// Version 1.0 of Falcon Ucode Application Interface Header
// https://wiki.nvidia.com/engwiki/index.php/VBIOS/Data_Structures/Falcon_Ucode/Multiple-Target_Interface/Spec_V1
//
#define FALCON_APPLICATION_MULTI_TGT_IFACE_TGT_ID_NONE          0
#define FALCON_APPLICATION_MULTI_TGT_IFACE_TGT_ID_PMU           1
#define FALCON_APPLICATION_MULTI_TGT_IFACE_TGT_ID_DPU           2
#define FALCON_APPLICATION_MULTI_TGT_IFACE_TGT_ID_FECS          3
#define FALCON_APPLICATION_MULTI_TGT_IFACE_TGT_ID_NVDEC         4
#define FALCON_APPLICATION_MULTI_TGT_IFACE_TGT_ID_SEC           5

#define FALCON_APPLICATION_MULTI_TGT_IFACE_LOAD_TYPE_ENTIRE     0
#define FALCON_APPLICATION_MULTI_TGT_IFACE_LOAD_TYPE_ALT        1
typedef struct MULTI_FALCON_INTERFACE
{
    NvU16   version;                       // Multi Falcon interface version
    NvU16   structSize;                    // Multi Falcon structure size
    NvU16   appVersion;                    // Appversion supported
    NvU16   appFeatures;                   // Features present
    NvU8    targetId;                      // Falcon where this UCODE will be executed
    NvU8    loadType;                      // Whether entire IMEM is loaded or only of size altImemSize is loaded
    NvU16   reserved10;
    NvU32   initStack;                     // Init stack pointer
} FALCON_APPLICATION_INTERFACE_MULTI_FALCON_V1, *PFALCON_APPLICATION_INTERFACE_MULTI_FALCON_V1;

// DEPRECATED by BIT_FALCON_DATA
//#define BIT_TOKEN_PMU_PTRS          0x70 // 'p' ; Pointers to PMU functions
typedef struct
{
    bios_U016 PMUFuncTablePtr;         // Pointer to PMU Func Table (16-bit deprecated)
    bios_U032 PMUFuncTable32Ptr;       // Pointer to PMU Func Table (32-bit)
    bios_U032 PMUIFRCodeImagePtr;      // Pointer to IFR code image in Kepler format
    bios_U032 PMUIFRCodeImageSize;     // Size of IFR code image in Kepler format
    bios_U008 PMUIFRCodeImageID;       // ID of IFR code image
    bios_U032 PMUIFRCodeImageInfoPtr;  // Pointer to info struct for IFR code image
    bios_U032 PMUIFRDataImagePtr;      // Pointer to IFR data image in VBIOS (PMU)
    bios_U032 PMUIFRDataImageSize;     // Size of IfrDataImage
    bios_U032 PMUDevinitDataStart_DMEM;// Pointer to DevinitData offset in DMEM (PMU)
    bios_U032 PMUDevinitDataStart_ROM; // Pointer to DevinitData offset in VBIOS
    bios_U032 PMUDevinitDataSize;
    bios_U032 PMUDevinitScriptStart_ROM; // Pointer to DevinitScript offset in VBIOS
    bios_U032 PMUDevinitScriptStart_DMEM;// Pointer to DevinitScript offset in DMEM (PMU)
    bios_U032 PMUDevinitScriptSize;
} BIT_DATA_PMU_PTRS_V1;

#define BIT_DATA_PMU_PTRS_V1_19_FMT    "1w3d1b1d"
#define BIT_DATA_PMU_PTRS_V1_SIZE_19   19
#define BIT_DATA_PMU_PTRS_V1_51_FMT    "1w3d1b9d"
#define BIT_DATA_PMU_PTRS_V1_SIZE_51   51

// Version 1.0 of PMUIFRCodeImageInfo struct.
typedef struct
{
    bios_U008 StructVersion;    // Structure version (1.0)
    bios_U016 StructSize;       // Structure size
    bios_U016 CodeImageVersion; // Version of code image
} PMU_IFR_CODE_IMAGE_INFO_10;

#define PMU_IFR_CODE_IMAGE_INFO_VERSION_10 0x10

#define PMU_IFR_CODE_IMAGE_INFO_HDR_FMT    "1b1w"

#define PMU_IFR_CODE_IMAGE_INFO_10_5_FMT   "1b2w"
#define PMU_IFR_CODE_IMAGE_INFO_10_SIZE_5  5

#define PMU_IFR_CODE_IMAGE_VERSION_00      0x00
#define PMU_IFR_CODE_IMAGE_VERSION_01      0x01


//#define BIT_TOKEN_MCP_SPECIFIC      0x6D // 'm' MCP specific data
struct BIT_DATA_MCP_SPECIFIC
{
    bios_U008 Entries;                   // number of entries in the table
    bios_U016 CPULatencyAltVidOn;        // CPU Latency with AltVid on
    bios_U016 CPULatencyAltVidOff;       // CPU Latency with AltVid off
};
#define BIT_DATA_MCP_SPECIFIC_FMT     "bww"
typedef struct BIT_DATA_MCP_SPECIFIC BIT_DATA_MCP_SPECIFIC;



#define NV_BIT_DATA_MXM_FLAGSTYPE_DCB_STATUS    3:0
#define NV_BIT_DATA_MXM_FLAGSTYPE_PACKAGE_TYPE  7:4


// #define BIT_TOKEN_MXM              0x78 // 'x' MXM Configuration Data
struct BIT_DATA_MXM
{
    bios_U008 ModuleSpecVersion;         // BCD version of the Thermal Electromechanical
                                         // Specification the module was designed

    bios_U008 ModuleFlags;               // MXM Form Factor
    bios_U008 ConfigFlags;               // Indicates whether DCB was modified with MXM  Data or not
                                         // Also indicates MXM GPU package type
    bios_U008 DpDriveStrengthScale;      // Used to modify the DP Drive Strengh for DP in MXM3.0 (Added in MXM3.0)
    bios_U016 MXMDigitalConnTablePtr;    // Pointer to table for mapping MXM Digital Connection no. into SOR/Sublinks config (Added in MXM3.0)
    bios_U016 MXMDDCAuxToCCBTablePtr;    // Pointer to table for mapping MXM DDC/Aux no. into CCB port no (Added in MXM3.0)
};

#define BIT_DATA_MXM_FMT                            "3b"
#define BIT_DATA_MXM3X_4_FMT                        "4b"
#define BIT_DATA_MXM3X_8_FMT                        "4b2w"
typedef struct BIT_DATA_MXM BIT_DATA_MXM;

#define BIT_DATA_MXM_VERSION_1X                     0x10
#define BIT_DATA_MXM_VERSION_2X                     0x20
#define BIT_DATA_MXM_VERSION_3X                     0x30
#define BIT_DATA_MXM_FORM_FACTOR_NON_MXM            0x00
#define BIT_DATA_MXM_FORM_FACTOR_TYPE_I             0x01
#define BIT_DATA_MXM_FORM_FACTOR_TYPE_II            0x02
#define BIT_DATA_MXM_FORM_FACTOR_TYPE_III           0x03
#define BIT_DATA_MXM_FORM_FACTOR_TYPE_IV            0x04

#define BIT_DATA_MXM_STRUCTURE_REQUIRED_MASK        0x01

#define BIT_DATA_MXM_SIZE                           0x03
#define BIT_DATA_MXM3X_4_SIZE                       0x04
#define BIT_DATA_MXM3X_8_SIZE                       0x08

//=========================================================
// SLI Info Table Header 1.x
//
// The SLI Info Table Header is pointed at by the SLIInfoTblPtr
// field in the BIOS Information Tokens (BIT) BIT_DISPLAY_PTRS structure.  The
// SLI Info Table starts with a header, followed immediately by an
// array of entries.
//
// https://wiki.nvidia.com/engwiki/index.php/VBIOS/Data_Structures/SLI_Info_Table
//
#define SLIINFO_HEADER_1X_VERSION  0x10

#define SLIINFO_HEADER_1X_SIZE_5_FMT        "5b"
#define SLIINFO_HEADER_1X_SIZE_5            5

#define     VBIOS_SLIINFO_TABLE_INDEX_MAX   (sizeof(struct _sliinfo)/sizeof(bios_U008))   //14
typedef struct
{
    bios_U008 Version;                  // Version
    bios_U008 HeaderSize;               // Size of header
    bios_U008 EntrySize;                // Size of each entry in bytes
    bios_U008 EntryCount;               // Number of delayData table entries.
    bios_U008 MaxPixelClock;            // Max pixel clock for the SLI bridge
} SLIINFO_HEADER_1X, *PSLIINFO_HEADER_1X;

// SLI Info Table Entry 1.x
//
#define SLIINFO_ENTRY_1X_SIZE_1_FMT         "1b"
#define SLIINFO_ENTRY_1X_SIZE_1             1

#define SLIINFO_ENTRY_1X_DATADLY_ENTRY_CNT    1
#define SLIINFO_ENTRY_1X_DATADLY_VALUE_CNT    1

typedef struct
{
    bios_U008 delayData;                // MIO delay data for the corrisponding pinset value..
} SLIINFO_ENTRY_1X;

#define NV_SLIINFO_ENTRY_1X_CLK_DLY         3:0
#define NV_SLIINFO_ENTRY_1X_DATA_DLY        7:4

//=========================================================
// SLI Info Table Header 1.2
//
// The SLI Info Table Header is pointed at by the SLIInfoTblPtr
// field in the BIOS Information Tokens (BIT) BIT_DISPLAY_PTRS structure.  The
// SLI Info Table starts with a header, followed immediately by an
// array of entries.
//
// https://wiki.nvidia.com/engwiki/index.php/VBIOS/Data_Structures/SLI_Info_Table
//
#define SLIINFO_HEADER_12_VERSION  0x12
#define SLIINFO_HEADER_12_SIZE_4_FMT        "4b"
#define SLIINFO_HEADER_12_SIZE_4            4


typedef struct
{
    bios_U008 Version;                  // Version
    bios_U008 HeaderSize;               // Size of header
    bios_U008 EntrySize;                // Size of each entry in bytes
    bios_U008 EntryCount;               // Number of delayData table entries.
} SLIINFO_HEADER_12, *PSLIINFO_HEADER_12;

// SLI Info Table Entry 1.2
//
#define SLIINFO_ENTRY_12_SIZE_18_FMT         "18b"
#define SLIINFO_ENTRY_12_SIZE_18             18

#define SLIINFO_ENTRY_12_DATADLY_ENTRY_CNT    4
#define SLIINFO_ENTRY_12_DATADLY_VALUE_CNT    4
typedef struct
{
    bios_U008 clkDly;                                           // MIO clock delay.
    bios_U008 dataDly0[SLIINFO_ENTRY_12_DATADLY_VALUE_CNT];     // PIOR Data DRO Data Delays0.
    bios_U008 dataDly1[SLIINFO_ENTRY_12_DATADLY_VALUE_CNT];     // PIOR Data DRO Data Delays1.
    bios_U008 dataDly2[SLIINFO_ENTRY_12_DATADLY_VALUE_CNT];     // PIOR Data DRO Data Delays2.
    bios_U008 dataDly3[SLIINFO_ENTRY_12_DATADLY_VALUE_CNT];     // PIOR Data DRO Data Delays3.
    bios_U008 maxPixelClock;                                    // max Pixel Clock.
} SLIINFO_ENTRY_12;

//=========================================================
#elif RMCFG_FEATURE_ENABLED(TEGRA_SOC_NVDISPLAY_MINIMAL)
#include "bitstubs.h"
#endif
#endif // _BIT_H_
