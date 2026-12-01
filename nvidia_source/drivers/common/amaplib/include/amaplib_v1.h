/**
 * @file amaplib_v1.h
 * @brief Define AddressMap structure
 * @details AddressMap structure is defined, which includes all type of address fields.
 * Each address translation request will have one AddressMap structure. All the output
 * fileds are supposed to hide from users as they are used to store intermediate results.
 *
 * @author Kun Fang (kfang@nvidia.com)
 * @date Mar. 22, 2016
 * @version 1.0
 */

#ifndef AMAPLIB_V1_H
#define AMAPLIB_V1_H

#include "common.h"

#if !defined(DRF_MASK_AMAP)
#define DRF_MASK_AMAP(drf)       ((~((unsigned)(0)))>>(31-((1?drf) % 32)+((0?drf) % 32)))
#endif

#if !defined(DRF_SHIFT_AMAP)
#define DRF_SHIFT_AMAP(drf)      ((0?drf) % 32)
#endif

#if !defined(DRF_SHIFTMASK_AMAP)
#define DRF_SHIFTMASK_AMAP(drf)  ((DRF_MASK_AMAP(drf))<<((0?drf) % 32))
#endif

#define   PACK_FIELD(addr, drf, value) (addr) |= (((value) & DRF_MASK_AMAP(drf)) << DRF_SHIFT_AMAP(drf));
#define UNPACK_FIELD(addr, drf) (((addr) & DRF_SHIFTMASK_AMAP(drf)) >> DRF_SHIFT_AMAP(drf));

#ifdef USE_LOCAL_AMAPLIB
namespace AMAPLIB_HW {
#endif

/**
 * @brief Address map structure
 *
 */
struct AddressMapV1 {

    AddressMapV1() {
      alias_padr = -1;
    }

    AmapPteKind pteKind;            /**< Input parameter PTE KIND, refer to AmapPteKind,  */
    AmapPageSize pageSize;          /**< Input parameter DRAM page size, refer to AmapPageSize */
    AmapAperture aperture;          /**< Input parameter Aperture, refer to AmapAperture */

    uint64_t pa;                    /**< Input parameter PA address to translate */

    // Calculated data for decode process
    // Input data for Encode process
    uint64_t paks;                  /**< Output PAKS */
    uint64_t quotient;              /**< Output quotient */
    uint32_t offset;                /**< Output offset */
    uint32_t remainder;             /**< Output remainder */

    uint64_t padr;                  /**< Output XBar raw address */
    uint32_t partition;             /**< Output L2 partition id FIXME*/
    uint32_t slice;                 /**< Output L2 slice id */
    uint32_t uGpu;                  /**< Output uGPU */
    uint32_t l2Sector;              /**< Output L2 sector id,  lowest sector Id */
    uint32_t l2SectorMask;          /**< Output L2 sector mask FIXME */

    uint64_t l2addrin;              /**< Output L2 input address */
    uint32_t l2Set;                 /**< Output L2 set id */
    uint32_t l2Bank;                /**< Output L2 bank id */
    uint64_t l2Tag;                 /**< Output L2 tag id */
    uint32_t l2Offset;              /**< Output L2 offset with 128B, Byte aligned*/

    uint32_t subPartition;          /**< Output DRAM subpartition id */
    uint32_t bank;                  /**< Output DRAM bank id */
    uint32_t extBank;               /**< Output DRAM extern bank id FIXME */
    uint64_t row;                   /**< Output DRAM row id */
    uint32_t column;                /**< Output DRAM column id */
    uint32_t pseudoChannel;         /**< Output DRAM pseudo channel id */
    uint64_t ramif;                 /**< Output DRAM RAMIF, only used in FMOD and Perfsim FIXME */
    uint64_t fbPadr;                /**< Output DRAM FB PADDR */
    uint64_t ftTag;                 /**< Output PA friend tracker tag */
    uint32_t ftSet;                 /**< Output PA friend tracker set */

    uint32_t TLBSet;
    uint32_t l2TLB;

    uint32_t nodeId;
    uint32_t fbHubPort;
    uint32_t fbpId;
    uint32_t nvLinkPort;
    uint32_t gnicPort;
    uint32_t gpc;
    
    // For CBC
    uint64_t compTagLine;           /**< Output CBC comptag line */
    uint64_t cbcTag;                /**< Output CBC tag */
    uint64_t cbcPadr;               /**< Output CBC Padr, 128B aligned, used for calculating backing store address FIXME */// 128B       
    uint32_t cbcSector;             /**< Output CBC Sector ID withing 128B padrFIXME: */// 32B
    uint32_t cbcWord;               /**< Output CBC word offset in sector FIXME */// Word offset in Sector (4B)
    uint32_t cbcByte;               /**< Output CBC byte offset in word FIXME*/ // Byte offset in word (1B)
    uint64_t cbcRamif;              /**< Output CBC RAMIF FIXME */// 32B aligned
    uint64_t cbcPa;                 /**< Output CBC global physical address to backing store Pa FIXME */// 32B aligned

    // Backing Store Size
    uint32_t maxNumCompTagLines;    /**< Max number of comptag Lines FIXME */
    uint32_t BackingStoreSize;      /**< backingstore size FIXME */

	// Probe Filter
    uint32_t PFSet;                 /**< Output probe filter set id */
    uint64_t PFTag;                 /**< Output probe filter tag */

    // ECC Registers
    uint32_t ECC_CONTROL_WRITE_KILL_PTR0;   /**< FIXME */
    uint32_t ECC_ERR_INJECTION_ADDR;        /**< FIXME */
	uint32_t ECC_ERR_INJECTION_ADDR_EXT;    /** added for hopper stack id */
    uint32_t EccErrInjection4BOffset;       /**< FIXME */
    uint32_t channel;                       /** The channel index for ECC/Row remapper */

    uint32_t ECC_ADDR;                      /**< ECC Addr register FIXME */
    uint32_t ECC_ADDR_EXT;                  /**< ECC Addr FIXME*/
	uint32_t ECC_ADDR_EXT2;                 /** added for hopper stack id */

    // Intermediate values
    uint32_t ComptaglinesPerCacheline;              /**< Output CBC number of comptag lines per cacheline */
    uint32_t GOBs_per_comptagline_per_slice;        /**< Output CBC number of GOBs per comptag line per slice */
    uint64_t lower;                                 /**< FIXME */
    uint64_t swizzle;
    bool swizzleCalc;

    //FBConfig
    uint32_t dramBankBits;
    uint32_t pseudoChannelBits;
    uint32_t colBitsAboveBit8;

    //For SMC swizid
    uint32_t swizid;
    int64_t  alias_padr;

	// For GH100 HSHUB select where we use address to choose n destinations
	uint32_t nDest;
	uint32_t indices;

    // Addition to support L3
    uint32_t l3Partition;
    uint32_t l3Slice;
    uint64_t l3Padr;
    uint32_t l3Sector;              /**< Output L3 sector id,  lowest sector Id */
    uint32_t l3SectorMask;          /**< Output L3 sector mask FIXME */

    uint64_t l3addrin;              /**< Output L3 input address */
    uint32_t l3Set;                 /**< Output L3 set id */
    uint32_t l3Bank;                /**< Output L3 bank id */
    uint64_t l3Tag;                 /**< Output L3 tag id */
    uint32_t l3Offset;              /**< Output L3 offset with 128B, Byte aligned*/

};
#ifdef USE_LOCAL_AMAPLIB
}
#endif

#endif

