/**
 * @file amap_v1.h
 * @brief AMAP input and output structures in each step.
 * @details Define all input and output structures for each step in
 * address translation stages.
 * @author Kun Fang (kfang@nvidia.com)
 * @date Mar. 22, 2016
 * @version 1.0
 */

#ifndef AMAP_V1_H
#define AMAP_V1_H

#ifndef __cplusplus
typedef unsigned char bool;
static const bool False = 0;
static const bool True = 1;
#endif
#include "common.h"

#ifdef USE_LOCAL_AMAPLIB
namespace AMAPLIB_HW {
#else
#ifdef __cplusplus
extern "C" {
#endif
#endif

#define configNewAmapV1(param) _configNewAmapV1((param), __FILE__, __FUNCTION__, __LINE__)
#define configNewAmapTrcV1(confparam, cbcparam) _configNewAmapTrcV1((confparam), (cbcparam), __FILE__, __FUNCTION__, __LINE__)

/**
 * @brief Memory access parameters
 */
typedef struct {
    uint32_t pteKind;           /**< Input parameter PTE KIND, refer to AmapPteKind FIXME*/
    uint32_t pageSize;          /**< Input parameter virtual page size, refer to AmapPageSize FIXME*/
    uint32_t aperture;          /**< Input parameter Aperture, refer to AmapAperture*/
    // remote swizid is don't care for vidmem access.
    // For none-vidmem, on forward mapping (P2R), it should take in values 0 ~ 14.
    //                  on reverse mapping (R2P), we only consider swizid 0. If it is not 0, please assign it to any none 0 value.
    uint32_t remoteSwizid;      /**< Input remoteSwzid is used for SMC sysmem accesses. It will tell amap to choose what slice group for the sysmem address. */
} MemParamsV1;

/**
 * @brief GPC structure
 */
typedef struct {
    uint32_t gnicPort;
    uint32_t gpc;
} GpcParamsV1;

/**
* @brief uGPU and DIE ID structure for Hopper CPU to allocate cache
* @brief We want to have some swizzle but no divide to get these IDs.
*/
typedef struct {
    uint32_t uGPU;
    uint32_t die;
} uGPUParamsV1;

 /**
 * @brief MMU stage address structure 
 */
typedef struct {
    uint64_t paks;              /**< PAKS */
    uint64_t quotient;          /**< quotient */
    uint32_t remainder;         /**< remainder */
    uint32_t offset;            /**< offset */
} MmuParamsV1;

/**
 * @brief XBar stage address structure
 */
typedef struct {
    uint64_t padr;              /**< XBar raw address 128B aligned */
    uint32_t partition;         /**< L2 partition ID */
    uint32_t slice;             /**< L2 slice ID */
    uint32_t l2SectorMask;      /**< L2 Sector mask. Mark out 4 sectors (32B each). It can be 8 bits mask for 256B padr. */
} XbarParamsV1;

/**
 * @brief L2 stage address output structure 
 */
typedef struct {
    uint64_t addrin;            /**< L2 address */
    uint64_t tag;               /**< L2 Tag */
    uint32_t set;               /**< L2 Set ID */
    uint32_t bank;              /**< L2 bank ID */
    uint32_t offset;            /**< Offset */
} L2ParamsV1;

/**
* @brief L3 stage address output structure
*/
typedef struct {
    uint32_t l3Partition;
    uint32_t l3Slice;
    uint32_t l3Padr;
    uint32_t l3SectorMask;
    uint64_t l3addrin;            /**< L3 address */
    uint64_t l3tag;               /**< L3 Tag */
    uint32_t l3set;               /**< L3 Set ID */
    uint32_t l3bank;              /**< L3 bank ID */
    uint32_t l3offset;            /**< Offset */
} L3ParamsV1;

/**
* @brief Anchor mapping input and output structure
*/
typedef struct {
    uint64_t padr;              /**< XBar raw address 128B aligned */
    uint32_t slice;             /**< L2 slice ID */
    uint32_t offset;            /**< Offset */
} AnchorParamsV1;

/**
 * @brief DRAM stage address structure
 */
typedef struct {
    uint64_t row;               /**< DRAM Row address */
    uint32_t bank;              /**< DRAM Bank address */
    uint32_t column;            /**< DRAM Column address 4B aligned */
    uint32_t extBank;           /**< DRAM extra bank address */
    uint32_t subPartition;      /**< DRAM subpartition index */
    uint32_t pseudoChannel;     /**< DRAM pseudo channel index */
    uint32_t partition;         /**< LTC partition index */
} DramParamsV1;

typedef struct {
    uint64_t padr;
    uint32_t nodeId;
    uint32_t slice;
    uint32_t l2SectorMask;
    uint32_t fbHubPort;
    uint32_t fbpId;
    uint32_t swizid;
} FBHubPortParamsV1;


/**
 * @brief ECC error injection structure
 */
typedef struct {
    uint64_t padr;
    uint32_t nodeId;
    uint32_t slice;
    uint32_t l2SectorMask;
    uint64_t ramif;
    uint32_t swizid;
} MMUfmodParamsV1;

typedef struct {
	uint64_t padr;
	uint32_t nodeId;
	uint32_t slice;
	uint32_t l2SectorMask;
	uint64_t ramif;
	uint32_t swizid;
	uint32_t indices;
    int64_t  alias_padr;
} MMUfmodParamsV2;

typedef struct {
    uint64_t fb_padr;
    uint32_t partition;
    uint32_t subp;
    uint32_t sectorMask;
} FBInputParamsV1;

//fba parameters config
typedef struct {
    uint32_t dramBankBits;
    uint32_t pseudoChannelBits;
    uint32_t colBitsAboveBit8;
} FBConfParamsV1;

//fbpadr 
typedef struct {
    uint64_t fbPadr;
} FBPadrV1;

/**
 * @brief ECC error injection structure
 */
typedef struct {
    uint32_t ECC_CONTROL_WRITE_KILL_PTR0;   /**< kill pointer register that enables the bit level error injection */
    uint32_t ECC_ERR_INJECTION_ADDR;        /**< this is the whole register value for error injection */
    // The following is needed but not input to the ECC ERR register
    // AMAP only produces the LOGICAL ID of the following fields.
    uint32_t subPartition;
    uint32_t partition;
} EccErrInjectParamsV1;

typedef struct {
	uint32_t ECC_CONTROL_WRITE_KILL_PTR0;   /**< kill pointer register that enables the bit level error injection */
	uint32_t ECC_ERR_INJECTION_ADDR;        /**< this is the whole register value for error injection */
	// Newly added priv register for HBM3
	uint32_t ECC_ERR_INJECTION_ADDR_EXT;
	// The following is needed but not input to the ECC ERR register
	// AMAP only produces the LOGICAL ID of the following fields.
	uint32_t subPartition;
	uint32_t partition;
	// We have dedicated priv registers per channle now starting from gh100 so adding a channel field. The channel is also equivalent to pseudo channel in HBM. In gh100, it has 4 channels.
	uint32_t channel;
} EccErrInjectParamsV2;

/**
 * @brief ECC Address structure FIXME
 */
typedef struct {
    uint32_t ECC_ADDR;           /**< this is the whole register value of ECC_ADDR for error reporting */
    uint32_t ECC_ADDR_EXT;       /**< this is the whole register value of ECC_ADDR_EXT for error reporting */
    // The following is needed but not comming from the ECC ADDR register
    // SW needs to get the LOGICAL ID of the following fields.
    uint32_t extBank; // this is extBank for AMAP. Do NOT confuse this as ECC_ADDR_EXT_EXTBANK. ECC_ADDR_EXT_EXTBANK may have other meanings (PC for HBM).
    uint32_t subPartition;
    uint32_t partition;
} EccAddrParamsV1;

typedef struct {
	uint32_t ECC_ADDR;           /**< this is the whole register value of ECC_ADDR for error reporting */
	uint32_t ECC_ADDR_EXT;       /**< this is the whole register value of ECC_ADDR_EXT for error reporting */
	// Newly added priv register for HBM3
	uint32_t ECC_ADDR_EXT2;
	// The following is needed but not comming from the ECC ADDR register
	// SW needs to get the LOGICAL ID of the following fields.
	uint32_t extBank; // this is extBank for AMAP. Do NOT confuse this as ECC_ADDR_EXT_EXTBANK. ECC_ADDR_EXT_EXTBANK may have other meanings (PC for HBM).
	uint32_t subPartition;
	uint32_t partition;
	// We have dedicated priv registers per channle now starting from gh100 so adding a channel field. The channel is also equivalent to pseudo channel in HBM. In gh100, it has 4 channels.
	uint32_t channel;
} EccAddrParamsV2;

/**
 * @brief ECC PA structure FIXME
 */
typedef struct {
    uint64_t pa; // byte aligned address. But the resolution is 4B (last 2 bits is always 0).
    // AMAP is 4B resolution. If you want to use the write kill pointer to address anything within 4B, use this. Otherwise make this 0;
    // Same on the output side. Any error bit within 4B will be reported here.
    uint32_t EccErrInjection4BOffset;
} EccPaParamsV1;

/**
 * @brief Input structure to calculate CBC address
 */
typedef struct {
    uint64_t compTagLine;       /**< Input CBC comptag line ID */
    uint64_t GOBPadr;           /**< Input CBC GOB Padr 128B aligned */
    uint32_t partition;         /**< Input LTC partition */
    uint32_t slice;             /**< Input LTC slice ID */
} CbcInputParamsV1;

/**
 * @brief Output structure of CBC address calculation
 */
typedef struct {
    uint64_t cbcPa;                             // Byte aligned 32B granularity
    uint64_t cbcRamif;                          // Byte aligned 32B granularity
    uint64_t cbcTag;
    uint64_t cbcPadr;                           // 128B aligned
    uint32_t cbcSector;                         // 32B aligned
    uint32_t cbcWord;                           // Word offset in Sector (4B)
    uint32_t cbcByte;                           // Byte offset in word (1B)
    uint32_t ComptaglinesPerCacheline;
    uint32_t GOBs_per_comptagline_per_slice;
} CbcOutputParamsV1;

typedef struct {
    uint32_t GOBs_per_comptagline_per_slice;
    uint32_t SMC_GOBs_per_comptagline_per_slice;
    enum AmapSMCSize SMC_partition_size;
}CBCParamsV1;

typedef struct {
	uint64_t pa;                                // for 1 and 2 HUB case
	uint64_t padr;                              // for 3 HUB case
	uint32_t partition;                         // for 3 HUB case
	uint32_t slice;                             // for 3 HUB case
	uint32_t l2SectorMask;                      // for 3 HUB case
	uint32_t numHUBs;
	uint32_t nvlinkCnt;
	uint32_t data;
}NVlinkParamsV1;

/**
 * @brief Params used for Tiled Resource Compression Swizzling
 */
typedef struct {  
    /*!
     * Linear FB physical address of a chunk of backing store
     * cached in local system memory.
     */
    uint64_t backingStoreChunkPA;  
    /*!
    * CPU Virtual address of system copy of backing store chunk.
    * starting at backingStoreChunkPA.
    */
    uint8_t *backingStoreChunkVA;
    /*!
     * Size in bytes of the cached backing store chunk.
     */
    uint32_t backingStoreChunkSize; 
     /*!
     * @params[in|out]
     * Bitmap of writes to compression cacheline chunk buffer.
     * Each bit represents 128 bytes in the compression cacheline 
     * chunk buffer. 
     */
    uint8_t *cacheWriteBitMap;    
    /*!
    * To differentiate between using BAR1 mapping of actual backing store for RD/WR
    * Or using system CPU copy of Backing store
    */
    bool trcForceBar1Read;
    bool trcForceBar1Write;
}CbcChunkParamsV1;

/**
 * @brief Params of the Compression backing store for tiled resource compression swizzling 
 */
typedef struct {
     /*!
     * Post-divide FB physical address of the start of the actual backing store data.
     * This corresponds (pre-divide) to a 2KB aligned linear address >= m_backingStoreAllocPA.
     */
    uint32_t cbcBaseAddress; 
    /*!
    *Size of compression cache line per L2 slice. Size in Bytes
    */
    uint32_t compCacheLineSize;
    /*!
     * Linear FB physical address of the start of the CBC backing store allocation (post multiply)
     * This is actually used by HW as start of backing store
     */
    uint64_t backingStoreStartPA; 
    /*!
     * FB linear address-space address of the driver-allocated
     * Backing Store region.
     */
    uint64_t backingStoreAllocPA;
    /*!
     * CPU virtual address mapping the entire backing store (through BAR1)
     * starting at m_backingStorePA.
     */
    uint8_t *backingStoreVA;
     /*!
     * If this value is more than 1 implies overfetch. 1 means no overfetch
     * Variable holds the number by which to align up/down the backing store range that needs to be fetched for 
     * a compression cacheline
     */
    uint32_t     backingStoreChunkOverfetch;
} CbcSwizzleParamsV1;

typedef struct {
    uint64_t padr;
} PFInputParamsV1;

typedef struct {
    uint64_t tag;
    uint32_t set;
} PFOutputParamsV1;

/**
* @brief Params of the row remapping logical row to physical row translations
*/
typedef struct {
	uint32_t index;                    /**< Index of the table entry for the row */
	uint32_t logicalRow;               /**< DRAM Row logical ID */
	uint32_t FBPA;                     /**< FBPA ID */
	uint32_t subp;                     /**< sub partition ID */
	uint32_t rank;                     /**< rank ID */
	uint32_t bank;                     /**< bank ID */
    uint32_t pc;                       /**< pc ID */
} RowRemappingInputParamsV1;

/**
* @brief Params of configuring SMC
* The address boundaries used in the Memory Partition Boundary Table are
* set by two Parameters: BOTTOM_PER_SLICE and MIDDLE_PER_SLICE.  Both
* parameters are in unit MEM_PARTITION_ATOM_SIZE. Having 20 bits for
* BOTTOM_PER_SLICE, BOTTOM_PER_SLICE, and TOP_PER_SLICE lets the size of
* the bottom/middle/top partition be in the range of zero to just shy of
* 384GB.

* Memory amount in Bottom region = BOTTOM_PER_SLICE * NUM_L2_SLICE * MEM_PARTITION_CFG_ATOM_SIZE

* Memory amount in partitionable region = MIDDLE_PER_SLICE * NUM_L2_SLICE * MEM_PARTITION_CFG_ATOM_SIZE
*/
typedef struct {
    uint32_t MEM_PARTITION_BOTTOM;   // 4KB aligned
    uint32_t MEM_PARTITION_MIDDLE;   // 4KB aligned
    uint32_t MEM_PARTITION_SECURE_TOP_ADDR;   // 64KB aligned
    uint32_t MEM_PARTITION_BOUNDARY_CFG0;
} SMCSwizidTableParamsV1;

typedef struct {
    /*!
     * Litter name to call right AMAP functions.
     */
    uint32_t litter;
     /*!
     * Number of active LTC Partitions
     */
    uint32_t numPartitions;
    /*!
    * Number of active FB Partitions
    */
    uint32_t numFBs;
     /*!
     * Number of L2 slices per L2 cache.
     */
    uint32_t numSlices;
    uint32_t numBanks;
    uint32_t numSlicesFS;
    /*! 
     *  Number of external banks (ranks)
     */
    uint32_t numExtBanks;
    uint32_t dramPageSize;
    /*! 
     *  Number of pseudo channels (for HBM)
     */
    uint32_t numPseudoChannels;
    ///*!
    //*  Number of banks within a rank (for HBM)
    //*/
    //uint32_t numHBMRankBanks;
     /*! 
     *  Is 2 PAs per FB
     */
    bool   b2PAsPerFb;
    bool   isECCOn;
    ///*!
    //*  Is dual rank HBM? (for HBM)
    //*/
    //bool   HBMDualRankEnable;
} ConfParamsV1;

typedef uint32_t(*AmapLibFBRead32)(uint64_t pa, const CbcSwizzleParamsV1 *cbcParams, const CbcChunkParamsV1 *chunkParams);
typedef void(*AmapLibFBWrite32)(uint64_t pa, uint32_t data, CbcSwizzleParamsV1 *cbcParams, CbcChunkParamsV1 *chunkParams);

/**
 * @brief Tile information for src/dst swizzling of comptag 
 */
typedef struct {
    /*!
    * 64KB aligned address of source 64KB tile for comptag reswizzle.
    */
    uint32_t srcAddr;
    /*!
    * 64KB aligned address of destination 64KB tile for comptag reswizzle.
    */
    uint32_t dstAddr;
   /*!
    * Comptag index assigned to the 64K sized tile relative to
    * the compcacheline. Absolute comptag index would be:
    * startComptagIndex + relComptagIndex.
    */
    uint16_t relComptagIndex; 
} TileInfoV1;

/**
 * @brief Params used for TRC swizzling by driver 
 */
typedef struct {
    /*!
    * Pointer to client allocated memory that will act as a bit map to track writes
    * done by compcacheline swizzle methods. 
    * Each bit in the bit map represents 128 bytes of modified data.
    * This pointer can be NULL, indicating that the client is not interested in
    * tracking the bytes modified within the compcacheline. 
    *  
    * Each byte is encoded from MSBit to LSBit thus:
    * Byte index           :      ------ 0 ------           --------- 1 ---------
    * Bit positions        : (MSB)7 6 5 4 3 2 1 0(LSB) (MSB)7  6  5  4  3  2  1 0(LSB)
    * 128 byte chunk number:      7 6 5 4 3 2 1 0           15 14 13 12 11 10 9 8
    */
    uint8_t * pCacheWriteBitMap;
    /*!
    * Start compression tag index for the compression cacheline we
    * are operating on.
    */
    uint32_t startComptagIndex;
    // startComptagIndex is Source start comptag index for *TileInfo::srcAddr*, 
    // and startDstComptagIndex is Dest start comptag index for *TileInfo::dstAddr*
    uint32_t startDstComptagIndex;
    //Set this bool to true if there is a separate ID for Destination CompTag
    bool useDstComptagIdx;
    /*! 
    * CPU-side buffer that holds contents of compression cache line 
    * copied over from the backing store. 
    */
    uint8_t * pCompCacheLine;
    /*!
    * Number of tiles/pages to update in the compression cacheline
    */
    uint32_t updateCount;
    /*!
    * Temporary CPU-side buffer to hold compression cache line for 
    * intermediate calculations. 
    */
    uint8_t * pCompCacheLineTemp;
    /*! 
    * Assumed to contain tileCount entries. 
    */
    TileInfoV1 *pTileInfo;

    AmapLibFBRead32 fbrd32;
    AmapLibFBWrite32 fbwr32;
} CompTagInfoV1;

uint32_t getNumL2Sectors(const void *amapConf);
uint32_t getNumPartitions(const void *amapConf);
uint32_t getNumPartitionsUsed(const void *amapConf);
uint32_t getNumL2Slices(const void *amapConf);
uint32_t getNumSlicesFS(const void *amapConf);
uint32_t getNumPCs(const void *amapConf);

void getFBConfParams(const void *amapConf, FBConfParamsV1 *fbConf);

void mapPaToFBPadrV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, FBPadrV1 *fbpadr);

void mapDramToFTTagV1(const void *amapConf, const MemParamsV1 *memParams, const DramParamsV1 *dram, uint64_t *pFTTag, uint32_t *pFTSet);

void mapPaToGpcV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, GpcParamsV1 *gpcparams);

