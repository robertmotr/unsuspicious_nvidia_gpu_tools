/*
 * NVIDIA_COPYRIGHT_BEGIN
 *
 * Copyright 2020 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * NVIDIA_COPYRIGHT_END
 */

#ifndef HWPM_RECORD_FORMAT_H
#define HWPM_RECORD_FORMAT_H

#include <assert.h>
#include "core/include/rc.h"
#include "core/include/types.h"

// Copied from /sw/devtools/Agora/Dev/Perfkit/Shared/Perfkit/Modules/Target/Counters/Hwpm/Inc/Perfkit/Counters/Hwpm/TargetMicroPassHwpm.h

// =============================================================================
// Mode E Record
// =============================================================================

// Basic mode E record in the native HW layout
struct ModeERecordRaw
{
    union
    {
        UINT64 timestamp;
        struct
        {
            UINT32 timestamp_lo;
            UINT08 timestamp_hi;
            UINT08 perfmon_id;
            UINT16 smplcnt_ds_sz;
        };
    };

    // counter results
    union
    {
        UINT32 counter[4];
        struct
        {
            UINT32 event;
            UINT32 trig0;
            UINT32 trig1;
            UINT32 sampl;
        };
    };

    UINT32 zero2;
    UINT32 zero3;
};

/*  Imported from \\hw\nvgpu_gvlit1\ip\perf\hwpm\2.0\defs\public\registers\pri_perf_pmm.ref with below corrections
    1) timestamp[40:32] => timestamp[39:32]

        15                     8 7                     0
        .--+--+--+--+--+--+--+--+--+--+--+--+--+--+-----.
0x00    |                timestamp[15:0]                |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x02    |                timestamp[31:16]               |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x04    |    PERFMONID[7:0]     |   timestamp[39:32]    |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x06    |0 |0 |SZ|DS|PMID[10:8]|     SMPLCNT[8:0]       |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x08    |                  count0[15:0]                 |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x0A    |                  count0[31:16]                |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x0C    |                  count1[15:0]                 |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x0E    |                  count1[31:16]                |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x10    |                  count2[15:0]                 |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x12    |                  count2[31:16]                |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x14    |                  count3[15:0]                 |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x16    |                  count3[31:16]                |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x18    |           pm local trigger B count            |  <-- or TOTAL_TRIG_RCV[15:0] if PMLOCALTRIGB_EN_DISABLE
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x1A    |                   bookmark B                  |  <-- or TOTAL_TRIG_RCV[31:0] if PMLOCALTRIGB_EN_DISABLE
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x1C    |           pm local trigger A count            |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x1E    |                   bookmark A                  |
        `--+--+--+--+--+--+--+--+--+--+--+--+--+--+-----'
*/

struct ModeERecordVolta : ModeERecordRaw
{
    static const UINT64 TimestampMask = 0x000000ffffffffffull;  // lower 40 bits

    RC GetTimestamp(UINT64 &Value) const
    {
        const UINT64 timestampMasked = timestamp & TimestampMask;
        Value = timestampMasked;
        return OK;
    }

    RC GetSampleCount(UINT16 &Value) const
    {
        UINT16 sampleCount = smplcnt_ds_sz & 0x01FF;
        Value = sampleCount;
        return OK;
    }

    RC GetPerfmonId(UINT32 &Value) const
    {
        UINT32 perfmonId_lsb = perfmon_id;
        UINT32 perfmonId_msb = (smplcnt_ds_sz & 0xe00) >> 1;
        UINT32 perfmonId = perfmonId_msb | perfmonId_lsb;
        Value = perfmonId;
        return OK;
    }

    RC GetTriggerCount(UINT32 &Value) const
    {
        Value = zero2;
        return OK;
    }

    bool IsDelayedSampled() const
    {
        UINT08 ds = (smplcnt_ds_sz >> 12) & 0x1;
        return !!ds;
    }

