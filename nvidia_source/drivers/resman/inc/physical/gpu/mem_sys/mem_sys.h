/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 1993-2022 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#ifndef NVOC
#include "g_mem_sys_nvoc.h"
#endif

#ifndef MEM_SYS_H
#define MEM_SYS_H

#include "core/strict.h"

//
// Skip MemorySystem definitions if RM strict is disabling physical engine
// access (e.g.: to ensure GSP client/VGPU guest safe code)
//
#if RM_STRICT_CONFIG_EMIT_MEMORY_SYSTEM_DEFINITIONS == 1

#include "core/core.h"
#include "core/info_block.h"
#if RMCFG_FEATURE_ENABLED(PHYSICAL_RM)
#include "gpu/clk/clk_types.h"
#include "gpu/clk/clk1/head_vpll_info.h"
#endif // RMCFG_FEATURE_ENABLED(PHYSICAL_RM)
#include "diagnostics/nv_debug_dump.h"
#include "gpu/mem_mgr/heap.h"
#include "gpu/gpu.h"
#if RMCFG_CLASS_ENABLED(PHYSICAL_CHANNEL_GPFIFO)
#include "physical/gpu/fifo/channel.h"
#endif // RMCFG_CLASS_ENABLED(PHYSICAL_CHANNEL_GPFIFO)
#if RMCFG_MODULE_ENABLED(GRMGR)
#include "physical/gpu/gr/graphics_manager.h"
#endif // RMCFG_MODULE_ENABLED(GRMGR)
#include "physmemsuballoc.h"
#include "objpmuclient.h"
#include "kernel/gpu/intrable/intrable.h"
#include "kernel/gpu/intr/intr_service.h"
#include "gpu/mem_sys/mem_sys_imp.h"
#include "ctrl/ctrl0080/ctrl0080fb.h" // NV0080_CTRL_FB_GET_COMPBIT_STORE_INFO_PARAMS (from hal)
#include "ctrl/ctrl2080/ctrl2080fb.h" // NV2080_CTRL_FB_INFO_*
#include "ctrl/ctrl208f/ctrl208ffb.h" // NV208F_CTRL_FB_ERROR_TYPE (from hal)
#include "ctrl/ctrl208f/ctrl208ffbio.h" // NV208F_CTRL_FBIO_RUN_TRAINING_EXP_PARAMS (from hal)
#include "ctrl/ctrl5070/ctrl5070chnc.h" // NV5070_CTRL_FERMI_IS_MODE_POSSIBLE_* (from hal)
#include "ctrl/ctrl9096.h" // NV9096_CTRL_SET_ZBC_COLOR_CLEAR_VALUE_SIZE
#include "ctrl/ctrlc0e1.h" // NVC0E1_CTRL_FB_GET_ECC_COUNTS_PARAMS (from hal)
#include "ctrl/ctrlc3e0.h" // ECC_ERROR_PARAMS (from hal)
#include "ctrl/ctrl2080/ctrl2080thermal.h" // NV2080_CTRL_THERMAL_THERM_DEVICE_PROV__NUM_PROV_INVALID
#include "ctrl/ctrl2080/ctrl2080perf_cf.h"
#include "gpu/disp/disp_max.h"
#include "nvgputypes.h"
#include "swizzle_compbits.h"
#include "gpu/mem_sys/kern_mem_sys.h" // for shared cache op defns
#include "containers/map.h"

typedef struct OBJCHANNEL *POBJCHANNEL;
typedef struct KERNEL_MIG_GPU_INSTANCE KERNEL_MIG_GPU_INSTANCE;

#define NV_FB_ECC_SBE_LOC_PER_UNIQUE_COLUMN_THRESHOLD 3

MAKE_LIST(FbEccBankColAddressList, NvU32);
MAKE_MAP(EccBankColAddressMap, FbEccBankColAddressList);
MAKE_MAP(FBPAMap, NvU32); // Map of FBPA<->LTC

// typedefs needed by HAL prototypes in "g_fb_hal.h"
typedef struct _def_fb_iso_linebuffer   *PFB_ISO_LINEBUFFER;
typedef struct _def_nv_zbc_clear_value   NV_ZBC_CLEAR_VALUE;
typedef struct FBRAMSETTINGS             FBRAMSETTINGS, *PFBRAMSETTINGS;

//Event for various scenarios while configuring iso hub mempool resource
typedef enum fb_dynamic_mempool_event {
    IMP_NO_PSTATE_CHANGE = 0,
    IMP_PSTATE_CHANGE_START,
    IMP_PSTATE_CHANGE_END
}FB_DYNAMIC_MEMPOOL_EVENT;

typedef enum
{
    FB_ASR_EVENT_LOAD,
    FB_ASR_EVENT_UNLOAD,              // Disable ASR before unloading driver
    FB_ASR_EVENT_VIDEO_CAPTURE_BEGIN,
    FB_ASR_EVENT_VIDEO_CAPTURE_END,
    FB_ASR_EVENT_VBI_CAPTURE_BEGIN,
    FB_ASR_EVENT_VBI_CAPTURE_END,
    FB_ASR_EVENT_PERF_CHANGE_BEGIN,
    FB_ASR_EVENT_PERF_CHANGE_END,
    FB_ASR_EVENT_MCLK_CHANGE_BEGIN,   // Notifies that a Clock is being changed
    FB_ASR_EVENT_MCLK_CHANGE_END,     // Notifies that mclk change is done
    FB_ASR_EVENT_VBIOS_FR_UPDATE,     // Vbios friendly update after an SMI Event
    FB_ASR_EVENT_SUPERVISOR_1_START,
    FB_ASR_EVENT_SUPERVISOR_3_END,
    FB_ASR_EVENT_PRE_MODESET,
    FB_ASR_EVENT_POST_MODESET,
    FB_ASR_EVENT_MEM_POOL_CHANGE
} FB_ASR_EVENT;


typedef struct _def_fb_dram_properties          FBDRAMPROPERTIES, *PFBDRAMPROPERTIES;
typedef struct _def_fb_decode_info              FBDECODEINFO, *PFBDECODEINFO;
typedef struct _def_fb_linktrain_buffer_info    FBLTBUFFERINFO, *PFBLTBUFFERINFO;
typedef struct _def_rbc_decode_result           RBCDECODERESULT, *PRBCDECODERESULT;
typedef struct _def_vpr_desc                    VPR_DESC, *PVPR_DESC;

typedef enum
{
    ltPatternType_unsupported        = 0,
    ltPatternType_patternTable       = 1,    // matching PATTERN_TABLE_BASE_ENTRY_FLAGS_DATA_TYPE_*
    ltPatternType_patternTableIndex  = 2,    //      ''
    ltPatternType_16bit = 16,
    ltPatternType_48bit = 48,
} LTPATTERN_TYPE;

typedef enum
{
    gddr3LT_rd = 0,
    gddr3LT_wr = 1,
    gddr3LT_vref = 2,
    gddr3LT_vrefQ = 3,
    gddr3LT_addr = 4,
    sddr3LT_quse = 5,
    gddr5LT_dbird   = 6,
    gddr5LT_dbiwr   = 7,
    gddr5LT_edcrd   = 8,
    gddr5LT_edcwr   = 9,
    sddr3LT_hwWrTr  = 10,
    sddr3LT_hwQuseTr  = 11, // Used till VBIOS confirms reuse of sddr3LT_quse
    gddr5LT_addr    = 12,
    gddr3LT_supported = 15,     // Use for "skip" entries
} GDDR3LT_TYPE;

// FB ECC Error Types
typedef enum
{
    FB_ECC_ERROR_TYPE_SEC       = 0,
    FB_ECC_ERROR_TYPE_DED       = 1,
    FB_ECC_ERROR_TYPE_POISON    = 2,
    FB_ECC_ERROR_TYPE_TOTAL
} FB_ECC_ERROR_TYPE;

#define FB_KDA_BAR0_WINDOW_SIZE 1024*1024

typedef struct _def_fb_iso_linebuffer
{
    struct
    {
        NvU32 BaseLimit;
        NvU32 OverlayLimit;
    } Head[OBJ_MAX_HEADS];
} FB_ISO_LINEBUFFER;


struct _def_nv_zbc_clear_value
{
    struct {
        NvU32           colorFB[NV9096_CTRL_SET_ZBC_COLOR_CLEAR_VALUE_SIZE];
        NvU32           colorDS[NV9096_CTRL_SET_ZBC_COLOR_CLEAR_VALUE_SIZE];
        NvU32           depth;
        NvU32           stencil;
        NvU32           refCntColor;
        NvU32           refCntDepth;
    } value;
    NvU32               type;   // NV_ZBC_CLEAR_OBJECT_TYPE_COLOR
                                // NV_ZBC_CLEAR_OBJECT_TYPE_DEPTH
                                // NV_ZBC_CLEAR_OBJECT_TYPE_STENCIL
    NvU32               format; // FB formmat for COLOR/DEPTH
    NvBool              bSkipL2Table; // skip L2 table programming
                                      //  only used in verification platforms
};

/*!
 * Return collected information for an L2 Cache ECC event
 *
 */
typedef struct
{
    NvBool bHasCorrectedError;
    NvU32  correctedCount;
    NvBool bCorrectedCountOverflow;
    NvU64  sbeCount;

    NvBool bHasUncorrectedError;
    NvU32  uncorrectedCount;
    NvBool bUncorrectedCountOverflow;
    NvU64  dbeCount;

    // L2 Error subtypes
    NvBool bHasCorrectedDstgError;
    NvBool bHasCorrectedRstgError;
    NvBool bHasCorrectedTstgError;

    NvBool bHasUncorrectedDstgError;
    NvBool bHasUncorrectedRstgError;
    NvBool bHasUncorrectedTstgError;

    // L2 Poison - Ampere and Later.
    NvBool bHasUncorrectedPoisonError;

    NvU32  address;
} L2_CACHE_ECC_EVENT, *PL2_CACHE_ECC_EVENT;

/*!
 * Defines the extents of a single compr cache line in terms of compr tags it spans
 * Also tracks whether it is currently being used by any clients.
 */
typedef struct
{
    /*!
     * Is set when the first ctag allocation falls within this cache line.
     * Is unset when the last ctag allocation is freed.
     * It is the ctag client's resposibility to allocate and free.
     */
    NvBool bUsed;
    /*!
     * Multiple clients can use different ctags which fall within the same cache line.
     * This field tracks how many unique ctag allocations have landed in the same cache line.
     *
     * @ref bUsed will be set to NV_FALSE when refCount turns 0.
     * @ref bUsed will be set to NV_TRUE when refCount turns 1.
     */
    NvU32  refCount;
    /*!
     * Starting ctag that defines this compr cache line. This will not include
     * any straddling ctags.
     */
    NvU32  ctagBegin;
    /*!
     * Ending ctag that defines this compr cache line. This will not include
     * any straddling ctags.
     */
    NvU32  ctagEnd;
} COMP_CACHE_LINE;

// Memory tags for the various users of reserved FB memory.  Not all will be
// used on all GPUs or in all setups.
typedef enum
{
    RSVD_MEM_TAG_INVALID = 0,
    RSVD_MEM_TAG_RESERVED_INSTMEM_MGMT,
    RSVD_MEM_TAG_COMPACTION,
    RSVD_MEM_TAG_DISP,
    RSVD_MEM_TAG_RUNLIST,
    RSVD_MEM_TAG_DUMMY_RAMFC,
    RSVD_MEM_TAG_IMPL_SPECIFIC,
    RSVD_MEM_TAG_BAR_CTX,
    RSVD_MEM_TAG_NULL_RAMFC,
    RSVD_MEM_TAG_FBLA,
    RSVD_MEM_TAG_SCRATCH_DWORD,
} RSVD_MEM_TAG;


typedef enum
{
    trainingDelayDevice_Trimmer,
    trainingDelayDevice_DigDll,
    trainingDelayDevice_Interpolator,
    trainingDelayDevice_Unknown
} TRAININGDELAYDEVICE, *PTRAININGDELAYDEVICE;

typedef enum
{
    rcvrSel_legacySchmitt,
    rcvrSel_diffAmp, // same as legacy_rx
    rcvrSel_lssa,
    rcvrSel_hssa,
    rcvrSel_Unknown
}RCVRSELMODE, *PRCVRSELMODE;

typedef enum
{
    extendedQuse_off,
    extendedQuse_short,
    extendedQuse_normal,
    extendedQuse_long
} EXTENDED_QUSE_TYPE;
// Defining this for clarity
#define extendedQuse_on     extendedQuse_normal

typedef enum
{
    rxDfe_devinit = 0,
    rxDfe_enable,
    rxDfe_disable
} RX_DFE_TYPE;

// These are flags associated with the KDA buffer.
typedef struct
{
    NvU32           DBfbKDASharedMem;       // KDA buffer
    NvU32           DBfbKDASize;            // Size of KDA buffer reserved by VBIOS
    NvU32           DBfbKDAMaxSize;         // Maximum size of KDA, use for moving/copying (only populated in KDA ver >=15)
} _FB_KDA_FLAGS;

// These are flags associated with verif FBIO training.
typedef struct
{
    NvU32 maxModSlots;
    NvU32 numModSlots;
    NV208F_CTRL_FBIO_SETUP_TRAINING_EXP_SET_MOD_SLOT_PARAMS *pModSlots;
} _FB_FBIO_FLAGS;

//
// Registry overrides; These indicators say whether the registry
// has overridden a value. They are only read on power-up
//
typedef struct
{
    NvU32  L2MaxWaysSysmemOverride :1;
    NvU32  L2CacheBypassOverride :1;
    NvU32  IsROPL2FuseMaskOverridden : 1;
    NvU32  reserved : 29;
} _FB_REGISTRY_OVERRIDES;

// Control clock-switch-driven framebuffer link training
typedef enum
{
    initialLinkTrainingState_Unknown = 0,     // It has not yet been determined if link training applies
    initialLinkTrainingState_Disabled,        // Link training does not apply
    initialLinkTrainingState_PatternFound,    // Link training pattern found in vbios or internal table.  Chip reset should return to this state.
    initialLinkTrainingState_PatternLoaded,   // Pattern RAMs have been loaded.  Ready for initial SDDR3 link training.
    initialLinkTrainingState_InProcess,       // Initial training has been started.
    initialLinkTrainingState_Done             // Initial training has been completed.
} _FB_INITIAL_LINK_TRAINING_STATE;

// Source of the data to use with link training
typedef enum
{
    linkTrainingPatternSource_Unknown = 0,    // The source has not yet been determined
    linkTrainingPatternSource_VbiosV1_0,      // Use VBIOS version 1.0.  See https://wiki.nvidia.com/engwiki/index.php/Resman/PLLs/Memory_Training_Table_1.0_Specification
    linkTrainingPatternSource_Internal        // Generate pattern internally instead of using PFBLTBUFFERINFO::trainingBuffer
} _FB_LINK_TRAINING_PATTERN_SOURCE;

// SDDR3 WR training state
typedef enum
{
    writeTrainingState_Unknown = 0,     // It has not yet been determined if write training applies
    writeTrainingState_Disabled,        // Write training does not apply
    writeTrainingState_PatternFound,    // Write training pattern found in vbios or internal table. Chip reset should return to this state.
    writeTrainingState_PatternLoaded,   // Pattern RAMs have been loaded.  Ready for SDDR3 Write training.
} _FB_WRITE_TRAINING_STATE;

// Source of the data to use with WR training
typedef enum
{
    writeTrainingPatternSource_Unknown = 0,    // The source has not yet been determined
    writeTrainingPatternSource_VbiosV1_0,      // Use VBIOS version 1.0.  See https://wiki.nvidia.com/engwiki/index.php/Resman/PLLs/Memory_Training_Table_1.0_Specification
    writeTrainingPatternSource_Internal        // Generate pattern internally instead of using PFBLTBUFFERINFO::trainingBuffer
} _FB_WRITE_TRAINING_PATTERN_SOURCE;

// SDDR3 QUSE training state
typedef enum
{
    quseTrainingState_Unknown = 0,   // It has not yet been determined if quse training applies
    quseTrainingState_Disabled,      // Quse training does not apply - true for GDDR5
    quseTrainingState_PatternFound,  // Training pattern found in vbios or internal table. Chip reset should return to this state.
    quseTrainingState_PatternLoaded, // Pattern RAMs have been loaded.  Ready for initial SDDR3 Quse training
    quseTrainingState_PatternPrimed, // Priming of patterns have been done
} _FB_QUSE_TRAINING_STATE;

typedef enum
{
    addrTrainingState_Unknown = 0,
    addrTrainingState_Disabled,
    addrTrainingState_PatternFound,
    addrTrainingState_PatternLoaded,
} _FB_ADDR_TRAINING_STATE;

// Source of the data to use with QUSE training
typedef enum
{
    quseTrainingPatternSource_Unknown = 0,    // The source has not yet been determined
    quseTrainingPatternSource_VbiosV1_0,      // Use VBIOS version 1.0.  See https://wiki.nvidia.com/engwiki/index.php/Resman/PLLs/Memory_Training_Table_1.0_Specification
    quseTrainingPatternSource_Internal        // Generate pattern internally instead of using PFBLTBUFFERINFO::trainingBuffer
} _FB_QUSE_TRAINING_PATTERN_SOURCE;

//
// Flags
//
#define FB_GET_SURFACE_PITCH_NO_ADJUST          0x01
#define FB_GET_SURFACE_PITCH_ALLOW_BAD_PITCH    0x02

//
// FB HAL Regkey Overrides
//
#define NV_FB_HAL_OVERRIDE_BUS_WIDTH                    2:0
#define NV_FB_HAL_OVERRIDE_BUS_WIDTH_NONE        0x00000000
#define NV_FB_HAL_OVERRIDE_BUS_WIDTH_32          0x00000001
#define NV_FB_HAL_OVERRIDE_BUS_WIDTH_64          0x00000002
#define NV_FB_HAL_OVERRIDE_BUS_WIDTH_128         0x00000003

//
// MRS field definitions for each memory type.
//
// NV_PFB_MRS shadows the mode register in the DRAMs.  The fields are
// defined differently on different memories, so our hardware doc just
// gives generic fields.
//

// BUFFER_DDR1
#define NV_PFB_MRS_DDR1_BL            2:0    // Burst length
#define NV_PFB_MRS_DDR1_BT            3:3    // Burst type
#define NV_PFB_MRS_DDR1_CL            6:4    // CAS latency
#define NV_PFB_MRS_DDR1_DR            8:8    // DLL reset

// BUFFER_DDR2
#define NV_PFB_MRS_DDR2_BL            2:0    // Burst length
#define NV_PFB_MRS_DDR2_BT            3:3    // Burst type
#define NV_PFB_MRS_DDR2_CL            6:4    // CAS latency
#define NV_PFB_MRS_DDR2_DR            8:8    // DLL reset
#define NV_PFB_MRS_DDR2_WR           11:9    // Write recovery

// BUFFER_GDDR3_BGA144
#define NV_PFB_MRS_GDDR3_BGA144_BL    2:0    // Burst length
#define NV_PFB_MRS_GDDR3_BGA144_BT    3:3    // Burst type
#define NV_PFB_MRS_GDDR3_BGA144_CL    6:4    // CAS latency
#define NV_PFB_MRS_GDDR3_BGA144_DR    8:8    // DLL reset
#define NV_PFB_MRS_GDDR3_BGA144_WL   11:9    // Write latency

// BUFFER_GDDR3_BGA136
#define NV_PFB_MRS_GDDR3_BGA136_BL    1:0    // Burst length
#define NV_PFB_MRS_GDDR3_BGA136_CL2   2:2    // CAS latency > 12
#define NV_PFB_MRS_GDDR3_BGA136_BT    3:3    // Burst type
#define NV_PFB_MRS_GDDR3_BGA136_CL1   6:4    // CAS latency
#define NV_PFB_MRS_GDDR3_BGA136_TM    7:7    // Test mode
#define NV_PFB_MRS_GDDR3_BGA136_DR    8:8    // DLL reset
#define NV_PFB_MRS_GDDR3_BGA136_WL   11:9    // Write latency

// BUFFER_DDR3
#define NV_PFB_MRS_DDR3_BL            1:0    // Burst length
#define NV_PFB_MRS_DDR3_CL2           2:2    // CAS latency >= 12
#define NV_PFB_MRS_DDR3_BT            3:3    // Burst type
#define NV_PFB_MRS_DDR3_CL1           6:4    // CAS latency
#define NV_PFB_MRS_DDR3_DR            8:8    // DLL reset
#define NV_PFB_MRS_DDR3_WR           11:9    // Write recovery

#define NV_PFB_EMRS_DDR3_AL           4:3    // Additive Latency


// BUFFER_GDDR4
#define NV_PFB_MRS_GDDR4_WR           2:0    // Write recovery
#define NV_PFB_MRS_GDDR4_CL           6:3    // CAS latency
#define NV_PFB_MRS_GDDR4_DR           8:8    // DLL reset
#define NV_PFB_MRS_GDDR4_WL          11:9    // Write latency

// BUFFER_GDDR5
#define NV_PFB_MRS_GDDR5_WL           2:0    // Write latency
#define NV_PFB_MRS_GDDR5_CL           6:3    // CAS latency
#define NV_PFB_MRS_GDDR5_WR          11:8    // Write recovery

#define NV_PFB_MRS5_GDDR5_RAS        11:6    // RAS

#define NV_PFB_MRS6_SDDR4_VREFD_OFFSET  6:0  // VREFD Offset

// BUFFER_SDDR4
#define NV_PFB_MRS6_SDDR4_CCDL       12:10   // tCCD_L

#define NV_PFB_MR0_SDDR4_CAS_9             0x9
#define NV_PFB_MR0_SDDR4_CAS_10            0xA
#define NV_PFB_MR0_SDDR4_CAS_11            0xB
#define NV_PFB_MR0_SDDR4_CAS_12            0xC
#define NV_PFB_MR0_SDDR4_CAS_13            0xD
#define NV_PFB_MR0_SDDR4_CAS_14            0xE
#define NV_PFB_MR0_SDDR4_CAS_15            0xF
#define NV_PFB_MR0_SDDR4_CAS_16            0x10
#define NV_PFB_MR0_SDDR4_CAS_18            0x12
#define NV_PFB_MR0_SDDR4_CAS_20            0x14
#define NV_PFB_MR0_SDDR4_CAS_22            0x16
#define NV_PFB_MR0_SDDR4_CAS_24            0x18
#define NV_PFB_MR0_SDDR4_CAS_RESERVED      0x19

#define NV_PFB_EMRS2_SDDR4_CWL             5:3     // CAS Write Latency
#define NV_PFB_EMRS2_SDDR4_CWL_9           0x9
#define NV_PFB_EMRS2_SDDR4_CWL_10          0xA
#define NV_PFB_EMRS2_SDDR4_CWL_11          0xB
#define NV_PFB_EMRS2_SDDR4_CWL_12          0xC
#define NV_PFB_EMRS2_SDDR4_CWL_14          0xE
#define NV_PFB_EMRS2_SDDR4_CWL_16          0x10
#define NV_PFB_EMRS2_SDDR4_CWL_18          0x12
#define NV_PFB_EMRS2_SDDR4_CWL_RESERVED    0x13

#define FB_TUNABLE_STATE_VERSION_5x     0x1
#define FB_TUNABLE_STATE_VERSION_FERMI  0x2

//
// This is the maximum arbitration priority that any niso-hub client can have
//
#define FB_NISO_ARB0_PRIO_MAX   3

//-----------------------------------------------------------------------------

#define MAX_FB_RAM_SETTINGS                         16   // Maximum different MCLK settings from bios

#define NV_FBRAMSETTING_FLAGS_DLL                    0:0
#define NV_FBRAMSETTING_FLAGS_DLL_ON                 1
#define NV_FBRAMSETTING_FLAGS_DLL_OFF                0

#define NV_FBRAMSETTING_FLAGS_VTTGEN                 1:1
#define NV_FBRAMSETTING_FLAGS_VTTGEN_ENABLE          1
#define NV_FBRAMSETTING_FLAGS_VTTGEN_DISABLE         0

#define NV_FBRAMSETTING_FLAGS_VREF                   2:2
#define NV_FBRAMSETTING_FLAGS_VREF_DISABLE           0
#define NV_FBRAMSETTING_FLAGS_VREF_ENABLE            1

#define NV_FBRAMSETTING_FLAGS_READ_DLCELL            3:3
#define NV_FBRAMSETTING_FLAGS_READ_DLCELL_OFF        0
#define NV_FBRAMSETTING_FLAGS_READ_DLCELL_ON         1

#define NV_FBRAMSETTING_FLAGS_WRITE_DLCELL           4:4
#define NV_FBRAMSETTING_FLAGS_WRITE_DLCELL_OFF       0
#define NV_FBRAMSETTING_FLAGS_WRITE_DLCELL_ON        1

#define NV_FBRAMSETTING_FLAGS_GPU_TERM               5:5
#define NV_FBRAMSETTING_FLAGS_GPU_TERM_OFF           0
#define NV_FBRAMSETTING_FLAGS_GPU_TERM_ON            1

#define NV_FBRAMSETTING_FLAGS_FBVTT_RAM_TERM         6:6
#define NV_FBRAMSETTING_FLAGS_FBVTT_RAM_TERM_FBVDDQ  0
#define NV_FBRAMSETTING_FLAGS_FBVTT_RAM_TERM_FBVTT   1

#define NV_FBRAMSETTING_FLAGS_RON                    7:7
#define NV_FBRAMSETTING_FLAGS_RON_OFF                0
#define NV_FBRAMSETTING_FLAGS_RON_ON                 1

#define NV_FBRAMSETTING_FLAGS_AUTO_ATR               8:8
#define NV_FBRAMSETTING_FLAGS_AUTO_ATR_OFF           0
#define NV_FBRAMSETTING_FLAGS_AUTO_ATR_ON            1

#define NV_FBRAMSETTING_FLAGS_ODT_DDR2               9:9
#define NV_FBRAMSETTING_FLAGS_ODT_DDR2_OFF           0
#define NV_FBRAMSETTING_FLAGS_ODT_DDR2_ON            1

// Legacy drive strength.
#define NV_FBRAMSETTING_FLAGS_DRVSTR                 10:10
#define NV_FBRAMSETTING_FLAGS_DRVSTR_LOW             0
#define NV_FBRAMSETTING_FLAGS_DRVSTR_HIGH            1

// Legacy RAM termination.
#define NV_FBRAMSETTING_FLAGS_RAM_TERM               11:11
#define NV_FBRAMSETTING_FLAGS_RAM_TERM_OFF           0
#define NV_FBRAMSETTING_FLAGS_RAM_TERM_ON            1

// Data VREF source
#define NV_FBRAMSETTING_FLAGS_DATA_VREF              12:12
#define NV_FBRAMSETTING_FLAGS_DATA_VREF_MEM_CLK_TABLE    0  // Use MemoryClockTableStrapEntry.DataVREF
#define NV_FBRAMSETTING_FLAGS_DATA_VREF_DEVINIT          1  // Parse the devinit opcodes pointed

// Workaround to override brick settings at low temperature
#define NV_FBRAMSETTING_FLAGS_BRICK_WAR              13:13
#define NV_FBRAMSETTING_FLAGS_BRICK_WAR_DISABLE      0
#define NV_FBRAMSETTING_FLAGS_BRICK_WAR_ENABLE       1

// Flag for early address / command
#define NV_FBRAMSETTING_FLAGS_EARLY_ADDR_CMD         14:14
#define NV_FBRAMSETTING_FLAGS_EARLY_ADDR_CMD_OFF     0
#define NV_FBRAMSETTING_FLAGS_EARLY_ADDR_CMD_ON      1

// Flag for training register
#define NV_FBRAMSETTING_FLAGS_TRAINING_REG           15:15
#define NV_FBRAMSETTING_FLAGS_TRAINING_REG_OFF       0
#define NV_FBRAMSETTING_FLAGS_TRAINING_REG_ON        1

// LOW_FREQ_MODE flag
#define NV_FBRAMSETTING_FLAGS_LOW_FREQ_MODE          16:16
#define NV_FBRAMSETTING_FLAGS_LOW_FREQ_MODE_OFF      0
#define NV_FBRAMSETTING_FLAGS_LOW_FREQ_MODE_ON       1

// Flag for FBVDD/Q voltage
#define NV_FBRAMSETTING_FLAGS_FBVDDQ                 17:17
#define NV_FBRAMSETTING_FLAGS_FBVDDQ_LOW             0
#define NV_FBRAMSETTING_FLAGS_FBVDDQ_HIGH            1

// Flag for Hynix Enable DLL off flag
#define NV_FBRAMSETTING_FLAGS_HYNIX_100MHZ           18:18
#define NV_FBRAMSETTING_FLAGS_HYNIX_100MHZ_OFF       0
#define NV_FBRAMSETTING_FLAGS_HYNIX_100MHZ_ON        1

// Flag for enable before script
#define NV_FBRAMSETTING_FLAGS_BEFORE_SCRIPT          19:19
#define NV_FBRAMSETTING_FLAGS_BEFORE_SCRIPT_OFF      0
#define NV_FBRAMSETTING_FLAGS_BEFORE_SCRIPT_ON       1

// Flag for enable after script
#define NV_FBRAMSETTING_FLAGS_AFTER_SCRIPT           20:20
#define NV_FBRAMSETTING_FLAGS_AFTER_SCRIPT_OFF       0
#define NV_FBRAMSETTING_FLAGS_AFTER_SCRIPT_ON        1

// Flag for DRAM active powerdown.
#define NV_FBRAMSETTING_FLAGS_ACPD                   21:21
#define NV_FBRAMSETTING_FLAGS_ACPD_OFF               0
#define NV_FBRAMSETTING_FLAGS_ACPD_ON                1

// Flag for strong pullup (E_PU40)
#define NV_FBRAMSETTING_FLAGS_STRONG_PULLUP          22:22
#define NV_FBRAMSETTING_FLAGS_STRONG_PULLUP_OFF      0
#define NV_FBRAMSETTING_FLAGS_STRONG_PULLUP_ON       1

// Flag for MRS test sequence on 32Mx16 Hynix DDR2.
#define NV_FBRAMSETTING_FLAGS_HYNIX_MRS_SEQ          23:23
#define NV_FBRAMSETTING_FLAGS_HYNIX_MRS_SEQ_OFF      0
#define NV_FBRAMSETTING_FLAGS_HYNIX_MRS_SEQ_ON       1


#define NV_FBRAMSETTING_FLAGS_DELAY_COMPENSATION            24:24
#define NV_FBRAMSETTING_FLAGS_DELAY_COMPENSATION_DISABLE    0
#define NV_FBRAMSETTING_FLAGS_DELAY_COMPENSATION_ENABLE     1

#define NV_FBRAMSETTING_FLAGS_BRICK                  25:25
#define NV_FBRAMSETTING_FLAGS_BRICK_ENABLE           1
#define NV_FBRAMSETTING_FLAGS_BRICK_DISABLE          0

//
// GDDR5: FBVREF Voltage (Bug 577063)
// For GDDR5 memories, this specifies the state of the "FBVREF Select" GPIO,
// which controls VREFC and External VREFD.  For non-GDDR5 memories, this flag
// is ignored and the "FBVREF Select" GPIO is set based on ODT.
//
#define NV_FBRAMSETTING_FLAGS_FBVREF_VOLT            26:26
#define NV_FBRAMSETTING_FLAGS_FBVREF_VOLT_HIGH       0
#define NV_FBRAMSETTING_FLAGS_FBVREF_VOLT_LOW        1

//
// GDDR5: Memory VREFD (Bug 577063)
// For GDDR5 memories, this specifies the programming of MRS7[7:7] (Half VREFD).
// For non-GDDR5 memories, this flag is ignored.
//
#define NV_FBRAMSETTING_FLAGS_VDDQ                   27:27
#define NV_FBRAMSETTING_FLAGS_VDDQ_70                0
#define NV_FBRAMSETTING_FLAGS_VDDQ_50                1

// FB Gearshift
#define NV_FBRAMSETTING_FLAGS_FB_GEARSHIFT           28:28
#define NV_FBRAMSETTING_FLAGS_FB_GEARSHIFT_OFF       0
#define NV_FBRAMSETTING_FLAGS_FB_GEARSHIFT_ON        1

// Samsung EVC Mode
#define NV_FBRAMSETTING_FLAGS_SAMSUNG_EVC_MODE       29:29
#define NV_FBRAMSETTING_FLAGS_SAMSUNG_EVC_MODE_OFF   0
#define NV_FBRAMSETTING_FLAGS_SAMSUNG_EVC_MODE_ON    1

// ASR enable
#define NV_FBRAMSETTING_FLAGS_ASR                    30:30
#define NV_FBRAMSETTING_FLAGS_ASR_DISABLE            0
#define NV_FBRAMSETTING_FLAGS_ASR_ENABLE             1

// ALIGN_MODE (Phase Detection or Pin alignment)
#define NV_FBRAMSETTING_FLAGS_ALIGN_MODE             31:31
#define NV_FBRAMSETTING_FLAGS_ALIGN_MODE_PHASE       0
#define NV_FBRAMSETTING_FLAGS_ALIGN_MODE_PIN         1

// Flag for read bank hit
#define NV_FBRAMSETTING_FLAGS2_READ_BANK_HIT         0:0
#define NV_FBRAMSETTING_FLAGS2_READ_BANK_HIT_DISABLE 0
#define NV_FBRAMSETTING_FLAGS2_READ_BANK_HIT_ENABLE  1

// Flag for write bank hit
#define NV_FBRAMSETTING_FLAGS2_WRITE_BANK_HIT        1:1
#define NV_FBRAMSETTING_FLAGS2_WRITE_BANK_HIT_DISABLE 0
#define NV_FBRAMSETTING_FLAGS2_WRITE_BANK_HIT_ENABLE  1

// Flag to stop write sorting on clean
#define NV_FBRAMSETTING_FLAGS2_EVICT_ON_CLEAN        2:2
#define NV_FBRAMSETTING_FLAGS2_EVICT_ON_CLEAN_DISABLE 0
#define NV_FBRAMSETTING_FLAGS2_EVICT_ON_CLEAN_ENABLE  1

// Flag to complete write snapshot before turning on reads
#define NV_FBRAMSETTING_FLAGS2_COMPLETE_SNAP_WR      3:3
#define NV_FBRAMSETTING_FLAGS2_COMPLETE_SNAP_WR_DISABLE 0
#define NV_FBRAMSETTING_FLAGS2_COMPLETE_SNAP_WR_ENABLE  1

// Flag for ISO to get priority over refresh cycles
#define NV_FBRAMSETTING_FLAGS2_VC1_BLOCKS_SPSM       4:4
#define NV_FBRAMSETTING_FLAGS2_VC1_BLOCKS_SPSM_DISABLE 0
#define NV_FBRAMSETTING_FLAGS2_VC1_BLOCKS_SPSM_ENABLE  1

#define NV_FBRAMSETTING_FLAGS2_READ_DELAY            5:5   // GDDR5 - Use Read DQS Delay (Bug 4645144)
#define NV_FBRAMSETTING_FLAGS2_READ_DELAY_NO           0   // Leave this at the devinit value
#define NV_FBRAMSETTING_FLAGS2_READ_DELAY_TABLE        1   // Use ReadDqsDelay value from Memory Clock Table Strap Entry

#define NV_FBRAMSETTING_FLAGS2_WRITE_DELAY           6:6   // GDDR5 - Use Write Data Delay (Bug 4645144)
#define NV_FBRAMSETTING_FLAGS2_WRITE_DELAY_TRAIN       0   // Use CMOS write training
#define NV_FBRAMSETTING_FLAGS2_WRITE_DELAY_TABLE       1   // Use WriteDataDelay value from Memory Clock Table Strap Entry

#define NV_FBRAMSETTING_FLAGS2_QUSE_TRAINING         7:7   // SDDR3/SDDR4 - Do QUSE training during MCLK switch
#define NV_FBRAMSETTING_FLAGS2_QUSE_TRAINING_DISABLE   0   // QUSE training disabled
#define NV_FBRAMSETTING_FLAGS2_QUSE_TRAINING_ENABLE    1   // QUSE training enabled