/**
* @brief map PA to uGPU stage address
* @param amapConf Input AMAP configuration
* @param pMemParams Input memory configuration
* @param pa Input address to translate
* @return func return void. Translated puGPU is passed by pointer
* @brief We need to get the translation before any divide otherwise it will be too slow for CPU to use
*/
void mapPaTouGPUV1(const void *amapConf, const MemParamsV1 *pMemParams, const uint64_t pa, uGPUParamsV1 *puGPU);
    
/**
 * @brief map PA to DRAM stage address
 * @param amapConf Input AMAP configuration
 * @param pMemParams Input memory configuration 
 * @param pa Input address to translate
 * @return func return void. Translated pDram is passed by pointer
 */
void mapPaToDramV1(const void *amapConf, const MemParamsV1 *pMemParams, const uint64_t pa, DramParamsV1 *pDram);

/**
 * @brief reverse map DRAM stage address to PA
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param dram Input DRAM stage address
 * @return func return void. Translated pPa is passed by pointer
 */
void mapDramToPaV1(const void *amapConf, const MemParamsV1 *memParams, const DramParamsV1 *dram, uint64_t *pPa);

/**
 * @breif map PA to XBar stage address
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param pa Input PA address to translate
 * @return func return void, Translated pXbar address is passed by pointer
 */