    bool Is32B() const
    {
        UINT08 sz = (smplcnt_ds_sz >> 13) & 0x1;
        return !sz;
    }
};

// =============================================================================
// Mode C Record
// =============================================================================

// Basic Mode C record in the native HW layout
struct ModeCRecordRaw
{
    UINT16 timestamp_15_0;

    union
    {
        UINT16 timestamp_31_16;
        struct
        {
            UINT08 timestamp_23_16;
            UINT08 total_trig_rcv_7_0;
        };
    };

    union
    {
        UINT08 timestamp_39_32;
        UINT08 total_trig_rcv_15_8;
    };

    UINT08 perfmon_id;
    UINT16 smplcnt_ds_sz_or_pmid;

    union
    {
        UINT16 counter[12];
        struct
        {
            UINT16 counter_2B[4];
            UINT32 counter_4B[4];
        };
    };
};

/*      https://p4viewer.nvidia.com/get//hw/nvgpu/ip/perf/hwpm/4.1/defs/public/registers/pri_perf_pmm.ref

           _MODEC_4X16_4X32_DISABLE                          _MODEC_4X16_4X32_RECONFIGURE

        15                     8 7                     0    15                     8 7                      0
        .--+--+--+--+--+--+--+--+--+--+--+--+--+--+-----.   .--+--+--+--+--+--+--+--+--+--+--+--+--+--+-----.
0x00    |                timestamp[15:0]                |   |                timestamp[15:0]                |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x02    |                timestamp[31:16]               |   |                timestamp[31:16]               | 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x02    |  TOTAL_TRIG_RCV[7:0]  |   timestamp[23:16]    |   |  TOTAL_TRIG_RCV[7:0]  |   timestamp[23:16]    | <-- or TOTAL_TRIG_RCV[7:0] only if TRIGRCV_IN_MODEC is set  
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x04    |    PERFMONID[7:0]     |   timestamp[39:32]    |   |    PERFMONID[7:0]     |   timestamp[39:32]    | 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x04    |    PERFMONID[7:0]     | TOTAL_TRIG_RCV[15:8]  |   |    PERFMONID[7:0]     | TOTAL_TRIG_RCV[15:8]  | <-- or TOTAL_TRIG_RCV[15:8] only if TRIGRCV_IN_MODEC is set
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x06    |0 |0 |0 |DS|PMID[10:8]|     SMPLCNT[8:0]       |   |0 |0 |0 |DS|PMID[10:8]|     SMPLCNT[8:0]       | 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x08    |                  count0[15:0]                 |   |                  count0[15:0]                 |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x0A    |                  count1[15:0]                 |   |                  count1[15:0]                 |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x0C    |                  count2[15:0]                 |   |                  count2[15:0]                 |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x0E    |                  count3[15:0]                 |   |                  count3[15:0]                 |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x10    |                  count4[15:0]                 |   |                  count4[15:0]                 |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x12    |                  count5[15:0]                 |   |                  count4[31:16]                |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x14    |                  count6[15:0]                 |   |                  count6[15:0]                 |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x16    |                  count7[15:0]                 |   |                  count6[31:16]                |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x18    |                  count8[15:0]                 |   |                  count8[15:0]                 |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x1A    |                  count9[15:0]                 |   |                  count8[31:16]                |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x1C    |                  count10[15:0]                |   |                  count10[15:0]                | <-- or 'pm local trigger A count' if NV_PERF_PMM_CONTROLB_PMLOCALTRIGA_EN is enabled 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+   +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x1E    |                  count11[15:0]                |   |                  count10[31:16]               | <-- or 'bookmark A' if NV_PERF_PMM_CONTROLB_PMLOCALTRIGA_EN is enabled
        `--+--+--+--+--+--+--+--+--+--+--+--+--+--+-----'   `--+--+--+--+--+--+--+--+--+--+--+--+--+--+-----'
*/