#define NV_FBRAMSETTING_FLAGS2_WR_TRAINING_CTRL      8:8   // SDDR3 - Select WRITE training control
#define NV_FBRAMSETTING_FLAGS2_WR_TRAINING_CTRL_TRIMMER 0  // WRITE training using trimmer
#define NV_FBRAMSETTING_FLAGS2_WR_TRAINING_CTRL_DLL     1  // WRITE training using DLL

#define NV_FBRAMSETTING_FLAGS2_EXTENDED_QUSE         9:9   // Extended Quse
#define NV_FBRAMSETTING_FLAGS2_EXTENDED_QUSE_DISABLE   0   // Enable Extended QUSE for this freq range
#define NV_FBRAMSETTING_FLAGS2_EXTENDED_QUSE_ENABLE    1   // Disable Extended Quse for this freq range

#define NV_FBRAMSETTING_FLAGS2_ANALOG_DLL_IB       10:10   // Is analog dll used for inbound
#define NV_FBRAMSETTING_FLAGS2_ANALOG_DLL_IB_DISABLE   0
#define NV_FBRAMSETTING_FLAGS2_ANALOG_DLL_IB_ENABLE    1

#define NV_FBRAMSETTING_FLAGS2_DIGITAL_DLL_IBOB          11:11   // Is digital dll used for IB/OB
#define NV_FBRAMSETTING_FLAGS2_DIGITAL_DLL_IBOB_DISABLE      0
#define NV_FBRAMSETTING_FLAGS2_DIGITAL_DLL_IBOB_ENABLE       1

#define NV_FBRAMSETTING_FLAGS2_MSCG                12:12
#define NV_FBRAMSETTING_FLAGS2_MSCG_DISABLE            0
#define NV_FBRAMSETTING_FLAGS2_MSCG_ENABLE             1

#define NV_FBRAMSETTING_FLAGS2_PERIODIC_TRAINING         13:13
#define NV_FBRAMSETTING_FLAGS2_PERIODIC_TRAINING_DISABLE     0
#define NV_FBRAMSETTING_FLAGS2_PERIODIC_TRAINING_ENABLE      1

#define NV_FBRAMSETTING_FLAGS2_ANALOG_DLL_OB             14:14
#define NV_FBRAMSETTING_FLAGS2_ANALOG_DLL_OB_DISABLE         0
#define NV_FBRAMSETTING_FLAGS2_ANALOG_DLL_OB_ENABLE          1

#define NV_FBRAMSETTING_FLAGS2_DIGDLL_CALIB              15:15
#define NV_FBRAMSETTING_FLAGS2_DIGDLL_CALIB_ENABLE           1
#define NV_FBRAMSETTING_FLAGS2_DIGDLL_CALIB_DISABLE          0

#define NV_FBRAMSETTING_FLAGS2_WR_TRAINING               16:16
#define NV_FBRAMSETTING_FLAGS2_WR_TRAINING_DISABLE           0
#define NV_FBRAMSETTING_FLAGS2_WR_TRAINING_ENABLE            1

#define NV_FBRAMSETTING_FLAGS2_ADR_TRAINING              17:17
#define NV_FBRAMSETTING_FLAGS2_ADR_TRAINING_DISABLE          0
#define NV_FBRAMSETTING_FLAGS2_ADR_TRAINING_ENABLE           1

#define NV_FBRAMSETTING_FLAGS2_GPU_DQS_TERM              18:18
#define NV_FBRAMSETTING_FLAGS2_GPU_DQS_TERM_OFF              0
#define NV_FBRAMSETTING_FLAGS2_GPU_DQS_TERM_ON               1

#define NV_FBRAMSETTING_FLAGS2_READ_LATENCY_OFFSET       19:19
#define NV_FBRAMSETTING_FLAGS2_READ_LATENCY_OFFSET_NO        0 // Leave this at the devinit value
#define NV_FBRAMSETTING_FLAGS2_READ_LATENCY_OFFSET_TABLE     1 // Use ReadLatencyOffset value from Memory Clock Table Strap Entry

#define NV_FBRAMSETTING_FLAGS2_WRITE_LATENCY_OFFSET      20:20
#define NV_FBRAMSETTING_FLAGS2_WRITE_LATENCY_OFFSET_NO       0 // Leave this at the devinit value
#define NV_FBRAMSETTING_FLAGS2_WRITE_LATENCY_OFFSET_TABLE    1 // Use WriteLatencyOffset value from Memory Clock Table Strap Entry

#define NV_FBRAMSETTING_FLAGS2_VREF_TRAINING             21:21
#define NV_FBRAMSETTING_FLAGS2_VREF_TRAINING_DISABLE         0
#define NV_FBRAMSETTING_FLAGS2_VREF_TRAINING_ENABLE          1

#define NV_FBRAMSETTING_FLAGS2_SDM                       22:22
#define NV_FBRAMSETTING_FLAGS2_SDM_DISABLE                   0
#define NV_FBRAMSETTING_FLAGS2_SDM_ENABLE                    1

#define NV_FBRAMSETTING_FLAGS2_SSC                       23:23
#define NV_FBRAMSETTING_FLAGS2_SSC_DISABLE                   0
#define NV_FBRAMSETTING_FLAGS2_SSC_ENABLE                    1

#define NV_FBRAMSETTING_FLAGS2_BG_8                      24:24
#define NV_FBRAMSETTING_FLAGS2_BG_8_DISABLE                  0
#define NV_FBRAMSETTING_FLAGS2_BG_8_ENABLE                   1

#define NV_FBRAMSETTING_FLAGS2_DLCELL_TRAINING           25:25
#define NV_FBRAMSETTING_FLAGS2_DLCELL_TRAINING_DISABLE       0
#define NV_FBRAMSETTING_FLAGS2_DLCELL_TRAINING_ENABLE        1

#define NV_FBRAMSETTING_FLAGS2_DIFF_DQS                  26:26
#define NV_FBRAMSETTING_FLAGS2_DIFF_DQS_DISABLE              0
#define NV_FBRAMSETTING_FLAGS2_DIFF_DQS_ENABLE               1

#define NV_FBRAMSETTING_FLAGS2_GDDR5_MRS7_VDD_HIGH       27:27
#define NV_FBRAMSETTING_FLAGS2_GDDR5_MRS7_VDD_HIGH_DISABLE   0
#define NV_FBRAMSETTING_FLAGS2_GDDR5_MRS7_VDD_HIGH_ENABLE    1

//
// GDDR5/GDDR5X - Determines the drive mode(VML/CML) of the command clock for
//command and address bus(CK) (Bug 200133217)
//
#define NV_FBRAMSETTING_FLAGS2_CK_DRV_MODE               28:28
#define NV_FBRAMSETTING_FLAGS2_CK_DRV_MODE_VML               0
#define NV_FBRAMSETTING_FLAGS2_CK_DRV_MODE_CML               1

//
// GDDR5/GDDR5X - Determines the drive mode(VML/CML) of the command clock for
// data bus(WCK) (Bug 200133217)
//
#define NV_FBRAMSETTING_FLAGS2_WCK_DRV_MODE              29:29
#define NV_FBRAMSETTING_FLAGS2_WCK_DRV_MODE_VML              0
#define NV_FBRAMSETTING_FLAGS2_WCK_DRV_MODE_CML              1

// GDDR5/GDDR5X - Determines if WCK termination should be enabled/disabled (Bug 200133217)
#define NV_FBRAMSETTING_FLAGS2_WCK_TERMINATION           30:30
#define NV_FBRAMSETTING_FLAGS2_WCK_TERMINATION_DISABLE       0
#define NV_FBRAMSETTING_FLAGS2_WCK_TERMINATION_ENABLE        1

#define NV_FBRAMSETTING_FLAGS2_G5X_COMMAND_MODE          31:31
#define NV_FBRAMSETTING_FLAGS2_G5X_COMMAND_MODE_G5           0
#define NV_FBRAMSETTING_FLAGS2_G5X_COMMAND_MODE_G5X          1

//
// GDDR5X: QDR Speed (Bug 1724458)
// For GDDR5X memories, this specifies the programming of MRS8[5:5]
// For non-GDDR5 memories, this flag is ignored.
//
#define NV_FBRAMSETTING_FLAGS3_GDDR5X_QDR_SPEED            0:0
#define NV_FBRAMSETTING_FLAGS3_GDDR5X_QDR_SPEED_LOW          0  // DRAMCLK < 4500 MHz, data rate upto 9 Gbps
#define NV_FBRAMSETTING_FLAGS3_GDDR5X_QDR_SPEED_HIGH         1  // DRAMCLK >= 4500 MHZ, data rate above 9 Gbps

//
// GDDR5X: Internal Vrefc (Bug 1734728)
// For GDDR5X memories, this specifies the programming of MRS7_ADR_GDDR5_TEMP_SENSE
// For non-GDDR5 memories, this flag is ignored.
//
#define NV_FBRAMSETTING_FLAGS3_GDDR5X_INTERNAL_VREFC       1:1
#define NV_FBRAMSETTING_FLAGS3_GDDR5X_INTERNAL_VREFC_70      0  // 70% Vrefc
#define NV_FBRAMSETTING_FLAGS3_GDDR5X_INTERNAL_VREFC_50      1  // 50% Vrefc

//
// SDDR4: Periodic DDLLCAL (Bug 200240518)
// For SDDR4 memories, this specifies the programming of DLLCAL_CTRL1
// Ignored for rest
//
#define NV_FBRAMSETTING_FLAGS3_PERIODIC_DIGDLL_CALIB                2:2
#define NV_FBRAMSETTING_FLAGS3_PERIODIC_DIGDLL_CALIB_ENABLE           1
#define NV_FBRAMSETTING_FLAGS3_PERIODIC_DIGDLL_CALIB_DISABLE          0


//
// GDDR5X: MRS14 Micron Voltage offset (Bug 200266342)
// For GDDR5X Micron these fields specify programming of NV_PFB_FBPA_GENERIC_MRS14
// Ignored for rest.
//
#define NV_FBRAMSETTING_MRS14_GDDR5X_MEM_INT_VOLT_OFFSET            5:0
#define NV_FBRAMSETTING_MRS14_GDDR5X_REG_SELECT                     6:6

//
// These flags have only one instance.  They are not per perf level.
//

// Flags for timing change.
#define NV_FBRAMSETTING_CHANGE_DLL              NVBIT64(0)
#define NV_FBRAMSETTING_CHANGE_VTTGEN           NVBIT64(1)
#define NV_FBRAMSETTING_CHANGE_VREF             NVBIT64(2)
#define NV_FBRAMSETTING_CHANGE_READ_DLCELL      NVBIT64(3)
#define NV_FBRAMSETTING_CHANGE_WRITE_DLCELL     NVBIT64(4)
#define NV_FBRAMSETTING_CHANGE_GPU_TERM         NVBIT64(5)
#define NV_FBRAMSETTING_CHANGE_FBVTT_RAM_TERM   NVBIT64(6)
#define NV_FBRAMSETTING_CHANGE_RON              NVBIT64(7)
#define NV_FBRAMSETTING_CHANGE_AUTO_ATR         NVBIT64(8)
#define NV_FBRAMSETTING_CHANGE_ODT_DDR2         NVBIT64(9)
#define NV_FBRAMSETTING_CHANGE_DRVSTR           NVBIT64(10)
#define NV_FBRAMSETTING_CHANGE_CAS_WR_CDLR      NVBIT64(11)
#define NV_FBRAMSETTING_CHANGE_RC_RFC_RAS_RP    NVBIT64(12)
#define NV_FBRAMSETTING_CHANGE_RCD_RRD          NVBIT64(13)
#define NV_FBRAMSETTING_CHANGE_RCD_PDEX         NVBIT64(14)
#define NV_FBRAMSETTING_CHANGE_RAM_TERM         NVBIT64(15)
#define NV_FBRAMSETTING_CHANGE_ADDR_TERM        NVBIT64(16)       // Addr term (GT21x+) or Hynix term (pre-GT21x)
#define NV_FBRAMSETTING_CHANGE_POWERDOWN_TIMING NVBIT64(17)
#define NV_FBRAMSETTING_CHANGE_EARLY_ADDR_CMD   NVBIT64(18)
#define NV_FBRAMSETTING_CHANGE_TRAINING_REG     NVBIT64(19)
#define NV_FBRAMSETTING_CHANGE_VDDP_MODE        NVBIT64(20)
#define NV_FBRAMSETTING_CHANGE_FBVDDQ           NVBIT64(21)
#define NV_FBRAMSETTING_CHANGE_VCLAMP_VAUXP     NVBIT64(22)
#define NV_FBRAMSETTING_CHANGE_ACPD             NVBIT64(23)
#define NV_FBRAMSETTING_CHANGE_STRONG_PULLUP    NVBIT64(24)
#define NV_FBRAMSETTING_CHANGE_R2P              NVBIT64(25)
#define NV_FBRAMSETTING_CHANGE_BRICK            NVBIT64(26)
#define NV_FBRAMSETTING_CHANGE_TOL              NVBIT64(27)       // Time ordered list parameters for GT200.
#define NV_FBRAMSETTING_CHANGE_CWL              NVBIT64(28)
#define NV_FBRAMSETTING_CHANGE_FAW              NVBIT64(29)
#define NV_FBRAMSETTING_CHANGE_QUSE_DLY         NVBIT64(30)
#define NV_FBRAMSETTING_CHANGE_FB_GEARSHIFT     NVBIT64(31)
#define NV_FBRAMSETTING_CHANGE_SAMSUNG_EVC_MODE NVBIT64(32)
#define NV_FBRAMSETTING_CHANGE_CKE              NVBIT64(33)
#define NV_FBRAMSETTING_CHANGE_TRAINING_QUSEPAD NVBIT64(34)
#define NV_FBRAMSETTING_CHANGE_ALIGN_MODE       NVBIT64(35)
#define NV_FBRAMSETTING_CHANGE_LOW_FREQ_MODE    NVBIT64(36)
#define NV_FBRAMSETTING_CHANGE_DATA_VREF        NVBIT64(37)
#define NV_FBRAMSETTING_CHANGE_FBVREF_VOLT      NVBIT64(38)
#define NV_FBRAMSETTING_CHANGE_VDDQ             NVBIT64(39)
#define NV_FBRAMSETTING_CHANGE_LVAUXC           NVBIT64(40)
#define NV_FBRAMSETTING_CHANGE_MAX_READS        NVBIT64(41)
#define NV_FBRAMSETTING_CHANGE_MAX_WRITES       NVBIT64(42)
#define NV_FBRAMSETTING_CHANGE_READ_BANK_HIT    NVBIT64(43)
#define NV_FBRAMSETTING_CHANGE_WRITE_BANK_HIT   NVBIT64(44)
#define NV_FBRAMSETTING_CHANGE_MAX_READ_CHAIN   NVBIT64(45)
#define NV_FBRAMSETTING_CHANGE_EVICT_ON_CLEAN   NVBIT64(46)
#define NV_FBRAMSETTING_CHANGE_COMPLETE_SNAP_WR NVBIT64(47)
#define NV_FBRAMSETTING_CHANGE_VC1_BLOCKS_SPSM  NVBIT64(48)
#define NV_FBRAMSETTING_CHANGE_READ_LIMIT       NVBIT64(49)
#define NV_FBRAMSETTING_CHANGE_WRITE_LIMIT      NVBIT64(50)
#define NV_FBRAMSETTING_CHANGE_MIN_READ_INT     NVBIT64(51)
#define NV_FBRAMSETTING_CHANGE_MIN_WRITE_INT    NVBIT64(52)
#define NV_FBRAMSETTING_CHANGE_VREFD_INTERNAL   NVBIT64(53)
#define NV_FBRAMSETTING_CHANGE_RCV_CTRL         NVBIT64(54)
#define NV_FBRAMSETTING_CHANGE_WRITE_TRAINING   NVBIT64(55)     // SDDR3 WRITE training for GF117 and beyond
#define NV_FBRAMSETTING_CHANGE_RCV_SEL          NVBIT64(56)     // should the receiver sel settings need to change
#define NV_FBRAMSETTING_CHANGE_READ_LATENCY     NVBIT64(57)
#define NV_FBRAMSETTING_CHANGE_WRITE_LATENCY    NVBIT64(58)
#define NV_FBRAMSETTING_CHANGE_BG_8             NVBIT64(59)
#define NV_FBRAMSETTING_CHANGE_RX_DFE           NVBIT64(60)
#define NV_FBRAMSETTING_CHANGE_LATENCY_INTERVAL NVBIT64(61)

//
// Number of subpartions in partition
// What is called subpartition in Fermi was called channel on pre-Fermi chips.
//
#define SINGLE_SUB_PARTITION SINGLE_CHN_PER_PARTITION
#define DUAL_SUB_PARTITION   DUAL_CHN_PER_PARTITION


// The training register located in the perf table.
//
// True -
//   Always use the training registers.
//   Training register values are contained in the perf level.
//   Do not copy the current training registers to the full set.
//   Ignore the script to set the training registers (the "Script Offset Before" script for each perf level).
//
// False - Copy the training registers to the full set when required.
//   Run the script to set the training registers (the "Script Offset Before" script).
//   Ignore the new training register fields in the perf table.
#define NV_FBRAMSETTING_TYPE_TRAIN_REG_PERF      NVBIT(0)

// Special flag for legacy drive strength and ODT.
#define NV_FBRAMSETTING_TYPE_LEGACY_DRVSTR_ODT   NVBIT(1)

// Special flag for broken Samsung DDR3 DLL reset.
// Only used on NV4x.
#define NV_FBRAMSETTING_TYPE_SAMSUNG_DDR3        NVBIT(2)

// Special flag for Qimonda 16Mx32 GDDR3 HYB18H512321BF (bug 363492).
// Qimonda has different MRS definitions.
#define NV_FBRAMSETTING_TYPE_QIMONDA_GDDR3       NVBIT(3)

// Special flag for Hynix GDDR3 (bug 412645).
// Hynix uses different values for tWR.
#define NV_FBRAMSETTING_TYPE_HYNIX_GDDR3         NVBIT(4)

// Special flag for Samsung H-Die (bug 440766).
// Not used on GT21x and later -- we issue precharge all all memories.
#define NV_FBRAMSETTING_TYPE_SAMSUNG_H_DIE       NVBIT(5)

// Special flag for Hynix 32Mx16 DDR2 MRS sequence (bug 351222).
#define NV_FBRAMSETTING_TYPE_HYNIX_SDDR2_MRS_SEQ NVBIT(6)

// Special flag for Hynix 16Mx32 GDDR3 DDC off mode (bug 258393)
#define NV_FBRAMSETTING_TYPE_HYNIX_GDDR3_DCC_OFF NVBIT(7)

// Special flag for Hynix 8Mx32 GDDR3 (bug 218370)
// Address/Command ODT uses separate bit - EMRS2[7]
#define NV_FBRAMSETTING_TYPE_HYNIX_ADDR_TERM     NVBIT(8)

// Special flag for Hynix SDDR3 (bug 540640).
#define NV_FBRAMSETTING_TYPE_HYNIX_SDDR3_MRS_SEQ NVBIT(9)

// Special flag for GDDR5 LP3 low power mode (bug 558173).
#define NV_FBRAMSETTING_TYPE_GDDR5_LP3           NVBIT(10)

// Samsung 32Mx32 GDDR3 E-die TMRS Test Mode flag (bug 579948).
#define NV_FBRAMSETTING_TYPE_SAMSUNG_TMRS_TEST_MODE NVBIT(11)

// Samsung 32Mx32 GDDR3 E-die TMRS Test Mode flag for Apple DVS (bug 606051).
#define NV_FBRAMSETTING_TYPE_SAMSUNG_TMRS_TEST_MODE_APPLE_DVS NVBIT(12)

// Special flag for Hynix GDDR5 DCC mode (bug 623866).
#define NV_FBRAMSETTING_TYPE_HYNIX_GDDR5_DCC_MODE   NVBIT(13)

// Deswizzle _EXT bank writes (bug 639441).
#define NV_FBRAMSETTING_TYPE_DESWIZZLE_EXT_BANK_COMMANDS   NVBIT(14)

// Flag to enable EDC
#define NV_FBRAMSETTING_TYPE_GDDR5_EDC_ENABLED  NVBIT(15)

// Flag to enable EDC Replay
#define NV_FBRAMSETTING_TYPE_GDDR5_EDC_REPLAY_ENABLED NVBIT(16)

// Special flag for Hynix GDDR3 disable mixer WAR.
#define NV_FBRAMSETTING_TYPE_HYNIX_GDDR3_MIXER_WAR   NVBIT(17)

// Qimonda, Elpida, and Winbond GDDR5 use MRS5[11:6] for RAS (bug 687508)
#define NV_FBRAMSETTING_TYPE_GDDR5_RAS_IN_MRS5       NVBIT(18)

// Special flag for Hynix SDDR3 (bug 721359).
#define NV_FBRAMSETTING_TYPE_HYNIX_SDDR3_MRS_SEQ2 NVBIT(19)

// Special flag for Hynix GDDR5 (bug 763957).
#define NV_FBRAMSETTING_TYPE_HYNIX_GDDR5_MRS_SEQ NVBIT(20)

// Special flag for Samsung 64Mx16 SDDR3 G-Die (bug 842057).
#define NV_FBRAMSETTING_TYPE_SAMSUNG_TMRS_LATENCY_DELAY_INCREASE_WAR NVBIT(21)

//
// Special flag for TMRS sequence to increase refresh strength
// on Hynix 128Mx16 GDDR5 B-Die (bug 1461594).
//
#define NV_FBRAMSETTING_TYPE_HYNIX_GDDR5_TMRS_SEQ2 NVBIT(22)

// Special flag for Hynix GDDR5 DCC mode (bug 1609422).
#define NV_FBRAMSETTING_TYPE_HYNIX_GDDR5_DCC_MODE_SEQ2 NVBIT(23)

//
// Special flag for TMRS sequence to improve timings
// on Hynix GDDR5 4GB (bug 1775792, 200210179).
//
#define NV_FBRAMSETTING_TYPE_HYNIX_GDDR5_TMRS_SEQ3 NVBIT(24)

//
// Special flag for setting internal memory core voltage
// on Micron GDDR5X (bug 200266342).
//
#define NV_FBRAMSETTING_TYPE_MICRON_GDDR5X_MRS_SEQ NVBIT(25)

//
// Special flag for TMRS sequence to improve timings
// on Hynix GDDR5 4GB (bug 200332075, 200332082).
//
#define NV_FBRAMSETTING_TYPE_HYNIX_GDDR5_TMRS_SEQ4 NVBIT(26)

// Value for ClockDelay indicating should use hard-coded setting.
#define NV_FBRAMSETTING_CLOCK_DELAY_USE_HARDCODED_VALUES 0xFF

// HAL RAM type defines
#define MEMSYS_GET_RAM_TYPE_DDR1   0
#define MEMSYS_GET_RAM_TYPE_DDR2   1
#define MEMSYS_GET_RAM_TYPE_DDR3   2
#define MEMSYS_GET_RAM_TYPE_LPDDR2 3
#define MEMSYS_GET_RAM_TYPE_LPDDR4 4
#define MEMSYS_GET_RAM_TYPE_LPDDR5 5

//
// Macros for internal use that help to check for specific memory type(s).
// Abstracts the NV2080_CTRL_FB_INFO_RAM_TYPE_* defines used underneath.
//
#define IS_MEMORY_GDDR5(n)          (n == NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR5)
#define IS_MEMORY_GDDR5X(n)         (n == NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR5X)
#define IS_MEMORY_GDDR6(n)          (n == NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR6)
#define IS_MEMORY_GDDR6X(n)         (n == NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR6X)
#define IS_MEMORY_HBM1(n)           (n == NV2080_CTRL_FB_INFO_RAM_TYPE_HBM1)
#define IS_MEMORY_HBM2(n)           (n == NV2080_CTRL_FB_INFO_RAM_TYPE_HBM2)
#define IS_MEMORY_HBM3(n)           (n == NV2080_CTRL_FB_INFO_RAM_TYPE_HBM3)
#define IS_MEMORY_GDDR5_VARIANT(n)  (IS_MEMORY_GDDR5(n) || IS_MEMORY_GDDR5X(n))
#define IS_MEMORY_HBM_VARIANT(n)    (IS_MEMORY_HBM1(n)  || IS_MEMORY_HBM2(n) || IS_MEMORY_HBM3(n))
#define IS_MEMORY_SDDR4(n)          (n == NV2080_CTRL_FB_INFO_RAM_TYPE_SDDR4)

/*! SW specific value used as an index to obtain LTC broadcast aperture. */
#define LTC_BROADCAST_INDEX 0xFFFFFFFF

// Prototypes for structures defined in bios.h.
struct _def_bios_drvslw_parms;

typedef struct
{
    NvU32 regOffset;
    NvU32 andMask;
    NvU32 orValue;
} FB_MEMTWEAK_REG_OVERRIDE, *PFB_MEMTWEAK_REG_OVERRIDE;

struct FBRAMSETTINGS
{

#define FB_MCLK_SKIP_ENTRY 0xffffffff

    NvU32   RamTimingMClkKHz;
    NvU32   clockScriptBefore;  // Clock script to run before clock change.
    NvU32   clockScriptAfter;   // Clock script to run after clock change (in place of DLL reset).

    NvU32   flags;  // One-bit values stored here.  See NV_FBRAMSETTING_FLAGS_
    NvU32   flags2; // Additional one-bit values; see NV_FBRAMSETTING_FLAGS2_
    NvU32   flags3; // Additional one-bit values; see NV_FBRAMSETTING_FLAGS3_

    NvU8    tWR;
    NvU8    tCDLR;
    NvU8    CAS;                  // CAS latency.
    NvU8    tRC;
    NvU8    tRFC;
    NvU8    tRAS;
    NvU8    tRP;
    NvU8    tRDRCD;
    NvU8    tWRRCD;
    NvU8    tRRD;
    NvU8    tPDEX;
    NvU8    driveStr;             // Drive strength.
    NvU8    dataTerm;             // Data (On-die) termination in RAM chips.
    NvU8    addrTerm;             // Address / Command termination in RAM chips.
    NvU8    VClamp;
    NvU8    VAUXP;
    NvU8    LVAUXC;
    NvU8    tR2P;
    NvU8    CWL;
    NvU8    tFAW;
    NvU8    tCKE;
    NvU8    tKO;
    NvU8    CK_VAUXC;
    NvU8    CLKDIST_VAUXC;
    NvU8    WCK_VAUXC;
    NvU8    CDB_VAUXC;
    NvU8    bCKPWRD;
    NvU8    bWCKPWRD;
    NvU8    bCLKDISTPWRD;
    NvU8    bCDBPWRD;
    NvU8    RDCRC;

    NvU8    DQSIB_R;              // Training register NV_PFB_TRAINING_DELAY_DQSIB_R value.
    NvU8    DQSIB_F;              // Training register NV_PFB_TRAINING_DELAY_DQSIB_F value.
    NvU8    WDATDLY;              // Training register NV_PFB_TRAINING_DELAY_WDATDLY value.
    NvU8    VREF_DAT;             // Training register NV_PFB_TRAINING_VREF_DAT value.
    NvU8    VREF_DQS;             // Training register NV_PFB_TRAINING_VREF_DQS value.
    NvU8    QUSEPAD_BRLSHFT;      // Training register NV_PFB2_TRAINING_DELAY2_QUSE_BRLSHFT value.
    NvU8    QUSEPAD_TRIM;         // Training register NV_PFB2_TRAINING_DELAY2_QUSE_DLY_PAD_TRIM value.
    NvU8    OB_BRLSHFT;           // Outbound barrel shift value to use when not write training.
    NvU8    IB_BRLSHFT;           // Inbound barrel shift value to use when not read training.

    NvU8    ClockDelay;           // Clock delay value to be programmed during CMOS -> CML MCLK switch.
    NvU8    VREFDInternalLower;   // Control offset(lower) for internal VREFD
    NvU8    VREFDInternalUpper;   // Control offset(upper) for internal VREFD

    NvU8    VREFDInternal;        // Control offset for internal VREFD used in SDDR4

    NvU8    QUSE_DLY;             // QUSE Delay.

    NvU8    VDDP_MODE;            // NV_PFB_FBPA_FBIO_CONFIG5_VDDP_MODE and NV_PFB_FBIO_CALGROUP_CFG_VDDP_MODE value.
    NvU8    CALGROUP_VDDP_MODE;   // NV_PFB_FBIO_CALGROUP_CFG_VDDP_MODE value for GP10X and onwards chips.

    NvU8    RCV_CTRL;             // NV_PFB_FBPA_FBIO_RCV_CTRL value. Used to vary the
                                  // current comsumed by FB in GPU.

    NvU8    Mrs14MicronOffset;    // Micron G5x memory internal core voltage offset ( Bug 200265650)

    EXTENDED_QUSE_TYPE extendedQuse;

    RCVRSELMODE    RCVSEL_DQ_WDQS; // can be Legacy_rx/schmitt trigger/rfe mode. for GF117/Kepler chips (28nm FB)
    RCVRSELMODE    RCVSEL_RDQS;    // can be Legacy_rx/schmitt trigger/rfe mode. for GF117/Kepler chips (28nm FB)
    NvU8    shadowRegIdx;          // shadow register index used for a given freq range. For GF117/Kepler chips (28nm FB)
    NvU32   memShadowRegScriptPtr; // VBIOS script offset for shadow register settings
    TRAININGDELAYDEVICE    trainingDelayDevice;  // Should we use interpolators/trimmers/digital-dlls for training

    NvU8    QUSE_DDLL;             // QUSE DDLL Trimmer (Bug 876127)

    RX_DFE_TYPE rxDfe;             // RX decision feedback equalization (Bug 1160684)

    // GT200
    NvU8    TOL_NUM_INST_BANKS;   // Time ordered list - number of instantaneous banks.
    NvU8    TOL_RMW_LIMIT;        // Time ordered list - RMW limit.
    NvU8    TOL_QUANTA_1_BANK;
    NvU8    TOL_QUANTA_2_BANK;
    NvU8    TOL_QUANTA_3_BANK;
    NvU8    TOL_QUANTA_GT3_BANK;

    NvU8    normVAUXP;            // Brick settings at normal temperature (for WAR only)
    NvU8    normVCLAMP;

    struct  _def_bios_drvslw_parms *pDrvSlwParms;

    // register settings/overrides
    NvU32   CONFIG0;
    NvU32   CONFIG1;
    NvU32   CONFIG2;
    NvU32   CONFIG3;
    NvU32   CONFIG4;
    NvU32   CONFIG5;
    NvU32   CONFIG6;
    NvU32   CONFIG7;
    NvU32   CONFIG8;
    NvU32   CONFIG9;
    NvU32   TIMING10;
    NvU32   TIMING21;
    NvU32   TIMING22;
    NvU32   CAL_TRNG_ARB;
    NvU32   CONFIG10;
    PFB_MEMTWEAK_REG_OVERRIDE pRegOverrides;
    NvU32 numRegOverrides;

    NvU8 txEnEarly;
    NvU8 txEnSetupStr;
    NvU8 txEnSetupDq;

    NvU16      maxReads;             // Max number of reads in flight.
    NvU16      maxWrites;            // Max number of writes in flight.
    NvU8       maxReadChain;         // Max 32B reads to sort together.
    NvU8       readIntervalLimit;    // Max read time before turning to writes.
    NvU8       writeIntervalLimit;   // Max write time before turning to reads.
    NvU8       minReadIntPerTurn;    // Min read time before turning to writes.
    NvU8       minWriteIntPerTurn;   // Min write time before turning to reads.
    NvU8       readLatencyOffset;
    NvU8       writeLatencyOffset;
    NvU32      latencyInterval;      // Latency Interval.
    NvU8       PartGroupId;          // Need to store the Partition Group Id for
                                     // the entry to account for mixed densities
    NvU32      spreadDelta;          // Stores the Spread Delta (in units of 0.01 %)
#if RMCFG_FEATURE_ENABLED(PHYSICAL_RM)
    SPREADTYPE spreadType;           // Type of spread (Center / Down)
#endif // RMCFG_FEATURE_ENABLED(PHYSICAL_RM)

    NvU8    shadowRegCmdIdx;          // shadow register cmd index used for a given freq range. For GP10X chips
    NvU32   memShadowRegCmdScriptPtr; // VBIOS cmd script offset for shadow register settings
    NvU32   origConfig4;              // We have RM controls that can overwrite CONFIG4::RRD. This will store the original VBIOS value
    NvU8    origReadIntervalLimit;    // We have RM controls that can overwrite readIntervalLimit. This will store the original VBIOS value
    NvU8    origWriteIntervalLimit;   // We have RM controls that can overwrite writeIntervalLimit. This will store the original VBIOS value
};


// Memory info structures
//
#define MEMORY_TYPE_INFO_SELECTION_METHOD_STRAP      0
#define MEMORY_TYPE_INFO_SELECTION_METHOD_HYBRID_A   1
#define MEMORY_TYPE_INFO_SELECTION_METHOD_HYBRID_B   2
#define MEMORY_TYPE_INFO_SELECTION_METHOD_MEMORY_ID  3
#define MEMORY_TYPE_INFO_SELECTION_METHOD_HBM_MEMORY_ID  4

#define MEMORY_TYPE_INFO_ENTRY_VENDORID_SAMSUNG      1
#define MEMORY_TYPE_INFO_ENTRY_VENDORID_QIMONDA      2
#define MEMORY_TYPE_INFO_ENTRY_VENDORID_ELPIDA       3
#define MEMORY_TYPE_INFO_ENTRY_VENDORID_ETRON        4
#define MEMORY_TYPE_INFO_ENTRY_VENDORID_NANYA        5
#define MEMORY_TYPE_INFO_ENTRY_VENDORID_HYNIX        6
#define MEMORY_TYPE_INFO_ENTRY_VENDORID_MOSEL        7
#define MEMORY_TYPE_INFO_ENTRY_VENDORID_WINBOND      8
#define MEMORY_TYPE_INFO_ENTRY_VENDORID_ESMT         9
#define MEMORY_TYPE_INFO_ENTRY_VENDORID_MICRON      15

#define MEMORY_TYPE_INFO_ENTRY_DENSITY_256M          0
#define MEMORY_TYPE_INFO_ENTRY_DENSITY_512M          1
#define MEMORY_TYPE_INFO_ENTRY_DENSITY_1G            2
#define MEMORY_TYPE_INFO_ENTRY_DENSITY_2G            3
#define MEMORY_TYPE_INFO_ENTRY_DENSITY_4G            4
#define MEMORY_TYPE_INFO_ENTRY_DENSITY_8G            5
#define MEMORY_TYPE_INFO_ENTRY_DENSITY_16G           6

#define MEMORY_TYPE_INFO_ENTRY_ORG_X4                0
#define MEMORY_TYPE_INFO_ENTRY_ORG_X8                1
#define MEMORY_TYPE_INFO_ENTRY_ORG_X16               2
#define MEMORY_TYPE_INFO_ENTRY_ORG_X32               3

typedef struct _memory_type_info_entry
{
    NvU32  vbiosIndex;
    NvU32  RamType;
    NvU8   Strap;
    NvU8   Index;
    NvU8   VendorID;
    NvU8   RevID;
    NvU8   Density;
    NvU8   Org;
    NvU8   bWar0;
    NvU8   bWar1;
    NvU8   bWar2;
    NvU8   bWar3;
    NvU8   bFeature0;
    NvU8   PartGroup;
    NvU16  MClkBGEnableFreqMHz;
    NvU8   bWar4;
    NvU8   bWar5;
    NvU8   tjMaxFan;
    NvU8   thrmOvrdIdxFirst;
    NvU8   thrmOvrdIdxLast;
    NvUFXP20_12 pwrAdjustmentSlope;
    NvSFXP20_12 pwrAdjustmentInterceptmW;
} MEMORYTYPEINFOENTRY;

// Max number of Logical Partitions supported(3 MC regs, 1 Bcast, 1 unicast)
#define NUM_LOGICAL_PARTITIONS 5