void mapPaToXbarV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, XbarParamsV1 *pXbar);
    
void mapPaToXbarTrcV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, XbarParamsV1 *pXbar);

/**
 * @brief reverse map Xbar address to PA address
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param xbar Input Xbar stage address
 * @return func return void. Translated pa address is passed by pointer
 */
void mapXbarToPaV1(const void *amapConf, const MemParamsV1 *memParams, const XbarParamsV1 *xbar, uint64_t *pa);

/**
* @brief reverse map L3 address to PA address
* @param amapConf Input AMAP configuration
* @param memParams Input memory configuration
* @param L3 Input L3 stage address
* @return func return void. Translated pa address is passed by pointer
*/
void mapL3ToPaV1(const void *amapConf, const MemParamsV1 *memParams, const L3ParamsV1 *l3, uint64_t *pa);

/**
 * @brief map Xbar address to DRAM address
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param xbar Input XBar address
 * @return func return void. Translated DRAM dram address is passed by pointer
 */
void mapXbarToDramV1(const void *amapConf, const MemParamsV1 *memParams, const XbarParamsV1 *xbar, DramParamsV1 *dram);

/**
 * @brief reverse map DRAM address to XBar address
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param dram Input DRAM address
 * @return func return void. Translated xbar address is passed by pointer
 */
