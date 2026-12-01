/**
 * @file hal_v1.h
 * @brief Interface for the DRAM HAL library. Include this file to use the logical to physical DRAM mapping provided by HAL library.
 * @details The DRAM HAL library maps the _logical_ DRAM parameters provided by the AMAP library to 
 * _physical_ parameters at the DRAM hardware (beat in a burst, dq pin, etc). The HAL can be configured for a specific DRAM type.
 * This file depends on amap_v1.h, as they share some struct definitions. The DRAM HAL version(v1) will be tied to the amap version.
 * 
 * @author Himaja Valavala (hvalavala@nvidia.com)
 * @date 18 May, 2016
 * @version 1.0
 */

#ifndef HAL_V1_H
#define HAL_V1_H

#include "amap_v1.h"

// This bit of code is needed when the files are built as part of nvshared.so with t_make
// The visibility attribute is required to make the functions visible outside the so
// The code is copied from clib/nvshared.h (Not including nvshared.h as it has other dependencies)
// NOTE: Windows build is not supported
#ifndef WIN32
# ifdef GCC_HASCLASSVISIBILITY
#     define NVSHAREDEXPORT __attribute__ ((visibility("default")))
# else
#     define NVSHAREDEXPORT
# endif
#else
# define NVSHAREDEXPORT
#endif

#ifdef USE_LOCAL_AMAPLIB
using namespace AMAPLIB_HW;
#endif