typedef struct _memory_type_info
{
    MEMORYTYPEINFOENTRY *pMemInfoEntries;   // Devinit can change register values that affect
                                        // which entry is selected.  Cache the decoded entries.
    MEMORYTYPEINFOENTRY current[NUM_LOGICAL_PARTITIONS];            // Once devinit is done, use this entry.
                                       // Each entry corresponds to the Logical Partition Group that the FB belongs to.

    NvU32   numMemInfoEntries;
    NvU32   memInfoSelectionMethod;
} MEMORYTYPEINFO;

typedef struct _memory_part_info_entry
{
    NvU32   PartitionMask; // Stores bitmask for active FBIOs for this logical partition
#if RMCFG_FEATURE_ENABLED(PHYSICAL_RM)
    MCTYPE  mcType;
#endif // RMCFG_FEATURE_ENABLED(PHYSICAL_RM)
    //
    // If bIsDisplayPartition is NV_TRUE, then this could be a scanout partition.
    // In that case, if any heads are enabled, and if we want to use ASR, it
    // will have to be ISO ASR rather than NISO ASR.
    //
    NvBool  bIsDisplayPartition;
    NvU32   bootTXSR;    // Cache the ASR2ASREX value during bootup
    NvU32   bootTXSNR;   // Cache the ASR2NRD value during bootup
    NvBool  bootAsrPd;   // Cache the ASR_ASRPD value during bootup
    NvU32   bootAsrThreshold;   // Cache the ASR no-NISO threshold value during bootup
    NvBool  bIsoAsrIsEnabled;
    NvBool  bNisoAsrIsEnabled;
} MEMORYPARTINFOENTRY, *PMEMORYPARTINFOENTRY;

typedef struct MEMORYPARTINFO
{
    MEMORYPARTINFOENTRY *pMemPartInfoEntries;
    NvU32   numMemPartInfoEntries;

    //
    // Point to the default partition group. It will be pointing to
    // 1) The GDDR5 partition group on a mixed memory config (there would be only 2 such groups there)
    // 2) On a mixed density case, the majority group (the one which has more physical partitions).
    //
    NvU32   defaultPartitionGroupId;
    //
    // On mixed memory systems, this points to SDDR3 which is the display partition.
    // For rest of them, it holds the same as defaultPartitionGroupId.
    //
    NvU32   displayPartitionGroupId;
} MEMORYPARTINFO;

struct _def_fb_dram_properties
{
    NvU32   internalBankBits;
    NvU32   externalBankBits;
    NvU32   columnBits;
    NvU32   burstLength;
    NvU32   bankSwizzlePattern;
    NvU32   bankSizeShift;
    NvU32   altBankSwizEnabled;
    NvU32   rowBits;
    NvU32   numDramBanks;
    NvU32   dramPageSize;
    NvU32   colBitsAboveBit8;
    NvU32   numColBits;
    NvU32   ltc_lines_per_page;
    NvU32   ecc_lines_per_page;
    NvBool  bDualRankEnable;
    NvU32   numBanksPerRank;
    NvU32   numExtBanks;
};

struct _def_rbc_decode_result
{
    NvU32 column;
    NvU32 subpartition;
    NvU32 row;
    NvU32 internalBank;
    NvU32 externalBank;
    NvU32 rawInternalBank;
};

struct _def_fb_decode_info
{
   NvU32 Dimm;      // always 0 on GPU; on C11/C17 returns which DIMM
   NvU32 ExtBank;   // External Bank (external banks have separate chip select)
   NvU32 IntBank;   // Banks within a single physical RAM
   NvU32 Row;
   NvU32 Column;
   NvU32 Partition; // Separately addressable section of the bus (NV20+)
   char   PartLetter;// Letter number (A through D) representing partition
   NvU32 Lane;      // 32-bit section of partition
   NvU32 BurstOrder;// DRAM burst order (same as column LSB)
   NvU32 InPageCrossingRegion; //XXX not quite sure how to describe this
};

// See https://wiki.nvidia.com/engwiki/index.php/Resman/PLLs/Memory_Training_Table_1.0_Specification
struct _def_fb_linktrain_buffer_info
{
    GDDR3LT_TYPE    ltType;                      // This pattern set is for what type of link-training
    LTPATTERN_TYPE  patternType;                 // pattern type 48bit deep or 16bit deep
    NvU32           numTimesLoadPatterns;        // number of patterns to load before link-training
    NvU32           numTrainingPatterns;         // Total number of trainingPatternSizeInBits-bit patterns
    NvU32           trainingBufferSize;          // size of trainingBuffer
    NvU16           *trainingBuffer;             // contains the decoded training pattern information
};

// max number of bytelanes per partition
#define MAX_GDDR3LT_BYTE_LANES       8

// depth of 48bit pattern
#define GDDR3_48B_PATTERN_DEPTH     48
// depth of GDDR5 per channel patterns
#define GDDR5_PER_CHANNEL_PATTERN_DEPTH     48
// depth of GDDR5X per channel patterns (6 deep fifo * burst_length of 16)
#define GDDR5X_PER_CHANNEL_PATTERN_DEPTH     96

/*!
 * @brief: VPR info descriptor
 */
struct _def_vpr_desc
{
    // VPR enabled BIT
    NvBool  bVprEnabled;

    // Start Address of VPR
    NvU64   vprStartAddress;

    // VPR end Address
    NvU64   vprEndAddress;
};

typedef union _pattern48
{
    NvU8    pattern08[4][48];
    NvU32   pattern32[48];
}PATTERN48, *PPATTERN48;

//-----------------------------------------------------------------------------

#define PARTITIONMASK_PART_A                    0x01
#define PARTITIONMASK_PART_C                    0x02
#define PARTITIONMASK_PART_B                    0x04
#define PARTITIONMASK_PART_D                    0x08
#define PARTITIONMASK_PART_E                    0x10
#define PARTITIONMASK_PART_F                    0x20
#define PARTITIONMASK_PART_G                    0x40
#define PARTITIONMASK_PART_H                    0x80

typedef enum
{
    asrDramFlags_Clk   = NVBIT(0),
    asrDramFlags_Nrd   = NVBIT(1),
    asrDramFlags_AsrEx = NVBIT(2)
} ASRDRAMTIMINGFLAGS;

typedef struct
{
    //
    // pMemGroupInfoEntry points to a structure for the partition group, which
    // is used on mixed memory type systems.
    //
    MEMORYPARTINFOENTRY *pMemGroupInfoEntry;
    NvU32               asrEx2Clk;
    NvU32               asr2Nrd;
    NvU32               asr2AsrEx;
    ASRDRAMTIMINGFLAGS  flags;  // List of items to update on a write call.
} ASRDRAMTIMING, *PASRDRAMTIMING;

typedef enum
{
    asrDramASRFlags_En        = NVBIT(0),
    asrDramASRFlags_Powerdown = NVBIT(1),
    asrDramASRFlags_AsrClkEn  = NVBIT(2),
    asrDramASRFlags_NoISOEn   = NVBIT(3)
} ASRDRAMASRFLAGS;

typedef struct
{
    //
    // pMemGroupInfoEntry points to a structure for the partition group, which
    // is used on mixed memory type systems.
    //
    MEMORYPARTINFOENTRY *pMemGroupInfoEntry;
    NvBool              asrEnabled;
    NvBool              asrPowerdown;
    NvBool              asrClockEnable;
    NvBool              asrNoISOEnabled;
    ASRDRAMASRFLAGS     flags;   // List of items to update on a write call.
} ASRDRAMASR, *PASRDRAMASR;

typedef struct
{
    NvU32                                  xbarPadr;
    NvU32                                  ltcSliceNumber;
    NvU32                                  ltcPartitionNum;
    NvU32                                  l2Offset;
} FBXBARADDRESS_FERMI, *PFBXBARADDRESS_FERMI;

/*!
 * ASR/MSCG related flags.
 */
typedef struct
{
    NvBool bMscgIsOn;

    //
    // bPrechargePowerdownEnabled indicates whether the precharge powerdown
    // power saving feature is enabled from SW.  When enabled from SW, HW
    // controls the actual engaging of the feature based on such criteria as
    // mempool occupancy and idle time.
    //
    NvBool bPrechargePowerdownEnabled;

    //
    // Precharge powerdown NISO mode is used when no displays are active. In
    // this mode, mempool occupancy will not be used as part of the criteria
    // for allowing HW to engage the feature.
    //
    // This field is valid only if bPrechargePowerdownEnabled is set.
    //
    NvBool bPrechargePowerdownNisoMode;

    NvBool bVideoCaptureInProgress;
    NvBool bVbiCaptureInProgress;
    NvBool bModeSetInProgress;
    NvBool bPerfChangeInProgress;

    //
    // NV_PDISP_ISOHUB_MISC_CTL_ASR must be set for NISO MSCG even if display
    // is disabled in SW (i.e., PDB_PROP_DISP_DISABLE is set, and/or the
    // display objects have not been initialized). This register really should
    // not be a display register.
    //
    // However, we don't want to write to the register if display is floorswept
    // or disabled in HW, because this would cause a PRI timeout, and it should
    // not be necessary because the PMU checks for this case (floorswept or
    // disabled in HW) and handles it, so we use bDispEngEnabled to keep track
    // of whether we need to write to this register.
    //
    NvBool bDispEngEnabled;

    //
    // bAsrMscgInitDone indicates that any initialization required for ASR/MSCG
    // has been completed and it should be safe to process events for entry
    // into and exit from ASR/MSCG.
    //
    NvBool bAsrMscgInitDone;
} FB_ASR_MSCG_FLAGS;

 /*!
 * Used in GM20X and later to track the amount of upper memory (if any) in an LTC.
 */
typedef struct
{
    NvU64 upperMemoryTotal;
    NvU64 upperMemoryToPlace;
    NvU8  ltcIndex;
    NvU8  references;
} UPPER_MEMORY_SIZE_INFO;

/*!
 * CBC Operations
 */
typedef enum
{
    FB_CBC_OP_CLEAN,
    FB_CBC_OP_INVALIDATE
} FB_CBC_OP;


// WDDM and MODS are the only supported platforms currently
#define TRC_ENABLED_PLATFORM \
( RMCFG_FEATURE_ENABLED(TILED_RESOURCE_COMPR)  &&   \
 !RMCFG_IS_PLATFORM(MODS_WINDOWS) &&   \
 (RMCFG_IS_PLATFORM(MODS) || RMCFG_IS_PLATFORM(WINDOWS_LDDM)))

#define FB_GOB_SIZE                   512

// Display Remapper parameters
#define FB_DISP_REMAP_ID_MAX          0x7
#define FB_DISP_REMAP_ID_MASK         0x7
#define FB_DISP_REMAP_ID_ERR          0xFF
#define FB_DISP_REMAP_LSB_SIZE        37
#define FB_DISP_REMAP_LSB_MASK        0x1fffffffffULL

//
// Private info definitions (FB-SPLIT-TODO: move out of chip specific directory)
//
#include "fermi/fermi_fb.h"
#include "fermi/fermi_zcull.h"
#include "kepler/kepler_carveout.h"
#include "volta/volta_fb.h"

//
// Accessors to get private info blocks (not to be used outside of
// MemorySystem implementation with exception for rare cases when
// there is intentionally strong coupling between two classes,
// e.g.: IMP calculations).
//
#define MEMORY_SYSTEM_GET_PRIVATE(p)          (&(p)->privateData)
#define MEMORY_SYSTEM_GET_ZCULL_PRIVATE(p)    (&(p)->zcullPrivate)
#define MEMORY_SYSTEM_GET_CARVEOUT_PRIVATE(p) (&(p)->carveoutPrivate)
#define MEMORY_SYSTEM_GET_IMP_PRIVATE(p)      (&(p)->impPrivate)

//
// Special LTC Index to get the maximum number of non-floorswept slices
//
#define LTC_INDEX_FOR_NONFS_LTS_COUNT          (~0u)

#if RMCFG_CHIP_ENABLED(HOPPER)
//
// This structure maintains slice information per LTC.
// It was introduced as part of the LTS floorsweeping feature
//
typedef struct
{
    NvU32   count;            // Number of slices in this LTC
    NvU32   firstGlobalIndex; // First global slice index across all LTCs
} LTSInfo;
MAKE_MAP(LTSMap, LTSInfo); // Map of LTC<->LTS
#endif

/*!
 * MemorySystem handles the low level GPU HW init, management and exception
 * handling, for areas such as ECC, IMP, FBIO, FBPA, etc.
 *
 * MemorySystem is CURRENTLY instantiated in the VGPU guest/GSP-Client
 * driver but this is being phased out. References to MemorySystem within
 * VGPU guest/GSP-client drivers should move to KernelMemorySystem
 */