void mapDramToXbarV1(const void *amapConf, const MemParamsV1 *memParams, const DramParamsV1 *dram, XbarParamsV1 *xbar);

/**
* @brief map DRAM address to ramif address
* @param amapConf Input AMAP configuration
* @param memParams Input memory configuration
* @param dram Input DRAM address
* @return func return void. Translated ramif address is passed by pointer
*/
void mapDramToRamifV1(const void *amapConf, const MemParamsV1 *memParams, const DramParamsV1 *dram, uint64_t *ramif);

/**
 * @brief map PA address to MMU address
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param pa Input PA address to translate
 * @return func return void. Translated mmu address is passed by pointer
 */
void mapPaToMmuV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, MmuParamsV1 *mmu);

/**
 * @brief reverse map XBar to MMU address
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param xbar Input XBar address to translate
 * @return func return void. Translated mmu address is passed by pointer
 */
void mapXbarToMmuV1(const void *amapConf, const MemParamsV1 *memParams, const XbarParamsV1 *xbar, MmuParamsV1 *mmu);

/**
 * @brief map PA address to L2 address
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param pa Input PA address to translate
 * @return func return void. Translated l2 address is passed by pointer
 */
void mapPaToL2V1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, L2ParamsV1 *l2);

/**
* @brief map PA address to L3 address
* @param amapConf Input AMAP configuration
* @param memParams Input memory configuration
* @param pa Input PA address to translate
* @return func return void. Translated l3 address is passed by pointer
*/
void mapPaToL3V1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, L3ParamsV1 *l3);

