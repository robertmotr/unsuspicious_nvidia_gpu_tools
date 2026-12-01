/**
 * @file halconf_v1.h
 * @brief Contains definitions that are commonly used by all dram types, but not exposed outside of hal lib
 * @details Contains the struct definition for DramConfV1 that is used by all dram types (hbm, gddr5, etc). 
 * Place any other internal struct/function definitions in this file. 
 * Note that this file is not included in hal_v1.h, and so not exposed outside of the hal library code.
 * Any changes here will not have to affect the user interface.
 * 
 * @author Himaja Valavala (hvalavala@nvidia.com)
 * @date 18 May, 2016
 * @version 1.0
 */

#ifndef HALCONF_V1_H
#define HALCONF_V1_H

/** @brief Internal DRAM conf struct used by all dram types
 * @details A new instance of this struct is created when the HAL library is first configured.
 * An opaque handle to it of type void* is returned to the user, that can be passed to mapping functions.
 * The lib code casts the void* handle back to type DramConfV1* for inferring the configuration parameters.
 * The void* allows this struct to change without affecting the interface.
 */
typedef struct {
    
    DramType   dramType;    /**< DRAM type, e.g. HBM. See hal_v1.h */
    AmapLitter litter;      /**< Litter, e.g. LITTER_GVLIT1. See hal_v1.h */
    
    uint32_t burstLength;       /**< DRAM burst length, e.g. 4 for HBM2 in pseudoChannel mode*/
    uint32_t dataBusWidth;      /**< Width of the DRAM data bus in bits, e.g. 128 for HBM2 */
    uint32_t columnGran;        /**< Size of a physical column in bits, 32B? */
    uint32_t numPseudoChannels; /**< Number of pseudochannels, should be 1 if not in pseudo channel mode */
    uint32_t numRanks;          /**< Set to 2 for a dual rank configuration */
    uint32_t numBanksPerRank;   /**< Number of banks per rank; relevant for dual-rank configurations */
    uint64_t fsLtcMask;         /**< LTC floorsweeping mask. Each bit represents an LTC; set to 1 if present */
    uint64_t fsFbioMask;        /**< FBIO floorsweeping mask. Each bit represents an FBIO; set to 1 if present */
    uint64_t fsHalfFbpaEnMask;  /**< Half FBPA floorsweeping mask. For GP10x 32b FBPA FS. Each bit represents an FBPA */
    //uint32_t ltcsPerFbp;    /** May be required for future litters? */
    //uint32_t dramPageSize;  /** DRAM Page Size. Currently unused */

} DramConfV1;

// amaplib gives a logical column that's 4B
static const uint32_t AMAP_COL_SIZE = 32; // In bits; amap generates 4B columns

#endif