NVOC_PREFIX(memsys) class MemorySystem: OBJENGSTATE, OBJPMUCLIENT, OBJINTRABLE, IntrService
{
public:
    /* ------------------------ Member Functions ---------------------------------------- */
    /*! Destructor */
    void memsysDestruct(MemorySystem *pMemorySystem);

    /*! Find if DLL reset required */
    NvBool memsysDllResetRequired(MemorySystem *pMemorySystem);

    /*! Start capturing of registers into IFR GC6 context sequence */
    NV_STATUS memsysGc6StartBootstrapSeqCapture(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! Restart capturing of registers into IFR GC6 context sequence */
    NV_STATUS memsysGc6RestartBootstrapSeqCapture(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! End capturing of registers into IFR GC6 context sequence */
    NV_STATUS memsysGc6StopBootstrapSeqCapture(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! Pause capturing of registers into IFR GC6 context sequence */
    NV_STATUS memsysGc6PauseBootstrapSeqCapture(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! Gets the compbit backing store post-divide base address */
    NvU32 memsysGetCbcBase(MemorySystem *pMemorySystem);

    /*! Get type of FB ram */
    NvU32 memsysGetRamType(MemorySystem *pMemorySystem);

    /*! Fills in AmapLib Configuration Parameters */
    NV_STATUS memsysGetAmapConfParams(OBJGPU *pGpu, MemorySystem *pMemorySystem, void *);

    /*! Fills in AmapLib Swizzle Parameters */
    NV_STATUS memsysGetCbcSwizzleParams(OBJGPU *pGpu, MemorySystem *pMemorySystem, void *);

    /*! Does runtime check to see if Tiled Resource Compression is enabled */
    NvBool memsysIsTrcEnabled(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! Get the compression page size */
    NvU32 memsysGetComprPageSize(MemorySystem *pMemorySystem);

    /*! Retrieves the ctags resereved for CBC eviction */
    NV_STATUS memsysGetCtagsForCbcEviction(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV2080_CTRL_FB_GET_CTAGS_FOR_CBC_EVICTION_PARAMS *);

    /*! Convert virtual fbpa index into a physical index */
    NV_STATUS memsysConvertVirtualFbpaIndexToPhysical(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32 *);

    /*! ZBC objects or ZBC-kind surfaces exist in PF/VFs. */
    NvBool memsysIsZbcTableReferenced(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! Clear used client ZBC entries when object+surface refcounts go to zero. */
    void memsysFlushZBCTableIfRequired(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! Generic engine constructor */
    virtual NV_STATUS memsysConstructEngine(OBJGPU *pGpu, MemorySystem *pMemorySystem, ENGDESCRIPTOR);

    /*! State pre-init with GPU locks released */
    virtual NV_STATUS memsysStatePreInitUnlocked(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! State init with GPU locks acquired */
    virtual NV_STATUS memsysStateInitLocked(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! State init with GPU locks released */
    virtual NV_STATUS memsysStateInitUnlocked(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! State load */
    virtual NV_STATUS memsysStateLoad(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32);

    /*! State post-load */
    virtual NV_STATUS memsysStatePostLoad(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32);

    /*! State pre unload */
    virtual NV_STATUS memsysStatePreUnload(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32);

    /*! State destroy */
    virtual void memsysStateDestroy(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! Handler for PMU INIT message */
    virtual NV_STATUS memsysPmuEventInit(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! PMU DEINIT handler */
    virtual NV_STATUS memsysPmuDeinit(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! Setup specific to coherent link (Nvlink / C2C) connecting CPU and GPU */
    NV_STATUS memsysSetupCoherentCpuLink(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! Teardown specific to coherent link (Nvlink / C2C) connecting CPU and GPU */
    void memsysTeardownCoherentCpuLink(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! Program ATS range registers for the chiplib peers in arch testing */
    virtual NV_STATUS memsysSetupAtsChiplibPeers(OBJGPU *pGpu, MemorySystem *pMemorySystem);

    /*! Insert any new entries into array of IntrServiceRecord. */
    virtual void memsysRegisterIntrService(OBJGPU *pGpu, MemorySystem *pMemorySystem, IntrServiceRecord pRecords[MC_ENGINE_IDX_MAX]);

    /*! Handle the stall interrupt. If return is nonzero, aids in stuck interrupt detection. */
    virtual NvU32 memsysServiceInterrupt(OBJGPU *pGpu, MemorySystem *pMemorySystem, IntrServiceServiceInterruptArguments *pParams);

    /*! Retrieves the swizzid associated with a ltc slice, if applicable */
    NV_STATUS memsysGetSwizzIdFromLtcSlice(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 ltc, NvU32 slice, NvU32 *pSwizzId);

    /*! Has this MIG instance experienced an attributed and contained ECC error? */
    NvBool memsysIsMIGInstancePoisoned(OBJGPU *pGpu, MemorySystem *pMemorySystem, MIG_INSTANCE_REF ref) = hal
    {
        KERNEL_ONLY                                         : return NV_FALSE;
        PHYSICAL_ONLY | MONOLITHIC                          : _IMPL;
    };

    /*! Mark this MIG instance as having experienced an attributed and contained ECC error */
    void memsysSetMIGInstancePoisoned(OBJGPU *pGPu, MemorySystem *pMemorySystem, MIG_INSTANCE_REF ref) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC                          : _IMPL;
    };

    /*! Construct HAL */
    NV_STATUS memsysConstructHal(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        ~AMODEL                                             : _GK104;
        AMODEL                                              : return NV_OK;
    };

    /*! Destruct HAL */
    void memsysDestructHal(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        ~AMODEL                                             : _GK104;
        AMODEL                                              : return;
    };

    /*! Init hw */
    NV_STATUS memsysStateInitLockedHal(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL... &~ VOLTA                                : _GK104;  // used by _T194, _GV100
        VOLTA &~ T194                                       : _GV100;
        TEGRA &~ T234D...                                   : _T194;
        AMODEL                                              : _AMODEL;
        T234D...                                            : return NV_OK;
    };

    /*! Destroy hw */
    void memsysStateDestroyHal(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL... &~ VOLTA                                 : _GK104;  // used by _T194, _GV100
        VOLTA                                               : _GV100;
        AMODEL | T234D...                                   : return;
    };

    /*! Load */
    NV_STATUS memsysStateLoadHal(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        UCODE | PF_MONOLITHIC : hal
        {
            __disabled__                                    : _GF100;  // used by _GK104, _GM200, _GM206, _GV100, _TU102, _GA100, _T194
            GM10X                                           : _GK104;  // used by _GM200, _GM206, _GV100, _TU102, _GA100
            GM20X...dVOLTA &~ (GM206 | GV100 | GV11B)       : _GM200;  // used by _GV100, _GM206
            GM206                                           : _GM206;
            GV100 | GV11B                                   : _GV100;
            dTURING                                         : _TU102;  // used by _GA100
            dAMPERE...                                      : _GA100;
            TEGRA &~ T234D...                               : _T194;
            AMODEL                                          : return NV_OK;
            T234D...                                        : STUB_ASSERT_AND_RETURN(NV_OK)
        }
    };

    /*! Get clock domain info for a given IMP domain */
    NV_STATUS memsysImpGetClkDomainInfo(OBJGPU *pGpu, MemorySystem *pMemorySystem, IMP_DOM_TO_CLK_DOM_INFO *pClkInfo) = hal
    {
        KERNEL_ONLY                                         : return NV_ERR_NOT_SUPPORTED;
        PHYSICAL_ONLY | MONOLITHIC                          : _IMPL;
    };

    /*! ECC pre-initialization routine */
    NV_STATUS memsysEccPreInit(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : _VGPUSTUB;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL                                        : _GK104;  // used by _GP100
            dPASCAL... | T194                               : _GP100;
            (AMODEL | TEGRA) &~ T194                        : return NV_OK;
        }
    };

    /*! ECC initialization routine */
    NV_STATUS memsysEccInit(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL                                        : _GK104;
            dPASCAL...                                      : _GP100;
            AMODEL | TEGRA                                  : return NV_OK;
        }
    };

    /*! Get the ECC DED count for an FBPA */
    NvU64 memsysEccGetFbpaDedCount(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32) = hal
    {
        KERNEL_ONLY                                                 : return 0;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...dADA &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) : _GK104;
            dHOPPER... &~ IG000                                             : _GH100;
            AMODEL | TEGRA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000     : return 0;
        }
    };

    /*! Clear the ECC DED count for an FBPA */
    void memsysEccClearFbpaDedCount(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        KERNEL_ONLY                                                 : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...dADA &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) : _GK104;
            dHOPPER... &~ IG000                                             : _GH100;
            AMODEL | TEGRA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000     : return;
        }
    };

    /*! Get the ECC SEC count for an FBPA */
    NvU64 memsysEccGetFbpaSecCount(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32) = hal
    {
        KERNEL_ONLY                                                     : return 0;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...dADA &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)     : _GK104;
            dHOPPER... &~ IG000                                                 : _GH100;
            AMODEL | TEGRA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000         : return 0;
        }
    };

    /*! Clear the ECC SEC count for an FBPA */
    void memsysEccClearFbpaSecCount(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        KERNEL_ONLY                                                 : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...dADA &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) : _GK104;
            dHOPPER... &~ IG000                                             : _GH100;
            AMODEL | TEGRA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000     : return;
        }
    };

    /*! Get the ECC status size for the MSS */
    NvU32 memsysEccGetStatusSize(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
            dMAXWELL...dADA &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) : _GK104;
            dHOPPER... &~ IG000                                             : _GH100;
            AMODEL | TEGRA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000     : return 0;
    };

    /*! Get the ECC DED count size for the MSS */
    NvU32 memsysEccGetDedCountSize(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
      KERNEL_ONLY                                                   : return 0;
      PHYSICAL_ONLY | MONOLITHIC : hal
      {
            dMAXWELL...dADA &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) : _GK104;
            dHOPPER... &~ IG000                                             : _GH100;
            AMODEL | TEGRA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000     : return 0;
      }
    };

    /*! Get the ECC SEC count size for the MSS */
    NvU32 memsysEccGetSecCountSize(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
         KERNEL_ONLY                                                : return 0;
         PHYSICAL_ONLY | MONOLITHIC : hal
         {
            dMAXWELL...dADA &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) : _GK104;
            dHOPPER... &~ IG000                                             : _GH100;
            AMODEL | TEGRA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000     : return 0;
         }
    };

    /*! Clear all pending SBE/DBE exceptions */
    void memsysEccClearExceptions(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                                     : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL... &~ (DFPGA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) : _GK104;
            AMODEL | TEGRA | DFPGA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 : return;
        }
    };

    /*! Service for handling FB ECC interrupts */
    void memsysEccServicePartition(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvV32, NvU32) = hal
    {
        KERNEL_ONLY                                             : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...dTURING                                          : _GK104;  // used by _GA100
            dAMPERE... &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)  : _GA100;
            AMODEL | TEGRA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 : return;
        }
    };

    /*! Wait for CPU firmware to handle portion of the FB ECC interrupt. Called on self-hosted platform only */
    NV_STATUS memsysEccServicePartitionCpuFirmware(OBJGPU *pGPU, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32, NvU32, NvU32) = hal
    {
        KERNEL_ONLY                                         : return NV_ERR_NOT_SUPPORTED;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            HOPPER... &~ IG000                              : _GH100;
            default                                         : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Get ECC Diag type - SEC, DBE, Poison */
    NV_STATUS memsysEccGetDiagType(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvV32, NvV32, FB_ECC_ERROR_TYPE *) = hal
    {
        dMAXWELL...dTURING                                  : _GK104;
        dAMPERE...                                          : _GA100;
        AMODEL | TEGRA                                      : return NV_OK;
    };

    /*! Get FBPA ECC Address for error type - SEC, DBE, Poison */
    NV_STATUS memsysEccGetAddress(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, FB_ECC_ERROR_TYPE, NvU32 *, NvU32 *, NvU32 *) = hal
    {
        dMAXWELL...dTURING                                              : _GK110;
        dAMPERE...dADA &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)  : _GA100;
        HOPPER... &~ IG000                                              : _GH100;
        AMODEL | TEGRA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000     : return NV_OK;
    };

    /*! Perform error handling in response to DBE error */
    NV_STATUS memsysEccDbeRcRecovery(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, struct HOST_VGPU_DEVICE *) = hal
    {
        dMAXWELL...dTURING                                  : _GK104;  // used by _GA100
        dAMPERE...                                          : _GA100;
        AMODEL | TEGRA                                      : return NV_OK;
    };

    /*! Perform error handling in response to DBE error in CBC region */
    NV_STATUS memsysEccDbeCbcErrorRecovery(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32, NvU64, NvU64, NvU32, NvU32, NvU32) = hal
    {
        dAMPERE...                                          : _GA100;
        ~dAMPERE...                                         : return NV_OK;
    };

    /*! Get SBE bit position */
    NV_STATUS memsysEccGetSbeBitPosition(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32*) = hal
    {
        PASCAL...ADA | T234D... | IG000                     : _GP100; // used by _GH100
        HOPPER... &~ IG000                                  : _GH100;
        AMODEL | ...MAXWELL                                 : return NV_OK;
    };

    /*! Scrub FB error from LTC to FB */
    NV_STATUS memsysEccScrubDramError(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvV32, NvU32, NvU32, NvBool, NvU32 *, NvU32 *, NvU32 *) = hal
    {
        KERNEL_ONLY                                         : return NV_ERR_NOT_SUPPORTED;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...                                     : _GK110;
            AMODEL | TEGRA                                  : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Determine if zero byte scrub is required */
    NvBool memsysIsZeroByteScrubRequired(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
            dHOPPER... &~ IG000                             : _GH100;
            default                                         : return NV_TRUE;
    };

    /*! Read ECC address and parse RBC address */
    NV_STATUS memsysEccReadAddrRBC(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvV32, NvU32, NvBool, NvU32 *, NvU32 *, NvU32 *, NvU32 *, NvU32 *, NvU32*, NvU32 *, NvU32 *, NvU32 *) = hal
    {
        dMAXWELL                                            : _GK110;
        dPASCAL...                                          : _GP100;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Start the zero-byte write scrub. */
    NV_STATUS memsysEccZeroByteWrite(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32) = hal
    {
        KERNEL_ONLY                                         : return NV_ERR_NOT_SUPPORTED;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...                                     : _GM107;
            AMODEL | TEGRA                                  : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Extra memory scrubbing addded to cover the difference between KMD segemnt and KMD reserved space */
    NvU32 memsysEccGetExtraKmdSize(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GK110;
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! The maximum KMD space for their Bar 1 region is the first 64 mb of memory */
    NvU32 memsysEccGetKmdBar1MaxSize(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GK110;
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Configures the amap structure to be used for reverse mapping */
    NV_STATUS memsysEccConfigureAmap(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dPASCAL...                                      : _GP100;
            AMODEL | TEGRA | ...MAXWELL                     : return NV_OK;
        }
    };

    /*! Configures the dramhal structure for calculating dq pin */
    void memsysEccConfigureDramhal(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dAMPERE...                                      : _GA100;
            AMODEL | TEGRA | ...TURING                      : return;
        }
    };

    /*! Frees the amap structure used for reverse mapping */
    NV_STATUS memsysEccFreeAmap(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dPASCAL...                                          : _GP100;
        AMODEL | TEGRA | ...MAXWELL                         : return NV_OK;
    };

    /*! Frees the dramhal structure used for calculating dq pin */
    void memsysEccFreeDramhal(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dAMPERE...                                      : _GA100;
            AMODEL | TEGRA | ...TURING                      : return;
        }
    };

    /*! Function that will forward map a PA to an RBC address */
    NV_STATUS memsysForwardMapPAToRBC(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV208F_CTRL_CMD_FB_ECC_GET_FORWARD_MAP_ADDRESS_PARAMS*) = hal
    {
        dPASCAL...dADA | IG000                              : _GP100; // used by _GH100
        HOPPER... &~ IG000                                  : _GH100;
        AMODEL | TEGRA | ...MAXWELL                         : return NV_OK;
    };

    /*! Function that will reverse map the ECC RBC address to LTC XBar */
    NV_STATUS memsysReverseMapRBCToXBar(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, NvBool, PFBXBARADDRESS_FERMI) = hal
    {
        GM20X                                               : _GM200;
        dPASCAL...dADA | IG000                              : _GP100; // used by _GH100
        HOPPER... &~ IG000                                  : _GH100;
        AMODEL | TEGRA | GM10X                              : return NV_OK;
    };

    /*! Function that will reverse map the LTC XBAR address to fb offset PA */
    NV_STATUS memsysReverseMapXbarToPA(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU64, NvU32, NvU32, NvU32, NvU32, NvU64*) = hal
    {
        GM20X                                               : _GM200;
        dPASCAL...                                          : _GP100;
        AMODEL | TEGRA | GM10X                              : return NV_OK;
    };

    /*! Reverse mapping of a Row/Bank/Column Address to a Physical Address, provides both ECC and non-ECC addresses */
    NV_STATUS memsysReverseMapRBCToPA(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32, NvU32, NvU32, NvU64*, NvU64*) = hal
    {
        GM20X                                               : _GK110;
        dPASCAL...dADA | IG000                              : _GP100; // used by _GH100
        HOPPER... &~ IG000                                  : _GH100;
        (AMODEL | TEGRA | GM10X)                            : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Parse row bank and col values from the rbc address */
    void memsysParseRBCVals(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32*, NvU32*, NvU32*, NvU32*, NvU32*, NvU32*, NvU32*, NvU32, NvU32, NvU32) = hal
    {
        dMAXWELL                                            : _GK110;
        dPASCAL...dADA                                      : _GP100;
        dHOPPER...                                          : _GH100;
        AMODEL | TEGRA                                      : return;
    };

    /*! Creates rbc address and rbc address ext given rbc vals */
    NV_STATUS memsysMapRBCValsToRBCAddr(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32*, NvU32*, NvU32*) = hal
    {
        dPASCAL...dADA | IG000                              : _GP100;
        HOPPER... &~ IG000                                  : _GH100;
        ~(dPASCAL...)                                       : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Converts physical address to ECC on or off */
    NV_STATUS memsysTogglePhysicalAddressEccOnOff(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV208F_CTRL_FB_TOGGLE_PHYSICAL_ADDRESS_ECC_ON_OFF_PARAMS*) = hal
    {
        dPASCAL...                                          : _GP100;
        AMODEL | TEGRA | ...MAXWELL                         : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get the write kill pointer offset for ECC error injection */
    NvU32 memsysEccGetWriteKillOffset(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dPASCAL...dTURING                                   : _GP100;
        dAMPERE...                                          : _GA100;
        ~dPASCAL...                                         : return 0;
    };

    /*! Check if LTC ECC injection is supported */
    NV_STATUS memsysLtcEccInjectionSupported(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV208F_CTRL_FB_ECC_INJECTION_SUPPORTED_PARAMS*) = hal
    {
        ...GV100 | ...T186                                  : _GK104;
        tAMPERE | GV11B | T194 | TURING...ADA | HOPPER      : _GV11B;
        default                                             : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Check if DRAM ECC injection is supported */
    NV_STATUS memsysDramEccInjectionSupported(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV208F_CTRL_FB_ECC_INJECTION_SUPPORTED_PARAMS*) = hal
    {
        ...dMAXWELL                                         : _GK104;
        dPASCAL...dADA | HOPPER                             : _GP100;
        default                                             : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Inject LTC ECC error in given ltc/slice */
    NV_STATUS memsysInjectLTCEccError(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32, NV208F_CTRL_FB_ERROR_TYPE) = hal
    {
        GV11B | TURING                                      : _GV11B;
        AMPERE... | T234D...                                : _GA100;
        ~(GV11B | dTURING... | T23X...)                     : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Check if LTC ECC priv register is write enabled */
    NvBool memsysIsLtcEccPrivWriteEnabled(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        T19X | GV11B                                        : _GV11B;
        TURING                                              : _TU102;
        ~(T19X | GV11B | TURING)                            : return NV_TRUE;
    };

    /*! Reads the ECC enablement value from the feature readout register */
    void memsysCheckReadoutEccEnablement(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool *, NvBool *) = hal
    {
        VOLTA...TURING                                      : _GV100;
        AMPERE... | T234D...                                : _GA100;
        ~(VOLTA... | T234D...)                              : return;
    };

    /*! Enable/disable single and/or double bit error interrupts */
    NV_STATUS memsysEccIntrControl(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool, NvBool) = hal
    {
        dMAXWELL... &~ GP10X...                             : _GK104;
        GP10X...dTURING                                     : _GP100;  // used by _GA100
        dAMPERE...                                          : _GA100;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Disable single bit error interrupts */
    void memsysDisableEccSecIntrControl(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvV32) = hal
    {
        dMAXWELL... &~ GP10X...                             : _GK104;
        GP10X...                                            : _GP100;
        AMODEL | TEGRA                                      : return;
    };

    /*! Checks which ECCs are enabled. */
    void memsysCheckEccEnablement(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool*, NvBool*, NvBool*) = hal
    {
        dMAXWELL                                            : _GM107;
        dPASCAL | T194                                      : _GP100;
        dVOLTA... &~ DFPGA                                  : _GV100;
        DFPGA                                               : _TU102F;
        AMODEL | TEGRA &~ T194                              : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Return the correct default kind used by AMAPlib */
    NvU32 memsysEccGetDefaultKindForAmapLib(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        PASCAL | VOLTA                                      : _GP100;
        TURING... | T234D...                                : _TU102;
        AMODEL | ...MAXWELL                                 : return 0;
    };

    /*! Populate ECC status for a particular slice */
    void memsysGetL2EccEvent(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, PL2_CACHE_ECC_EVENT) = hal
    {
        ...VOLTA &~ (T194 | GV11B)                          : _GK104;
        GV11B | T194 | TURING                               : _GV11B;  // used by _GA100
        AMPERE... | T234D...                                : _GA100;
        AMODEL                                              : return;
    };

    /*! Clear ECC intr as requested */
    NV_STATUS memsysClearL2EccIntrForLTCAndSlice(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, PL2_CACHE_ECC_EVENT) = hal
    {
        ...VOLTA &~ (T194 | GV11B)                          : _GK104;
        GV11B | T194 | TURING                               : _GV11B;
        AMPERE... | T234D...                                : _GA100;
        AMODEL                                              : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Detect if the current SBE is part of a column failure */
    NvBool memsysEccDetectColumnFailure(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32, NvU32, NvU32, NvU32) = hal
    {
        GV100 | GA100                                       : _GV100;
        ~(GV100 | GA100)                                    : return NV_FALSE;
    };

    /*! Clear the LTC ECC counter HW registers */
    void memsysEccClearLtcCounters(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...dVOLTA &~ GV11B                          : _GM107;
        GV11B | dTURING...                                  : _GV11B;
        ~dMAXWELL...                                        : return;
    };

    /*! Get the address of the ECC error. */
    NV_STATUS memsysGetL2EccAddressForLTCAndSlice(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32 *pEccAddress) = hal
    {
        VOLTA &~ GV11B                                      : _GV100;
        /* Initialize *pEccAddress in STUB to silence used uninitialized warnings. */
        TURING... | GV11B                                   :
        {
            *pEccAddress = 0U;
            NV_ASSERT_PRECOMP(0);
            return NV_ERR_NOT_SUPPORTED;
        };
        ...PASCAL | AMODEL | T234D...                       :
        {
            *pEccAddress = 0U;
            return NV_ERR_NOT_SUPPORTED;
        };
    };

    /*! Get the physical FBPA / subpartition corresponding to the given logical LTC. */
    NV_STATUS memsysGetPhysicalFBPAForLogicalLTC(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32*, NvU32*) = hal
    {
        GP100 | GV100                                       : _GP100;  // used by _GA100
        GP102... &~ (GV100 | GA100 | G00X | GH100 | GB10X ) : _GP102;
        GA100 | G00X | GH100 | GB10X                        : _GA100;
        ~GP100...                                           : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Function to get physical FBP id from partition local */
    NV_STATUS memsysGetPhysicalFBPIdFromLocal(OBJGPU *, MemorySystem *, NvU32 localId, NvU32 *pPhysId, KERNEL_MIG_GPU_INSTANCE *) = hal
    {
        KERNEL_ONLY                                         :{ NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
        PHYSICAL_ONLY | MONOLITHIC                          : _PHYSICAL;
    };

    NV_STATUS memsysGetPhysicalLTCIdFromLocal
    (
        OBJGPU *,
        MemorySystem *,
        NvU32 localId,
        NvU32 *pPhysId,
        KERNEL_MIG_GPU_INSTANCE *
    ) = hal
    {
        KERNEL_ONLY                                         :{ NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
        PHYSICAL_ONLY | MONOLITHIC                          : _PHYSICAL;
    };

    /*! Enable FB AERR interrupts */
    NV_STATUS memsysSetAERRIntr(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            ~(GP100 | GV100 | GV11B | GA100 | GH100 | GB10X | G000) : _GK104;
            GP100 | GV100 | GA100 | GV11B | GH100 | GB10X | G000    : _GP100;
        }
    };

    /*! Service for handling FB AERR interrupts */
    void memsysAERRServicePartition(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvV32, NvU32) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            ~(GP100 | GV100 | GV11B | GA100 | GH100 | GB10X | G000) : _GK104;
            GP100 | GV100 | GV11B | GA100 | GH100 | GB10X| G000     : _GP100;
        }
    };

    /*! ECC specific page properties */
    void memsysGetDramEccProperties(OBJGPU *pGpu, MemorySystem *pMemorySystem, PFBDRAMPROPERTIES) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM20X                                           : _GK110;
            GP100                                           : _GP100;
            ~(GM20X | GP100)                                : return;
        }
    };

    /*! Get the LTC partition corresponding to the corresponding FBPA physical partition index */
    NV_STATUS memsysGetLTCForFBPA(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 fbpaIdx, NvU32, NvU32 *, NvBool*) = hal
    {
        GM20X                                               : _GM200;
        GP100 | GV100                                       : _GP100;  // used by _GA100
        GP102... &~ (GV100 | G00X | GA100 | GH100 | GB10X)  : _GP102;
        GA100 | G00X | GH100 | GB10X                        : _GA100;
        ~GM20X...                                           : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Returns the LTC ECC feature override */
    void memsysCheckLtcEccFeatureOverride(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool *, NvBool *) = hal
    {
        PASCAL...TURING                                     : _GP100;
        AMPERE... | T234D...                                : _GA100;
        AMODEL | ...MAXWELL                                 : return;
    };

    /*! Returns the DRAM ECC feature override */
    void memsysCheckDramEccFeatureOverride(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool *, NvBool *) = hal
    {
        PASCAL...TURING                                     : _GP100;
        AMPERE... | T234D...                                : _GA100;
        AMODEL | ...MAXWELL                                 : return;
    };

    /*! Returns true if there is a pending LTC SEC interrupt */
    NvBool memsysCheckEccLtcSec(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        MAXWELL                                             : _GK104;
        PASCAL... | T234D...                                : _GP100;
        AMODEL                                              : return NV_FALSE;
    };

    /*! Returns true if there is a pending LTC DED interrupt */
    NvBool memsysCheckEccLtcDed(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        MAXWELL                                             : _GK104;
        PASCAL... | T234D...                                : _GP100;
        AMODEL                                              : return NV_FALSE;
    };

    /*! Get the count of single-bit and double-bit errors. */
    void memsysGetL2EccReportForLTCAndSlice(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32 *pSecCount, NvU32 *pDedCount) = hal
    {
        MAXWELL...VOLTA &~ (GV11B | T194)                   : _GM107;
        /* Initialize *pSecCount and *pDedCount in STUB to silence used uninitialized warnings. */
        AMODEL | T194 | GV11B | dTURING... | T23X           :
        {
            *pSecCount = 0U;
            *pDedCount = 0U;
            NV_ASSERT_PRECOMP(0);
        };
    };

    /*! Sets FBPA ECC capability flag if FPBA ECC is present on the chip */
    void memsysCheckEccCapability(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return;
    };

    /*! RC Recovery in response to LTC ECC UnCorrectable Error interrupt on a given partition and slice */
    void memsysEccServiceLtcSliceUncorrErrorRc(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, PL2_CACHE_ECC_EVENT) = hal
    {
        MAXWELL...TURING                                    : _GK104;  // used by _GA100
        AMPERE... | T234D...                                : _GA100;
        AMODEL                                              : return;
    };

    /*! Service for handling LTC ECC interrupts on a given partition and slice */
    void memsysEccServiceLtcSlice(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return;
    };

    /*! Service for handling LTC ECC Correctable Error interrupts on a given partition and slice */
    void memsysEccServiceLtcSliceCorrError(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, PL2_CACHE_ECC_EVENT) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return;
    };

    /*! Handler for LTC ECC UnCorrectable RSTG Error (CBC Parity) interrupts on a given partition and slice */
    void memsysEccServiceLtcSliceUncorrRstgError(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, PL2_CACHE_ECC_EVENT) = hal
    {
        AMPERE... | T234D...                                : _GA100;
        AMODEL | ...TURING                                  : return;
    };

    /*! Handler for LTC ECC UnCorrectable TSTG Error (Tag Parity) interrupts on a given partition and slice */
    void memsysEccServiceLtcSliceUncorrTstgError(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, PL2_CACHE_ECC_EVENT) = hal
    {
        AMPERE... | T234D...                                : _GA100;
        AMODEL | ...TURING                                  : return;
    };

    /*! Service for handling LTC ECC UnCorrectable Error interrupts on a given partition and slice */
    void memsysEccServiceLtcSliceUncorrError(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, PL2_CACHE_ECC_EVENT) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return;
    };

    /*! Service for handling LTC ECC UnCorrectable Poison Error interrupts on a given partition and slice */
    void memsysEccServiceLtcSliceUncorrPoisonError(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, PL2_CACHE_ECC_EVENT) = hal
    {
        AMPERE | ADA | T234D... | IG000                     : _GA100; // used by _GH100
        HOPPER... &~ IG000                                  : _GH100;
        AMODEL | ...TURING                                  : return;
    };

    /*! Check if rbcAddress is part of a remapped row */
    NV_STATUS memsysCheckIsRemappedRow(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvBool*) = hal
    {
        dAMPERE...                                          : _GA100;
        ~dAMPERE...                                         : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get the IMP clock frequencies */
    void memsysGetImpClocksHz(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 perfLevel, NvU64 clockFreqHz[]) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Gets the number of RRRB Pool entries */
    NvU32 memsysGetRrrbPoolEntries(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return 0U;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL &~ DISPLAYLESS                         : _GK208;
            dPASCAL...dVOLTA &~ DISPLAYLESS                 : _GP100;
            dTURING &~ DISPLAYLESS                          : _TU102;
            dAMPERE...dADA &~ DISPLAYLESS                   : _GA102;
            dHOPPER... &~ DISPLAYLESS                       : _G000;
            AMODEL | TEGRA | DISPLAYLESS                    : return 0U;
        }
    };

    /*! Gets the number of AWP blocks in each AWP pool (1 pool per L2 slice) */
    NvU32 memsysGetAwpEntries(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GM107;
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Get the size of an RRRB block */
    NvU32 memsysGetBytesPerRrrbBlock(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL... &~ (DISPLAYLESS | dTURING...)           : _GK208;
        dTURING &~ DISPLAYLESS                              : _TU102;
        dAMPERE...dADA &~ DISPLAYLESS                       : _GA102;
        dHOPPER... &~ DISPLAYLESS                           : _GH202;
        AMODEL | TEGRA | DISPLAYLESS                        : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Tells if EDC replays are enabled at the specified mclk frequency */
    NvBool memsysImpIsEdcReplayEnabled(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU64 mclkHz) = hal
    {
        GM200... &~ DISPLAYLESS                             : _GM200;
        AMODEL | TEGRA | ...GM108 | DISPLAYLESS             : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_FALSE); }
    };

    /*! Initializes architectural constants for IMP */
    void memsysInitIMPArchConstants(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV5070_CTRL_FERMI_IMP_FB_INPUT *pImpFbIn) = hal
    {
        __disabled__                                        : _GK104;  // used by _GK110, _GK208, _GM107, _GM200, _GP100, _GP102
        __disabled__                                        : _GK208;  // used by _GM107, _GM200, _GP100, _GP102
        GM10X &~ DISPLAYLESS                                : _GM107;  // used by _GM200
        GM20X &~ DISPLAYLESS                                : _GM200;
        GP100                                               : _GP100;
        GP10X...dPASCAL &~ (GP100 | DISPLAYLESS)            : _GP102;
        AMODEL | TEGRA | VOLTA... | DISPLAYLESS             : return;
    };

    /*! Programs the dynamic RRRB setting and enables dynamic RRRB */
    void memsysProgramDynamicRrrb(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        dMAXWELL...dVOLTA                                   : _GK104;
        dTURING &~ DFPGA                                    : _TU102;
        AMODEL | TEGRA | AMPERE...                          : return;
    };

    /*! Fermi: is mode possible? */
    NV_STATUS memsysFermiIsModePossible(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV5070_CTRL_FERMI_IS_MODE_POSSIBLE_INPUT *pInput, NV5070_CTRL_FERMI_IS_MODE_POSSIBLE_OUTPUT *pOutput) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        TEGRA | VOLTA...                                    :
        {
            pOutput->result = NV_TRUE;
            return NV_OK;
        }
        AMODEL                                              : return NV_OK;
    };

    /*! Print IMP debug info to debug spew */
    void memsysPrintImpDebugInfo(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return;
    };

    /*! Initializes fbimp input struct */
    NV_STATUS memsysIMPFermiInitInStruct(
        OBJGPU                                     *pGpu,
        MemorySystem                               *pMemorySystem,
        NV5070_CTRL_FERMI_IS_MODE_POSSIBLE_INPUT   *pIMPIn,
        NV5070_CTRL_IMP_DISP_DISP_OUTPUT           *pIMPDispOut) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | VOLTA...                           : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Calculates bandwidth required for a stream, on all IMP clock domains */
    void memsysImpCalculateChannelResourceUse(
        OBJGPU                                  *pGpu,
        MemorySystem                            *pMemorySystem,
        NV_MEMORY_LAYOUT                         channelMemoryLayout,
        NV_SUPER_SAMPLE                          superSamplingMode,
        NvU32                                    bytesPerPixel,
        NvU32                                    surfaceWidth,
        NvU32                                    linebufferLimit,
        NV5070_CTRL_FERMI_IMP_FB_INPUT          *pFbInput,
        PNV5070_IMP_FB_USAGE_VALUES              pValues,
        GF100_FB_IMP_BANDWIDTH                   bwTypeRequested) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        /* Initialize all fields of *pValues in STUB to silence used uninitialized warnings. */
        AMODEL | TEGRA | VOLTA...                           :
        {
            pValues->dramChip   = 0ULL;
            pValues->ltcBwUnit  = 0ULL;
            pValues->xbar       = 0ULL;
            pValues->sys        = 0ULL;
            pValues->iso        = 0ULL;
            pValues->fos        = 0ULL;
            pValues->awp        = 0ULL;
            pValues->rrrb       = 0ULL;
            NV_ASSERT_PRECOMP(0);
        };
    };

    /*! Returns latency on the FB pipe, to use in IMP calculations */
    void memsysGetUpdatedLatency(
        MemorySystem                             *pMemorySystem,
        NV5070_CTRL_FERMI_IS_MODE_POSSIBLE_INPUT *pInput,
        NV5070_FERMI_LATENCY                     *pLatency,
        NvU64                                    *awpLatency,
        NvU64                                    *rrrbLatency) = hal
    {
        dMAXWELL...GP100                                    : _GK104;  // used by _GP102, _GP106
        PASCAL &~ (TEGRA | GP100 | GP106)                   : _GP102;
        GP106                                               : _GP106;
        /* Initialize *awpLatency and *rrrbLatency in STUB to silence used uninitialized warnings. */
        AMODEL | TEGRA | VOLTA...                           :
        {
            *awpLatency  = 0ULL;
            *rrrbLatency = 0ULL;
            NV_ASSERT_PRECOMP(0);
        };
    };

    /*! Calculates latency on the FB pipe */
    void memsysGetLatency(
          MemorySystem                             *pMemorySystem,
          NV5070_CTRL_FERMI_IS_MODE_POSSIBLE_INPUT *pInput,
          NV5070_FERMI_LATENCY                     *pLatency,
          NvU64                                    *awpLatency,
          NvU64                                    *rrrbLatency) = hal
    {
        dMAXWELL...dPASCAL                                  : _GM107;
        /* Initialize *awpLatency and *rrrbLatency in STUB to silence used uninitialized warnings. */
        AMODEL | TEGRA | VOLTA...                           :
        {
            *awpLatency  = 0ULL;
            *rrrbLatency = 0ULL;
            NV_ASSERT_PRECOMP(0);
        };
    };

    /*! Calculates bandwidth required in various clock domains along the FB pipe */
    void memsysCalculateRequiredBandwidth(
        OBJGPU                                      *pGpu,
        MemorySystem                                *pMemorySystem,
        NV5070_CTRL_FERMI_IS_MODE_POSSIBLE_INPUT    *pInput,
        NV5070_CTRL_FERMI_IS_MODE_POSSIBLE_OUTPUT   *pOutput,
        GF100_FB_IMP_BANDWIDTH                       bwTypeRequested,
        NV5070_IMP_FB_USAGE_VALUES                  *pTotal) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | VOLTA...                           : return;
    };

    /*! Calculates FB IMP bandwidth */
    void memsysImpCalculateBandwidth(
        OBJGPU                                      *pGpu,
        MemorySystem                                *pMemorySystem,
        NV5070_CTRL_FERMI_IS_MODE_POSSIBLE_INPUT    *pInput,
        NV5070_CTRL_FERMI_IS_MODE_POSSIBLE_OUTPUT   *pOutput,
        NV5070_IMP_FB_USAGE_VALUES                  *pTotal,
        NV5070_FERMI_MIN_CLOCKS                     *pMinClocks,
        GF100_FB_IMP_BANDWIDTH                       bwTypeRequested,
        NvBool                                       bIncludeLUT) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | VOLTA...                           : return;
    };

    /*! Calculates FB bandwidth and latency for all perf levels */
    NV_STATUS memsysImpStateLoad(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GV100... &~ DISPLAYLESS                             : _GV100;
        AMODEL | TEGRA | ...PASCAL | DISPLAYLESS            : return NV_OK;
    };

    /*! Cleans up after memsysImpStateLoad */
    void memsysImpStateUnload(MemorySystem *pMemorySystem) = hal
    {
        GV100... &~ DISPLAYLESS                             : _GV100;
        AMODEL | TEGRA | ...PASCAL | DISPLAYLESS            : return;
    };

    /*! Helper function which calculates FB bandwidth and latency for one perf level */
    NV_STATUS memsysImpStateLoadHelper(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32, NvU64 clockFreqHz[], NvU32 bytesPerClockX1000[], NvU32) = hal
    {
        GV100... &~ DISPLAYLESS                             : _GV100;
        AMODEL | TEGRA | ...PASCAL | DISPLAYLESS            : return NV_OK;
    };

    /*! Calculates BW domain pipe widths, and AWP and RRRB capacities */
    void memsysImpGetByteMultipliers(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32  bytesPerClockX1000[], NvU32 *pAwpBytes, NvU32 *pBytesPerRrrbBlock, NvU32 *pRrrbBytes) = hal
    {
        GV100... &~ DISPLAYLESS                             : _GV100;
        AMODEL | TEGRA | ...PASCAL | DISPLAYLESS            : return;
    };

    /*! Read latency constants from dev_imp.ref defines */
    NV_STATUS memsysImpGetLatencyClocks(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU64 clockFreqHz[], NvU32 latencyClocks[], NvU32 *pLatencyConstantNs) = hal
    {
        dVOLTA &~ DISPLAYLESS                               : _GV100;  // used by _TU102
        dTURING... &~ DISPLAYLESS                           : _TU102;
        AMODEL | TEGRA | ...PASCAL | DISPLAYLESS            : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Selects the required RRRB entries for the given perf level */
    void memsysImpSelectRrrbSetting(MemorySystem *pMemorySystem, NvU32 minPerfLevel) = hal
    {
        dVOLTA...dTURING &~ DISPLAYLESS                     : _GV100;
        AMODEL | TEGRA | ...PASCAL | AMPERE... | DISPLAYLESS : return;
    };

    /*! Get num lines fetched for BL memory */
    NvU32 memsysGetNumLinesFetchedForBLMemory(MemorySystem *pMemorySystem) = hal
    {
        MAXWELL...                                          : _GK104;
        AMODEL    | T234D...                                : return 0;
    };

    /*! Read latency constants for memory type G6 and G6X from dev_imp.ref defines */
    void memsysImpGetG6xLatencyClocks(MemorySystem *pMemorySystem, NvU64 clockFreqHz[], NvU32 latencyClocks[], NvU32 *pLatencyConstantNs) = hal
    {
        dTURING &~ DISPLAYLESS                              : _TU102;
        dAMPERE... &~ (DISPLAYLESS | dADA)                  : _GA102;
        dADA &~ DISPLAYLESS                                 : _AD102;
        AMODEL | TEGRA | ...dVOLTA | DISPLAYLESS            : return;
    };

    /*! Read latency constant for sysclk */
    void memsysImpGetLatSysclkComp(MemorySystem *pMemorySystem, NvU32 *pSysclkLatencyComp) = hal
    {
        dTURING &~ DISPLAYLESS                              : _TU102;
        dAMPERE... &~ (DISPLAYLESS | dADA)                  : _GA102;
        dADA &~ DISPLAYLESS                                 : _AD102;
        AMODEL | TEGRA | ...dVOLTA | DISPLAYLESS            : return;
    };

    /*! Read latency constant for xbarclk */
    void memsysImpGetLatXbarclkComp(MemorySystem *pMemorySystem, NvU32 *pXbarclkLatencyComp) = hal
    {
        dTURING... &~ (DISPLAYLESS | dADA)                  : _TU102;
        dADA &~ DISPLAYLESS                                 : _AD102;
        AMODEL | TEGRA | ...dVOLTA | DISPLAYLESS            : return;
    };

    /*! Calculates the available bandwidth guaranteed by the FB at the given p-state */
    void memsysImpGetAvailableBandwidth(OBJGPU *pGpu, MemorySystem *pMemorySystem, PNV5070_CTRL_FERMI_IS_MODE_POSSIBLE_INPUT, PNV5070_IMP_FB_USAGE_VALUES) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | VOLTA...                           : return;
    };

    /*! Calculates the resource usage to fetch the specified bytes of data */
    void memsysImpCalcNominalFetchUsage(OBJGPU *pGpu, MemorySystem *pMemorySystem, PNV5070_CTRL_FERMI_IS_MODE_POSSIBLE_INPUT, NvU32, PNV5070_IMP_FB_USAGE_VALUES) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | VOLTA...                           : return;
    };

    /*! Calculates the nominal max fetch rate from the max usage and the fetch usage */
    NvU64 memsysImpCalcNominalMaxFetchRate(OBJGPU *pGpu, MemorySystem *pMemorySystem, PNV5070_CTRL_FERMI_IS_MODE_POSSIBLE_INPUT, PNV5070_IMP_FB_USAGE_VALUES, PNV5070_IMP_FB_USAGE_VALUES) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | VOLTA...                           : return 0;
    };

    /*! Calculate tXSR value for ASR */
    NvU32 memsysAsrCalcTxsr(MemorySystem *pMemorySystem, NvBool bDllOn, NvU32 partitionIndex) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Read DRAM timing register */
    NV_STATUS memsysASRReadDramTiming(OBJGPU *pGpu, MemorySystem *thisFb, PASRDRAMTIMING pDramTiming ) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...                                     : _GK104;
            AMODEL | TEGRA                                  : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Write DRAM timing register */
    NV_STATUS memsysASRWriteDramTiming(OBJGPU *pGpu, MemorySystem *thisFb, PASRDRAMTIMING pDramTiming ) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...                                     : _GK104;
            AMODEL | TEGRA                                  : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Read DRAM ASR register */
    NV_STATUS memsysASRReadDramASR(OBJGPU *pGpu, MemorySystem *thisFb, PASRDRAMASR pDramASR ) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...                                     : _GK104;
            AMODEL | TEGRA                                  : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Write DRAM ASR register */
    NV_STATUS memsysASRWriteDramASR(OBJGPU *pGpu, MemorySystem *thisFb, PASRDRAMASR pDramASR ) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...                                     : _GK104;
            AMODEL | TEGRA                                  : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Initialize ASR wakeup */
    NV_STATUS memsysASRInitWakeup(OBJGPU *pGpu, MemorySystem *thisFb) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Read current asr threshold setting */
    NvU32 memsysReadAsrThreshold(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Set asr threshold */
    void memsysSetAsrThreshold(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Enable MSCG */
    NV_STATUS memsysMscgEnable(OBJGPU *pGpu, MemorySystem *pMemorySystem, PNV5070_CTRL_STUTTER_FEATURES_OUTPUT pIMPMSCGOut) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | VOLTA...                           : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Disable MSCG */
    void memsysMscgDisable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool bBlocking) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | VOLTA...                           : return;
    };

    /*! Allow MSCG to be considered in IMP calculations */
    NV_STATUS memsysAllowMSCG(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 pstateIndex, NvBool bEnable) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Is MSCG allowed to be considered in IMP calculations */
    NvBool memsysIsMSCGAllowed(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 pstateIndex) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_FALSE); }
    };

    /*! Compute WCK training delay */
    NvU64 memsysIMPASRGetExitDelayGDDR5(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV5070_CTRL_FERMI_IS_MODE_POSSIBLE_INPUT*, NvBool) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | VOLTA...                           : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Calculates the maximum LUT fetch bandwidth supported by the FB at the given p-state */
    NvU32 memsysCalculateMaxLutFetchBW(OBJGPU *pGpu, MemorySystem *pMemorySystem, PNV5070_CTRL_FERMI_IS_MODE_POSSIBLE_INPUT) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | VOLTA...                           : return 0;
    };

    /*! Get max FBPs per xbar slice */
    NvU32 memsysGetMaxFbpsPerXbarSlice(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Returns MCLK limit at which MSCG is supported */
    NvU32 memsysGetMscgMclkLimit(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...dADA | IG000                             : _GM107;
        HOPPER... &~ IG000                                  : _GH100;
        AMODEL | TEGRA                                      : return 0;
    };

    /*! Initializes IMP DRAM timing related info */
    void memsysInitIMPDramTimingInfo(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV5070_CTRL_FERMI_IMP_FB_INPUT*, PFBRAMSETTINGS) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | VOLTA...                           : return;
    };

    /*! Return mclk switching time */
    NvU32 memsysGetMClkSwitchTime(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvBool) = hal
    {
        MAXWELL...PASCAL                                    : _GK104;
        AMODEL | VOLTA... | T234D...                        : return 0;
    };

    /*! Compute the time required to exit from precharge powerdown */
    NvU64 memsysIMPPrechargePowerdownGetExitDelayNs(MemorySystem *pMemorySystem, NV5070_CTRL_FERMI_IS_MODE_POSSIBLE_INPUT *) = hal
    {
        GM20X...dPASCAL &~ DISPLAYLESS                      : _GM200;
        AMODEL | TEGRA | ...GM10X | VOLTA... | DISPLAYLESS  : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Get bytes per clock for dram to fbp interface. */
    NvU32 memsysGetDramToFbpBytesPerClock(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dVOLTA                                              : _GV100;
        TU102...                                            : _TU102;
        AMODEL | TEGRA | ...PASCAL                          : return 0;
    };

    /*! Get bytes per clock for fbp to ltc interface */
    NvU32 memsysGetFbpToLtcBytesPerClock(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        dVOLTA                                              : _GV100;
        TU102...                                            : _TU102;
        AMODEL | TEGRA | ...PASCAL                          : return 0;
    };

    /*! Init old ram setting fields with VBIOS CONFIG0-9 settings */
    void memsysUpdateFbpaConfigRamSettings(OBJGPU *pGpu, MemorySystem *pMemorySystem, PFBRAMSETTINGS pRamSettings) = hal
    {
        dMAXWELL...GP100                                    : _GK104;  // used by _GP102, _TU102, _TU104, _GA100, _GH100
        GP10X...GV11X &~ GP100                              : _GP102;
        dTURING                                             : _TU102;
        dAMPERE | TEGRA_DGPU_ADA | IG000                    : _GA100;
        dADA &~ TEGRA_DGPU_ADA                              : _AD102;
        dHOPPER... &~ IG000                                 : _GH100;
        AMODEL | TEGRA                                      : return;
    };

    /*! Parse values from the row remapper register */
    void memsysParseRemapRegVals(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32*, NvU32*, NvU32*, NvU32*, NvBool*) = hal
#define HAL_MAPPING_TEMPLATE_REMAP_REG_VAL(stub_expr)                        \
    {                                                                        \
        GA100                                               : _GA100;        \
        GA10X...AD10X &~ GA100                              : _GA102;        \
        dHOPPER...                                          : _GH100;        \
        ~GA10X... | AD102F                                  : stub_expr      \
    }
    HAL_MAPPING_TEMPLATE_REMAP_REG_VAL( STUB_RETURN( /* void */ ) );

    /*! Read the remap register value */
    NV_STATUS memsysGetRemapRegVal(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32*, NvU32, NvU32, NvU32, NvU32, NvU32) = hal
    HAL_MAPPING_TEMPLATE_REMAP_REG_VAL( STUB_RETURN(NV_ERR_NOT_SUPPORTED) );

    /*! Create REMAP_WR register value */
    NV_STATUS memsysCreateRemapWrRegVal(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32*, NvU32, NvU32, NvU32, NvU32, NvU32) = hal
    HAL_MAPPING_TEMPLATE_REMAP_REG_VAL( STUB_RETURN(NV_ERR_NOT_SUPPORTED) );

    /*! Create REMAP_RD register value */
    NV_STATUS memsysCreateRemapRdRegVal(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32*, NvU32, NvU32, NvU32, NvU32, NvU32) = hal
    HAL_MAPPING_TEMPLATE_REMAP_REG_VAL( STUB_RETURN(NV_ERR_NOT_SUPPORTED) );

    /*! Calc pfb timing */
    NV_STATUS memsysCalcPFBTiming(OBJGPU *pGpu, MemorySystem *pMemorySystem, void *pHalTiming, NvU32 MClk, NvU32 updateCurrFbSettings) = hal
    {
        dMAXWELL...GP100                                    : _GK104;  // used by _GP102, _GP108
        GP102...GP107                                       : _GP102;  // used by _GP108
        dPASCAL &~ GP100...GP107                            : _GP108;
        /* Initialize fields of pHalTiming in STUB to silence used uninitialized warnings. */
        AMODEL | TEGRA | dVOLTA...                          :
        {
            PFBHALTIMING_FERMI pTiming  = (PFBHALTIMING_FERMI) pHalTiming;

            pTiming->flags              = 0U;
            pTiming->VDDP_MODE          = 0U;
            pTiming->CALGROUP_VDDP_MODE = 0U;
            pTiming->LVAUXC             = 0U;
            NV_ASSERT_PRECOMP(0);
            return NV_ERR_NOT_SUPPORTED;
        };
    };

    /*! Calculate the register settings needed to disable / enable DRAM bank grouping. */
    void memsysCalcPFBTimingForBankGrouping(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 partGroupId, NvU32 mclkFreqKHzTarget, NvU32 *pConfig3) = hal
    {
        GM10X                                               : _GK104;
        GM20X...dPASCAL                                     : _GM200;
        AMODEL | TEGRA | dVOLTA...                          : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Read EMRS BA field */
    void memsysReadEmrsBa(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32 *, NvU32 *) = hal
    {
        (MAXWELL | GP100) &~ TEGRA                          : _GK104;
        PASCAL... &~ (TEGRA | GP100)                        : _GP102;
        AMODEL | TEGRA                                      : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Calculate MRS, EMRS */
    NV_STATUS memsysCalcMRS_EMRS(OBJGPU *pGpu, MemorySystem *pMemorySystem, void *pHalTiming) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | dVOLTA...                          : return NV_OK;
    };

    /*! Program FBPA HW config for a specific MCLK frequency */
    NV_STATUS memsysSetFbpaConfig(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 mclkKhz) = hal
    {
        dMAXWELL                                            : _GK104;
        dPASCAL                                             : _GP10X;
        AMODEL | TEGRA | dVOLTA...                          : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Dram page stride */
    NvU32 memsysDramPageStride(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return 0;
    };

    /*! Get fbpa count */
    NV_STATUS memsysGetFBPACount(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *fbpas) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get misc dram configuration properties */
    NV_STATUS memsysGetDramProperties(OBJGPU *pGpu, MemorySystem *pMemorySystem, PFBDRAMPROPERTIES) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...                                     : _GK104;
            AMODEL | TEGRA                                  : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Get misc dram configuration properties for given partition */
    NV_STATUS memsysGetDramPartitionProperties(OBJGPU *pGpu, MemorySystem *pMemorySystem, PFBDRAMPROPERTIES, NvU32 fbPartition) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Service for handling FB interrupts */
    NvV32 memsysServiceFBPA(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        ...MAXWELL &~ TEGRA                                             : _GK104;
        dPASCAL                                                         : _GP100;  // used by _GV100
        dVOLTA                                                          : _GV100;
        dTURING...dADA &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)  : _TU102;
        dHOPPER... &~ IG000                                             : _GH100;
        AMODEL | TEGRA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000     : return 0;
    };

    /*! Creates the pattern buffer to be used during link-training */
    NV_STATUS memsysCreateLTPatternInfoBuffer(OBJGPU *pGpu, MemorySystem *pMemorySystem, LTPATTERN_TYPE, GDDR3LT_TYPE, NvU32, NvU32, NvU32, NvU8* ) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Provides the size and alignment for the buffer used for link-training */
    NV_STATUS memsysGetLinkTrainingBufferSize(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32*, NvU32* ) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Register GDDR5 link training event handler with PMU */
    void memsysRegisterGddr5PmuEventHandler(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return;
    };

    /*! Build sequence to poll for link training completion */
    NV_STATUS memsysBuildLinkTrainingPollForCompletionSeq(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT, NvU32 timeoutUs) = hal
    {
        dMAXWELL | GP100                                    : _GK104;
        GP10X... &~ GP100                                   : _GP102;
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Free link training buffer resources */
    NV_STATUS memsysDestroyLinkTrainingBuffer(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_OK;
    };

    /*! Get calibration lock failed */
    NV_STATUS memsysGetCalibrationLockFailed(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV2080_CTRL_FB_GET_CALIBRATION_LOCK_FAILED_PARAMS *pGCLF) = hal
    {
        dMAXWELL... &~ (GP100 | GV100 | GA100 | GH100 | GB10X)  : _GK104;
        GP100                                                   : _GP100;
        GV100 | GA100 | GH100 | GB10X                           : _GV100;
        AMODEL | TEGRA                                          :
        {
            pGCLF->driveStrengthRiseCount = 0;
            pGCLF->driveStrengthFallCount = 0;
            pGCLF->driveStrengthTermCount = 0;
            pGCLF->slewStrengthRiseCount  = 0;
            pGCLF->slewStrengthFallCount  = 0;
            return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Handles writing TRAINING_CMD for single/dual subpartition parts */
    NV_STATUS memsysSeqWriteTrainingCmdReg(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT, NvU32) = hal
    {
        dMAXWELL | GP100                                    : _GK104;
        dPASCAL &~ GP100                                    : _GP102;
        AMODEL | TEGRA | dVOLTA...                          : return NV_OK;
    };

    /*! Write a skinny partition register */
    void memsysWriteSkinnyPartitionReg(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT, NvU32 addr, NvU32 data) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Read a per-partition register by partition index */
    NvU32 memsysReadPerPartitionReg(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 addr, NvU32 partIdx) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0xFFFFFFFF); }
    };

    /*! Get the TESTCMD entry values for GDDR5 */
    void memsysGetSelfRefreshEntryValsGddr5(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *pEntry1, NvU32 *pEntry2) = hal
    {
        dMAXWELL...dVOLTA                                   : _GK104;
        /* Initialize *pEntry1 and *pEntry2 in STUB to silence used uninitialized warnings. */
        AMODEL | TEGRA | dTURING...                         :
        {
            *pEntry1 = 0U;
            *pEntry2 = 0U;
            NV_ASSERT_PRECOMP(0);
        };
    };

    /*! Enter DRAM self-refresh with or without sequencer */
    void memsysEnableSelfRefresh(OBJGPU *pGpu, MemorySystem *pMemorySystem, OBJSEQ*) = hal
    {
        dMAXWELL...dVOLTA                                   : _GK104;
        AMODEL | TEGRA | dTURING...                         : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Get shift mask for FBIO->FBP mapping */
    NV_STATUS memsysGetFBIOShiftMask(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *pFbioShiftMask) = hal
    {
        dMAXWELL...                                         : _GM107;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Return FBPA unicast/multicast address space stride */
    NvU32 memsysStride(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL                                            : _GK104;
        dPASCAL...                                          : _GP100;
        AMODEL | TEGRA                                      : return 0;
    };

    /*! Calculate settings to enable/disable the Memory DLL/PLL. */
    NV_STATUS memsysCalcMRS_EMRS_MemoryDllPll(OBJGPU *pGpu, MemorySystem *pMemorySystem, void *pHalTiming, NvU32) = hal
    {
        GM10X | GM20X | GP100                               : _GK104;  // used by _GP102
        dPASCAL &~ GP100                                    : _GP102;
        AMODEL | TEGRA | dVOLTA...                          : return NV_OK;
    };

    /*! Load any needed initial RD/WR CRC settings. */
    void memsysLoadRdWrCRC(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL | GP100                                     : _GK104;
        AMODEL | TEGRA | GP102...                           : return;
    };

    /*! Set the correct Source Index of shadow regs for given MCLK Freq */
    void memsysSetSrcIdxForShadowRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem, OBJSEQ*, PSEQSCRIPT, NvU32, NvBool) = hal
    {
        dMAXWELL...dVOLTA                                   : _GK104;
        AMODEL | TEGRA | dTURING...                         : return;
    };

    /*! Get link training patterns if appropriate */
    void memsysLinkTrainingPreInit(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...                                     : _GK104;
            AMODEL | TEGRA                                  : return;
        }
    };

    /*! Sets the trianing data pointer */
    NV_STATUS memsysWriteTrainingPatternPtrDp(OBJGPU *pGpu, MemorySystem *pMemorySystem, OBJSEQ*, NvU32, NvU32) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Generates and Loads the fb link training pattern to registers */
    NV_STATUS memsysLoadTrainingPattern(OBJGPU *pGpu, MemorySystem *pMemorySystem, PFBLTBUFFERINFO, NvU32) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Build a PMU sequence for running the link training that must be done at every MCLK switch. */
    void memsysBuildPerSwitchMemoryLinkTrainingSeq(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT, NvBool) = hal
    {
        dMAXWELL | dPASCAL                                  : _GM107;
        AMODEL | TEGRA | dVOLTA...                          : return;
    };

    /*! Build GDDR5 specific PMU sequence for running the link training that must be done at every MCLK switch. */
    void memsysBuildPerSwitchMemoryLinkTrainingSeqGddr5(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT, NvBool) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | dVOLTA...                          : return;
    };

    /*! Build a PMU sequence for running the address training that must be done at every MCLK switch. */
    void memsysBuildAddressTrainingSeqGddr5(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | dVOLTA...                          : return;
    };

    /*! Setup the training control register prior to link training. */
    void memsysSetTrainingCtrl(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT) = hal
    {
        dMAXWELL | GP100                                    : _GK104;
        GP10X... &~ GP100                                   : _GP102;
        AMODEL | TEGRA                                      : return;
    };

    /*! Set some PFB timing prior to freq change */
    NV_STATUS memsysSetPFBTimingBefFreq(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT, void *pHalTiming) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | dVOLTA...                          : return NV_OK;
    };

    /*! Writes the specifc MRS regs */
    void memsysSetMrsRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT, void *pProgMClkArgs, NvU32 mrsOffset) = hal
    {
        dMAXWELL | GP100                                    : _GK104;  // used by _GP102
        dPASCAL &~ GP100                                    : _GP102;
        AMODEL | TEGRA | dVOLTA...                          : return;
    };

    /*! Writes the MRS/EMRS regs */
    NV_STATUS memsysSetMRS_EMRS(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT, void *pProgMClkArgs) = hal
    {
        __disabled__                                        : _GK104;  // used by _GM107
        dMAXWELL | dPASCAL                                  : _GM107;
        AMODEL | TEGRA | dVOLTA...                          : return NV_OK;
    };

    /*! Update NV_PFB_FBPA_FBIO_VTT_CNTL value based on current value and timings */
    void memsysUpdateFbioVttCntl(OBJGPU *pGpu, MemorySystem *pMemorySystem, void *, NvU32 *) = hal
    {
        dMAXWELL | GP100                                    : _GK104;
        (AMODEL | TEGRA | GP10X...) &~ GP100                : return;
    };

    /*! Set Fbpa registers */
    void memsysSetFbpaRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT, void *pHalTiming) = hal
    {
        dMAXWELL...GP100                                    : _GK104;
        dPASCAL &~ GP100                                    : _GP102;
        AMODEL | TEGRA | dVOLTA...                          : return;
    };

    /*! Set pfb timing */
    NV_STATUS memsysSetPFBTiming(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT, void *pHalTiming) = hal
    {
        dMAXWELL...GP100                                    : _GK104;  // used by _GP102
        dPASCAL &~ GP100                                    : _GP102;
        AMODEL | TEGRA | dVOLTA...                          : return NV_OK;
    };

    /*! Reads the Timing 10 Reftr value */
    NvU32 memsysReadTiming10Reftr(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        GM10X                                               : _GK104;
        GM20X...                                            : _GM200;
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Flushes the MRS/EMRS regs */
    NV_STATUS memsysFlushMRS_EMRS(OBJGPU *pGpu, MemorySystem *pMemorySystem, OBJSEQ*, PSEQSCRIPT, NvU32 *pFbpaCfg0) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | dVOLTA...                          : return NV_OK;
    };

    /*! Loads the shadow register scripts specified in the vbios */
    NV_STATUS memsysLoadShadowRegisterValues(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...GP100                                : _GK104;  // used by _GP102
            dPASCAL...dVOLTA &~ GP100                       : _GP102;
            AMODEL | TEGRA | dTURING...                     : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Prints the FB Ram Settings as specified in the vbios */
    void memsysPrintRamSettingsFromVBIOS(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...GP100                                    : _GK104;  // used by _GP102
        dPASCAL... &~ GP100                                 : _GP102;
        AMODEL | TEGRA                                      : return;
    };

#if RMCFG_FEATURE_ENABLED(PHYSICAL_RM)
    /*! Converts MC enum into descriptive string */
    const char * memsysGetMcName(OBJGPU *pGpu, MemorySystem *pMemorySystem, MCTYPE) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NULL;
    };