/**
* @brief doing anchor mapping. We go from a 1KB anchor and calculate the raw address to a given offset
* @param amapConf Input AMAP configuration
* @param memParams Input memory configuration
* @param AnchorParams Input anchor address and offset to translate
* @return func return void. Translated raw address is passed by pointer
*/
void transAnchorAddressV1(const void *amapConf, const MemParamsV1 *memParams, const AnchorParamsV1 *anchorAddress, AnchorParamsV1 *outputRaw);

/**
 * @brief map PA address to RAMIF
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param pa Input PA address to translate
 * @return func return void. Translated ramif is passed by pointer
 */
void mapPaToRamifV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, uint64_t *ramif);

/**
 * @brief reverse map RAMIF to PA address
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param ramif Input RAMIF to translate
 * @return func return void. Translated pa is passed by pointer
 */
void mapRamifToPaV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t ramif, uint64_t* pa);

/**
 * @brief map XBar address to RAMIF
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param xbarParams Input XBar address to translate
 * @return func return void. Translated ramif is passed by pointer
 */
void mapXbarToRamifV1(const void *amapConf, const MemParamsV1 *memParams, const XbarParamsV1 *xbarParams, uint64_t *ramif);

/**
 * @brief reverse map RAMIF to XBar address
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param ramif Input RAMIF to translate
 * @return func return void. Translated xbarParams is passed by pointer
 */
void mapRamifToXbarV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t ramif, XbarParamsV1 *xbarParams);

void mapPaToRawFBHubV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, FBHubPortParamsV1 *fbHubPortParams, bool throughNVLink);

void mapRawToPaFBHubV1(const void *amapConf, const MemParamsV1 *memParams, const FBHubPortParamsV1 *fbHubPortParams, uint64_t *pa, bool throughNVLink);

void mapPaToRawMMUV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, MMUfmodParamsV1 *mmuFmodParams, bool isHookpath);

void mapPaToRawMMUV2(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, const uint32_t num_destinations, MMUfmodParamsV2 *mmuFmodParams, bool isHookpath);

void mapPaToNDestV1(const void *amapConf, const MemParamsV1 *memParams, const uint64_t pa, const uint32_t num_destinations, uint32_t * indices);

//void mapRawToPAMMUV1(const void *amapConf, const MemParamsV1 *memParams, const MMUfmodParamsV1 *mmuFmodParams, uint64_t *pa, bool isHookpath);

void transSliceToHubport(const void *amapConf, FBHubPortParamsV1 *fbHubPortParams);

void transRawToHubport(const void *amapConf, FBHubPortParamsV1 *fbHubPortParams);

void transHubportToSlice(const void *amapConf, FBHubPortParamsV1 *fbHubPortParams);

void calcMimcBankV1(const void *amapConf, const uint64_t page_addr, bool ut, uint32_t granularity, uint32_t * bank);

void calcMomcBankV1(const void *amapConf, const uint64_t page_addr, uint32_t granularity, uint32_t * bank);

/**
 * @brief Calculates CBC specific parameters like GOBs per comptagLine 
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param ramif Input RAMIF to translate
 * @return func return void. Translated cbcOutputParams is passed by pointer
 */
void calcCbcV1(const void *amapConf, const MemParamsV1 *memParams, const CbcInputParamsV1 *cbcInputParams, CbcOutputParamsV1 *cbcOutputParams);

void calcCbcTrcV1(const void *amapConf, const MemParamsV1 *memParams, const CbcInputParamsV1 *cbcInputParams, CbcOutputParamsV1 *cbcOutputParams);

/**
 * @brief FIXME
 *
 */
void calcBackingStoreSize(const void *amapConf, const uint32_t maxNumCompTagLines, uint32_t *BackingStoreSize);

void calcComptaglineLimitFromBS(const void *amapConf, const uint32_t BackingStoreSize, uint32_t *maxNumCompTagLines);

void calcProbeFilterV1(const void *amapConf, const PFInputParamsV1 *pfInputParams, PFOutputParamsV1 *pfOutputParams);