struct ModeCRecordVolta_12x16 : public ModeCRecordRaw
{
    static const UINT64 TimestampMask = 0x000000ffffffffffull;  // lower 40 bits(TRIGRCV_IN_MODEC_DISABLE)

    RC GetTimestamp(UINT64 &Value)
    {
        const UINT64 timestamp64 = *(reinterpret_cast<UINT64*>(this));
        const UINT64 timestampMasked = timestamp64 & TimestampMask;
        Value = timestampMasked;
        return OK;
    }

    RC GetSampleCount(UINT16 &Value) const
    {
        UINT16 sampleCount = smplcnt_ds_sz_or_pmid & 0x01FF;
        Value = sampleCount;
        return OK;
    }

    RC GetPerfmonId(UINT32 &Value) const
    {
        const UINT32 perfmonId_lsb = perfmon_id;
        const UINT32 perfmonId_msb = (smplcnt_ds_sz_or_pmid & 0xe00) >> 1;
        const UINT32 perfmonId = perfmonId_msb | perfmonId_lsb;
        Value = perfmonId;
        return OK;
    }

    bool IsDelayedSampled() const
    {
        UINT08 ds = (smplcnt_ds_sz_or_pmid >> 12) & 0x1;
        return !!ds;
    }
};

/*
//hw/nvgpu/ip/perf/hwpm/4.1/defs/public/registers/pri_perf_pma.ref

APPENDIX D - PMA RECORD FORMAT 
 
PMA PERFMONID = 0x7FF  Other Perfmons should not be programmed to use that ID. 
 
        15                     8 7                     0 
        .--+--+--+--+--+--+--+--+--+--+--+--+--+--+-----. 
0x00    |                timestamp[15:0]                |            
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x02    |                timestamp[31:16]               | 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x04    |    PERFMONID[7:0]     |   timestamp[40:32]    | 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x06    |0 |0 |SZ|DR| PMID[10:8]|   unused              |   
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x08    |                  start[15:0]                  | 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x0A    |                  start[31:16]                 | 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x0C    |                  end[15:0]                    | 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x0E    |                  end[31:16]                   | 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x10    |                  total[15:0]                  |            
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x12    |                  total[31:16]                 | 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x14    |                  bookmark[15:0]               | 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x16    |                  bookmark[31:16]              | 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x18    |                  PTIMER[10:0]  | 0  0  0  0  0| 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x1A    |                  PTIMER[26:11]                | 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x1C    |                  PTIMER[42:27]                | 
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+ 
0x1E    | 0  0  0|         PTIMER[55:43]                | 
        `--+--+--+--+--+--+--+--+--+--+--+--+--+--+-----' 

PTIMER - 56 bits (32 bit granulariy) global timer on fixed frequency clock
incoming from the SOC in gray code format.
The DR bit stands for dropped record. The PMA can only process 1 packet at a time, 
until it goes into the record buffer. All the triggers which come in during this period 
will not have packets generated for each of them.
If the PMA gets multiple triggers in a short window, then it only sends the packet for the first trigger.
The trigger counts are updated to account for the missed triggers.
After it completes processing the first packet, it then sends a packet when a new trigger comes in.
To indicate this, the DR bit will be set to 1 in the packet that is sent next. 
The DR bit will be seen as set when the difference in total trigger counts is more than 1 
in the current and the previous packet.
*/

// copied from //sw/devtools/Agora/Dev/Perfkit/Shared/Perfkit/Modules/Target/Counters/Hwpm/Inc/Perfkit/Counters/Hwpm/TargetMicroPassHwpm.h

// PMA Record
enum { PMA_PerfmonId = 0x7FF }; // Other perfmons should not be programmed to use this ID.

struct PmaRecordRaw
{
    UINT32 timestamp_lo;
    UINT08 timestamp_hi;
    UINT08 perfmon_id;
    UINT16 sz_dr_pmid; // "dr" stands for dropped record