#endif // RMCFG_FEATURE_ENABLED(PHYSICAL_RM)

    /*! Get detailed edc counts */
    NV_STATUS memsysGetEdcCounts(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV90E1_CTRL_FB_GET_EDC_COUNTS_PARAMS *pStatus) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get per-partition EDC expected/actual CRC data */
    NV_STATUS memsysGetEdcCrcData(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV90E1_CTRL_FB_GET_EDC_CRC_DATA_PARAMS *pParams) = hal
    {
        dMAXWELL... &~ (GP100 | GV100 | GV11B | TU10X...)   : _GK104;
        AMODEL | TEGRA | GP100 | GV100 | GV11B | TU10X...   : return NV_ERR_NOT_SUPPORTED;
    };

#if RMCFG_FEATURE_ENABLED(PHYSICAL_RM)
    /*! Gets the corresponding MC register address */
    NvU32 memsysGetMcReg(OBJGPU *pGpu, MemorySystem *pMemorySystem, MCTYPE mcType, NvU32 addr) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      :
        {
            return addr;
        }
    };
#endif // RMCFG_FEATURE_ENABLED(PHYSICAL_RM)

    /*! Get high FBvddqwar MClk */
    NvU32 memsysGetHighFbvddqWarMClk(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 targetMClk, NvU32 *pFlags) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | dVOLTA...                          : return 0;
    };

    /*! Lookup FBPA broadcast/unicast/multicast register address */
    NvU32 memsysRegAddress(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32) = hal
    {
        dMAXWELL                                            : _GK104;
        dPASCAL...                                          : _GP100;
        AMODEL | TEGRA                                      : return 0;
    };

    /*! Power down/up different components in FB pads. */
    void memsysToggleDllPowerDowns(OBJGPU *pGpu, MemorySystem *pMemorySystem, TRAININGDELAYDEVICE, NvU32*, NvBool, NvBool, NvBool, NvBool bEnableInterpolator, NvBool bDisablePowerDowns) = hal
    {
        dMAXWELL | GP100                                    : _GK104;
        dPASCAL &~ GP100                                    : _GP102;
        AMODEL | TEGRA | dVOLTA...                          : return;
    };

    /*! Enable strong 40 ohm driver pullup. */
    void memsysToggle40OhmPullup(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32*, NvU32*, NvBool) = hal
    {
        dMAXWELL | GP100                                    : _GK104;
        dPASCAL &~ GP100                                    : _GP102;
        AMODEL | TEGRA | dVOLTA...                          : return;
    };

    /*! Setup the VREF range (if applicable) and termination mode. */
    void memsysSetVrefRangeAndTerminationMode(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32*, NvU32, NvBool, NvBool, NvBool) = hal
    {
        dMAXWELL | GP100                                    : _GK104;
        dPASCAL &~ GP100                                    : _GP102;
        AMODEL | TEGRA | dVOLTA...                          : return;
    };

    /*! Set the CDB VAUXC level */
    void memsysSetCDBVauxcLevelAndPwrdwnCtrl(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT pSeqScript, NvU32 cdbVauxc, NvBool bCdbPwrd) = hal
    {
        dMAXWELL...GP100                                    : _GK104;
        dPASCAL &~ GP100                                    : _GP102;
        AMODEL | TEGRA | dVOLTA...                          : return;
    };

#if RMCFG_FEATURE_ENABLED(PHYSICAL_RM)
    /*! Program WCK termination */
    void memsysToggleWCKtermination(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 fbTimingFlag2, NvU32 fbCfg0, MCLKSOURCEMODE mclkSrc, NvBool b8WckPads, NvU32 *pMrs3) = hal
    {
        dMAXWELL | GP100                                    : _GK104;
        dPASCAL &~ GP100                                    : _GP102;
        AMODEL | TEGRA | dVOLTA...                          : return;
    };