void reverseProbeFilterV1(const void *amapConf, const PFOutputParamsV1 *pfOutputParams, PFInputParamsV1 *pfInputParams);

/**
 * @brief
 * @reverse map from l2 {tag,set} to padr
 * @note that this function has a return value because {tag,set} is not always legal due to none-pow-2 mapping.
 */
uint32_t reverseL2SetsV1(const void *amapConf, const PFOutputParamsV1 *pfOutputParams, PFInputParamsV1 *pfInputParams);


void calcTLBV1(const void *amapConf, const MemParamsV1 *memParams, const uint32_t numTLBSets, const uint32_t numL2TLBs, const uint64_t addr, uint32_t *TLBSet, uint32_t *L2TLB);

/**
 * @brief map PA to ECC error injection
 * @details functions for SW use ONLY!!! ECC error injection and reporting
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param EccpaInputParams FIXME
 * @return EccErrInjParams which contains the full register value for error injection
 */
void mapPaToEccErrInjectV1(const void *amapConf, const MemParamsV1 *memParams, const EccPaParamsV1 *EccPaInputParams, EccErrInjectParamsV1 *EccErrInjParams);
// Start a new version since GH100 because manual change
void mapPaToEccErrInjectV2(const void *amapConf, const MemParamsV1 *memParams, const EccPaParamsV1 *EccPaInputParams, EccErrInjectParamsV2 *EccErrInjParams);

/**
 * @brief map ECC error reporting to PA
 * @details functions for SW use ONLY!!! ECC error injection and reporting
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param EccAddrParams which contains the full register value of error reporting
 * @return EccPaOutputParams which contains the reverse mapped physical address
 */
void mapEccAddrToPaV1(const void *amapConf, const MemParamsV1 *memParams, const EccAddrParamsV1 *EccAddrParams, EccPaParamsV1 *EccPaOutputParams);

void mapPaToEccAddrV1(const void *amapConf, const MemParamsV1 *memParams, const EccPaParamsV1 *EccPaInputParams, EccAddrParamsV1 *EccAddrParams);
// Start a new version since GH100 because manual change
void mapEccAddrToPaV2(const void *amapConf, const MemParamsV1 *memParams, const EccAddrParamsV2 *EccAddrParams, EccPaParamsV1 *EccPaOutputParams);

void mapPaToEccAddrV2(const void *amapConf, const MemParamsV1 *memParams, const EccPaParamsV1 *EccPaInputParams, EccAddrParamsV2 *EccAddrParams);

// needed for HAL FB stand_sim to get PA from ltc2fbpa interface

void mapFBinToPAV1(const void *amapConf, const MemParamsV1 *memParams, const FBInputParamsV1 *fbin, uint64_t* pa);

/**
 * @brief needed for MODS blocklinear testing that fb_raw re-format happens in L2
 * @param amapConf Input AMAP configuration
 * @param memParams Input memory configuration
 * @param dram Serves as both input and output
 * @return dram will contain modified col and pc after fb_raw change
 */

void addFBRawInToDRAMV1(const void *amapConf, const MemParamsV1 *memParams, DramParamsV1 *dram);

/**
* @brief return the dram values to xbar_raw so a reverse mapping from dram will work
* @param amapConf Input AMAP configuration
* @param memParams Input memory configuration
* @param dram Serves as both input and output
* @return dram will contain modified col and pc after xbar_raw change
*/

void removeFBRawFromDRAMV1(const void *amapConf, const MemParamsV1 *memParams, DramParamsV1 *dram);

/**
* @brief return the swizid for a specific L2 location (ltc, slice)
* @brief NOTE!!!! This function ignores bottom and top so it won't give back swizid 0 if PBE is not 0. Bug: 2499992
* @param amapConf Input AMAP configuration
* @param memParams Input memory configuration
* @param xbarParams Input xbar raw address
* @return swizid according to PBE table programming
*/
uint32_t getSwizidFromL2Location(void *amapConf, const MemParamsV1 *memParams, const XbarParamsV1 *xbarParams);

void getCBCParamsForL2(void *amapConf, const MemParamsV1 *memParams, const XbarParamsV1 *xbarParams, CBCParamsV1 * cbcParams);

int32_t nvlink_idV1(const void *amapConf, const MemParamsV1 *memParams, const NVlinkParamsV1 *nvlinkParams);

int32_t nvlink_id(const void *amapConf, uint64_t addr, uint32_t nvlink_cnt, uint32_t data);

/**
 * @brief configuration AMAP
 * @param confParams Input configuration parameters
 * @details this function should not be called directly. The MACRO configNewAmapV1 should be called and will automatically add in the file name and line number from the caller.
 */
void* _configNewAmapV1(const ConfParamsV1 *confParams, const char *filename, const char* funcname, uint32_t linenumber);
void* setDefaultAmapV1(enum AmapLitter litter, ConfParamsV1 *confParams);
/**
 * @brief configuration AMAP for TRC
 * @details this function should not be called directly. The MACRO configNewAmapTrcV1 should be called and will automatically add in the file name and line number from the caller.
 * @param confParams Input configuration parameters
 * @param cbcParams Input configuration parameters
 */
void* _configNewAmapTrcV1(const ConfParamsV1 *confParams, const CbcSwizzleParamsV1 *cbcParams, const char *filename, const char *function, uint32_t linenumber);

/**
 * @brief free AMAP configuration
 * @param amapConf Input AMAP parameters to free
 */
void freeAmapConfV1(void *amapConf);

/**
 * @brief print AMAP configuration
 * @param amapConf Input AMAP parameters to free
 */
