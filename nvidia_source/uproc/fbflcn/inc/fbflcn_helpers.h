/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2016-2019 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#ifndef FBFLCN_HELPERS_H
#define FBFLCN_HELPERS_H

#include "fbflcn_defines.h"
#include "nvuproc.h"

// event definition:
//  debug printout is limitied to the lowest 24 bit due to a prefix header in the msb.
#define EVENT_MASK_CLEAR (0x0)
#define EVENT_MASK_CMD_QUEUE0 (1<<0)
#define EVENT_MASK_CMD_QUEUE1 (1<<1)
#define EVENT_MASK_CMD_QUEUE2 (1<<2)
#define EVENT_MASK_CMD_QUEUE3 (1<<3)
#define EVENT_MASK_TIMER_EVENT (1<<8)
#define EVENT_MASK_IEEE1500_TEMP_MEASURE (1<<9)
#define EVENT_MASK_TEMP_TRACKING (1<<10)
#define EVENT_MASK_IEEE1500_PERIODIC_TR (1<<11)
#define EVENT_MASK_EXECUTE_MCLK_SWITCH (1<<16)
#define EVENT_SAVE_TRAINING_DATA (1<<17)


#define max(a,b) \
		({ __typeof__ (a) _a = (a); \
		__typeof__ (b) _b = (b); \
		_a > _b ? _a : _b; })

#define min(a,b) \
		({ __typeof__ (a) _a = (a); \
		__typeof__ (b) _b = (b); \
		_a < _b ? _a : _b; })

/*
 * falcon halt function macro
 */
#define FBFLCN_HALT(code) \
{                         \
	NvU32 pc;             \
	falc_rspr(pc,PC);     \
	falc_stxb_i((NvU32*)(NV_CFBFALCON_FIRMWARE_MAILBOX(14)), 0, pc); \
	falc_stxb_i((NvU32*)(NV_CFBFALCON_FIRMWARE_MAILBOX(15)), 0, code); \
	falc_halt();  \
}

/*
 * special for nitroC
 */
#define NIO_PRINT(...) { }
#define NIO_ERROR(fmt,...) { }

#define LIMIT(a,b,code) \
        ({ __typeof__ (a) _a = (a); \
        __typeof__ (b) _b = (b); \
        if (_a > _b) { FBFLCN_HALT(code); }})
/*
 * Event Handling
 */
extern volatile NvU32 gEventVector;
void enableEvent(NvU32 eventMask);
void disableEvent(NvU32 eventMask);
NvBool testEvent(NvU32 eventMask);
void clearEvent(void);

#include "config/fbfalcon-config.h"
#if (FBFALCONCFG_FEATURE_ENABLED(FBFALCONCORE_ADDITIONS_GA10X))
void enableIntEvent(NvU32 eventMask);
void joinIntEvent(void);
NvBool testIntEvent(NvU32 eventMask);
#endif

/*
 * lock and unlock for atomic code segements
 */
void lock(void);
void unlock(void);

/*
 * memcopy operations
 */
void* memcpyNvU8(void *s1, const void *s2, NvU32 n);
void *memsetNvU8(void *s1, NvU8 val, NvU32 n);

/*
 * parition handling
 */

extern NvU32 gDisabledFBPAMask;
extern NvU8  gNumberOfPartitions;
extern NvU32 gLowestIndexValidPartition;
extern NvU32 localEnabledFBPAHalfPartitionMask;
extern NvU32 localDisabledFbioMask;
extern NvU32 localEnabledFBPAMask;

// getter function for the partition enabled bit
NvBool isPartitionEnabled(NvU8 inx);
// getter function for half partition enabled bit
NvBool isLowerHalfPartitionEnabled(NvU8 inx);
static inline NvBool isUpperHalfPartitionEnabled(NvU8 inx) GCC_ATTRIB_ALWAYSINLINE();
NvU32 unicast (NvU32 priv_addr, NvU32 partition);
NvU32 detectPLLFrequencyMHz(void);
void delay_us (NvU32 delayInMicroSec);
void detectLowestIndexValidPartition(void);
static inline NvU32 getPartitionMask(void) GCC_ATTRIB_ALWAYSINLINE();
static inline NvU32 getDisabledPartitionMask(void) GCC_ATTRIB_ALWAYSINLINE();
static inline NvU32 unicastMasterReadFromBroadcastRegister (NvU32 priv_addr) GCC_ATTRIB_ALWAYSINLINE();
static inline NvU32 multicastMasterWriteFromBrodcastRegister (NvU32 priv_addr) GCC_ATTRIB_ALWAYSINLINE();

#if (FBFALCONCFG_FEATURE_ENABLED(FBFALCONCORE_ADDITIONS_GH10X))
//Helper functions for L2 slice disable
void read_l2_slice_disable_fuse(void);
NvBool isL2SliceDisabled(NvU8 pa_idx, NvU8 subp_idx, NvU8 channel_idx);
NvBool isSubpDisabled(NvU8 pa_idx, NvU8 subp_idx);
#endif
//
// inline functions
//
static inline NvBool isUpperHalfPartitionEnabled(NvU8 inx) { return isPartitionEnabled(inx);}
static inline NvU32 getPartitionMask(void) { return localEnabledFBPAMask;}
static inline NvU32 getDisabledPartitionMask(void) { return localDisabledFbioMask;}

// Translate broadcast read to single unicast read for serial priv
// Should be used to translate address for every ldx load from serial priv
static inline NvU32
unicastMasterReadFromBroadcastRegister
(
		NvU32 priv_addr
)
{
	NvU32 retval = priv_addr + gLowestIndexValidPartition - 0x000a0000;
	return retval;
}

// Translate generic priv access to the controlling MC group accessing serial priv
// at the moment this is programmed in vbios into MC2 (multicast 2)
// mcmaster_write_from_bcreg
static inline NvU32
multicastMasterWriteFromBrodcastRegister
(
		NvU32 priv_addr
)
{
	NvU32 retval = priv_addr + 0x00088000 - 0x000a0000;
	return retval;
}



#endif