#ifdef __cplusplus
extern "C" {
#endif


enum DramType {
    DRAM_TYPE_HBM1,
    DRAM_TYPE_HBM2,
    DRAM_TYPE_GDDR5,
    DRAM_TYPE_GDDR5X,
    DRAM_TYPE_GDDR6,
	DRAM_TYPE_GDDR6X,
    DRAM_TYPE_HBM3
};

/** 
 * @brief Input parameters for configuring the DRAM HAL.
 */
typedef struct {
    enum DramType type;
    enum AmapLitter litter;
    uint32_t numPseudoChannels;
    uint32_t burstLength;
    uint32_t numRanks;
    uint32_t numBanksPerRank;
    uint64_t fsLtcMask;
    uint64_t fsFbioMask;
    uint64_t fsHalfFbpaEnMask;
} DramConfParamsV1;

/**
  * @brief Chip parameters for helper functions
  */
typedef struct {
    enum DramType dramType;
    enum AmapLitter litter;
} DramHalChipConfV1;

/**
 * @brief Output DRAM parameters at hardware for a given PA and logical DramParams 
 * HAL calculates the beat in a DRAM burst and the DQ pin for given input. 
 * The value of logical column from the input is translated to the physical column based on DRAM type.
 * subp may be flipped for some partitions based on the litter.
 * Some entries like row, bank, etc may be left unchanged from the input DramParams.
 */
typedef struct {
    uint32_t ltcId;
    uint32_t subp;
    uint32_t fbioId;
    uint32_t site;
    uint32_t channel;
    uint32_t rank;
    uint64_t row;
    uint32_t bank;
    uint32_t column;
    uint32_t pseudoChannel;
    uint32_t beat;  /**< which beat of the DRAM burst has the data */
    uint32_t pin;   /**< which DQ pin on the data bus corresponds to the input bit */
} HwParamsV1;

/**
 * @brief Input to the function mapDramHwToAmapV1 for converting R,B,C etc from RTL to logical values for amaplib
 * This is meant for use by the FBPA stand_sim testbench environment for checking equivalency between amaplib and RTL.
 */
typedef struct {
    uint64_t row;
    uint32_t bank;
    uint32_t column;
    uint32_t extBank;
    uint32_t fbioPartition;
    uint32_t subp;
    uint32_t pseudoChannel;
} HwToAmapInputV1;

/** 
 * @brief Creates a new DRAM HAL configuration. 
 * Needs to be called to configure the HAL before other library functions can be used.
 * Can be called multiple times, once for each new configuration.
 * @param conf Pointer to the DramConfParamsV1 struct containing input configuration parameters
 * @return Returns a handle of type void* to a config object used internally by the DRAM type-specific HAL library.
 * Pass this handle to the mapping function(s) to work based on the configuration.
 * Be sure to free the config object by calling freeDramConfV1(..) on it at the end of its use.
 */
NVSHAREDEXPORT void* configNewDramHalV1(const DramConfParamsV1 *conf);

NVSHAREDEXPORT void printDramHalConfigV1(const void *dramConf);
NVSHAREDEXPORT void configDramHalTypeV1(const void *dramConf, enum DramType type);
NVSHAREDEXPORT void configDramHalLitterV1(const void *dramConf, enum AmapLitter litter);
NVSHAREDEXPORT void configDramHalNumPseudoChannelsV1(const void *dramConf, uint32_t numPseudoChannels);
NVSHAREDEXPORT void configDramHalBurstLengthV1(const void *dramConf, uint32_t burstLength);
NVSHAREDEXPORT void configDramHalNumRanksV1(const void *dramConf, uint32_t numRanks);
NVSHAREDEXPORT void configDramHalNumBanksPerRankV1(const void *dramConf, uint32_t numBanksPerRank);
NVSHAREDEXPORT void configDramHalFsLtcMaskV1(const void *dramConf, uint64_t fsLtcMask);
NVSHAREDEXPORT void configDramHalFsFbioMaskV1(const void *dramConf, uint64_t fsFbioMask);
NVSHAREDEXPORT void configDramHalFsHalfFbpaMaskV1(const void *dramConf, uint64_t fsHalfFbpaEnMask);

/**
* @brief For ECC in gh100, priv ring will build the logical LTC to physical LTC mapping and store it in a register. DRAM_HAL also needs the information to out put the correct physical ID. MODS needs to set this up for it to funciton
* @param dramConf Handle to the DRAM HAL config created by calling the configNewDramHalV1(..) function
* @param numAcitveLTC Input to tell how may LTCs are active
* @param physicalLTC Input for the array of physical LTC ids in logical order.
* @return No return value. Output is returned in the struct passed in dramParams
*/
NVSHAREDEXPORT void configLogicalLTC2Physical(const void *dramConf, uint32_t numActiveLTCs, uint32_t *physicalLTC);

/** 
 * @brief Maps the logical DramParams from the amaplib to physical HwParams at the DRAM level
 * @param dramConf Handle to the DRAM HAL config created by calling the configNewDramHalV1(..) function
 * @param pa Input physical address, must be 4B aligned
 * @param bitOffset Bit in the 4B address that needs to be mapped to a DRAM pin; must be between 0-31
 * @param dramParams Pointer to the input DramParamsV1 struct containing logical DRAM parameters (RBC etc)
 *             Can be obtained from amaplib, by calling mapPaToDramV1(..) for example
 * @param hwParams Pointer to the hwParamsV1 struct that will contain the output from the function. 
 *           Note that some entries may be left unchanged from dramParams.
 * @return No return value. Output is returned in the struct passed in hwParams
 */
NVSHAREDEXPORT void getDramHalMappingV1(const void *dramConf, uint32_t bitOffset, const DramParamsV1 *dramParams, HwParamsV1 *hwParams);

/* @brief Maps HW FBIO and subpartition to the site and channel at the FBIO/Brick interface for HBM2
 * @param dramConf Handle to the DRAM HAL config created by calling the configNewDramHalV1(..) function
 * @param hwFbio Hardware FBIO ID as returned by the HAL mapping
 * @param subp Hardware subpartition value (0 or 1)
 * @param site Pointer to hold return value of site
 * @param channel Pointer to hold return value of channel
 * @return No return value. Results returned in parameters above.
 */
NVSHAREDEXPORT void mapHwFbioSubpToFbioBrickIfV1(const DramHalChipConfV1 *chipConf, uint32_t hwFbio, uint32_t subp, uint32_t *site, uint32_t *channel);

/* @brief Reverse maps site and channel at the FBIO/Brick interface to the HW FBIO and subpartition
 * @param conf Pointer to the DramConfV1 struct used for this configuration
 * @param site Value of site (0-4) at the HBM2 FBIO/Brick interface
 * @param channel Value of channel (0-7) at the HBM2 FBIO/Brick interface (0 or 1)
 * @param hwfbio Pointer to hold return value of hardware FBIO
 * @param subp Pointer to hold return value of subpartition
 * @return No return value. Results returned in parameters above.
 */
NVSHAREDEXPORT void mapFbioBrickIfToHwFbioSubpV1(const DramHalChipConfV1 *chipConf, uint32_t site, uint32_t channel, uint32_t *hwFbio, uint32_t *subp);

/* @brief Maps HW FBIO and subpartition to the site and channel at the FBIO/Brick interface for HBM3
* @param dramConf Handle to the DRAM HAL config created by calling the configNewDramHalV1(..) function
* @param hwFbio Hardware FBIO ID as returned by the HAL mapping
* @param subp Hardware subpartition value (0 or 1)
* @param pc Hardware pseudo channel value (0 to 3)
* @param site Pointer to hold return value of site
* @param channel Pointer to hold return value of channel
* @return No return value. Results returned in parameters above.
*/
NVSHAREDEXPORT void mapHwFbioSubpToFbioBrickIfV2(const DramHalChipConfV1 *chipConf, uint32_t hwFbio, uint32_t subp, uint32_t pc, uint32_t *site, uint32_t *channel);

/* @brief Reverse maps site and channel at the FBIO/Brick interface to the HW FBIO and subpartition, pseudo channel
* @param conf Pointer to the DramConfV1 struct used for this configuration
* @param site Value of site (0-4) at the HBM3 FBIO/Brick interface
* @param channel Value of channel (0-15) at the HBM3 FBIO/Brick interface (0 or 1)
* @param hwfbio Pointer to hold return value of hardware FBIO
* @param subp Pointer to hold return value of subpartition
* @param pcg Pointer to hold return value of pseudo channel group (!!!!!! important note, we can only recover the upper bit of PC here so pcg is the pc group 0 = pc0/pc1; 1 = pc2/pc3
* @return No return value. Results returned in parameters above.
*/
NVSHAREDEXPORT void mapFbioBrickIfToHwFbioSubpV2(const DramHalChipConfV1 *chipConf, uint32_t site, uint32_t channel, uint32_t *hwFbio, uint32_t *subp, uint32_t *pcg);

/** 
 * @brief Reverse maps DRAM parameter values from RTL to AMAP library's logical DramParams. \
 * This function is mainly for use in the FBPA stand_sim testbench.
 * @param dramConf Handle to the DRAM HAL config created by calling the configNewDramHalV1(..) function
 * @param hwParams Input pointer to the HwToAmapInputV1 struct that contains (physical) R,B,C etc values.
 * @param dramParams Pointer to DramParams struct that will contain the output of the reverse mapping
 * @return No return value. Output is returned in the struct passed in dramParams
 */
NVSHAREDEXPORT void mapDramHwToAmapV1(const void *dramConf, const HwToAmapInputV1 *hwToAmapInput, DramParamsV1 *dramParams);

/**
* @brief map logical LTC id to Physical LTC ID using the ltc floor sweeping mask for HBM2 configs
* @param dramConf Handle to the DRAM HAL config created by calling the configNewDramHalV1(..) function
* @param logicalLTCID Input for the logical ID
* @param physicalLTCID Output that will contain the physical ID
* @return No return value. Output is returned in the struct passed in dramParams
*/
void mapLogicalLTCToPhysical(const void *dramConf, const uint32_t logicalLTCID, uint32_t * physicalLTCID);

/**
* @brief map Physical LTC id to logical LTC ID using the ltc floor sweeping mask for HBM2 configs
* @param dramConf Handle to the DRAM HAL config created by calling the configNewDramHalV1(..) function
* @param physicalLTCID Input for the Physical ID
* @param logicalLTCID Output that will contain the logical ID
* @return No return value. Output is returned in the struct passed in dramParams
*/
void mapPhysicalLTCToLogical(const void *dramConf, const uint32_t physicalLTCID, uint32_t * logicalLTCID);

/**
* @brief map amap LTC id to HW FBPA ID using the ltc floor sweeping mask for HBM2 configs
* @param dramConf Handle to the DRAM HAL config created by calling the configNewDramHalV1(..) function
* @param amapLTCID Input for the logical ID
* @param hwFBPAID Output that will contain the HWFBPA ID
* @return No return value. Output is returned in the struct passed in dramParams
*/
void mapAMAPLtcToHwFBPA(const void *dramConf, const uint32_t amapLTCID, uint32_t * hwFBPAID);

/**
* @brief map HW FBPA id to amap LTC ID using the ltc floor sweeping mask for HBM2 configs
* @param dramConf Handle to the DRAM HAL config created by calling the configNewDramHalV1(..) function
* @param hwFBPAID Input for the Physical ID
* @param amapLTCID Output that will contain the logical ID
* @return No return value. Output is returned in the struct passed in dramParams
*/
void mapHwFBPAToAMAPLtc(const void *dramConf, const uint32_t hwFBPAID, uint32_t * amapLTCID);

/**
* @brief For FCV in gh100, the FBPA will use 4 slice mapping even for slice floor sweeping so it miss-matches with the amaplib all logical mapping. We need to convert them back to logical domain.
* @param dramConf Handle to the DRAM HAL config created by calling the configNewDramHalV1(..) function
* @param physicalSliceMask Input for telling the floor sweeping slice.
* @param physicalSubp Input for the physical subp id.
* @param physicalPC Input for the physical PC id.
* @param logicalSubp Output for the logical subp id.
* @param logicalPC Output for the logical PC id.
* @return No return value. Output is returned in the struct passed in dramParams
*/
NVSHAREDEXPORT void mapPhysicalSubpPCTological(const void *dramConf, uint32_t physicalSliceMask, uint32_t physicalSubp, uint32_t physicalPC, uint32_t *logicalSubp, uint32_t *logicalPC);

/**
 * @brief Frees the config object returned by configNewDramHalV1(..)
 * @param dramConf Pointer to the conf object to be freed
 */
NVSHAREDEXPORT void freeDramConfV1(void *dramConf);

#ifdef __cplusplus
}
#endif

#endif