    UINT32 start_trigger_count;
    UINT32 stop_trigger_count;
    UINT32 total_trigger_count;

    UINT32 bookmark;
    UINT64 ptimer;
};

// adapted from PmaRecordTuring in //sw/devtools/Agora/Dev/Perfkit/Shared/Perfkit/Modules/Target/Counters/Hwpm/Inc/Perfkit/Counters/Hwpm/TargetMicroPassHwpm.h

struct PmaRecordSoc : public PmaRecordRaw
{
    UINT32 GetPerfmonId(UINT32 &Value) const
    {
        UINT32 perfmonId_lsb = perfmon_id;
        UINT32 perfmonId_msb = (sz_dr_pmid & 0xe00) >> 1;  // there is an unused bit in position 8
        UINT32 perfmonId = perfmonId_msb | perfmonId_lsb;
        Value = perfmonId;
        return OK;
    }

    bool IsDroppedRecord() const
    {
        const UINT08 dr = (sz_dr_pmid >> 12) & 0x1;
        return !!dr;
    }

    // Number of start triggers sent to perfmons
    RC GetStartTriggerCount(UINT32 &Value) const
    {
        Value = start_trigger_count;
        return OK;
    }

    // Number of end/stop triggers sent to perfmons
    RC GetStopTriggerCount(UINT32 &Value) const
    {
        Value = stop_trigger_count;
        return OK;
    }

    // The total number of triggers including PMA pulses sent to perfmons
    RC GetTotalTriggerCount(UINT32 &Value) const
    {
        Value = total_trigger_count;
        return OK;
    }

    // The last value from the PmTrigger packet
    RC GetBookmark(UINT32 &Value) const
    {
        Value = bookmark;
        return OK;
    }

    // TODO: is the PTIMER value in gray code?
    // From empirical testing, it doesn't look that way.
    RC GetPtimer(UINT64 &Value) const
    {
        UINT64 ptimer_val = (ptimer & 0x1fffffffffffffe0ull) >> 5;
#if 0
        // http://morwenn.github.io/cpp-gray/converting-to-and-from-gray-code/
        ptimer_val = ptimer_val ^ (ptimer_val >> 32);
        ptimer_val = ptimer_val ^ (ptimer_val >> 16);
        ptimer_val = ptimer_val ^ (ptimer_val >> 8);
        ptimer_val = ptimer_val ^ (ptimer_val >> 4);
        ptimer_val = ptimer_val ^ (ptimer_val >> 2);
        ptimer_val = ptimer_val ^ (ptimer_val >> 1);
#endif
        Value = ptimer_val;
        return OK;
    }
};

// adapted from PmRecordVoltaCommonPrefix in //sw/devtools/Agora/Dev/Perfkit/Shared/Perfkit/Modules/Target/Counters/Hwpm/Inc/Perfkit/Counters/Hwpm/TargetMicroPassHwpm.h

struct PmRecordSocCommonPrefix
{
/*
        15                     8 7                     0
        .--+--+--+--+--+--+--+--+--+--+--+--+--+--+-----.
0x00    |                    data0                      |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x02    |                    data1                      |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x04    |    PERFMONID[7:0]     |        data2          |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
0x06    |   data4   |PMID[10:8]|         data3          |
        +--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
*/
    UINT16 data0_2B;
    UINT16 data1_2B;
    UINT08 data2_1B;
    UINT08 perfmon_id;
    UINT08 data3_1B;
    UINT08 data4_pmid;

    RC GetPerfmonId(UINT32 &Value) const
    {
        const UINT32 perfmonId_lsb = perfmon_id;
        const UINT32 perfmonId_msb = (data4_pmid & 0xe) << 7;
        const UINT32 perfmonId = perfmonId_msb | perfmonId_lsb;
        Value = perfmonId;
        return OK;
    }
};

static_assert(sizeof(PmRecordSocCommonPrefix) == 8, "sizeof(PmRecordSocCommonPrefix) == 8B");

#endif
