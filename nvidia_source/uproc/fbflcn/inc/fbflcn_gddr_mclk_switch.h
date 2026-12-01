#ifndef FBFLCN_GDDR_MCLK_SWITCH_H
#define FBFLCN_GDDR_MCLK_SWITCH_H

#include <nvtypes.h>
#include "nvuproc.h"

#include "fbflcn_defines.h"
#include "config/fbfalcon-config.h"


#define VBIOS_TABLE_SUPPORT

#ifndef VBIOS_TABLE_SUPPORT
#define LEGACY_STANDSIM_SUPPORT
#endif // ~VBIOS_TABLE_SUPPORT

NvBool GblAddrTrPerformedOnce;
NvBool gSaveRequiredAfterFirstMclkSwitch;

NvU32 doMclkSwitchPrimary (NvU32 targetFreqMHz, NvBool bPreAddressBootTraining, NvBool bPostAddressBootTraining, NvBool bPostWckRdWrBootTraining)
	GCC_ATTRIB_SECTION("memory", "doMclkSwitchPrimary");
NvU32 doMclkSwitchInMultipleStages(NvU32 targetFreqKHz, NvBool bPreAddressBootTraining, NvBool bPostAddressBootTraining, NvBool bPostWckRdWrBootTraining)
	GCC_ATTRIB_SECTION("memory", "doMclkSwitchInMultipleStages");
void gddr_edc_tracking (void)
  GCC_ATTRIB_SECTION("memory", "gddr_edc_tracking");
#if ((FBFALCONCFG_FEATURE_ENABLED(FBFALCONCORE_ADDITIONS_GA10X)))
void gddr_in_boot_training(NvBool in_boot_trng)
  GCC_ATTRIB_SECTION("memory", "gddr_in_boot_training");
#endif
#endif // FBFLCN_GDDR_MCLK_SWITCH_H