void printAmapConfV1(const void *amapConf);

void configCbcV1(uint32_t cbcBase, uint32_t cbcLineSize, void *amapConf);
void configRawModeCBCV1(bool isRaw, void *amapConf);
void configProbeFilterV1(void *amapConf, uint32_t numSets, uint32_t numL2LinesPerPFLine);

// These are needed for Fmodel support
void configAmapLitterV1(void *amapConf, enum AmapLitter litter);
void configAmapPartitionsV1(void *amapConf, uint32_t numPartitions);
void configAmapSlicesFSV1(void *amapConf, uint32_t numSlicesFS);
void configAmapFBsV1(void *amapConf, uint32_t numFBs);
void configAmapL2SlicesV1(void *amapConf, uint32_t numL2Slices);
void configAmapL2SectorsV1(void *amapConf, uint32_t numL2Sectors);
void configAmapL2SetsV1(void *amapConf, uint32_t numL2Sets);
void configAmapL2BanksV1(void *amapConf, uint32_t numL2Banks);
void configAmapDramBanksV1(void *amapConf, uint32_t numDramBanks);
void configAmapExtDramBanksV1(void *amapConf, uint32_t numExtDramBanks);
void configAmapDramPageSizeV1(void *amapConf, uint32_t dramPageSize);
void configAmapPseudoChannelsV1(void *amapConf, uint32_t numPseudoChannels);
void configAmap2PasPerFbV1(void *amapConf, bool b2PAsPerFb);
void configAmapBalancedLTCFS(void *amapConf, bool bBalancedLTCFS);
void configAmapL3PartitionsV1(void *amapConf, uint32_t numL3s);
void configAmapL3SlicesV1(void *amapConf, uint32_t numL3Slices);
void configAmapSysl2PartitionsV1(void *amapConf, uint32_t numSysl2s);
void configAmapSysl2SlicesV1(void *amapConf, uint32_t numSysl2Slices);
void configAmapL3SetsV1(void *amapConf, uint32_t numL3Sets);
/**
* @brief Function that configure the dual rank HBM for ECC porpuse.
* @detail AMAP will look at the dual rank configuration to determin the right way to assemble the register value
* @param amapConf Input AMAP parameters
* @param bDualRank a boolean to tell if dural rank is enabled
* @param numBankPerRank tells how many banks we have for each rank
*/
void configAmapDualRanksV1(void *amapConf, bool bDualRank, uint32_t numBanksPerRank);
void configAmapEccOnV1(void *amapConf, bool bEccOn);
void configAmapEccPageSizeV1(void *amapConf, uint32_t eccPageSize);
void configAmapFBHubPortsV1(void *amapConf, uint32_t numFBHubPorts, uint32_t numAccCounterBanks);

uint32_t legalizeBoundaries(uint32_t rawPBE);
enum AmapPteKind getAMAPKindFromClientKind(void *amapConf, uint32_t clientKind);
void configAmapSwizidTableV1(void *amapConf, const SMCSwizidTableParamsV1 * SMCSwizidParams);
void getAmapSwizidTableV1(void *amapConf, SMCSwizidTableParamsV1 * SMCSwizidParams);
void getAmapSMCPartitionTableV1(void *amapConf, uint32_t *SMCPartitionTable, uint32_t size);
void getLtcMaskFromSwizidV1(void *amapConf, const uint32_t swizid, uint64_t * ltcMask);
void getSliceMaskFromSwizidV1(void *amapConf, const uint32_t swizid, uint64_t * sliceMask);
void getSliceMaskFromSwizidPerLTCV1(void *amapConf, const uint32_t swizid, const uint32_t ltc, uint64_t * sliceMask);


bool getSMCEnabled(void * amapConf);

/**
* @brief Function that takes in vMMU page size in KB and tells SW which vMMU page to use for each SMC partition.
* @param amapConf Input AMAP parameters
* @param vMMUPageSizeKB Input the granularity of vMMU pages in KB.
* @param vMMUPageIDVector Output the vMMU page ID for each partition.
* Vector format:     [B start][B end][swizid 7 start][swizid 7 end][swizid 8 start][swizid 8 end][swizid 9 start][swizid 9 end][swizid 10 start][swizid 10 end][swizid 11 start][swizid 11 end][swizid 12 start][swizid 12 end][swizid 13 start][swizid 13 end][swizid 14 start][swizid 14 end][T start]
*/

void getvMMUPageIDVectorForSMCV1(void *amapConf, const uint64_t vMMUPageSizeKB, uint32_t * vMMUPageIDVector);

/**
* @brief Function that takes in vMMU page size in KB and tells SW which vMMU page to use for a given SMC partition.
* @brief AMAPLib clients can use this output as is without making adjustments. Any required minimum space between partitions is already taken care in the output
* @param amapConf Input AMAP parameters
* @param vMMUPageSizeKB Input the granularity of vMMU pages in KB.
* @param swizid Input the swizid is querying. If input swizid = fffffffe, we will return the boundaries for Bottom. If input swizid = ffffffff, we will return for Top
* @param vMMUPageIDVector Output the vMMU page ID for .
* Vector format:     [swizid x start][swizid x end] or [B start][B end] or [T start][don't care]
*/
#define AMAPLIB_SWIZZ_ID_TOP 0xffffffff
#define AMAPLIB_SWIZZ_ID_BOTTOM 0xfffffffe

void getvMMUPageIDPerSwizidForSMCV1(void *amapConf, const uint64_t vMMUPageSizeKB, uint32_t swizid, uint32_t * vMMUPageIDVector);