#endif // RMCFG_FEATURE_ENABLED(PHYSICAL_RM)

    /*! Carry out DDLL Calibration */
    void memsysDigDllCalibSDDR34(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT pSeqScript, void *pHalTiming, NvU32 *pFbioCfgPwrd, NvBool bEnableDigDllCalib) = hal
    {
        dMAXWELL...GP107                                    : _GK104;  // used by _GP108
        GP108... &~ dVOLTA...                               : _GP108;
        AMODEL | TEGRA | dVOLTA...                          : return;
    };

    /*! Init fbpa count */
    void memsysInitFBPACount(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Is Mclk Ok2switch is supported or not */
    NvBool memsysIsMclkOkToSwitchSupported(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 headsActiveCount) = hal
    {
        MAXWELL...PASCAL                                    : _GK104;
        AMODEL | VOLTA... | T234D...                        : return NV_FALSE;
    };

    /*! Service for handling EDC interrupts for a given partition */
    void memsysEdcServicePartition(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvV32, NvU32) = hal
    {
        dMAXWELL... &~ (GP100 | GV100 | GV11B | TU10X...)   : _GK104;
        AMODEL | TEGRA | GP100 | GV100 | GV11B | TU10X...   : return;
    };

    /*! Prepare for fb_clamp signal to be asserted */
    NV_STATUS memsysPreGc6Clamp(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...dVOLTA &~ (GV100 | GV11B)                : _GK104;
        GV100                                               : _GV100;
        AMODEL | TEGRA | GV11B | dTURING...                 : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Prepare for GPU power-off after fb_clamp signal is asserted */
    NV_STATUS memsysPostGc6Clamp(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...dVOLTA                                   : _GK104;
        AMODEL | TEGRA | dTURING...                         : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Get edc max error deltas */
    NV_STATUS memsysGetEdcMaxDeltas(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV90E1_CTRL_FB_GET_EDC_MAX_DELTAS_PARAMS *pParams) = hal
    {
        dMAXWELL... &~ (GP100 | GV100 | GV11B | TU10X...)   : _GK104;
        AMODEL | TEGRA | GP100 | GV100 | GV11B | TU10X...   : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Insert the sequencer opcodes to fill WCK_DDLL to a certain value */
    void memsysBuildWckDdllFillSeq(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT, NvU32 value) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | dVOLTA...                          : return;
    };

    /*! Set the WCKB_TX_PWRD value in CFG_PWRD */
    void memsysSetWckbTxPwrdValue(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *pCfgPwrd, NvBool bEnable) = hal
    {
        dMAXWELL...dPASCAL                                  : _GK104;
        AMODEL | TEGRA | dVOLTA...                          : return;
    };

    /*! Checks whether WR Training is required for given MCLK */
    NV_STATUS memsysIsWrTrainingReqForMclkFreq(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvBool*) = hal
    {
        dMAXWELL...                                         : _GM107;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Number of channels/subpartitions per partition */
    NV_STATUS memsysGetNumOfChnPerPartition(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *numChnPerPartition) = hal
    {

        KERNEL_ONLY                                     : STUB_ASSERT_AND_RETURN(NV_ERR_NOT_SUPPORTED)
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL                                    : _GK104;
            dPASCAL...                                  : _GP102;
            AMODEL | TEGRA                              : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Get the TESTCMD entry values for SDDR3 */
    void memsysGetSelfRefreshEntryValsSddr3(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *pEntry1, NvU32 *pEntry2) = hal
    {
        dMAXWELL...dVOLTA                                   : _GK104;
        /* Initialize *pEntry1 and *pEntry2 in STUB to silence used uninitialized warnings. */
        AMODEL | TEGRA | dTURING...                         :
        {
            *pEntry1 = 0U;
            *pEntry2 = 0U;
            NV_ASSERT_PRECOMP(0);
        };
    };

    /*! Get RAM timing data corresponding to the specified mclk */
    PFBRAMSETTINGS memsysGetRamTimingTable(MemorySystem *pMemorySystem, NvU32, NvU32) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NULL;
    };

    /*! Patch MemorySystem::FbRamSettings for bug 1321962. */
    NV_STATUS memsysPatchFbRamSettings(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 numLevels) = hal
    {
        GM206                                               : _GM206;
        ~GM206                                              : return NV_OK;
    };

    /*! Calc CCDS & CCDL timing */
    NV_STATUS memsysCalcCCDSTiming(OBJGPU *pGpu, MemorySystem *pMemorySystem, void*, NvU32) = hal
    {
        dMAXWELL...                                         : _GM107;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Run SDDR4 Geardown sequence in 2T Mode */
    NV_STATUS memsysSddr4GeardownSequence(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GM107;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Perform pre-initialization of SDDR4 specific datastructure before MCLK Switch */
    NV_STATUS memsysSddr4PreMclkSwitchInit(OBJGPU *pGpu, MemorySystem *pMemorySystem, void*) = hal
    {
        dMAXWELL | dPASCAL                                  : _GM107;
        AMODEL | TEGRA | VOLTA...                           : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Set SDDR4 RDV_OFFSET to 1 if extended QUSE flag is set */
    void memsysSetSddr4RdvOffset(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool bExtendedQuse) = hal
    {
        dMAXWELL | dPASCAL                                  : _GM107;
        AMODEL | TEGRA | VOLTA...                           : return;
    };

    /*! Increase GPU current while Switching FbVddq to reduce the FbVddq settle time. Bug 1253278, Bug 1339909 */
    NvBool memsysIncreaseCurrentFbvddqSwitch(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT, NvU32, NvU32 *) = hal
    {
        dMAXWELL...dPASCAL                                  : _GM107;
        AMODEL | TEGRA | VOLTA...                           : return NV_FALSE;
    };

    /*! Sets NV_PFB_FBPA_GENERIC_MRS7_ADR_GDDR5_VDD_RANGE */
    void memsysSetGddr5VddRange(OBJGPU *pGpu, MemorySystem *pMemorySystem, void*) = hal
    {
        dMAXWELL | dPASCAL                                  : _GM107;
        AMODEL | TEGRA | VOLTA...                           : return;
    };

    /*! Read memory size of a partition */
    NvU32 memsysGetPartitionMemorySize(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 fbpaIndex) = hal
    {
        GM20X... | GM10X                                    : _GM200;
        AMODEL | TEGRA                                      : return 0;
    };

    /*! Programs various settings necessary for precharge powerdown, and enables it */
    void memsysPrechargePowerdownSetupAndEnable(OBJGPU *pGpu, MemorySystem *pMemorySystem, OBJISOHUB *pIsohub, PNV5070_CTRL_STUTTER_FEATURES_OUTPUT pIMPASROut, NvU32 numActiveHeads) = hal
    {
        GM20X...                                            : _GM200;
        AMODEL | TEGRA | ...GM10X                           : return;
    };

    /*! Disables precharge powerdown and restores non-PP register setting values */
    void memsysPrechargePowerdownTearDownAndDisable(OBJGPU *pGpu, MemorySystem *pMemorySystem, OBJISOHUB *pIsohub) = hal
    {
        GM20X...                                            : _GM200;
        AMODEL | TEGRA | ...GM10X                           : return;
    };

    /*! Program cmd fifo depth for perf (higher pstates) or IMP latency (lower pstates) */
    void memsysProgramCmdFifoDepth(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        (GM206 | dPASCAL...dVOLTA) &~ DISPLAYLESS           : _GM200;
        (AMODEL | TEGRA | dMAXWELL | TURING... | DISPLAYLESS) &~ GM206           : return;
    };

    /*! Check and Set if FB address training is again required */
    NV_STATUS memsysConfigureAddressTrainingIfRequired(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        GM204 | dPASCAL                                     : _GM204;
        ~(GM204 | dPASCAL)                                  : return NV_OK;
    };

    /*! Changes the row-to-row delay used for the given Pstate number to the provided value */
    NV_STATUS memsysSetRrdForPstate(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 rrd, NvU32 pstateNum) = hal
    {
        dPASCAL                                             : _GP100;
        ~dPASCAL                                            : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Modifies the NV_PFB_FBPA_DIR_CFG0_READ_LIMIT values used for the given Pstate number */
    NV_STATUS memsysSetReadLimitForPstate(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU8 readLimit, NvU32 pstateNum) = hal
    {
        dPASCAL                                             : _GP100;
        ~dPASCAL                                            : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Modifies the NV_PFB_FBPA_DIR_CFG0_WRITE_LIMIT values used for the given Pstate number */
    NV_STATUS memsysSetWriteLimitForPstate(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU8 writeLimit, NvU32 pstateNum) = hal
    {
        dPASCAL                                             : _GP100;
        ~dPASCAL                                            : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Determine whether half FBPA mode (aka 32-bit mode) is enabled. */
    NvBool memsysIsHalfFBPAEnabled(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                                         : return NV_FALSE;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            PASCAL... &~ (TEGRA | GP100 | GV11B | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)           : _GP102;
            AMODEL | TEGRA | ...MAXWELL | GP100 | GV11B | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000    : return NV_FALSE;
        }
    };

    /*! Determine whether half FBPA mode (aka 32-bit mode) is enabled for the given FBPA. */
    NvBool memsysIsHalfFBPAEnabledForFBPA(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 fbpaIdx) = hal
    {
        KERNEL_ONLY                                                                                 : return NV_FALSE;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            PASCAL...VOLTA &~ (TEGRA | GP100 | GV11B) | dAMPERE... &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)  : _GP102;
            dTURING                                                                                                 : _TU102;
            AMODEL | TEGRA | ...MAXWELL | GP100 | GV11B | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000                : return NV_FALSE;
        }
    };

    /*! Determine whether half FBPA mode is enabled for any active FBPA. */
    NvBool memsysIsHalfFBPAEnabledForActiveFBPA(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return NV_FALSE;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            PASCAL... &~ (TEGRA | GP100)                    : _GP102;
            AMODEL | TEGRA | ...MAXWELL | GP100             : return NV_FALSE;
        }
    };

    /*! Count the number of active subpas */
    void memsysInitSubpaCount(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GP102... &~ (TEGRA | DFPGA)                         : _GP102;
        AMODEL | TEGRA | ...GP100 | DFPGA                   : return;
    };

    /*! Get number of active subpas */
    NV_STATUS memsysGetSubpaCount(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *pNumSubpas) = hal
    {
        GP102... &~ TEGRA                                   : _GP102;
        AMODEL | TEGRA | ...GP100                           : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Re-calibrate the clock pad */
    void memsysReCalibrateClkPad(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT) = hal
    {
        GP10X &~ GP100                                      : _GP102;
        ~GP10X | GP100                                      : return;
    };

    /*! Force a cal code update in the clock pad */
    void memsysForceClkCalCodeUpdate(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT) = hal
    {
        GP10X &~ GP100                                      : _GP102;
        ~GP10X | GP100                                      : return;
    };

    /*! Switch the clock drive mode to VML/CML */
    void memsysSwitchClkDrvMode(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT, NvU8 ckDrvMode, NvU8 wckDrvMode) = hal
    {
        dPASCAL &~ GP100                                    : _GP102;
        AMODEL | TEGRA | MAXWELL | GP100 | VOLTA...          : return;
    };

    /*! Insert an appropriate delay after CLK/WCK TX_PWRD is set to disable */
    void memsysInsertTxPwrdDelay(OBJGPU *pGpu, MemorySystem *pMemorySystem, OBJSEQ*, PSEQSCRIPT) = hal
    {
        GP102...GP106                                       : _GP102;
        dPASCAL &~ GP100...GP106                            : _GP107;
        AMODEL | TEGRA | MAXWELL | GP100 | VOLTA...          : return;
    };

    /*! Set the correct Cmd Source Index of shadow regs for given MCLK Freq */
    void memsysSetCmdSrcIdxForShadowRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem, OBJSEQ*, PSEQSCRIPT, NvU32, NvBool) = hal
    {
        dPASCAL...dVOLTA &~ GP100                           : _GP102;
        AMODEL | TEGRA | ...dMAXWELL | GP100 | dTURING...   : return;
    };

    /*! Program L2 sector promotion on GDDR5X */
    void memsysProgramL2SectorPromotion(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT pSeqScript, NvBool bG5xMode) = hal
    {
        dPASCAL &~ GP100                                    : _GP102;
        AMODEL | TEGRA | ...GM20X | GP100 | dVOLTA...       : return;
    };

#if RMCFG_FEATURE_ENABLED(PHYSICAL_RM)
    /*! Program RD/WR CRC settings. */
    void memsysProgramRdWrCRC(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT pSeqScript, void *pHalTiming, NvU32 *pMrs4, MCLKSOURCEMODE mclkSourceModeRequested, MCLKSOURCEMODE mclkSourceModeCurrent) = hal
    {
        GP102... &~ dVOLTA...                               : _GP102;
        AMODEL | TEGRA | ...GM20X | GP100 | dVOLTA...       : return;
    };
#endif // RMCFG_FEATURE_ENABLED(PHYSICAL_RM)

    /*! Initialize any settings related to the LTC BW Limiter register. */
    void memsysInitLTCBwLimiter(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        PASCAL &~ (TEGRA | GP100)                           : _GP102;
        AMODEL | TEGRA | ...GM20X | GP100 | VOLTA...        : return;
    };

#if RMCFG_FEATURE_ENABLED(PHYSICAL_RM)
    /*! Program the LTC BW Limiter register settings. */
    void memsysProgramLTCBwLimiter(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT pSeqScript, void *pHalTiming, NvU32 *pLTCBwLimiter, MCLKSOURCEMODE mclkSourceModeRequested, MCLKSOURCEMODE mclkSourceModeCurrent) = hal
    {
        PASCAL &~ (TEGRA | GP100)                           : _GP102;
        AMODEL | TEGRA | ...GM20X | GP100 | VOLTA...        : return;
    };
#endif // RMCFG_FEATURE_ENABLED(PHYSICAL_RM)

    /*! Set remaning pfb timing after MCLK is out of self refresh */
    void memsysSetTimingRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT, void *pHalTiming) = hal
    {
        dPASCAL &~ GP100                                    : _GP102;
        AMODEL | TEGRA | dMAXWELL...GP100 | dVOLTA...       : return;
    };

    /*! Program TMRS writes for Hynix 4 GB */
    void memsysProgramTmrsWrites(OBJGPU *pGpu, MemorySystem *pMemorySystem, PSEQSCRIPT pSeqScript, NvU32 mclkFreqKHz) = hal
    {
        GP102... &~ dVOLTA...                               : _GP102;
        AMODEL | TEGRA | ...GP100 | dVOLTA...               : return;
    };

    /*! Get fbio training caps */
    NV_STATUS memsysGetFbioTrainingCaps(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV208F_CTRL_FBIO_GET_TRAINING_CAPS_PARAMS *pGFTC) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      :
        {
            pGFTC->supported = 0;
            return NV_OK;
        }
    };

    /*! Initialize FBIO link training HW-specific resources */
    NV_STATUS memsysFbioTrainingInitHw(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_OK;
    };

    /*! Destroy FBIO link training HW-specific resources */
    void memsysFbioTrainingDestroyHw(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return;
    };

    /*! Setup FBIO Link Training experiment */
    NV_STATUS memsysSetupFbioTrainingExp(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV208F_CTRL_FBIO_SETUP_TRAINING_EXP_PARAMS *pSFTE) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Run FBIO link training experiment */
    NV_STATUS memsysRunFbioTrainingExp(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV208F_CTRL_FBIO_RUN_TRAINING_EXP_PARAMS *pRFTE) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Service for handling LTC interrupts */
    NvV32 memsysServiceLTC(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        ...MAXWELL                                          : _GK104;
        PASCAL | VOLTA                                      : _GP100;
        TURING...ADA | T234D... | IG000                     : _TU102;
        HOPPER... &~ IG000                                  : _GH100;
        AMODEL                                              : return 0;
    };

    /*! Set the L2 coherence probe filter to CLEAN */
    void memsysSetLTCProbeFilterClean(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        VOLTA...                                            : _GV100;
        ~VOLTA...                                           : return;
    };

    /*! Service for handling FBHUB interrupts */
    NvV32 memsysServiceFbHub(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        ...MAXWELL                                          : _GK104;
        AMPERE... | T234D...                                : _GA100;
        AMODEL | PASCAL...TURING                            : return 0;
    };

    /*! Get bus width */
    NV_STATUS memsysGetBusWidth(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *width) = hal
    {
        KERNEL_ONLY                                         : STUB_ASSERT_AND_RETURN(NV_ERR_NOT_SUPPORTED)
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            (TEGRA | MAXWELL...) &~ GP102...                : _GK104;  // used by _GP102
            GP102...dADA | IG000                            : _GP102;  // used by _GH100
            HOPPER... &~ IG000                              : _GH100;
            AMODEL                                          : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Get SMC Partition bus width */
    NV_STATUS memsysGetPartitionBusWidth(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *pWidth, NvHandle hClient) = hal
    {
        (dAMPERE... | tAMPERE...)                           : _GA100;
        (MAXWELL...TURING | TEGRA | AMODEL) &~ (tAMPERE...) : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get fbp count */
    NV_STATUS memsysGetFBPCount(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *fbps) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Initialize the translation table from HW DDR modes to SW RAM types. */
    void memsysInitTableRamTypeFromDDRMode(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM10X                                               : _GM107;
        GM20X                                               : _GM200;  // used by _GP100, _GP102, _TU102, _GA102
        GP100                                               : _GP100;  // used by _GP102, _TU102, _GA102
        (GP10X...dVOLTA) &~ GP100                           : _GP102;  // used by _TU102, _GA102
        dTURING | GA100                                     : _TU102;  // used by _GA102
        (dAMPERE...dADA & ~GA100) | IG000                   : _GA102;  // used by _GH100
        HOPPER... &~ IG000                                  : _GH100;
        AMODEL | TEGRA                                      : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Init RAM type */
    NV_STATUS memsysInitRamType(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : _VGPUSTUB;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            __disabled__                                    : _GK104;  // used by _GM107, _GP102
            dMAXWELL...GP100                                : _GM107;  // used by _GP102
            dPASCAL... &~ GP100                             : _GP102;
            TEGRA                                           : _T194;
            AMODEL                                          : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Load hw prod Vals */
    void memsysLoadHwProdVals(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL... &~ (GV11B | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) : _GM107;
        TEGRA | GV11B | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000          : _GV11B;
        AMODEL                                                              : return;
    };

    /*! Load BLCG/SLCG prod Vals */
    void memsysSubSystemClockGatingSet(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...  &~ (GV11B | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | GH100 | GB10X)    : _GM107;
        GH100 | GB10X                                                                           : _GH100;
        TEGRA | GV11B | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000                              : _GV11B;
        AMODEL                                                                                  : return;
    };

    /*! Load hw ltc prod Vals */
    void memsysLoadHwLtcProdVals(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM20X                                           : _GM200;
            dPASCAL...dVOLTA &~ (GP102 | GV11B)             : _GP100;  // used by _GP102
            GP102                                           : _GP102;
            TURING                                          : _TU102;
            GA100                                           : _GA100;
            GA10X &~ (GA100 | TEGRA_DGPU_AMPERE)            : _GA102;
            default                                         : return;
        }
    };

    /*! Sets the Recirculate bit during ASR enable / disable */
    void memsysAsrSetRecirculate(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        dMAXWELL...dTURING                                  : _GM107;
        AMODEL | TEGRA | AMPERE...                          : return;
    };

    /*! Allow ASR to be considered in IMP calculations */
    void memsysAllowASR(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool bAllow) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return;
    };

    /*! Is ASR allowed to be considered in IMP calculations */
    NvBool memsysIsASRAllowed(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_FALSE); }
    };

    /*! Set ASR efficiency threshold */
    NV_STATUS memsysSetASREfficiencyThreshold(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 pstateIndex, NvU32 efficiencyThreshold) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get ASR efficiency threshold */
    NV_STATUS memsysGetASREfficiencyThreshold(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 pstateIndex, NvU32 *pASREfficiencyThreshold) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! ASR notify event */
    void memsysAsrNotifyEvent(OBJGPU *pGpu, MemorySystem *pMemorySystem, FB_ASR_EVENT) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dMAXWELL...dPASCAL                              : _GK104;
            AMODEL | TEGRA | VOLTA...                       : return;
        }
    };

    /*! Get partition mask */
    NV_STATUS memsysGetPartitionMask(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *partitionsMask) = hal
    {
        MAXWELL... | T234D...                               : _GM107;
        AMODEL                                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get FBP mask */
    NV_STATUS memsysGetFBPMask(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *fbpMask) = hal
    {
        MAXWELL... | T234D...                               : _GM107;
        AMODEL                                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get dram dual rank properties */
    void memsysGetDramDualRankProperties(OBJGPU *pGpu, MemorySystem *pMemorySystem, PFBDRAMPROPERTIES) = hal
    {
        dPASCAL...                                          : _GP100;
        AMODEL | ...MAXWELL | T194 | T234... | T234D...     : return;
    };

    /*! Set cache bypass mode */
    NV_STATUS memsysSetCacheBypassMode(OBJGPU *pGpu, MemorySystem *pMemorySystem, FB_CACHE_BYPASS_MODE) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            MAXWELL... | T234D...                           : _GK104;
            AMODEL                                          : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
        }
    };

    /*! Get L2 write mode */
    NV_STATUS memsysGetL2WriteMode(OBJGPU *pGpu, MemorySystem *pMemorySystem, FB_CACHE_WRITE_MODE *) = hal
    {
        dMAXWELL...                                         : _GK104;
        TEGRA                                               : _T194;
        AMODEL                                              : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Performs initialization operations for ASR and MSCG */
    void memsysAsrMscgInit(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...dVOLTA                                   : _GK104;
        dTURING...                                          : _TU102;
        AMODEL | TEGRA                                      : return;
    };

    /*! Disables MSCG for driver unload */
    void memsysMscgUnload(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dTURING...                                          : _TU102;
        AMODEL | TEGRA | ...VOLTA                           : return;
    };

    /*! Get the state of the L2 Bypass Mode. */
    void memsysGetL2BypassMode(OBJGPU *pGpu, MemorySystem *pMemorySystem, FB_CACHE_BYPASS_MODE*) = hal
    {
        VF                                                  : _VGPUSTUB;
        PF | UCODE : hal
        {
            MAXWELL... | T234D...                           : _GM107;
            AMODEL                                          : { NV_ASSERT_PRECOMP(0); }
        }
    };

    /*! Set the state of the L2 Bypass Mode. */
    void memsysSetL2BypassMode(OBJGPU *pGpu, MemorySystem *pMemorySystem, FB_CACHE_BYPASS_MODE) = hal
    {
        MAXWELL... | T234D...                               : _GM107;
        AMODEL                                              : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Perform RC in response to error corresponding to logical LTC, slice */
    NV_STATUS memsysLtcSliceErrorToSmcPartitionRecovery(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32) = hal
    {
        dAMPERE...                                          : _GA100;
        ~dAMPERE...                                         : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Record ecc exceptions */
    NV_STATUS memsysRecordEccExceptions(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 unit, NvU64 sbe, NvU64 dbe) = hal
    {
        dMAXWELL... &~ DFPGA                                : _GK104;
        AMODEL | TEGRA | DFPGA                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Reset ecc exception history  */
    NV_STATUS memsysResetEccExceptionHistory(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 unit) = hal
    {
        dMAXWELL... &~ DFPGA                                : _GK104;
        AMODEL | TEGRA | DFPGA                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get ecc status */
    NV_STATUS memsysGetEccStatus(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 unit, NV2080_CTRL_GPU_QUERY_ECC_UNIT_STATUS *pStatus) = hal
    {
        dMAXWELL... &~ DFPGA                                : _GK104;
        AMODEL | TEGRA | DFPGA                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get volatile DRAM and LTC ECC counts */
    NV_STATUS memsysGetEccDetailedCounts(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV2080_CTRL_ECC_GET_DETAILED_ERROR_COUNTS_PARAMS *) = hal
    {
        dMAXWELL...                                         : _GK104;
        ~dMAXWELL...                                        : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get volatile DRAM and LTC ECC counts */
    NV_STATUS memsysGetEccCounts(OBJGPU *pGpu, MemorySystem *pMemorySystem, ECC_ERROR_PARAMS *pEccErrors, NvBool) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get detailed ecc counts */
    NV_STATUS memsysGetEccCountsV1(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV90E1_CTRL_FB_GET_ECC_COUNTS_PARAMS *pStatus) = hal
    {
        dMAXWELL... &~ DFPGA                                : _GK104;
        AMODEL | TEGRA | DFPGA                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get detailed ecc counts */
    NV_STATUS memsysGetEccCountsV2(OBJGPU *pGpu, MemorySystem *pMemorySystem, NVA0E1_CTRL_FB_GET_ECC_COUNTS_PARAMS *) = hal
    {
        dMAXWELL                                            : _GK110;
        ~dMAXWELL                                           : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get detailed ecc counts */
    NV_STATUS memsysGetEccCountsV3(OBJGPU *pGpu, MemorySystem *pMemorySystem, NVC0E1_CTRL_FB_GET_ECC_COUNTS_PARAMS *) = hal
    {
        GP100 | GP102 | GP104                               : _GP100;
        ~(GP100 | GP102 | GP104)                            : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get the geometry of the FB ECC */
    NV_STATUS memsysGetEccGeometry(OBJGPU *pGpu, MemorySystem *pMemorySystem, NVC0E1_CTRL_FB_GET_ECC_COUNTS_PARAMS *) = hal
    {
        GP100                                               : _GP100;
        GP102                                               : _GP102;
        GP104                                               : _GP104;
        ~(GP100 | GP102 | GP104)                            : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get the error injection base address for a subpartition */
    void memsysGetEccErrInjectionAddr(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32 *, NvU32 *) = hal
    {
        dPASCAL...dADA &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)  : _GP100;
        HOPPER... &~ IG000                                              : _GH100;
        ~dPASCAL... | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000        : return;
    };

    /*! Setting the write kill or kill pointer causes an ECC error for accesses at a particular DRAM address */
    NV_STATUS memsysEccSetWriteKill(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV208F_CTRL_FB_ERROR_TYPE, NvU64, NvBool) = hal
    {
        dPASCAL...dADA &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)  : _GP100; // used by _GH100
        HOPPER... &~ IG000                                              : _GH100;
        ~dPASCAL... | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000        : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Checks if the DRAM ECC priv register is write enabled */
    NvBool memsysIsDramEccPrivWriteEnabled(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GP100                                               : _GP100;
        dPASCAL...dVOLTA &~ GP100                           : _GP102;
        dTURING... &~ GA100                                 : _TU102;  // used by _GA100
        GA100                                               : _GA100;
        ~dPASCAL...                                         : return NV_TRUE;
    };

    /*! Get detailed Dram ecc counts */
    NV_STATUS memsysGetDramEccCounts(OBJGPU *pGpu, MemorySystem *pMemorySystem, NVA0E1_CTRL_FB_GET_DRAM_ECC_COUNTS_PARAMS *pStatus) = hal
    {
        GM20X...                                            : _GK110;
        ~GM20X...                                           : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get detailed LTC (layer 2 cache) ecc counts */
    NV_STATUS memsysGetLtcEccCounts(OBJGPU *pGpu, MemorySystem *pMemorySystem, NVA0E1_CTRL_FB_GET_LTC_ECC_COUNTS_PARAMS *pStatus) = hal
    {
        GP100 | GV100 | GV11B | TU10X...                    : _GK110;
        ~(GP100 | GV100 | GV11B | TU10X...)                 : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get addresses of single-bit errors */
    NV_STATUS memsysGetSbeAddresses(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV90E1_CTRL_FB_GET_SBE_ADDRESSES_PARAMS *pStatus) = hal
    {
        dMAXWELL... &~ DFPGA                                : _GK104;
        AMODEL | TEGRA | DFPGA                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get addresses of double-bit errors */
    NV_STATUS memsysGetDbeAddresses(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV90E1_CTRL_FB_GET_DBE_ADDRESSES_PARAMS *pStatus) = hal
    {
        dMAXWELL... &~ DFPGA                                : _GK104;
        AMODEL | TEGRA | DFPGA                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get the latest DRAM RBC(Row/Bank/Column) addresses which had an ECC event */
    NV_STATUS memsysGetLatestEccAddresses(OBJGPU *pGpu, MemorySystem *pMemorySystem, NVA0E1_CTRL_FB_GET_LATEST_ECC_ADDRESSES_PARAMS *pParams, NvU32) = hal
    {
        dMAXWELL...                                         : _GK110;
        ~dMAXWELL...                                        : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Unbind engine */
    NV_STATUS memsysUnbindEngine(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        MAXWELL...PASCAL                                    : _GK104;
        VOLTA...TURING                                      : _GV100;  // used by _GA100
        AMPERE...ADA | T234D...                             : _GA100;
        HOPPER...                                           : _GH100;
        AMODEL                                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Calculates and returns the GPU L2 cache size in bytes. */
    NvU32 memsysGetL2CacheSize(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : _VGPUSTUB;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            MAXWELL                                         : _GK104;
            PASCAL... | T234D...                            : _GP100;
            AMODEL                                          : return 0;
        }
    };

    /*! Do any prep work to get ready for full chip reset */
    NV_STATUS memsysPrepareForXVEReset(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL...VOLTA                                     : _GK104;
        ~MAXWELL...VOLTA                                    : return NV_OK;
    };

#if RMCFG_FEATURE_ENABLED(PROTOBUF)
    /*! Dumps Error Information */
    NV_STATUS memsysDumpEngineFunc(OBJGPU *pGpu, MemorySystem *pMemorySystem, PRB_ENCODER *pPrbEnc, NVD_STATE *pNvDumpState) = hal
    {
        GM10X                                               : _GM107;
        GM20X                                               : _GM200;
        dPASCAL...dADA | IG000                              : _GP100;
        dHOPPER... &~ IG000                                 : _GH100;
        AMODEL | TEGRA                                      : return NV_OK;
    };
#endif

    /*! Program floorsweeping registers */
    void memsysInitFSState(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : _VGPUSTUB;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM10X                                           : _GK208;
            TEGRA | GM20X...                                : _GM200;
            AMODEL                                          : return;
        }
    };

    /*! Validate FS State for FBP */
    NvBool memsysValidateFSStateFbp(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM20X  | PASCAL                                     : _GM200;
        default                                             : return NV_TRUE;
    };

    /*! Read and clear LTC interrupts for a given partition and slice */
    void memsysServiceLTCSlice(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 ltcVirtIndex, NvU32 slice) = hal
    {
        __disabled__                                        : _GF100;  // used by _GK104, _GK208, _GM200, _GV100
        __disabled__                                        : _GK104;  // used by _GK208
        GM10X                                               : _GK208;
        GM20X | GP10X | T21X | T18X                         : _GM200;  // used by _GV100
        VOLTA...ADA | T234D... | IG000                      : _GV100;  // used by _GH100
        HOPPER... &~ IG000                                  : _GH100;
        AMODEL                                              : return;
    };

    /*! Check ILLEGAL_ROP_ACCESS_PENDING intr */
    void memsysCheckIllegalRopAccessIntr(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 ltcVirtIndex, NvU32 slice, NvU32 ltcIntr, NvU32 *pLtcIntrWr) = hal
    {
        GM20X...dTURING | GA100 | T194                      : _GM200;
        (AMODEL | ...GM10X | GA10X... | T23X...) &~ GA100   : return;
    };

    /*! Check ILLEGAL_COMPSTAT or CBC_OUTSIDE_SAFE_SIZE intr */
    void memsysCheckCompstatOrCBCIntr(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 ltcVirtIndex, NvU32 slice, NvU32 ltcIntr, NvU32 *pLtcIntrWr) = hal
    {
        default                                             : _GF100;
        HOPPER... | TEGRA_DGPU_ADA                          : _GH100;
        AMODEL                                              : return;
    };

    /*! Determine how many partitions have upper memory */
    NvU32 memsysGetUpperMemCount(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        TEGRA                                               : _GK104;
        GM10X                                               : _GK110;
        GM20X...dVOLTA &~ GV11B                             : _GM200;
        GV11B                                               : _GV11B;
        AMODEL | dTURING...                                 : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Set the upper mem count with the number of partitions that have upper memory. */
    NV_STATUS memsysSetUpperMemCount(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        GM20X                                               : _GM200;
        GP10X...dVOLTA &~ GV11B                             : _GP100;
        TEGRA | GV11B                                       : _GV11B;
        AMODEL | ...GM10X | dTURING...                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Determine the starting address of the upper memory address range for mixed-density / mixed-mode. */
    NvU64 memsysGetUpperMemAddress(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...dVOLTA                                   : _GM107;
        AMODEL | TEGRA | dTURING...                         : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Set the given upper mem partition field with the given logical partition. */
    NV_STATUS memsysSetUpperMemPart(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32) = hal
    {
        GM20X...dVOLTA &~ GV11B                             : _GM200;
        AMODEL | TEGRA | ...GM10X | GV11B | dTURING...      : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Initialize the register fields related to setting up the upper range (if any). */
    NV_STATUS memsysSetUpperMem(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU64*, NvU32, NvU64, NvU64, NvU32*) = hal
    {
        GM20X...dVOLTA                                      : _GM200;
        AMODEL | TEGRA | ...GM10X | dTURING...              : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Destroy the buffer for upper mem LTC tracking */
    void memsysTearDownUpperMem(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM20X...dVOLTA                                      : _GM200;
        AMODEL | TEGRA | ...GM10X | dTURING...              : return;
    };

    /*! Get ramcfg */
    NV_STATUS memsysGetRamCfg(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *pRamCfg) = hal
    {
        dMAXWELL...                                         : _GK104;
        TEGRA                                               : _T194;
        AMODEL                                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Save GC6 global context to reserved FB buffer for IFR-PMU bootstrap */
    NV_STATUS memsysSaveGc6CtxBuffer(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Invalidate all GC6 global contexts in FB */
    NV_STATUS memsysInvalidateGc6CtxBuffers(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...dVOLTA                                   : _GK104;
        dTURING...                                          : return NV_OK; // HW scubber takes care of upper 256MB
        AMODEL | TEGRA                                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Get per-LTC (L2) configuration parameters. */
    void memsysGetL2Params(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *, NvU32 *, NvU32 *, NvU32 *) = hal
    {
        GM10X                                               : _GK208;
        GM20X                                               : _GM200;
        PASCAL... | T234D...                                : _GP100;
        AMODEL                                              : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Get the L2 interrupt status register for a given ltc and slice. */
    void memsysGetL2IntrStatusForLTCAndSlice(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32*) = hal
    {
        MAXWELL... | T234D...                               : _GM107;
        AMODEL                                              : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Get the L2 INTR2 interrupt status register for a given ltc and slice. */
    void memsysGetL2Intr2StatusForLTCAndSlice(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32*) = hal
    {
        VOLTA... | T234D...                                 : _GV100;
        AMODEL | ...PASCAL                                  : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Get the L2 INTR3 interrupt status register for a given ltc and slice. */
    void memsysGetL2Intr3StatusForLTCAndSlice(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32*) = hal
    {
        VOLTA... | T234D...                                 : _GV100;
        AMODEL | ...PASCAL                                  : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Set the L2 interrupt status register for a given ltc and slice. */
    void memsysSetL2IntrStatusForLTCAndSlice(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32) = hal
    {
        MAXWELL... | T234D...                               : _GM107;
        AMODEL                                              : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Set the L2 INTR2 interrupt status register for a given ltc and slice. */
    void memsysSetL2Intr2StatusForLTCAndSlice(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32) = hal
    {
        VOLTA... | T234D...                                 : _GV100;
        AMODEL | ...PASCAL                                  : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Set the L2 INTR3 interrupt status register for a given ltc and slice. */
    void memsysSetL2Intr3StatusForLTCAndSlice(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32) = hal
    {
        VOLTA... | T234D...                                 : _GV100;
        AMODEL | ...PASCAL                                  : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Flush all L2 Rams and Caches using the ELPG flush */
    NV_STATUS memsysFlushL2AllRamsAndCaches(OBJGPU *pGpu, MemorySystem *pMemorySystem, PRMTIMEOUT) = hal
    {
        MAXWELL... | T234D...                               : _GM107;
        AMODEL                                              : return NV_OK;
    };

    /*! Init the fb in cache only mode */
    NV_STATUS memsysPreInitCacheOnly(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL... | T234D...                               : _GM107;
        AMODEL                                              : return NV_OK;
    };

    /*! Set FB & L2 registers for the given large page size. */
    void memsysSetLargePageSize(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM10X                                           : _GM107;
            TEGRA | GM20X...                                : _GM200;
            AMODEL                                          : { NV_ASSERT_PRECOMP(0); }
        }
    };

    /*! Setup how MMU computes the comp tag line. */
    void memsysSetMmuCompTagLineMode(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM20X...dVOLTA | T194                           : _GM200;
            AMODEL | GM10X | dTURING... | T23X...           : return;
        }
    };

    /*! Save FB & L2 registers used to configure MMU and page size. */
    void memsysSaveMmuAndPageSizeControls(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM10X                                           : _GM107;
            TEGRA | GM20X...                                : _GM200;
            AMODEL                                          : { NV_ASSERT_PRECOMP(0); }
        }
    };

    /*! Restore FB & L2 registers used to configure MMU and page size. */
    void memsysRestoreMmuAndPageSizeControls(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM10X                                           : _GM107;
            TEGRA | GM20X...                                : _GM200;
            AMODEL                                          : { NV_ASSERT_PRECOMP(0); }
        }
    };

    /*! Set L2 registers for zero FB. */
    void memsysSetL2ForZeroFb(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool, NvBool) = hal
    {
        MAXWELL... | T234D...                               : _GM107;
        AMODEL                                              : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Set FB & L2 registers for the given number of active FBPs. */
    void memsysSetNumActiveFbps(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        GM10X                                               : _GM107;
        AMODEL | TEGRA | GM20X...                           : return;
    };

    /*! Save Active LTCS and LTCS2 registers */
    void memsysSaveActiveLTCRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM20X                                               : _GM200;
        ~GM20X                                              : return;
    };

    /*! Restore Active LTCS and LTCS2 registers */
    void memsysRestoreActiveLTCRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM20X                                               : _GM200;
        ~GM20X                                              : return;
    };

    /*! Assert that FB and L2 are idle. */
    NV_STATUS memsysForceIdle(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL... &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) : _GM107;
        AMODEL | TEGRA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Get the active FBPs, taking floorsweeping into account. */
    NvU32 memsysGetActiveFBPs(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM20X                                               : _GM200;
        PASCAL... | T234D...                                : _GP100;
        (AMODEL | ...GM10X)                                 : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Get the active FBIOs for the given FBP, taking floorsweeping into account. */
    NvU32 memsysGetActiveFBIOsForFBP(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU8) = hal
    {
        GM20X...                                            : _GM200;
        AMODEL | TEGRA | ...GM10X                           : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Get the active LTCs for the given FBP, taking floorsweeping into account. */
    NvU32 memsysGetActiveLTCsForFBP(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU8) = hal
    {
        GM10X                                               : _GK104;
        GM20X                                               : _GM200;
        PASCAL... | T234D...                                : _GP100;
        AMODEL                                              : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Get the active ROPs for the given FBP, taking floorsweeping into account. */
    NV_STATUS memsysGetActiveROPsForFBP(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 fbpIndex, NvU32 *pRopEnMask) = hal
    {
        ...TURING | GA100                                   : _GK104;
        (AMODEL | AMPERE... | T234D...) &~ GA100            : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Init FB MMU debug registers, mainly for sparse zero page support on GM20X */
    NV_STATUS memsysInitMmuDebugBuffer(OBJGPU *pGpu, MemorySystem *pMemorySystem, PMEMORY_DESCRIPTOR, PMEMORY_DESCRIPTOR) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            (TEGRA | GM20X...dVOLTA) &~ (GP100 | GV100)     : _GM200;  // used by _GP100
            GP100 | GV100 | TU10X...                        : _GP100;
            AMODEL | GM10X                                  : return NV_OK;
        }
    };

    /*! Programs the MMU debug buffer registers */
    NV_STATUS memsysWriteDebugBufferRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                                             : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GP100 | GV100 | TU10X | DFPGA                                               : _GP100;
            GA100                                                                       : _GA100;
            dAMPERE... &~ (GA100 | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | DFPGA)  : _GA102;
            (AMODEL | TEGRA | GM10X...dVOLTA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) &~ (GP100 | GV100 | DFPGA) : return NV_OK;
        }
    };

    /*! Gets the active BE count. */
    NvU32 memsysGetActiveBECount(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM10X                                               : _GK104;
        TEGRA | GM20X...                                    : _GM200;
        AMODEL                                              : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Gets the active LTC count. */
    NvU32 memsysGetActiveLTCCount(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        VF                                                  : return 1;
        PF | UCODE : hal
        {
            GM10X                                           : _GK104;
            GM20X | PASCAL...TURING | GA100                 : _GM200;
            (AMPERE... | T234D...) &~ GA100                 : _GA102;
            AMODEL                                          : return 0;
        }
    };

    /*! Gets the active LTS count. */
    NvU32 memsysGetActiveLTSCount(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        VF                                                  : return 1;
        PF | UCODE : hal
        {
            ...ADA | T234D... | IG000                       : _GK104;
            HOPPER... &~ IG000                              : _GH100;
            AMODEL                                          : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
        }
    };

    /*! Gets the LTS Per LTC count. */
    NvU32 memsysGetLTSPerLTCCount(POBJGPU pGpu, MemorySystem *pMemorySystem, NvU32 ltcIndex) = hal
    {
        VF                                                  : return 1;
        PF | UCODE : hal
        {
            GM10X                                           : _GK104;
            TEGRA | GM20X...dADA                            : _GM200;
            HOPPER...                                       : _GH100;
            AMODEL                                          : return 0;
        }
    };

    /*! Get the first global index of an LTS (slice) across all LTCs */
    NvU32 memsysGetFirstGlobalSliceIndex(POBJGPU pGpu, MemorySystem *pMemorySystem, NvU32 ltcIndex) = hal
    {
        ...ADA | T234D...                                   : _GA102;
        HOPPER...                                           : _GH100;
        default                                             : return 0;
    };

    /*! Get the channels per FBPA */
    NvU32 memsysGetChannelsPerFBPA(MemorySystem *pMemorySystem) = hal
    {
        HOPPER... &~ IG000                                      : _GH100;
        TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | tAMPERE    : _GA10B;
        default                                                 : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Gets the FBPA Per FBP count. */
    NvU32 memsysGetFBPAPerFBPCount(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM20X...                                            : _GM200;
        AMODEL | TEGRA | ...GM10X                           : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Get number of LTCs per FBP without floorsweeping */
    NvU32 memsysGetLTCPerFBPCount(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM10X                                               : _GK110;
        TEGRA | GM20X...                                    : _GM200;
        AMODEL                                              : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Sets up the MMU DEBUG dummy page size. */
    void memsysSetMmuDebugCtrlPageSize(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 dummyPageSize) = hal
    {
        KERNEL_ONLY                                                             : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM20X... &~ (GP100 | GV100 | GV11B | TU10X...)                              : _GM200;  // used by _GP100, _GA100, _GA102
            (GP100 | GV100 | TU10X | DFPGA)                                             : _GP100;
            GA100                                                                       : _GA100;
            dAMPERE... &~ (GA100 | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | DFPGA)  : _GA102;
            AMODEL | TEGRA | GV11B | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | GM10X : return;
        }
    };

    /*! Initialize various FB registers that SBIOS could not do. */
    void memsysPreInitForSbios(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            (MAXWELL... | T234D...) &~ GM10X                : _GM200;
            AMODEL | GM10X                                  : return;
        }
    };

    /*! Clear latest addresses in fermi fb info block */
    void memsysClearLatestEccAddresses(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dMAXWELL...                                         : _GK110;
        ~dMAXWELL...                                        : return;
    };

    /*! Enable/disable the use of NVLINK for peers in FBHUB */
    NV_STATUS memsysEnableNvlinkPeers(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvBool) = hal
    {
        GP100 | GV100                                       : _GP100;
        dTURING...                                          : _TU102;
        ~(GP100 | GV100 | TU10X...)                         : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! NVLINK peer register programming in FBHUB */
    NV_STATUS memsysProgramNvlinkPeers(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvBool) = hal
    {
        ((dTURING...dADA) & ~(GA10B | GA11B)) | IG000       : _TU102; // used by GH100
        HOPPER... &~ IG000                                  : _GH100;
        ~(TU10X...) | GA10B | GA11B                         : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Return nvlink peer enable value from the FBHUB register */
    NvBool memsysIsNvlinkPeerEnabled(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        ((PASCAL...ADA) & ~(GA10B | GA11B)) | IG000         : _GP100;
        HOPPER... &~ IG000                                  : _GH100;
        ~(PASCAL...) | GA10B | GA11B                        : return NV_FALSE;
    };

    /*! Enables the use of 47-bit peer addressing over NVLINK.  */
    void memsysEnableNvlinkComputePeerAddressing(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32*) = hal
    {
        dVOLTA...dTURING                                    : _GV100;
        dAMPERE...dADA | IG000                              : _GA100;
        HOPPER... &~ IG000                                  : _GH100;
        AMODEL | TEGRA | ...PASCAL                          : return;
    };

    /*! Enable/disable NVLINK in NISO HUB */
    NV_STATUS memsysEnableNvlinkInNisoHub(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        GP100 | GV100 | GV11B | TU10X...                    : _GP100;
        ~(GP100 | GV100 | GV11B | TU10X...)                 : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Initialize HSHUB floorsweeping related registers */
    void memsysLoadHshubFSRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC                          : hal
        {
            GP100 | GV100                                   : _GP100;
            TURING &~ DFPGA                                 : _TU102;
            (AMPERE | ADA | T234D... | IG000) &~ DFPGA      : _GA100;
            HOPPER... &~ (DFPGA | GH20X | IG000)            : _GH100; // Used by GH202
            GH20X                                           : _GH202;
            (AMODEL | ...VOLTA | DFPGA) &~ (GP100 | GV100)  : return;
        }
    };

    /*! Sets bottom and top of FB regions to set partitionable memory for SMC */
    NV_STATUS memsysSetPartitionableMem(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU64, NvU64, NvU64, NvU64*, NvU64*) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GA100                                               : _GA100;
            HOPPER... &~ (GH202 | IG000)                        : _GH100;
            default                                             : return NV_OK;
        }
    };

    /*! Update L2's LTCS Hshub config registers */
    NV_STATUS memsysUpdateLtcsHshubConfigRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GA100                                               : _GA100;
        ~GA100                                              : return NV_OK;
    };

    /*! Update FBHUB's Hshub config registers */
    NV_STATUS memsysUpdateFbHshubConfigRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 peerMask) = hal
    {
        GA100                                               : _GA100;
        dAMPERE...dADA &~ GA100 | IG000                     : _GA102;
        HOPPER... &~ IG000                                  : _GH100;
        ~(dAMPERE...)                                       : return NV_OK;
    };

    /*! Update HSMMU's Hshub config registers */
    NV_STATUS memsysUpdateHsmmuHshubConfigRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 peerMask) = hal
    {
        dAMPERE...dADA &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA)      : _GA100;
        HOPPER... &~ IG000                                          : _GH100;
        ~(dAMPERE...) | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000  : return NV_OK;
    };

    /*! Invalidate HSMMU conn_cfg registers for peers in given peer mask */
    NV_STATUS memsysInvalidateHsmmuPeerConfigRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 peerMask) = hal
    {
        dAMPERE...dADA &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | DFPGA)          : _GA100;
        ~dAMPERE...dADA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | DFPGA    : return NV_OK;
    };

    /*! Update HUBMMU's Hshub config registers */
    NV_STATUS memsysUpdateHubmmuHshubConfigRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 peerMask) = hal
    {
        dAMPERE...dADA | IG000                              : _GA100;
        HOPPER... &~ IG000                                  : _GH100;
        ~dAMPERE...                                         : return NV_OK;
    };

    /*! Update HSHUB MMU registers */
    NV_STATUS memsysUpdateHshubMMURegs(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                                     : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC                                      : hal
        {
            (GP100 | GV100 | TU10X) &~ DFPGA                                                                    : _GP100;
            GA100                                                                                               : _GA100;
            dAMPERE... &~ (GA100 | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | DFPGA)                          : _GA102;
            (AMODEL | TEGRA | ...VOLTA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | DFPGA) &~ (GP100 | GV100) : return NV_OK;
        }
    };

    /*! Returns the number of HSMMUs */
    NvU32 memsysGetHsmmuSize(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        (AMPERE... | T234D...) & ~(ADA)                          : _GA100;
        ...TURING | AMODEL | ADA                                 : return 0;
    };

    /*! Determine if given Peer ID is connected via Nvlink or PCIE */
    NvBool memsysIsNvlinkPeer(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 peerId) = hal
    {
        dAMPERE...dADA &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | DFPGA)                   : _GA100;
        HOPPER... &~ (DFPGA | IG000)                                                     : _GH100;
        AMODEL | TEGRA | ...TURING | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | DFPGA  : return NV_FALSE;
    };

    /*! Returns L2_EVICT_LAST cache_ops value */
    NvU32 memsysReadL2MaxWaysEvictLast(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GA100                                               : _GA100;
        ~GA100                                              : return 0;
    };

    /*! Configures L2_EVICT_LAST cache_ops */
    void memsysConfigL2EvictLast(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        GA100                                               : _GA100;
        ~GA100                                              : return;
    };

    /*! Invalidate *_PEER_CONNECTION_CFG registers in RM stateload */
    void memsysBug2519652PeerConfigWar(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GA100                                           : _GA100;
            ~GA100                                          : return;
        }
    };

    /*! Disable uGPU SUPER_EVICT to WAR HW bug (Sysmem/ATS only) */
    void memsysBug2599376EarlyWriteAckWar(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GA100 | GH100 | GB10X                               : _GA100;
        ~(GA100 | GH100 | GB10X)                            : return;
    };

    /*! Programs the GPU L2 in Raw Mode based on the input */
    void memsysProgramGpuInRawMode(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        AMPERE...ADA | T234D... | IG000                          : _GA100;
        AMODEL | ...TURING | (HOPPER... &~ IG000 )               : return;
    };

    /*! Is VPR possbile to be setup in RM */
    NvBool memsysIsVPRSetupPossibleFromRM(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return NV_FALSE;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM20X...dVOLTA | T194                           : _GM200;
            TURING                                          : _TU102;
            GA100                                           : _GA100;
            GA102... | T23X...                              : _GA102;
            AMODEL | ...GM10X                               : return NV_FALSE;
        }
    };

    /*! Disable Write through for fast clears and CE when L2 ECC is enabled */
    void memsysDisableWriteThruForFastClears(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GA100                                               : _GA100;
        ~GA100                                              : return;
    };

    /*! Returns the status of the HW scrubber - running/idle */
    NV_STATUS memsysGetScrubberStatus(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool *, NvU32 *, NvU64 *, NvU64 *, NvU64 *) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM206                                           : _GM206;
            dPASCAL...                                      : _GP100;
            (AMODEL | TEGRA | ...MAXWELL) &~ GM206          : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Waits for the HW scrbber to finish. */
    void memsysHandleHwScrubbing(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GP102...                                        : _GP102;
            AMODEL | TEGRA | ...GP100                       : return;
        }
    };

    /*! Initializes the maximum VPR boundaries */
    void memsysInitVprBounds(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dPASCAL...                                      : _GP100;
            AMODEL | TEGRA | ...MAXWELL                     : return;
        }
    };

    /*! Load the VPR scrubber binary which validates VPR scrubbing and releases VPR */
    void memsysHandleVprScrubbing(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GP102...                                        : _GP102;
            AMODEL | TEGRA | ...GP100                       : return;
        }
    };

    /*! Waits for the VPR scrubbing to finish */
    NV_STATUS memsysWaitForVPRScrubbingToFinish(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM206...                                        : _GM206;
            AMODEL | TEGRA | ...GM204                       : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Estimated time for HW scrubbing to complete. */
    NvU32 memsysGetScrubTimeoutUs(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return 0;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM206...                                        : _GM206;
            AMODEL | TEGRA | ...GM204                       : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
        }
    };

    /*! Returns VPR capability information */
    NV_STATUS memsysGetVprCaps(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU64 *, NvU64 *) = hal
    {
        GM206...                                            : _GM206;
        AMODEL | TEGRA | ...GM204                           : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Returns if VPR enabled */
    NvBool memsysIsVprEnabled(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        TU10X...dADA &~ TEGRA_DGPU_ADA                      : _TU10X;
        HOPPER... | TEGRA_DGPU_ADA                          : _GH100;
        AMODEL | ...dVOLTA | T194 | tAMPERE | T234D...      : return NV_FALSE;
    };

    /*! Reads VPR INFO register and update VPR_DESC with VPR range */
    NV_STATUS memsysGetCurrentVprRange(OBJGPU *pGpu, MemorySystem *pMemorySystem, PVPR_DESC) = hal
    {
        (T194 | GM206...dVOLTA) &~ TEGRA                    : _GM206;
        TU10X...                                            : _TU10X;
        AMODEL | TEGRA | ...GM204                           : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Read HW scratch registers and populate VPR capabilities */
    void memsysPopulateVprCapsInRM(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                                     : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GP10X &~ GP100                                                                    : _GP102;
            GV100... &~ (DFPGA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)                  : _GV100;
            AMODEL | TEGRA | ...GP100 | DFPGA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000    : return;
        }
    };

    /*! Reads UDE version and returns if GPU is VPR capable */
    NvBool memsysIsUDEVersionVprCapable(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        VOLTA &~ T194                                       : _GV100;
        AMODEL | ...PASCAL | TURING... | T194 | T234D...    : return NV_TRUE;
    };

    /*! Returns if VPR is locked and needed to be scrubbed */
    NvBool memsysIsVprScrubbingNeeded(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        KERNEL_ONLY                                         : return NV_FALSE;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GP102... &~ (TEGRA | DFPGA)                     : _GP102;
            AMODEL | TEGRA | ...GP100 | DFPGA               : return NV_FALSE;
        }
    };

    /*! Returns if we need to run scrubber binary for any WAR */
    NvBool memsysIsScrubberBinaryNeededForAnyWAR(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GP10X &~ GP100                                                                                 : _GP102;
        GV100 | TURING | GA102 | GA103 | GA104 | GA106 | GA107 | AD102 | AD103 | AD104 | AD106 | AD107 : _GV100;
        default                                                                                        : return NV_FALSE;
    };

    /*! Enable/disable display address remapper */
    NV_STATUS memsysEnableDisplayRemapper(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dPASCAL                                         : _GP100;
            ~dPASCAL                                        : return NV_OK;
        }
    };

    /*! Checks if system memory range fits in a single remapper */
    NV_STATUS memsysCheckDisplayRemapperRange(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU64, NvU64) = hal
    {
        dPASCAL                                             : _GP100;
        ~dPASCAL                                            : return NV_OK;
    };

    /*! Save Display Remapper registers */
    void memsysSaveDisplayRemapperRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dPASCAL                                         : _GP100;
            ~dPASCAL                                        : return;
        }
    };

    /*! Restore Display Remapper registers */
    void memsysRestoreDisplayRemapperRegs(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dPASCAL                                         : _GP100;
            ~dPASCAL                                        : return;
        }
    };

    /*! Add display remapping */
    NV_STATUS memsysAddDisplayRemapper(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU64, NvU64 *) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dPASCAL                                         : _GP100;
            ~dPASCAL                                        : return NV_OK;
        }
    };

    /*! Remove display remapping */
    NV_STATUS memsysRemoveDisplayRemapper(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU64 address, NvBool bRemapped) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dPASCAL                                         : _GP100;
            ~dPASCAL                                        : return NV_OK;
        }
    };

    /*! Initialize HSHUB HW CLock Gating i.e BLCG and SLCG */
    void memsysHshubClockGatingSet(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            TURING &~ DFPGA                                 : _TU102;
            (AMPERE | ADA | T234D...) &~ DFPGA              : _GA100;
            HOPPER... &~ DFPGA                              : _GH100;
            AMODEL | ...VOLTA | DFPGA                       : return;
        }
    };

    /*! Get OS ATS address ranges and flush to HW */
    NV_STATUS memsysInitAtsTargetAddressRangesUsingOsSuppliedValues(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        (GV100 | dAMPERE...) &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)                : _GV100;
        (AMODEL | TEGRA | ...TURING | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) &~ GV100  : return NV_OK;
    };

    /*! Get current HW ATS address range */
    NV_STATUS memsysGetAtsTargetAddressRange(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *, NvU32 *, NvU32 *, NvU32 *, NvU32 *, NvBool, NvU32) = hal
    {
        (GV100 | dAMPERE...) &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)                : _GV100;
        (AMODEL | TEGRA | ...TURING | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) &~ GV100  : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Set current HW ATS address range */
    NV_STATUS memsysSetAtsTargetAddressRange(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32, NvU32, NvU32, NvBool, NvU32) = hal
    {
        (GV100 | dAMPERE...) &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)                : _GV100;
        (AMODEL | TEGRA | ...TURING | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) &~ GV100  : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Determines if ATS LOCAL address range value is properly initialized */
    NvBool memsysIsAtsLocalTargetAddressRangeValid(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        (GV100 | dAMPERE...) &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)                : _GV100;
        (AMODEL | TEGRA | ...TURING | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) &~ GV100  : return NV_FALSE;
    };

    /*! Configures all ATS peers in the system */
    NV_STATUS memsysConfigureAtsPeers(OBJGPU *pGpu1, MemorySystem *pMemorySystem1, NvU32 peer1, OBJGPU *pGpu2, MemorySystem *pMemorySystem2, NvU32 peer2) = hal
    {
        (GV100 | dAMPERE...) &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)                : _GV100;
        (AMODEL | TEGRA | ...TURING | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) &~ GV100  : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Setup all ATS peers with a certain GPU */
    NV_STATUS memsysSetupAllAtsPeers(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        PHYSICAL_ONLY             : return NV_OK;
        KERNEL_ONLY | MONOLITHIC  : hal
        {
            GV100 | dAMPERE...                               : _GV100;
            ~(GV100 | dAMPERE...)                            : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Setup two ATS peers */
    NV_STATUS memsysSetupAtsPeers(OBJGPU *pGpu, MemorySystem *pMemorySystem, OBJGPU *pRemoteGpu) = hal
    {
        PHYSICAL_ONLY             : return NV_OK;
        KERNEL_ONLY | MONOLITHIC  : hal
        {
            GV100 | dAMPERE...                               : _GV100;
            ~(GV100 | dAMPERE...)                            : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Set bank group holdoff for GP100 4 high parts. */
    void memsysSetBankGroupHoldoffWar(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GP100                                               : _GP100;
        ~GP100                                              : return;
    };

    /*! Configure sysmem atomics */
    NV_STATUS memsysConfigureSysmemAtomics(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GV10X | TURING... | T194 | T23X...                  : _GV100;
        default                                             : return NV_OK;
    };

    /*! Program the default production atomics setting for sysmem access */
    void memsysConfigureDefaultSysmemAtomics(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GV100 | (TU10X...dADA) | IG000                      : _GV100;
        HOPPER... &~ (GH20X | IG000)                        : _GH100; // Used by GH202
        default                                             : return;
    };

    /*! Override the atomics setting for sysmem access from registry */
    NV_STATUS memsysRegistryOverrideSysmemAtomics(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GV10X                                                                   : _GV100;
        GV11B | T194                                                            : _GV11B;
        TURING                                                                  : _TU102;
        GA100                                                                   : _GA100;
        dAMPERE...dADA &~ (GA100 | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)  : _GA102;
        TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | T23X...                    : _GA10B;
        HOPPER... &~ (GH20X | IG000)                                            : _GH100; // Used by GH202
        GH20X                                                                   : _GH202;
        ~(TURING... | GV10X | GV11B | T194 | T234D...)                          : return NV_OK;
    };

    /*! Enables/disables CYA TSTG_SET_MGMT_1_SERIALIZE_AND_CACHE_VOL depending on NVLink SYSMEM enable */
    NV_STATUS memsysConfigureSerializeAndCacheVolWar(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        GV100                                               : _GV100;
        ~GV100                                              : return NV_OK;
    };

    /*! Gets the min and max possible temperatures of a HBM site */
    NV_STATUS memsysHBMSiteTempRangeGet(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvTemp *pNvTempMin, NvTemp *pNvTempMax) = hal
    {
        dVOLTA...                                           : _GV100;
        ~dVOLTA...                                          : return NV_OK;
    };

    /*! Get range of F24.8 temperature of the GDDR6/GDDR6X thermal sensor */
    NV_STATUS memsysSensorGDDR6XCombinedTempRangeGet(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU8 provIdx, NvTemp *pNvTempMin, NvTemp *pNvTempMax) = hal
    {
        GA10X... &~ (GA100 | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)                 : _GA102;
        AMODEL | TEGRA | ...TURING | GA100 | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000  : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get the total number of provider indices for GDDR6_X_COMBINED THERM_DEVICE */
    NvU8 memsysDeviceGDDR6XCombinedNumProvGet(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GA10X... &~ (GA100 | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)                 : _GA102;
        AMODEL | TEGRA | ...TURING | GA100 | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000  : return NV2080_CTRL_THERMAL_THERM_DEVICE_PROV__NUM_PROV_INVALID;
    };

    /*! Validate the repair address for HBM lane repair */
    NvBool memsysIsValidLaneRepairAddr(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        GP100                                               : _GP100;
        ~GP100                                              : return NV_FALSE;
    };

    /*! Check affected setting in memory script table for bug 1989210 */
    void memsysBug1989210MemScriptCheck(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM108                                               : _GM108;
        ~GM108                                              : return;
    };

    /*! Correct wrong setting in memory script table for bug 1989210 */
    void memsysBug1989210MemScriptWar(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32*) = hal
    {
        GM108                                               : _GM108;
        ~GM108                                              : return;
    };

    /*! Depending on vbios version, decide if alt binary is to be used */
    void memsysDetermineAltBinariesScrubberBug1998166(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        dVOLTA                                              : _GV100;
        ~dVOLTA                                             : return;
    };

    /*! Get the maximum allowed value of the kill pointer */
    NvU32 memsysGetEccControlWriteKillPtr1Max(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GP100 | GV100 | GA100 | GH100 | GB10X                                                               : _GP100;
        dPASCAL... &~ (GP100 | GV100 | GA100 | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | GH100 | GB10X)  : _GP102;
        AMODEL | ...MAXWELL | T194 | T234... | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | T234D...        : return 0;
    };

    /*! Bug 2144827 WAR */
    NV_STATUS memsysBug2144827War(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC  : hal
        {
            TU102 | TU104 | TU106                           : _TU102;
            ~(TU102 | TU104 | TU106)                        : return NV_OK;
        }
    };

    /*! Bug 2144827 WAR prologue */
    NV_STATUS memsysBug2144827WarPrologue(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC  : hal
        {
            TU102 | TU104 | TU106                           : _TU102;
            ~(TU102 | TU104 | TU106)                        : return NV_OK;
        }
    };

    /*! Apply Bug 2144827 WAR eplilogue */
    NV_STATUS memsysBug2144827WarEpilogue(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC  : hal
        {
            TU102 | TU104 | TU106                           : _TU102;
            ~(TU102 | TU104 | TU106)                        : return NV_OK;
        }
    };

    /*! Disable all NVLINK FB peers */
    NV_STATUS memsysDisableNvlinkPeers(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        TURING... | T234D...                                : _TU102;
        ~(TURING... | T234D...)                             : return NV_OK;
    };

    /*! Setup FBPA<->LTC map based on HW config */
    NV_STATUS memsysSetupFbpaLtcMap(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GA100 | G00X | GH100 | GB10X                         : _GA100;
        ~(GA100 | G00X | GH100 | GB10X)                      : return NV_OK;
    };

    /*! Destroy the LTC<->FBPA map */
    void memsysDestroyFbpaLtcMap(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GA100 | G00X | GH100 | GB10X                        : _GA100;
        ~(GA100 | G00X | GH100 | GB10X)                     : return;
    };

    /*! Setup LTC<->LTS map based on HW config */
    NV_STATUS memsysSetupLtcLtsMap(POBJGPU pGpu, MemorySystem *pMemorySystem) = hal
    {
        HOPPER...                                           : _GH100;
        default                                             : return NV_OK;
    };

    /*! Destroy the LTC<->LTS map */
    void memsysDestroyLtcLtsMap(POBJGPU pGpu, MemorySystem *pMemorySystem) = hal
    {
        HOPPER...                                           : _GH100;
        default                                             : return;
    };

    /*! Reads the active LTC mask fuse for an FBP */
    NvU32 memsysCheckFuseLTCMaskForFBP(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU8 fbpIdx) = hal
    {
        PASCAL...TURING | GA100                             : _GP100;
        (AMPERE... | T234D...) &~ GA100                     : _GA102;
        AMODEL | ...MAXWELL                                 : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Get the active LTSs for the given FBP */
    NvU32 memsysGetActiveLTSsForFBP(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU8) = hal
    {
        ...VOLTA | GA100 &~ T234D...                                                    : _GK104;
        TURING                                                                          : _TU102;
        AMPERE...ADA &~ (GA100 | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | T23X...)  : _GA102;
        HOPPER... & ~(TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | T23X...)             : _GH100;
        AMODEL | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | T23X...                   : return 0;
    };

    /*! Checks if FBPAs are in balanced config */
    NvBool memsysIsBalancedConfigEnabled(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        PASCAL... &~ (GH100 | GA100 | GB10X)                    : _GP102;
        AMODEL | ...MAXWELL | GH100 | GA100 | GB10X | T234D...  : return NV_FALSE;
    };

    /*! Returns the number of peers */
    NvU32 memsysGetNumPeers(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        (GA100 | HOPPER...) &~ (GH202 | DFPGA | IG000)                  : _GA100;
        (AMPERE | ADA | GH202 | T234D... | IG000) &~ (GA100 | DFPGA)    : _GA102;
        ...TURING | AMODEL | DFPGA                                      : return 0;
    };

    /*! Checks if the ECC address is in the current SMC partition */
    NvBool memsysIsAddressInSmcPartition(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV2080_CTRL_ECC_GET_LATEST_ECC_ADDRESSES_ADDRESS, NvU32) = hal
    {
        GA100 | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000      : _GA100;
        ~(GA100 | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)   : return NV_TRUE;
    };

    /*! Override tRP value only for the applicable SKUs. */
    NV_STATUS memsysTRPOverrideWar(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GV100                                               : _GV100;
        ~GV100                                              : return NV_OK;
    };

    /*! Handle PMC_ENABLE logic required when initializing FB */
    void memsysInitHandlePmcEnable(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        ...VOLTA                                            : _GK104;
        TURING... | T234D...                                : _TU102;
        AMODEL                                              : return;
    };

    /*! Checks FBPA fuse to determine 0FB state */
    void memsysInitZeroFb(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        PF_KERNEL_ONLY                                      : return;
        VF | PF_MONOLITHIC | UCODE : hal
        {
            PASCAL...TURING                                 : _GP100;
            AMODEL | ...MAXWELL | AMPERE... | T234D...      : return;
        }
    };

    /*! Invalidate and evict the L2 cache */
    NV_STATUS memsysL2InvalidateEvict(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 flags) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            MAXWELL... | T234D...                           : _GM107;
            AMODEL                                          : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Stop or restart FB interface */
    NV_STATUS memsysSetHwState(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        dMAXWELL...                                         : _GK104;
        AMODEL | TEGRA                                      : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Setup the VPR memory */
    NV_STATUS memsysSetupProtectedRegion(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM20X...GV10X                                   : _GM200;
            GV11B | T194 | (TURING... | T234D...) & ~GA100  : _GV11B;
            GA100                                           : _GA100;
            AMODEL | ...GM10X                               : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Commit the VPR region in HW */
    NV_STATUS memsysCommitProtectedRegion(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM20X...dVOLTA                                      : _GM200;
        TEGRA                                               : _T194;
        (AMODEL | dMAXWELL...) &~ GM20X...dVOLTA            : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Fetch the VPR info from GPU */
    NV_STATUS memsysFetchProtectedRegion(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        T194                                                : _T194;
        AMODEL | dMAXWELL... | T23X...                      : return NV_OK;
    };

    /*! Validate the VPR info from GPU with SW settings */
    NV_STATUS memsysValidateProtectedRegion(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM20X...dVOLTA | T194                               : _GM200;
        TU10X... | T23X...                                  : _TU102;
        AMODEL | ...GM10X                                   : return NV_OK;
    };

    /*! Destroy FBHALINFO carveout */
    void memsysDestroyProtectedRegion(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        TEGRA | GM20X...                                    : _GM200;
        AMODEL | ...GM10X                                   : return;
    };

    /*! Retrieves VPR CYA value overrides */
    NV_STATUS memsysGetProtectedRegionCyaOverride(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32*, NvU32*) = hal
    {
        #if  RMCFG_FEATURE_ENABLED(VERIF_ONLY_CONTROLS)
            TEGRA | GM20X...                                : _GM200;
        #endif
        default                                             : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Enables peer caching */
    NV_STATUS memsysConfigurePeerCaching(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        (VOLTA...ADA | T234D... | IG000) & ~(GA10B | GA11B)       : _GV100; // Used by GH202
        HOPPER... &~ (GH20X | IG000)                              : _GH100; // Used by GH202
        GH20X                                                     : _GH202;
        ~(VOLTA... | T234D...) | GA10B | GA11B                    : return NV_OK;
    };

    /*! Count compressible size */
    NvU64 memsysCountCompressibleSize(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return 0;
    };

    /*! Count largest free compressible size */
    NvU64 memsysCountLargestFreeCompressibleSize(MemorySystem *pMemorySystem) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : { NV_ASSERT_OR_RETURN_PRECOMP(0, 0); }
    };

    /*! Release reacquire compr */
    NV_STATUS memsysReleaseReacquireCompr(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool bRelease, FB_ALLOC_INFO *pFbAllocInfo) = hal
    {
        MAXWELL...                                          : _GK104;
        AMODEL | T234D...                                   : return NV_OK;
    };

    /*! Allocate compbit backing store */
    NV_STATUS memsysAllocateCompbitStore(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PF_MONOLITHIC | UCODE : hal
        {
            MAXWELL... &~ DFPGA | T234D...                  : _GK104;
            AMODEL | DFPGA                                  : return NV_OK;
        }
    };

    /*! Free compbit backing store */
    void memsysFreeCompbitStore(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL... &~ DFPGA | T234D...                      : _GK104;
        AMODEL | DFPGA                                      : return;
    };

    /*! Is compbit backing store */
    NvBool memsysIsCompbitStore(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU64) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_FALSE;
    };

    /*! Get compbit backing store info */
    NV_STATUS memsysGetCompbitStoreInfo(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV0080_CTRL_FB_GET_COMPBIT_STORE_INFO_PARAMS *) = hal
    {
        MAXWELL... &~ DFPGA | T234D...                      : _GK104;
        AMODEL | DFPGA                                      : return NV_OK;
    };

    /*! Get the maximum size supported for the compbit backing store */
    NvU64 memsysGetCompbitBackingStoreMaxSize(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GP102... &~ TEGRA                                   : _GP102;
        AMODEL | TEGRA | ...GP100                           : return 0;
    };

    /*! Gets the base-2 log of page size covered per compression tag */
    NvU32 memsysGetComprPageShift(MemorySystem *pMemorySystem) = hal
    {
        ...MAXWELL                                          : _GM107;
        PASCAL...TURING                                     : _GP100;  // used by _GA100
        AMPERE...                                           : _GA100;
        AMODEL | T234D...                                   : return 0;
    };

    /*! Alloc compr resources */
    NV_STATUS memsysAllocComprResources(OBJGPU *pGpu, MemorySystem *pMemorySystem, FB_ALLOC_INFO *, NvU64, NvU32, NvU32*, NvU32) = hal
    {
        MONOLITHIC : hal
        {
            MAXWELL...ADA | IG000                               : _GK104;
            HOPPER... &~ IG000                                  : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_INVALID_STATE); }
            AMODEL | T234D...                                   : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
        }
        KERNEL_ONLY | PHYSICAL_ONLY                             : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Init fbp count */
    void memsysInitFBPCount(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : { NV_ASSERT_PRECOMP(0); }
    };

    /*! Read CBC_PARAM register value */
    NvU64 memsysReadCbcParamReg(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        VF                                                  : return 0;
        PF | UCODE : hal
        {
            GM10X | GM20X                                   : _GM107;
            PASCAL...VOLTA                                  : _GP100;
            TURING... | T234D...                            : _TU102;
            AMODEL                                          : return 0;
        }
    };

    /*! Get compression bit backing store sizing parameters. */
    void memsysInitCompbitBsSizingParams(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        VF                                                  : return;
        PF | UCODE : hal
        {
            GM10X                                           : _GK104;
            GM20X                                           : _GM200;
            PASCAL                                          : _GP100;
            VOLTA                                           : _GV100;
            TURING... | T234D...                            : _TU102;
            AMODEL                                          : return;
        }
    };

    /*! Calculate compbit backing store */
    void memsysCalcCompbitBackingStoreSize(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU64) = hal
    {
        KERNEL_ONLY                                         : return;
        PF_MONOLITHIC | UCODE : hal
        {
            ...MAXWELL                                      : _GK104;
            PASCAL...TURING                                 : _GP100;  // used by _GA100
            AMPERE... | T234D...                            : _GA100;
            AMODEL                                          : return;
        }
    };

    /*! Calculate CBC_BASE register and write to HW */
    void memsysCalcAndSetCbcBase(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            (MAXWELL... |  T234D...) & ~GA100               : _GK104;
            GA100                                           : _GA100;
            AMODEL                                          : return;
        }
    };

    /*! Checks if the CBC has been validated by the MMU and is safe */
    NvBool memsysCbcIsSafe(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return NV_TRUE;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            TURING... | T234D...                            : _TU102;
            ~(TURING... | T234D...)                         : return NV_TRUE;
        }
    };

    /*! Set the compbit backing store post divide 2KB aligned base address. */
    void memsysSetCbcBase(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM10X                                           : _GM107;
            GM20X...dVOLTA &~ GV11B                         : _GM206;  // used by _T194
            GV11B | dTURING                                 : _GV11B;  // used by _T194, _GA100
            dAMPERE... | tAMPERE                            : _GA100;
            T194 | T234D...                                 : _T194;
            AMODEL                                          : return;
        }
    };

    /*! Creates Memory Descriptor for Compression backing store and sets the properties */
    NV_STATUS memsysCreateCbcMemdesc(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL...ADA | T234D...                            : _GK104; // used by _GH100
        HOPPER...                                           : _GH100;
        AMODEL                                              : return NV_OK;
    };

    /*! Clear compbit backing store comptag lines. */
    void memsysClearCompbitBSCompTags(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32) = hal
    {
        VF                                                  : return;
        PF | UCODE : hal
        {
            GM10X                                           : _GK104;  // used by _GM206
            TEGRA | GM20X...                                : _GM206;
            AMODEL                                          : return;
        }
    };

    /*! Initiate clear compbit backing store comptag lines. */
    void memsysInitiateClearCompbitBSCompTags(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32) = hal
    {
        VF                                                  : return;
        PF | UCODE : hal
        {
            MAXWELL                                         : _GM107;
            PASCAL...VOLTA                                  : _GP100;
            TURING... | T234D...                            : _TU102;
            AMODEL                                          : return;
        }
    };

    /*! Wait for clear compbit backing store comptag lines. */
    void memsysWaitClearCompbitBSCompTags(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        VF                                                  : return;
        PF | UCODE : hal
        {
            MAXWELL | PASCAL... | T234D...                  : _GM107;
            AMODEL                                          : return;
        }
    };

    /*! Get the max comp hw tag size */
    NvU32 memsysGetMaxCompHwTagSize(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM10X                                               : _GK104;
        MAXWELL &~ GM10X                                    : _GM200;
        PASCAL...VOLTA                                      : _GP100;
        TURING... | T234D...                                : _TU102;
        AMODEL                                              : return 0;
    };

    /*! Gets compbit store memdesc. */
    PMEMORY_DESCRIPTOR memsysGetCompbitStoreMemDesc(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NULL;
    };

    /*! Maps compbit backing store via bar1 */
    void memsysMapCompbitBackingStore(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        VF                                                  : return;
        PF | UCODE : hal
        {
            MAXWELL... | T234D...                           : _GK104;
            AMODEL                                          : return;
        }
    };

    /*! Unmaps compbit backing store via bar1 */
    void memsysUnmapCompbitBackingStore(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        VF                                                  : return;
        PF | UCODE : hal
        {
            MAXWELL... | T234D...                           : _GK104;
            AMODEL                                          : return;
        }
    };

    /*! Clean or Invalidate the CBC on all slices */
    NV_STATUS memsysCbcOp(OBJGPU *pGpu, MemorySystem *pMemorySystem, FB_CBC_OP cbcOp) = hal
    {
        MAXWELL... | T234D...                               : _GM200;
        AMODEL                                              : return NV_OK;
    };

    /*! Return Cache Line Fetch Alignment */
    NvU32 memsysComprCachelineFetchAlignment(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        VF                                                  : return 1;
        PF | UCODE : hal
        {
            GM10X                                           : _GM107;
            GM20X                                           : _GM200;
            dPASCAL                                         : _GP100;
            dVOLTA...                                       : _GV100;
            ~(dPASCAL... | GM10X | GM20X)                   : return 1;
        }
    };

    /*! Return fudge factor for GM107 comptagsPerCacheLine Adjust */
    NvU32 memsysComprCompcachelinePacking(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM10X                                               : _GM107;
        ~GM10X                                              : return 0;
    };

    /*! Returns Comp CacheLine Size for Swizzle Params */
    NvU32 memsysGetCompCacheLineSize(MemorySystem *pMemorySystem) = hal
    {
        GP100...                                            : _GP100;
        ~GP100...                                           : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Constructs a heap for managing compression tags */
    NV_STATUS memsysConstructCtagHeap(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL...                                          : _GK104;
        AMODEL | T234D...                                   : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Destroy the heap for managing compression tags */
    void memsysDestructCtagHeap(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL...                                          : _GK104;
        AMODEL | T234D...                                   : return;
    };

    /*! Reserves ctags used for atomically evicting CBC entries */
    NV_STATUS memsysReserveCbcEvictionCtags(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return NV_ERR_NOT_SUPPORTED;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            MAXWELL...VOLTA                                 : _GK104;
            AMODEL | TURING... | T234D...                   : return NV_OK;
        }
    };

    /*! Release ctags reserved for CBC eviction */
    void memsysReleaseCbcEvictionCtags(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL...VOLTA                                     : _GK104;
        AMODEL | TURING... | T234D...                       : return;
    };

    /*! Disables the illegal compstat access interrupt */
    void memsysDisableIllegalCompbitAccessIntr(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM20X...                                        : _GM200;
            ~GM20X...                                       : return;
        }
    };

    /*! Disables the LRC coalescing */
    void memsysDisableLrcCoalescing(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            HOPPER &~ (GH20X | IG000)                       : _GH100;
            BLACKWELL... &~ IG000                           : _GB100; 
            ~HOPPER... | GH20X | IG000                      : return;
        }
    };

    /*! Construct compr cache lines with right ctag extents, without straddling ctags */
    NV_STATUS memsysConstructCompCacheLinesSansStraddlingCtags(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        VF                                                  : return NV_OK;
        PF | UCODE : hal
        {
            PASCAL... | T234D...                            : _GP100;
            AMODEL | ...MAXWELL                             : return NV_OK;
        }
    };

    /*! Destroy the compr cache line structure */
    void memsysDestructCompCacheLines(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        VF                                                  : return;
        PF | UCODE : hal
        {
            PASCAL... | T234D...                            : _GP100;
            AMODEL | ...MAXWELL                             : return;
        }
    };

    /*! Get the first unused compr cacheline */
    NV_STATUS memsysGetFreeCompCacheLine(OBJGPU *pGpu, MemorySystem *pMemorySystem, COMP_CACHE_LINE *, NvU32 *cacheLineNum) = hal
    {
        VF                                                  : return NV_ERR_NOT_SUPPORTED;
        PF | UCODE : hal
        {
            PASCAL... | T234D...                            : _GP100;
            AMODEL | ...MAXWELL                             : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Change the 'used' state of compr cache line */
    NV_STATUS memsysSetCompCacheLineUsedState(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 cacheLine, NvBool bUsed) = hal
    {
        VF                                                  : return NV_ERR_NOT_SUPPORTED;
        PF | UCODE : hal
        {
            PASCAL... | T234D...                            : _GP100;
            AMODEL | ...MAXWELL                             : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Change the 'used' state of compr cache lines that fall within a given ctag range */
    NV_STATUS memsysSetCompCacheLineUsedStateInRange(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 ctagMin, NvU32 ctagMax, NvBool bUsed) = hal
    {
        VF                                                  : return NV_ERR_NOT_SUPPORTED;
        PF | UCODE : hal
        {
            PASCAL... | T234D...                            : _GP100;
            AMODEL | ...MAXWELL                             : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Sets the PDB for straddling ctags */
    void memsysInitStraddlingCtagsProp(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        VF                                                  : return;
        PF | UCODE : hal
        {
            PASCAL... | T234D...                            : _GP100;
            AMODEL | ...MAXWELL                             : return;
        }
    };

    /*! Free ctags */
    void memsysFreeComprResources(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32) = hal
    {
        true                                                : _GK104;
    };

    /*! Get compression tag info according to hwResId */
    NV_STATUS memsysGetComprTagAllocInfo(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 hwResId, NvU32 *retCtagMin, NvU32 *retCtagMax) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_OK;
    };

    /*! Determines comptagline allocation policy based on reg keys and platform */
    void memsysDetermineComptaglineMode(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        TURING | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | T234...                       : _TU102;
        (AMPERE...ADA | T234D...) &~ (TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | T234...) : _GA100;
        AMODEL | ...VOLTA | HOPPER... &~ IG000                                              : return;
    };

    /*! Get zcull max size */
    NV_STATUS memsysGetZcullMaxSize(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 *pMaxSize) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Init zbc table */
    NV_STATUS memsysInitZBCTable(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            MAXWELL...TURING | GA100                        : _GK104;  // used by _GA102
            (AMPERE... | T234D...) &~ GA100                 : _GA102;
            AMODEL                                          : return NV_OK;
        }
    };

    /*! Alloc zbc clear */
    NV_STATUS memsysAllocZBCClear(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_OK;
    };

    /*! Free zbc clear */
    NV_STATUS memsysFreeZBCClear(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_OK;
    };

    /*! Add zbc clear */
    NV_STATUS memsysAddZBCClear(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV_ZBC_CLEAR_VALUE *pAddValue) = hal
    {
        MAXWELL... | T234D... | AMODEL                      : _GK104;
    };

    /*! Restore zbc clear */
    NV_STATUS memsysRestoreZBCClear(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV_ZBC_CLEAR_VALUE *pAddValue, NvU32 index) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            MAXWELL... | T234D...                           : _GK104;
            AMODEL                                          : return NV_OK;
        }
    };

    /*! Get the requested ZBC entry data */
    NV_STATUS memsysGetZBCTableEntry(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV9096_CTRL_GET_ZBC_CLEAR_TABLE_ENTRY_PARAMS *pGetTableEntryParams) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_OK;
    };

    /*! Get zbc clear */
    NV_STATUS memsysGetZBCClear(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV9096_CTRL_GET_ZBC_CLEAR_TABLE_PARAMS *pGetTableParams) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_OK;
    };

    /*! Set the ZBC clear table in hw */
    NV_STATUS memsysSetZBCClear(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV9096_CTRL_SET_ZBC_CLEAR_TABLE_PARAMS *pSetTableParams) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            MAXWELL... | T234D...                           : _GK104;
            AMODEL                                          : return NV_OK;
        }
    };

    /*! Reset zbc clear */
    NV_STATUS memsysResetZBCClear(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL...ADA | GH20X | T234D... | IG000               : _GK104;
        HOPPER &~ (GH20X | IG000)                              : _GH100;
        BLACKWELL... &~ IG000                                  : _GB100;
        AMODEL                                                 : return NV_OK;
    };

    NV_STATUS memsysDisableZBCColorIndices(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32) = hal
    {
        HOPPER &~ (GH20X | IG000)                              : _GH100;
        BLACKWELL... &~ IG000                                  : _GB100;
        AMODEL                                                 : return NV_OK;
        ...ADA | GH20X | T234D... | IG000                      : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Set the L2 Zero Bandwidth Clear color values. */
    void memsysSetZBCClearColorValues(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32 values[], NvU8) = hal
    {
        KERNEL_ONLY                                                   : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            MAXWELL...TURING | GA100                                  : _GM107;  // used by _GA102
            (AMPERE... | T234D...) &~ (GA100 | GH100 | GB10X | G00X)  : _GA102;
            GH100                                                     : _GH100;
            (GB10X | G00X)                                            : _GB100;
            AMODEL                                                    : _AMODEL;
        }
    };

    /*! Set the L2 Zero Bandwidth Clear depth value. */
    void memsysSetZBCClearDepthValue(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            MAXWELL...TURING | GA100                        : _GM107;  // used by _GA102
            (AMPERE... | T234D...) &~ GA100                 : _GA102;
            AMODEL                                          : _AMODEL;
        }
    };

    /*! Clear used client ZBC entries. */
    NV_STATUS memsysFlushZBCTable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        MAXWELL                                             : _GK104;
        PASCAL... | T234D...                                : _GP100;
        AMODEL                                              : return NV_OK;
    };

    /*! Clears the ZBC Color table */
    NV_STATUS memsysFlushZBCColorTable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        MAXWELL                                                  : _GK104;
        PASCAL...TURING | GA100                                  : _GP100;  // used by _GA102
        (AMPERE...ADA | GH20X | T234D... | IG000) &~ GA100       : _GA102;
        HOPPER  &~ (GH20X | IG000)                               : _GH100;
        BLACKWELL... &~ IG000                                    : _GB100;
        AMODEL                                                   : return NV_OK;
    };

    /*! Clears the ZBC Depth table */
    NV_STATUS memsysFlushZBCDepthTable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        MAXWELL                                             : _GK104;
        PASCAL... | T234D...                                : _GP100;
        AMODEL                                              : return NV_OK;
    };

    /*! Adds ZBC Depth */
    NV_STATUS memsysAddZBCDepth(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NV_ZBC_CLEAR_VALUE*) = hal
    {
        MAXWELL                                             : _GK104;
        PASCAL... | T234D...                                : _GP100;
        AMODEL                                              : _AMODEL;
    };

    /*! Returns the size of the ZBC color table */
    NvU32 memsysGetZBCColorTableSize(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        ...TURING | GA100                                   : _GK104;
        (AMPERE... | T234D...) &~ GA100                     : _GA102;
        AMODEL                                              : _AMODEL;
    };

    /*! Adds ZBC Color */
    NV_STATUS memsysAddZBCColor(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NV_ZBC_CLEAR_VALUE*) = hal
    {
        MAXWELL                                             : _GK104;
        PASCAL...TURING | GA100                             : _GP100;  // used by _GA102
        (AMPERE... | T234D...) &~ GA100                     : _GA102;
        AMODEL                                              : _AMODEL;
    };

    /*! Adds ZBC Stencil */
    NV_STATUS memsysAddZBCStencil(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NV_ZBC_CLEAR_VALUE*) = hal
    {
        PASCAL... &~ GP100                                  : _GP102;
        ...MAXWELL | GP100 | T234D...                       : return NV_OK;
        AMODEL                                              : _AMODEL;
    };

    /*! Init ZBC Color Table */
    NV_STATUS memsysInitZBCColorTable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_OK;
    };

    /*! Init ZBC Depth Table */
    NV_STATUS memsysInitZBCDepthTable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_OK;
    };

    /*! Init ZBC Stencil Table */
    NV_STATUS memsysInitZBCStencilTable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        PASCAL... &~ GP100                                  : _GP102;
        AMODEL | ...MAXWELL | GP100 | T234D...              : return NV_OK;
    };

    /*! Restore HW ZBC Color Table */
    NV_STATUS memsysRestoreHwZBCColorTable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_OK;
    };

    /*! Restore HW ZBC Depth Table */
    NV_STATUS memsysRestoreHwZBCDepthTable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_OK;
    };

    /*! Restore HW ZBC Stencil Table */
    NV_STATUS memsysRestoreHwZBCStencilTable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        PASCAL... &~ GP100                                  : _GP102;
        AMODEL | ...MAXWELL | GP100 | T234D...              : return NV_OK;
    };

    /*! Sets ZBC Stencil clear value in the L2 table */
    void memsysSetZBCClearStencilValue(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32) = hal
    {
        (PASCAL...TURING | GA100) &~ GP100                  : _GP102;  // used by _GA102
        (AMPERE... | T234D...) &~ GA100                     : _GA102;
        (...MAXWELL | GP100)                                : return;
        AMODEL                                              : _AMODEL;
    };

    /*! Sets ZBC Stencil clear value */
    NV_STATUS memsysSetZBCStencilClear(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NV_ZBC_CLEAR_VALUE*, NV9096_CTRL_SET_ZBC_CLEAR_TABLE_PARAMS *) = hal
    {
        PASCAL... &~ GP100                                  : _GP102;
        AMODEL | ...MAXWELL | GP100 | T234D...              : return NV_OK;
    };

    /*! Clears the ZBC Stencil table */
    NV_STATUS memsysFlushZBCStencilTable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvBool) = hal
    {
        PASCAL... &~ GP100                                  : _GP102;
        AMODEL | ...MAXWELL | GP100 | T234D...              : return NV_OK;
    };

    /*! Checks the HW table to see if there is a ZBC Color entry */
    NvBool memsysZBCColorEntryExist(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV_ZBC_CLEAR_VALUE*) = hal
    {
        ...TURING | GA100                                   : _GK104;
        (AMPERE... | T234D...) &~ GA100                     : _GA102;
        AMODEL                                              : return NV_TRUE;
    };

    /*! Checks the HW table to see if there is a ZBC Depth entry */
    NvBool memsysZBCDepthEntryExist(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV_ZBC_CLEAR_VALUE*) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_TRUE;
    };

    /*! Checks the HW table to see if there is a ZBC Stencil entry */
    NvBool memsysZBCStencilEntryExist(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV_ZBC_CLEAR_VALUE*) = hal
    {
        PASCAL... &~ GP100                                  : _GP102;
        AMODEL | ...MAXWELL | GP100 | T234D...              : return NV_TRUE;
    };

    /*! Zcull init */
    NV_STATUS memsysZcullInit(OBJGPU *pGpu, MemorySystem *pMemorySystem, OBJOS *) = hal
    {
        KERNEL_ONLY                                         : return NV_ERR_NOT_SUPPORTED;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            true                                            : _GK104;
        }
    };

    /*! Alloc ZCull Resources */
    NV_STATUS memsysZcullAlloc(OBJGPU *pGpu, MemorySystem *pMemorySystem, FB_ALLOC_INFO *) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get the width of the ZCULL region to allocate for the given FB memory allocation parameters. */
    NV_STATUS memsysGetZcullWidth(OBJGPU *pGpu, MemorySystem *pMemorySystem, FB_ALLOC_INFO *, NvU32*) = hal
    {
        GM10X                                               : _GK104;  // used by _GM200
        TEGRA | GM20X...                                    : _GM200;
        AMODEL                                              : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Convert the width / height of the ZCULL region from samples to pixels (if necessary). */
    NV_STATUS memsysGetZcullWidthHeightFromSamples(OBJGPU *pGpu, MemorySystem *pMemorySystem, FB_ALLOC_INFO *, NvU32*, NvU32*) = hal
    {
        GM10X                                               : _GK104;  // used by _GM200
        TEGRA | GM20X...                                    : _GM200;
        AMODEL                                              : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! KDA take buffer semaphore */
    NV_STATUS memsysKDATakeBufferSemaphore(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 timeout) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! KDA release buffer semaphore */
    NV_STATUS memsysKDAReleaseBufferSemaphore(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_OK;
    };

    /*! KDA get edid buffer */
    NV_STATUS memsysKDAGetEDIDBuffer(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU8 *pEdid, NvU32 edidSize) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! KDA get user data */
    NV_STATUS memsysKDAGetUserData(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 UserDataType, NvU8*pUserDataBuffer, NvU32*pUserDataBufferSize) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              :
        {
            *pUserDataBufferSize = 0;
            return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! KDA clear user data VBIOS message */
    NV_STATUS memsysKDAClearUserDataMessage(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! KDA get mxmtable */
    NV_STATUS memsysKDAGetMXMTable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU8 *MXMBuffer) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Is KDA present */
    NV_STATUS memsysIsKDAPresent(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32* eax) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_OK;
    };

    /*! Get initial KDA pointer */
    NV_STATUS memsysGetInitialKDAPointer(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Get vbios post time, stored in KDA buffer by vbios */
    NV_STATUS memsysGetVbiosPostTime(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU64*) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_OK;
    };

    /*! Check memory address range settings for the VPR and WPR checks */
    NV_STATUS memsysValidateMemoryRanges(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GM20X | GP100                                       : _GM200;
        AMODEL | TEGRA | ...GM10X | GP102...                : return NV_OK;
    };

    /*! Retrieves values of params needed to construct CompBitCopy object */
    void memsysGetCompBitCopyConstructParams(OBJGPU *pGpu, MemorySystem *pMemorySystem, CompBitCopyConstructParams *) = hal
    {
        VF                                                  : return;
        PF | UCODE : hal
        {
            GM10X                                           : _GM107;
            GM20X                                           : _GM200;
            ~(GM10X | GM20X)                                : return;
        }
    };

    /*! Returns the AmapLib Configuraton Parameter: Litter */
    NvU32 memsysGetAmapConfLitter(MemorySystem *pMemorySystem) = hal
    {
        GP100                                               : _GP100;
        PASCAL &~ GP100                                     : _GP102;
        VOLTA                                               : _GV100;
        TURING                                              : _TU102;
        GA100                                               : _GA100;
        (AMPERE...ADA | T234D... | IG000) &~ GA100          : _GA102;
        HOPPER... &~ IG000                                  : _GH100;
        AMODEL | ...MAXWELL                                 : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Initializes chip dependent Tiled Resource Compression info */
    NV_STATUS memsysTrcInit(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM10X | GM20X                                   : _GK110;
            ~(GM10X | GM20X)                                : return NV_ERR_NOT_SUPPORTED;
        }
    };

    /*! Destroys chip dependent Tiled Resource Compression info */
    void memsysTrcDestroy(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                                         : return;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            GM10X | GM20X                                   : _GK110;
            ~(GM10X | GM20X)                                : return;
        }
    };

    /*! Intialize memory range mag and scale. */
    NV_STATUS memsysCalculateUsableFbSize(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU64 *pFbSize) = hal
    {
        dPASCAL... &~ (GP100 | TEGRA_DGPU | IG000)          : _GP102;
        default                                             : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
    };

    /*! Initialize the FBP/FBPA partitions, along with related bookeeping */
    void memsysInitPartitionCount(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return;
    };

    /*! Calculates CBC boundaries for the CBC_MAX_SAFE Check and MODS allocating protected regions */
    void memsysCalcCompbitBSBoundaries(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        TURING... &~ (TEGRA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000)       : _TU102;
        AMODEL | TEGRA | ...VOLTA | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000  : return;
    };

    /*! Returns maximum number of pages that can be dynamaically blacklisted */
    NvU16 memsysGetMaximumBlacklistPages(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        MAXWELL...TURING                                    : _GK104;
        AMPERE...                                           : _GA100;
        AMODEL | T234D...                                   : return 0;
    };

    /*! Retrieves addresses to be blacklisted from inforom */
    NV_STATUS memsysInitDynamicBlackList(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        AMPERE...                                           : _GA100;
        AMODEL | ...TURING | T234D...                       : STUB_ASSERT_AND_RETURN(NV_ERR_NOT_SUPPORTED)
    };

    /*! Calculates and returns the GPU L2 cache size for SMC partition bytes. */
    NvU64 memsysGetL2CacheSizeForPartition(OBJGPU *pGpu, MemorySystem *pMemorySystem, KERNEL_MIG_GPU_INSTANCE *) = hal
    {
        VF                                                  : _VGPUSTUB;
        PF | UCODE : hal
        {
            AMPERE...                                       : _GA100;
            AMODEL | ...TURING | T234D...                   : return 0;
        }
    };

    /*! Populates per-GI LTC mask use by GI */
    NV_STATUS memsysPopulateGPUInstanceLTCInfo(OBJGPU *pGpu, MemorySystem *pMemorySystem, KERNEL_MIG_GPU_INSTANCE *) = hal
    {
        (GA100 | dHOPPER...) &~ (GH202 | IG000)                         : _GA100;
        (TEGRA | ...ADA | GH202 | tAMPERE | IG000 | AMODEL) &~ GA100    : return NV_OK;
    };

    /*! Populates per-GI FBP mask use by GI */
    NV_STATUS memsysPopulateGPUInstanceFBPInfo(OBJGPU *pGpu, MemorySystem *pMemorySystem, KERNEL_MIG_GPU_INSTANCE *) = hal
    {
        (GA100 | dHOPPER...) &~ (GH202 | IG000)                        : _GA100;
        (TEGRA | ...ADA | GH202 | tAMPERE | AMODEL | IG000) &~ GA100   : return NV_OK;
    };

    /*! Enable Compute peer addressing mode for L2 */
    void memsysEnableL2ComputePeerAddressing(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GA100                                               : _GA100;
        ~GA100                                              : return;
    };

    /* ! Generate the key for column failure map */
    NV_STATUS memsysGenerateColumnFailureMapKey(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32, NvU32, NvU32, NvU32, NvU64 *) = hal
    {
        GV100                                               : _GV100;
        GA100                                               : _GA100;
        ~(GV100 | GA100)                                    : return NV_ERR_NOT_SUPPORTED;
    };

    /*! State pre-init with GPU locks acquired */
    virtual NV_STATUS memsysStatePreInitLocked(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        DFPGA                                               : _GP107F;
        dMAXWELL... &~ DFPGA                                : _GK104;  // used by _GP107F, _T194
        TEGRA &~ T234D...                                   : _T194;
        AMODEL                                              : _AMODEL;
        T234D...                                            : return NV_OK;
    };

    /*! State unload */
    virtual NV_STATUS memsysStateUnload(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return NV_OK;
    };

    /*! Get RAM type */
    NV_STATUS memsysGetRamTypeHw(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32*) = hal
    {
        T194                                                : _T194;
        tAMPERE...                                          : _T234;
        AMODEL | T234D...| dMAXWELL...                        : return NV_ERR_NOT_SUPPORTED;
    };

    void memsysZCullCommit(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return;
    };

    void memsysZCullFree(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32) = hal
    {
        MAXWELL... | T234D...                               : _GK104;
        AMODEL                                              : return;
    };

    /*! Returns the AmapLib Configuraton Parameter: numExtBanks */
    NvU32 memsysGetExtBanksCount(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        HOPPER... &~ IG000                                  : _GH100;
        default                                             : return 0;
    };

    /*! Calculate number of Floorswept LTS */
    NvU32 memsysCalculateNumFSSlices(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        HOPPER... &~ IG000                                  : _GH100;
        default                                             : return 0;
    };

    /*! Return the number of LTC used in PM Ctxsw buffer. */
    NvU32 memsysGetNumLtcs(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GA102...                                        : _GA102;
        default                                         : _GK104;
    };

    /*! Retrieve the logical FBPs' info of the GPU Instance */
    NV_STATUS memsysPmSensorCcuMIGGetFbpCfg(OBJGPU *pGpu, MemorySystem *pMemorySystem, KERNEL_MIG_GPU_INSTANCE *pKernelMIGGpuInstance, NV2080_CTRL_PERF_PERF_CF_PM_SENSOR_CCU_V10_CFG *pMIGCfg) = hal
    {
        default                                                : return NV_OK;
        GH100                                                  : _GH100;
    };

    /*! Return if Evict CB Event is pending or not */
    NvBool memsysIsEvictedCbEventPending(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GA102...                                        : _GA102;
        default                                         : return NV_FALSE;
    };

    /*! Return if an allocation lies in VPR region */
    NvBool memsysIsAllocationInVprRegion(OBJGPU *pGpu, MemorySystem *pMemorySystem, MEMORY_DESCRIPTOR *pMemDesc) = hal
    {
        GA100                                           : _GA100;
        default                                         : return NV_FALSE;
    };

    NV_STATUS memsysGetLTSPhysIdFromLogical(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 physLTCId, NvU32 localLTSId, NvU32 *pPhysLTSId) = hal
    {
        HOPPER... &~ IG000                              : _GH100;
        default                                         : _GK104;
    };

     /*! Clear the EVICTED_CB Event */
    void memsysEvictedCbEventClear(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GA102...                                        : _GA102;
        default                                         : return;
    };

    /*! Gets all non-notification physical interrupt vector #(s) for this engine */
    virtual NV_STATUS memsysGetPhysicalIntrVectors(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 maxIntrs, NvU32* pIntrs, NvU32 *pMcEngineIdxs, NvU32 *pCount) = hal
    {
        HOPPER... &~ IG000                                  : _GH100;
        default                                             : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Gets all non-notification kernel interrupt vector #(s) for this engine */
    virtual NV_STATUS memsysGetKernelIntrVectors(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 maxIntrs, NvU32* pIntrs, NvU32 *pMcEngineIdxs, NvU32 *pCount) = hal
    {
        HOPPER... &~ IG000                                  : _GH100;
        default                                             : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Function to create and return LTS mask for a specific partition */
    NV_STATUS memsysGetPartitionLtsMask(OBJGPU *, MemorySystem *, NvU32 swizzId, NvU32 *pLtsMask, NvU32 *pLtsMaskArrCount) = hal
    {
        KERNEL_ONLY                                         : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
        PHYSICAL_ONLY | MONOLITHIC                          : _IMPL;
    };

    /*! Get the active LTCs for the given FBP, taking floorsweeping into account. */
    NV_STATUS memsysGetPartitionLTCsForFBP(OBJGPU *, MemorySystem *, NvHandle hClient, NvU32 fbpIndex, NvU32 *pLtcEnMask) = hal
    {
        KERNEL_ONLY                                         : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
        PHYSICAL_ONLY | MONOLITHIC                          : _IMPL;
    };

    /*! Get the active LTCs for the given FBP and swizzId, taking floorsweeping into account. */
    NV_STATUS memsysProfilerMonGetPartitionLTCsForFBP(OBJGPU *, MemorySystem *, NvHandle hClient, NvU32 fbpIndex, NvU32 swizzId, NvU32 *pLtcEnMask) = hal
    {
        KERNEL_ONLY                                         :{ NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
        PHYSICAL_ONLY | MONOLITHIC                          : _IMPL;
    };

    /*! Make a copy of the Mem Partition Boundary CFG register which has the given swizz ID set */
    NV_STATUS memsysSetSwizzIdForMemPartitionBoundaryCfgCopy(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 swizzId, NvU32 *pMemPartitionBoundaryCfg) = hal
    #define HAL_MAPPING_SET_SWIZZ_ID_FOR_MEM_PARTITION_BOUNDARY_CFG_COPY           \
    {                                                                              \
        GA100... &~ (GH202 | IG000)                 : _GA100;                      \
        default                                     : return NV_ERR_NOT_SUPPORTED; \
    }
    HAL_MAPPING_SET_SWIZZ_ID_FOR_MEM_PARTITION_BOUNDARY_CFG_COPY;

    /*! Make a copy of the Mem Partition Boundary CFG register which has the given swizz ID unset */
    NV_STATUS memsysClearSwizzIdForMemPartitionBoundaryCfgCopy(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 swizzId, NvU32 *pMemPartitionBoundaryCfg) = hal
    HAL_MAPPING_SET_SWIZZ_ID_FOR_MEM_PARTITION_BOUNDARY_CFG_COPY;

    /*! Sets memory partitioning table for requested swizzID */
    NV_STATUS memsysSetMIGMemPartitionTable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 swizzId) = hal
#define HAL_MAPPING_SET_MIG_MEM_PARTITION_TABLE                                   \
    {                                                                         \
        GA100                                               : _GA100;         \
        HOPPER... &~ (GH202 | IG000)                        : _GH100;         \
        AMODEL                                              : _AMODEL;        \
        (TEGRA | MAXWELL...ADA | GH202 | IG000) &~ GA100    : return NV_OK;   \
    }
    HAL_MAPPING_SET_MIG_MEM_PARTITION_TABLE;

    /*! Allocate and initialize LTC apertures. */
    NV_STATUS memsysConstructLtcApertures(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                : return NV_OK;
        PHYSICAL_ONLY | MONOLITHIC : _IMPL;
    };

    /*! Free up memory allocated for LTC apertures. */
    void memsysDestructLtcApertures(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        KERNEL_ONLY                : return;
        PHYSICAL_ONLY | MONOLITHIC : _IMPL;
    };

    /*! Accessor for arch specific LTC layout information. */
    NV_STATUS memsysGetLtcApertureInfo
    (
        OBJGPU *pGpu,
        MemorySystem *pMemorySystem,
        NvU32 *pLtc0Base,
        NvU32 *pLtcsBase,
        NvU32 *pLtcStride
    ) = hal
    {
        KERNEL_ONLY                : return NV_ERR_NOT_SUPPORTED;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            MAXWELL...ADA | HOPPER : _GM107;
            BLACKWELL...           : _GB100;
            default                : return NV_OK;
        };
    };

    /*! Clears memory partitioning table for requested swizzID */
    NV_STATUS memsysClearMIGMemPartitionTable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 swizzId) = hal
    HAL_MAPPING_SET_MIG_MEM_PARTITION_TABLE;

    /* ------------------------ getter/setters for private member------------------------ */

    NvBool memsysIsEccLtcEnabled(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bEccLtcEnabled;
    };

    NvBool memsysIsbBug1790718CacheFbvddqGpioState(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bBug1790718CacheFbvddqGpioState;
    };

    NvBool memsysIsBug1866539LowFrequencyMode(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bBug1866539LowFrequencyMode;
    };

    NvBool memsysIsBug1989210MemScriptWarEnabled(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bBug1989210MemScriptWarEnabled;
    };

    NvBool memsysIsUseAltImagesSecurescrubBug1998166(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bUseAltImagesSecurescrubBug1998166;
    };

    NvBool memsysIsUse1to1ComptaglineAllocation(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bUse1to1ComptaglineAllocation;
    };

    NvBool memsysIsUseOneToFourComptagLineAllocation(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bUseOneToFourComptagLineAllocation;
    };

    NvBool memsysIsUseRawModeComptaglineAllocation(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bUseRawModeComptaglineAllocation;
    };

    NvBool memsysIsBug2144827MmuPdbCacheMiss(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bBug2144827MmuPdbCacheMiss;
    };

    NvBool memsysIsGetActiveFbpsWarBug2762001Def(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bGetActiveFbpsWarBug2762001Def;
    };

    NvBool memsysIsBug2968134War(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bBug2968134War;
    };

    NvBool memsysIsUsingVbiosMemclock11AndAboveTables(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bUsingVbiosMemclock11AndAboveTables;
    };

    void memsysSetUsingVbiosMemclock11AndAboveTables(MemorySystem *pMemorySystem, NvBool value)
    {
        pMemorySystem->bUsingVbiosMemclock11AndAboveTables = value;
    };

    NvBool memsysIsGddr5AddressTrainingPatternLoaded(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bGddr5AddressTrainingPatternLoaded;
    };

    NvBool memsysIsGddr5EnableAddressTraining(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bGddr5EnableAddressTraining;
    };

    NvBool memsysIsGddr5AddressRetrainingWarDisabled(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bGddr5AddressRetrainingWarDisabled;
    };

    NvBool memsysIsUseAddrTrainingPatternsForPeriodicTraining(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bUseAddrTrainingPatternsForPeriodicTraining;
    };

    void memsysSetUseAddrTrainingPatternsForPeriodicTraining(MemorySystem *pMemorySystem, NvBool value)
    {
        pMemorySystem->bUseAddrTrainingPatternsForPeriodicTraining = value;
    };

    NvBool memsysUseWinidlePwrdsAndHybridPads(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bUseWinidlePwrdsAndHybridPads;
    };

    NvBool memsysSeparateCalgroupVddpModeDef (MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bSeparateCalgroupVddpModeDef;
    };

    void memsysSetVbiosInRsvdMemory(MemorySystem *pMemorySystem, NvBool val)
    {
        pMemorySystem->bVbiosInRsvdMemory = val;
    };

    NvBool memsysIsCompbitBackingDisabled(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bDisableCompbitBacking;
    };

    NvBool memsysAreFbpaShadowRegistersAvailable(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bFbpaShadowRegistersAvailable;
    };

    NvBool memsysIsEccFbpaEnabled(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bEccFbpaEnabled;
    };

    NvBool memsysIsPostL2CompressionDisabled(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bDisablePostL2Compression;
    }

    NvBool memsysIsCpuFirmwareEccInterruptHandlerReady(MemorySystem *pMemorySystem)
    {
        return pMemorySystem->bCpuFirmwareEccInterruptHandlerReady;
    }

    /*! Used to retrieve LTC aperture based on index. */
    NV_STATUS memsysGetLtcAperture(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 ltcIndex, IO_APERTURE **pIoAperture) = hal
    {
        KERNEL_ONLY                                         : { NV_ASSERT_OR_RETURN_PRECOMP(0, NV_ERR_NOT_SUPPORTED); }
        PHYSICAL_ONLY | MONOLITHIC                          : _IMPL;
    };

    /*! Returns the number of ranks. StackID for HBM3, extbank for everything else */
    NvU32 memsysGetNumRanks(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        ...ADA | IG000                                      : _GA100;
        HOPPER... &~ IG000                                  : _GH100;
        T234D... | AMODEL                                   : return 0;
    };

    /*! Returns mask which need to be set in partition table for a swizzId */
    NvU32 memsysGetMIGPartitionTableMask(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 swizzId) = hal
    {
        KERNEL_ONLY                                         : return 0U;
        PHYSICAL_ONLY | MONOLITHIC : hal
        {
            dAMPERE...                                      : _GA100;
            AMODEL                                          : _AMODEL;
            TEGRA | ...TURING                               : return 0U;
        }
    };

    /*! Grab FB Memory Page Range for the given swizzId and vmmuSegmentSize. This helps remove Hopper's AMAP dependency in Kernel RM */
    NV_STATUS memsysSwizzIdToFbMemPageRange(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 swizzId, NvU64 vmmuSegmentSize, NV_RANGE *pPageRange) = hal
    {
        default                                                : return NV_ERR_NOT_SUPPORTED;
        HOPPER...                                              : _GH100;
    };

    /*! Reads memory partition boundaries from HW */
    NV_STATUS memsysGetMIGMemPartitionAddrs(OBJGPU *pGpu, MemorySystem *pMemorySystem, NV2080_CTRL_INTERNAL_MEMSYS_GET_MIG_MEMORY_CONFIG_PARAMS *pParams) = hal
    {
        GA100                                               : _GA100;
        dHOPPER... &~ (GH202 | IG000)                       : _GH100;
        default                                             : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Reads memory partition boundaries from HW and calls kmemsysConfigAmapSwizzIdTable */
    NV_STATUS memsysInitAmapSwizzIdTable(OBJGPU *pGpu, MemorySystem *pMemorySystem) = hal
    {
        GA100 | dHOPPER... &~ (GH202 | IG000)               : _GA100;
        default                                             : return NV_ERR_NOT_SUPPORTED;
    };

    /*! Configure AMAPLib swizzID table */
    NV_STATUS memsysConfigAmapSwizzIdTable(OBJGPU *pGpu, MemorySystem *pMemorySystem, NvU32 memPartitionBoundaryCfg0) = hal
    {
        (GA100 | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000 | tAMPERE | dHOPPER...) &~ GH202    : _GA100;
        default                                                                                 : return NV_ERR_NOT_SUPPORTED;
    };

    /* ------------------------ Properties ---------------------------------------------- */
    /*! Check if engine is missing at runtime
     *  virtual PDB -- a.k.a PDB_PROP_ENGSTATE_IS_MISSING */
    NVOC_PROPERTY NvBool PDB_PROP_MEMSYS_IS_MISSING = hal
    {
        PF_KERNEL_ONLY                      : NV_TRUE;
        VF | PF_MONOLITHIC | UCODE          : NV_FALSE;
    };

    /* ------------------------ Public Variables ---------------------------------------- */
    NVOC_PROPERTY NvBool PDB_PROP_MEMSYS_ECC_FBPA_CAPABLE;

    /*! List of chips that support LTC ECC */
    NVOC_PROPERTY NvBool PDB_PROP_MEMSYS_ECC_LTC_CAPABLE = hal
    {
        GP100 | GV100 | GV11B | TU10X...         : NV_TRUE;
        default                                  : NV_FALSE;
    };

    NVOC_PROPERTY NvBool PDB_PROP_MEMSYS_LTS_FLOORSWEEPING_CAPABLE = hal
    {
        HOPPER... &~ IG000                       : NV_TRUE;
        default                                  : NV_FALSE;
    };

    NVOC_PROPERTY NvBool PDB_PROP_MEMSYS_VBIOS_MANAGED_CBC_REGION = hal
    {
        HOPPER...                                : NV_TRUE;
        default                                  : NV_FALSE;
    };

    /* ------------------------ Private Variables ---------------------------------------- */
// private:
    //
    // Private data -- do not access directly outside MemorySystem implementation
    // or with exception for rare cases when there is intentionally strong coupling
    // between two classes, e.g.: IMP calculations
    //
    MEMORY_SYSTEM_PRIVATE privateData;
    ZCULL_PRIVATE         zcullPrivate;
    CARVEOUT_PRIVATE      carveoutPrivate;
    MEMORY_SYSTEM_IMP     impPrivate;

    // Cached HW scrubber state
    NvBool            bHwScrubDone;
    NvU64             scrubStartAddr;
    NvU64             scrubEndAddr;

    // These are flags associated with the KDA buffer.
    _FB_KDA_FLAGS                           KDA;

    // These are flags associated with verif FBIO training.
    _FB_FBIO_FLAGS                          fbioTraining;

    NvU64  fbCompressibleMemSize;   // FB size which can be compressible

    //
    // Registry overrides; These indicators say whether the registry
    // has overridden a value. They are only read on power-up
    //
    _FB_REGISTRY_OVERRIDES                  FBOverrides;

    FB_ASR_MSCG_FLAGS                       asrMscgFlags;

    //
    // RRRB (Read Return Reorder Buffer) entries are used to store out-of-order
    // data from FB until it can be returned in order.
    //
    NvU32   rrrbPoolEntries;
    //
    // The adjusted RRRB entries are the subset of total entries needed for ISO
    // to avoid underflows.
    //
    NvU32   adjustedRrrbPoolEntries;

    NvU32   ROPL2FuseMaskOverride;

    NvU32   l2MaxWaysSysmem;            // L2 Max Ways Sysmem setting used in cache only mode
    NvU32   l2MaxWaysEvictLast;         // L2 Max Ways Evict last setting

    NvU32   RamType;                    // BUFFER_SDRAM, BUFFER_DDR1, etc.
    NvU64   fbSettingFlags;             // Flags for which features to set.  See NV_FBRAMSETTING_CHANGE_
    NvU32   fbSettingTypeFlags;         // Flags for RAM type.               See NV_FBRAMSETTING_TYPE_

    NvU32   NumFbRamSettings;           // Index into above arrays

    NvU32   activeLTCS;
    NvU32   activeLTCS2;
    // Need to have these settings per Logical Partition
    FBRAMSETTINGS                           FbRamSettings[MAX_FB_RAM_SETTINGS * NUM_LOGICAL_PARTITIONS];
    FBRAMSETTINGS                          *pCurrentFbRamSettings; // Ram settings currently being used.

    // Ram settings currently being used for the Unicast writes to the Skinny partition.
    FBRAMSETTINGS                          *pCurrentFbRamSettingsSkinnyPartition;

    MEMORYTYPEINFO                          memoryTypeInfo;

    MEMORYPARTINFO                          memoryPartitionInfo;

    //Keeping count when we have to clear the HW for WAR
    NV2080_CTRL_FB_GET_CALIBRATION_LOCK_FAILED_PARAMS CalFailures;

    // Control clock-switch-driven framebuffer link training
    _FB_INITIAL_LINK_TRAINING_STATE         initialLinkTrainingState;

    // Source of the data to use with link training
    _FB_LINK_TRAINING_PATTERN_SOURCE        linkTrainingPatternSource;

    // SDDR3 WR training state
    _FB_WRITE_TRAINING_STATE writeTrainingState;

    // Source of the data to use with WR training
    _FB_WRITE_TRAINING_PATTERN_SOURCE       writeTrainingPatternSource;

    // SDDR3 QUSE training state
    _FB_QUSE_TRAINING_STATE                 quseTrainingState;

    _FB_ADDR_TRAINING_STATE                 addrTrainingState;

    // Source of the data to use with QUSE training
    _FB_QUSE_TRAINING_PATTERN_SOURCE        quseTrainingPatternSource;

    NvU32 fbCfgPwrdVal;            // Value of the CFG_PWRD field read from the VBIOS to be used to Apply the WAR for FBVDDQ fast settling (Bug 697424)

    // sequencer script for fb usage
    PSEQSCRIPT pSeqScript;

    NvBool  fbCacheBypassModeEnabled;
    NvBool  bTraining2T;                // SDDR4 2T mode-NV_PFB_FBPA_FBIO_BROADCAST_2T_CMD_MODE

    PMEMORY_DESCRIPTOR pIfrGc6CtxDesc;
    PSEQSCRIPT         pIfrGc6SeqScript;
    UPPER_MEMORY_SIZE_INFO *pUpperMemorySizeArrayForActiveLTCs;

    NvBool  bRamTypeGddr5M;             // Differentiator for GDDR5-M memory type

    //
    // Translation table from NV_PFB_FBPA_FBIO_BROADCAST_DDE_MODE to
    // NV2080_CTRL_FB_INFO_RAM_TYPE.
    //
    NvBool bRamTypeFromDDRModeInitialized;
    NvU32  tableRamTypeFromDDRMode[16];
    NvU32  ddrMode;

    //
    // Compbit backing store related variables in stateLoad
    // After stateInit, we got the base address of the occupied physical memory
    // by CB. Now in stateLoad, we calculate the CBC_BASE register value and
    // write to HW.
    //
    // CBC backing store post-div 2KB aligned address.
    // For historical reason, CBC_BASE is 2KB aligned. Reason unclear.
    //
    NvU32 cbcBase;
    // CBC backing store effective start address (post-divide multiplied back to linear).
    NvU64 compbitBackingActualBase;

    // Stores the cpu pointer to compbit backing store start address.
    NvU32 *pCpuVACompbitBSStart;
    NvU32 *pCpuVACompbitBSPriv;

    // Store Pointer to ARCH Tiled Resource Compression CompBitCopy OBJ for this FB (GPU)
    void *pCompBitCopyObject;

    // Pointer to @ref SwizzleParams required to call CompBitCopy methods.
    void *pSwizzleParams;

#if RMCFG_IS_PLATFORM(WINDOWS)
    /*! Spinlock to protect remapper when called with BYPASS_LOCK */
    PORT_SPINLOCK *pDisplayRemapperSpinlock;
#endif

    // Display Remapper reference counts
    NvU32 displayRemapperRefCount[FB_DISP_REMAP_ID_MAX + 1];

    /*! Set only for testing. Selects the remapper based on physical address */
    NvBool bDisplayRemapperSupportArchTest;

    // Store the Display Remapper Registers.
#define FB_DISP_REMAP_REGS_MAX        0x4
    NvU32  displayRemapperRegs[FB_DISP_REMAP_REGS_MAX];
    NvBool bRestoreDisplayRemapperRegs;

    // Cache VPR max range
    VPR_DESC        vprDesc;

    // When enabled, this forces a cal code update in the clock pad
    NvBool bClkCalUpdate;

    //
    // The L2 VIDMEM promotion value which is programmed to
    // NV_PLTCG_LTCS_LTSS_TSTG_CFG_2 register. Bug 1755616
    //
    NvU32 l2VidmemPromote;

    // The initial value of LTC BW Limiter Reads.
    NvU32 initLTCBwLimiterReads;

    // Used for ATSD WAR
    POBJCHANNEL pAtsdWarChannel;

    // Registry key override for sysmem atomics configuration.
    // This is used on ATS systems to determine whether GPU to sysmem atomics
    // are coherent at the L2, or the CPU, among other settings.
    NvU32 sysmemSelectAtomicsConfig;

    // Registry key override for sysmem non-coherent atomics configuration.
    // This is used on ATS systems to determine whether GPU to sysmem atomics
    // for non-cohetrent memory map to L2 or coherent settings
    NvU32 sysmemSelectAtomicsConfigNcoh;

    //
    // Indicates whether atomics configuration has been applied according
    // to registry keys.
    //
    NvBool bAtomicsRegkeyOverridePresent;

    // Registry key override for Peer caching through L2
    // @ref NV_REG_STR_RM_NVLINK_PEER_THROUGH_L2
    // Is peer traffic being forwarded through the L2 hook
    NvU32 nvlinkPeerThroughL2;

    EccBankColAddressMap eccBankColAddressTotals;
    NvBool bEccBankColAddressTotalsValid;

    //
    // This Boolean controls whether we will currently be overriding the
    // POR VBIOS values for per-bank refresh (NV_PFB_FBPA_TIMING22_RFCSBA and
    // NV_PFB_FBPA_TIMING22_RFCSBR) with ones determined to be more suitable for
    // mining. Set by nv2080CtrlCmdFbPatchForMining and consulted during
    // memsysCalcPFBTiming_HAL. See JIRA task GSSRM-712 and its attachments.
    //
    NvBool bPatchPbrForMining;

    FBPAMap FBPAToLTCMap;
#if RMCFG_CHIP_ENABLED(HOPPER)
    LTSMap LTCToLTSMap;
#endif

    /*! For comptag calculation (see bug 258795) */
    NvBool bUseOrigFbreqSize;

    NvBool bDisableZbcDefaultLoad;

    NvBool bZbcFlushEnable = hal
    {
        MAXWELL... | T234D...: NV_TRUE;
        default              : NV_FALSE;
    };

    /*! Flag for turning on/off the ASR feature (Bug: 314114)
     *  Bug 913275 has details on decision to disable HW-ASR in GK10X.*/
    NvBool bAsrEnabled = hal
    {
        dMAXWELL...         : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Note that NISO ASR is a subset of the ASR feature, so it will not
     *  be enabled unless the ASR_ENABLED property (above) and
     *  NISO_ASR_ENABLED_DEF are both enabled for a given product. */
    NvBool bNisoAsrEnabledDef = hal
    {
        dMAXWELL...         : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Flag for turning on/off non-ISO wakeup for ASR
     *
     *  ASR is not used on Kepler and later because MSCG provides better
     *  power savings.  GM20X employs a new power saving feature,
     *  precharge powerdown, which is intended to be used in P0 only, and
     *  which makes use of the same stutter mechanism that ASR used to
     *  use.  If ASR is enabled in vbios, this property determines what
     *  actually happens: if the property is set, precharge powerdown
     *  will be used, and ASR will not be used.  If the property is not
     *  set, ASR will be used.  This behavior is independent of pstate.
     *  (Bug 1373862.) */
    NvBool bAsrWakeup;

    /*! ASR stutter activates precharge powerdown instead of ASR */
    NvBool bUsePrechargePowerdownInsteadOfAsrDef = hal
    {
        GM20X...            : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Indicates whether partitionCount was already initialized */
    NvBool bPartitionCountInitialized;

    NvBool bEccFbpaSupportsSeparateAddrRegs = hal
    {
        AMPERE...           : NV_TRUE;
        default             : NV_FALSE;
    };

    NvBool bEccLtcEnabled;

    /*! Bits for ECC fuse override read from FECS_OVERRIDE_ECC */
    NvBool bEccLtcFecsOverrideOn;
    NvBool bEccLtcFecsOverrideEnabled;

    /*! Compression tags can span 2 compression cache lines */
    NvBool bStraddlingCtags;

    /*! Bug 1761410 and 1760281: LTC portion of the WAR - Disabling 2xRR on all LTC slices */
    NvBool bDisable2xReadReturnBug1761410 = hal
    {
        GP102               : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Disables illegal compstat access interrupt */
    NvBool bDisableIntrIllegalCompstatAccess;

    /*! Use cached GPIO state of FBVDDQ pin during MCLK switch */
    NvBool bBug1790718CacheFbvddqGpioState;

    /*! During MCLK switch disable LF mode prior to self refresh and enable LF mode after self refresh */
    NvBool bBug1866539LowFrequencyMode;

    /*! Bug 200279966: Need to set CYA TSTG_SET_MGMT_1_SERIALIZE_AND_CACHE_VOL for non-nvlink skus */
    NvBool bBug200279966SerializeAndCacheVolWar = hal
    {
        GV100               : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Set when the PMU is required to set the compbit backing store base address */
    NvBool bCbcBaseInfoPmuSend;

    /*! Set when the GDDR5 PMU INIT/DEINIT event handling is required */
    NvBool bMemsysGddr5PmuEventHandle;

    /*! Flag to tell if WAR for bug 1989210 is enabled */
    NvBool bBug1989210MemScriptWarEnabled;

    /*! To avoid revlock with VBIOS, use alternate Scrubber Binaries for suitable VBIOS */
    NvBool bUseAltImagesSecurescrubBug1998166;

    /*! Used to test the top bits of the comptagline, by forcing the
     *  allocation of comptagline (Max, Min) */
    NvBool bForceMaxComptagline;

    /*! Determines if RM should sanity check the value of NUM_ACTIVE_FBPS set by VBIOS. The register is deprecated from Turing+ */
    NvBool bSanityCheckNumActiveFbps = hal
    {
        ...VOLTA            : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Determines if RM should use 1 to 4 Comptagline allocation policy, 1 comptagline mapped to 4 FB pages */
    NvBool bUseOneToFourComptagLineAllocation;

    /*! Determines if RM should use Raw Mode Comptagline allocation policy
     *  RM has already enabled raw mode in ampere for all platforms except simulation, SLI and GSP.
     *  For hopper we wouldn't need scrubber for simulation platforms but we would still need to fix
     *  scrubber for GSP and SLI configs.*/
    NvBool bUseRawModeComptaglineAllocation = hal
    {
        GH100... &~ IG000    : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Set if VPR region is being managed by MODS for verification */
    NvBool bVprRegionManagedByMods = hal
    {
        dTURING... | T234... | T234D...         : NV_TRUE;
        default                                 : NV_FALSE;
    };

    /*! Determines if the WAR for bug 2046774 to override tRP value is enabled
     *  This PDB being true only indicates the chips on which this WAR is enabled and does not assure that the WAR will be
     *  applied to all the SKUs for the given chips. The actual SKUs for which it will be applied is determined in
     *  memsysTRPOverrideWar_xyz.*/
    NvBool bBug2046774TripOverrideWarEnabled = hal
    {
        GV100               : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Determines if HSHUB HW CLock Gating i.e BLCG/SLCG is supported or not */
    NvBool bHshubHwClockGatingSupportedDef = hal
    {
        (TU116 | TU117 | dAMPERE...) &~ DFPGA : NV_TRUE;
        default                               : NV_FALSE;
    };

    /*! Determines if the SLCG for FBPA nees to programmed securely by PMU or not */
    NvBool bFbpaSlcgSecureProgrammingSupportedDef = hal
    {
        dTURING             : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! MMU HW bug 2144827 */
    NvBool bBug2144827MmuPdbCacheMiss = hal
    {
        TU102 | TU104 | TU106 : NV_TRUE;
        default               : NV_FALSE;
    };

    /*! WAR for asserts in GET_ACTIVE_FBPS (remove once all subtracted chips are deprecated) */
    NvBool bGetActiveFbpsWarBug2762001Def = hal
    {
        ~GM10X              : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Is the WAR for BUG 2968134 enabled */
    NvBool bBug2968134War = hal
    {
        GA100               : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Skip DS Table Programming for GA10x Chips */
    NvBool bSkipDsTableProgramming = hal
    {
        (AMPERE...ADA | GH202 | G000) &~ GA100     : NV_TRUE;
        default                                    : NV_FALSE;
    };

    NvBool bMidFrameMclkSwitchSuppported = hal
    {
        dMAXWELL...         : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Indicates that vbios has memclock 1.1 and memtweak 2.0 and above tables (added as part of 28nm FB effort gf117/kepler chips) */
    NvBool bUsingVbiosMemclock11AndAboveTables;

    /*! Indicates if the FB address training pattern is loaded for high speed mclk mode */
    NvBool bGddr5AddressTrainingPatternLoaded;

    /*! Indicates if address training needs to be performed when switching to high-speed mclk mode */
    NvBool bGddr5EnableAddressTraining;

    /*! If address retraining WAR is disabled by regkey */
    NvBool bGddr5AddressRetrainingWarDisabled;

    /*! Indicates if vref training needs to be performed when switching to high-speed mclk mode */
    NvBool bGddr5EnableVrefTraining;

    /*! Indicate whether fpba is present or not */
    NvBool bFbpaPresent = hal
    {
        dMAXWELL... &~ (GV11B | TEGRA_DGPU_AMPERE | TEGRA_DGPU_ADA | IG000) : NV_TRUE;
        default                                                             : NV_FALSE;
    };

    /*! Indicates if address training buffer contains a set of training patterns for periodic training */
    NvBool bUseAddrTrainingPatternsForPeriodicTraining;

    /*! Increase the dynamic RRRB computed for ISO to prevent underflows */
    NvBool bBug875526IncreaseIsoDynamicRrrbDef = hal
    {
        dMAXWELL...         : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Use average value of dynamic RRRB for ISO
     *
     * If this is set, REDUCED_RRRB is programmed based on the
     * average of the number of RRRB entries required for the display
     * mode and the number of RRRB entries required to support the max
     * ISO BW for the pstate.
     *
     * Originally (prior to Kepler), REDUCED_RRRB was programmed based
     * on the number of entries required for the display mode.  Then to
     * fix a GK107 underflow problem (bug 875526) it was changed to use
     * the number of RRRB entries required to support the max ISO BW for
     * the pstate, so more entries would be reserved for ISO.  Now for
     * GP107 we are taking the average of the two, to fix a hang problem
     * (bug 1957855).  Reducing the RRRB entries reserved for ISO again
     * increases the underflow risk, but Pascal has OOO (out of order)
     * return, and it is thought that this will help reduce the
     * underflow risk.
     *
     * In order to use the average calculation,
     * bBug875526IncreaseIsoDynamicRrrbDef must also be set. */
    NvBool bBug1957855AverageIsoDynamicRrrbDef = hal
    {
        GP107               : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Measured FB latency exceeds expected values for unknown reasons; use the measured value in IMP calculations to avoid underflows */
    NvBool bBug200189917PatchFbLatencyForImpDef = hal
    {
        GP102...            : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! IHUB latency is included in the calculated value for RRRB latency
     *
     * Originally, IMP used a single latency value that included FB latency
     * (DRAMCLK, LTCCLK, XBARCLK, and SYSCLK domains) and IHUB latency (HUBCLK
     * domain).  Later, the algorithm was refined such that some calculations
     * (specifically, related to RRRB BW and REQ_LIMIT) were to use FB latency
     * excluding IHUB latency, while other calculations were to use the total
     * latency.  These refinements were not implemented until Ampere.  Earlier
     * chips retain the original behavior for now, to reduce testing and risk
     * of regression.
     *
     * This restores the original behavior.  It is valid for dGPU NvDisplay
     * chips only. */
    NvBool bBug2971870ImpIncludeIhubLatencyInRrrbLatencyDef = hal
    {
        AMPERE...           : NV_FALSE;
        default             : NV_TRUE;
    };

    /*! Reduce P5 available ISO BW to 80%
     * P5 available ISO BW is reduced to 80%, bumping some P5 display
     * modes to P3, to work around some underflow problems that were
     * observed at P5. */
    NvBool bBug2394390ReduceAvailableBandwidthDef = hal
    {
        TURING              : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Determines if RM should use 1 to 1 Comptagline allocation policy */
    NvBool bUse1to1ComptaglineAllocation;

        /*! Use alternate L2 arbitration scheme to prevent livelock */
    NvBool bBug881757UseAlternateL2Arbitration  = hal
    {
        GM20X               : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Are FB clamps supported on the chip */
    NvBool bChipSupportsFbClampsDef = hal
    {
        dMAXWELL...         : NV_TRUE;
        default             : NV_FALSE;
    };

    /*!  Defer first pstate change on Elpida memory  */
    NvBool bBug171405ElpidaMemoryDeferPstateChange;

    NvBool bDisablePlcForCertainOffsetsBug3046774 = hal
    {
#if defined(USE_AMAPLIB)
        AMPERE              : NV_TRUE;
#endif
        default             : NV_FALSE;
    };

    /*! Is PAKS swizzle enabled in FB */
    NvBool bPaksSwizzleEnabled = hal
    {
        MAXWELL...          : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Program Vclamp & Vauxp for each mclk switch */
    NvBool bProgramBrickVclampVauxp = hal
    {
        GM20X...            : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Bug 1618435: SW WAR for writing to FECS_OVERRIDE registers during PGRAPH reset */
    NvBool bBug1618435CapsFeatureOverride = hal
    {
        GP100               : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! If set, RM is allowed to allocate compression tagline 0 for any surface */
    NvBool bAllowComptagZero;

    /*! Set to True if driver supports Tiled Resource Compression on this chip */
    NvBool bTrcSupported = hal
    {
        dMAXWELL            : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Bug 1644430: SW WAR for always setting _RECIRCULATE bit to _AFTER_DRAINING_PENDING */
    NvBool bBug1644430AlwaysAfterDrainingPending = hal
    {
        GP100 | TURING      : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Set if HBM AERR should be forcibly disabled. */
    NvBool bAerrForceDisable;

    /*! Set if we have to use hybrid pads and the corresponding receiver powerdown sequence */
    NvBool bUseWinidlePwrdsAndHybridPads = hal
    {
        GP10X... &~ GP100   : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! WAR for bug 1730392, preventing a CBC livelock */
    NvBool bIsoCommitUnallocateNever = hal
    {
        GM204               : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! HBM2 memory running in HBM1/legacy mode */
    NvBool bHbm2InHbm1Mode = hal
    {
        GP100 | GV100       : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Enables writing of _CALGROUP_CFG_VDDP_MODE from a separate flag in Vbios other than VDDP_MODE flag */
    NvBool bSeparateCalgroupVddpModeDef = hal
    {
        GP102...            : NV_TRUE;
        default             : NV_FALSE;
    };

    /*!  Disables Robust Channel recovery on double bit errors */
    NvBool bEccDisableRcOnDblBitError;

    /*!  Assert on an ECC error  */
    NvBool bAssertOnEcc;

    /*! Set if we know vbios is in the last portion of reserved memory. */
    NvBool bVbiosInRsvdMemory;

    /*!  Tells if COMPBIT_BACKING_SIZE has been overridden to zero (i.e. disabled) */
    NvBool bDisableCompbitBacking = hal
    {
        DFPGA               : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! Set to enable one-time pre-fill of L2 during fb pre-init. */
    NvBool bL2PreFill;

    /*!  Locates RM reserved memory at the bottom of FB (instead of the top) */
    NvBool bReservedMemAtBottom;

    NvBool bFbpaShadowRegistersAvailable = hal
    {
        dMAXWELL...dVOLTA   : NV_TRUE;
        default             : NV_FALSE;
    };

    /*! ECC is enabled in FBPA or not. */
    NvBool bEccFbpaEnabled;

    /*! Used to disable post L2 compression */
    NvBool bDisablePostL2Compression;

    /*! Used to disable LRC coalescing */
    NvBool bDisableLRCCoalescing;

    /*! Determine if the RAS CPU Firmware can handle FB ECC interrupts (self-hosted mode only) */
    NvBool bCpuFirmwareEccInterruptHandlerReady;

    /*! global count of zbc objects */
    NvU32 zbcObjects;

    /*! ZBC-kind surfaces are allocated by PF */
    NvBool bPfZbcSurfacesExist;

    /*! Determine if coherent link between CPU and GPU is present */
    NvBool bCoherentCpuLinkPresent;

    /*! Allocate compbit backing store as a seperate region */
    NvBool bAllocateCompbitStoreAsRegion = hal
    {
        PF_KERNEL_ONLY | VF | PF_MONOLITHIC : NV_FALSE;
        UCODE                               : hal
        {
            dTURING...dADA &~ (TEGRA_DGPU)     : NV_TRUE;
            default                            : NV_FALSE;
        };

    };

    /*! Array of apertures used to access LTC registers with 0-based register macros. */
    IO_APERTURE *pLtcApertures;

    /*! Number of apertures created for LTC, this includes unicast and the broadcast aperture.
     *  ltcApertureCount = numLtcs + 1 (1 extra for the broadcast aperture).
     */
    NvU32 ltcApertureCount;
};

#endif // RM_STRICT_CONFIG_EMIT_MEMORY_SYSTEM_DEFINITIONS == 1

#endif // MEM_SYS_H