void getAliasStartSPAForSwizidV1(void *amapConf, const MemParamsV1 *memParams, uint32_t swizid, uint64_t * aliasPA, uint64_t *endOfswizid);

uint64_t getSMCBottomAddrV1(void *amapConf);
uint64_t getSMCSizeV1(void *amapConf);

/**
* @brief Function that configure the row remapping table to do logical -> physical row translation.
* @detail AMAP will look at the table to translate logical row to physical row
* @param amapConf Input AMAP parameters
* @param numRowBits Input to tell amap to know how many row bits are configured
* @param logicalRow Input to program the table to remembe remapped row IDs
* @param index Input to program the table to remembe what index in the table the above logical row mapps to
*/

void configAmapRowRemappingV1(void *amapConf, uint32_t numRowBits, RowRemappingInputParamsV1* rowRemapInput);

/**
* @brief Function that translate logical -> physical row.
* @detail The index in the input struct is not no-op for this function.
* @param amapConf Input AMAP parameters
* @param logicalRow Input logical row id
* @param physicalRow Output remapped physical row id. If the row is not remapped, physical == logical
*/

void translateLogicalToPhysicalRowV1(void *amapConf, RowRemappingInputParamsV1* rowRemapInput, uint32_t * physicalRow);

/**
 * @brief Function that calls all the compbit swizzling code in the amaplib
 * @detail It operates at a tile level
 * @param amapConf Input AMAP parameters
 */
bool swizzleCompbitsTRC(void* amapConf, const CompTagInfoV1 *compTagInfo, CbcChunkParamsV1 *chunkParams);

/**
 * @brief get {part, slice} for byte offset starting at physical address dataPhysicalStart
 * 
 */
void getPartSliceOffset(const void* amapConf, uint32_t *part, uint32_t *slice, uint64_t *gobPadr, uint64_t dataPhysicalStart, uint64_t surfaceOffset);

/**
 * @brief This method populates the buffer with comp bits
 */
bool readCompCacheLine(const void* amapConf, uint32_t compCacheLine[], uint32_t comptagLine, uint32_t partition, uint32_t slice, AmapLibFBRead32 fbrd32, const CbcChunkParamsV1 *chunkParams);
/**
 * @brief Write compCacheLine for a given {part, slice} from memory at input pointer
 */
bool writeCompCacheLine(const void* amapConf, uint32_t compCacheLine[], uint32_t comptagLine, uint32_t partition,uint32_t slice, AmapLibFBWrite32 fbwr32, CbcChunkParamsV1 *chunkParams);
/**
 * @brief Recover compbits for a 256B tile from CompCacheLine {part, slice}
 */
bool getCompBits(const void* amapConf, uint32_t *compbits, uint32_t compCacheLine[],  uint64_t gobPadr, uint32_t comptagLine);
/**
 * @brief Read compbits, replace with new compbits, write back to memory
 */
bool putCompBits(const void* amapConf,uint32_t compbits, uint32_t compCacheLine[], uint64_t gobPadr, uint32_t comptagLine);

uint32_t getComptagLinesPerCacheLine(const void* amapConf, uint32_t * GOBs_per_comptagline_per_slice);
/**
 * @brief Returns total compcacheLine size across all the FB partitions
 */
uint64_t getTotCompCacheLineSize(const void *amapConf);

/**
 * @brief Returns comptag line ID where the input comptagLine resides 
 */
uint64_t getCompCacheLineId(const void *amapConf, uint32_t comptagLine);

/**
 * @brief returns a the pointer in the cache line array at a given array offset.
 */
uint32_t* getPartSliceCacheLine(uint8_t* pBase, uint8_t id, uint64_t CompCacheLineSize);

/**
 * @brief returns the id of the partition slice array
 */
uint8_t getPartSliceId(uint32_t part, uint32_t slice, uint64_t maxSlices);

/**
 * @brief Used to optimize swizzleCompbitsTRC by calculating swizzle only once per page
 */
void getPAKSSwizzle(void* amapConf, uint64_t dataPhysicalStart);

uint64_t getPAOffset(const void* amapConf, const uint64_t dataPhysicalStart, uint64_t surfaceOffset, uint32_t comptagLine);

uint32_t commoncalc_fb_padr_pseudo_channel_V1(void* amapConf, enum AmapLitter litter, uint64_t fb_padr, uint32_t sector); 

// For FBPA unit sim
void getLTCPartSlice(void* amapConf, uint32_t fbpa_id, uint32_t fbpa_port, uint32_t * ltc, uint32_t * slice);
uint32_t getLTCPartForDRAM(void* amapConf, uint32_t fbpa_id, uint32_t subp);

// For GA100 PLC Bug B WAR, we can not do PLC on the first 32B of the 2KB CBC line
/**
* @brief returns 0 if this configuration supports WAR. 1 otherwise
* @param amapConf Input AMAP configuration
* @param pageSize Input memory configuration to tell the page size using KB alignment. (64 = 64KB, 2048 = 2MB)
* @param baseAddressOfPage Byte address of the page start
* @param isPLCable will return if we can do PLC on the input page or not.
*/
uint32_t getPagePLCable(const void * amapConf, const uint32_t pageSize, const uint64_t baseAddressOfPage, bool * isPLCable);

// perfsim knob
void configAmapExperiment(void *amapConf, int value);
void configAmapExperiment2(void *amapConf, int value);
void configAmapExperiment3(void *amapConf, int value);
void configAmapExperiment4(void *amapConf, int value);
void configPseudoIC(void *amapConf, bool value);


#ifdef USE_LOCAL_AMAPLIB
}
#else
#ifdef __cplusplus
}
#endif
#endif

#endif
