/*
 * NVIDIA_COPYRIGHT_BEGIN
 *
 * Copyright 2014 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * NVIDIA_COPYRIGHT_END
*/

#define DEBUG_MODE 0

#include "tulit2.h"

#define PA_MSB 39
#define NUM_GALOIS_BANK_SWIZZLE_BITS 17
#define NUM_GALOIS_PSEUDO_CHANNEL_SWIZZLE_BITS 25
#define RAMIF_ADDR_PART_BITS 36
#define GOB_SIZE 512

#ifdef USE_LOCAL_AMAPLIB
namespace AMAPLIB_HW {
#endif
namespace tulit2 {

//These defines are specific to each litter
#define NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_COL                        8:0 /* RWIVF */ 
#define NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_PC                         9:9 /* RWIVF */ 
#define NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_ROW                      26:10 /* RWIVF */ 
#define NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_BANK                     30:27 /* RWIVF */ 
#define NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_EXTBANK                  31:31 /* RWIVF */ 

#define NV_PFB_FBPA_ECC_ADDR_COL                                    10:0 /* R-IVF */ 
#define NV_PFB_FBPA_ECC_ADDR_ROW                                   27:11 /* R-IVF */ 
#define NV_PFB_FBPA_ECC_ADDR_BANK                                  31:28 /* R-IVF */ 

#define NV_PFB_FBPA_ECC_ADDR_EXT_COL                                 7:0 /* R-IVF */ 
#define NV_PFB_FBPA_ECC_ADDR_EXT_PSEUDO_CHANNEL                    30:30 /* R-IVF */ 
#define NV_PFB_FBPA_ECC_ADDR_EXT_EXTBANK                           31:31 /* R-IVF */ 

// Ravi's Partition to Port mapping
#define  ENUM_node_id_t_NODE_GPC_0 0
#define  ENUM_node_id_t_NODE_FBP_0 1
#define  ENUM_node_id_t_NODE_GPC_1 2
#define  ENUM_node_id_t_NODE_FBP_1 3
#define  ENUM_node_id_t_NODE_GPC_2 4
#define  ENUM_node_id_t_NODE_FBP_2 5
#define  ENUM_node_id_t_NODE_GPC_3 6
#define  ENUM_node_id_t_NODE_FBP_3 7
#define  ENUM_node_id_t_NODE_GPC_4 8
#define  ENUM_node_id_t_NODE_FBP_4 9
#define  ENUM_node_id_t_NODE_GPC_5 10
#define  ENUM_node_id_t_NODE_FBP_5 11
#define  ENUM_node_id_t_NODE_GPC_6 12
#define  ENUM_node_id_t_NODE_FBP_6 13
#define  ENUM_node_id_t_NODE_GPC_7 14
#define  ENUM_node_id_t_NODE_FBP_7 15
#define  ENUM_node_id_t_NODE_HUB 16
#define  ENUM_node_id_t_NODE_HUB_0 16
#define  ENUM_node_id_t_NODE_FBP_8 17
#define  ENUM_node_id_t_NODE_FBP_9 19
#define  ENUM_node_id_t_NODE_FBP_10 21
#define  ENUM_node_id_t_NODE_FBP_11 23
#define  ENUM_node_id_t_NODE_FBP_12 25
#define  ENUM_node_id_t_NODE_HUB_1 26
#define  ENUM_node_id_t_NODE_FBP_13 27
#define  ENUM_node_id_t_NODE_HUB_2 28
#define  ENUM_node_id_t_NODE_FBP_14 29
#define  ENUM_node_id_t_NODE_HUB_3 30
#define  ENUM_node_id_t_NODE_FBP_15 31


    // Help function to do bits operation
static AMAPLIB_INLINE
    uint64_t bits (int msb, int lsb, uint64_t address) {
#if DEBUG_MODE==1
        AMAP_ASSERT(msb >= 0 && lsb >= 0 && msb > lsb && msb < 64);
#endif
        return (msb == 63 && lsb == 0) ? address : ((address >> lsb) & (((uint64_t)1 << (uint64_t)(msb-lsb+1)) - 1));
    }
static AMAPLIB_INLINE
    uint64_t bit(int bit, uint64_t address) {
#if DEBUG_MODE==1
        AMAP_ASSERT(bit >= 0 && bit < 64);
#endif
        return (address >> (uint64_t)bit) & 1;
    }

    AMAPLIB_INLINE uint32_t log2i(uint32_t x) {
        uint32_t ret = 0;
        while( x >>= 1 ) {
            ret++;
        }
        return ret;
    }


    void computePartitionInterleave (AmapConf *tulit2Conf) {
            tulit2Conf->partitionInterleave = 2048;
    }

    void computeDramBankBits(AmapConf *conf) {
        switch (conf->numDramBanks) {
            case 8:
                conf->dramBankBits = 3;
                break;
            case 16:
                conf->dramBankBits = 4;
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of banks: %d\n", conf->numDramBanks);
                AMAP_ASSERT(0);
        }
    }

    void computeDramExtBankBits(AmapConf *conf) {
        switch (conf->numExtDRAMBanks) {
            case 0:
                conf->numDRAMExtBanksBits = 0;
                break;
            case 1:
                conf->numDRAMExtBanksBits = 1;
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of Ext banks: %d\n", conf->numExtDRAMBanks);
                AMAP_ASSERT(0);
        }
    }

    void computeDramPseudoChannelBits(AmapConf *conf) {
        switch (conf->numDRAMPseudoChannels) {
            case 0:
            case 1:
                conf->pseudoChannelBits = 0;
                break;
            case 2:
                conf->pseudoChannelBits = 1;
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of PCs: %d\n", conf->numDRAMPseudoChannels);
                AMAP_ASSERT(0);
        }
    }

    void computeDramColBits(AmapConf *conf) {
        switch (conf->dramPageSize) {
            case 2048:
                conf->dramColBits = 9;
                conf->dramColBitsAbove8 = 1;
                break;
            case 4096:
                conf->dramColBits = 10;
                conf->dramColBitsAbove8 = 2;
                break;
            case 8192:
                conf->dramColBits = 11;
                conf->dramColBitsAbove8 = 3;
                break;
            case 16384:
                conf->dramColBits = 12;
                conf->dramColBitsAbove8 = 4;
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "WARN: Invalid page size: %d\n", conf->dramPageSize);
                //assert(0);
        }
    }

    void computePFSetBits(AmapConf *conf) {
        switch (conf->pfNumSets) {
            case 256:
                conf->pfNumSetsBits = 8;
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "WARN: Invalid probe filter set size: %d\n", conf->pfNumSets);
                AMAP_ASSERT(0);
        }
    }

    void computeL2LinesPerPFLineBits(AmapConf *conf) {
        switch (conf->numL2LinesPerPFLine) {
            case 4:
                conf->numL2LinesPerPFLineBits = 2;
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "WARN: Invalid probe filter line size: %d\n", conf->numL2LinesPerPFLine);
                AMAP_ASSERT(0);
        }
    }

    void SetEccPageSize(AmapConf *conf) {
        conf->eccPageSize = 2048;
        conf->ltcLinesPerPage = conf->eccPageSize / (1 << conf->numL2LineSizeBits);  // 128 should be replaced with a proper line size

        uint32_t line_size_check_bits = (1 << conf->numL2LineSizeBits) + 8;
        conf->eccLinesPerPage = conf->eccPageSize / line_size_check_bits;
    }

    void printAmapConf(const AmapConf *conf) {
#ifdef USE_LOCAL_AMAPLIB
        PRINTF(AMAP_INFO_TAG "** HW amaplib **\n");
#else
        PRINTF(AMAP_INFO_TAG "** SW amaplib **\n");
#endif
        PRINTF(AMAP_INFO_TAG "litter name = TULIT1,TULIT2\n");
        PRINTF(AMAP_INFO_TAG "num of partition = %d\n", conf->numPartitions);
        PRINTF(AMAP_INFO_TAG "num of sub partition = %d\n", conf->numSubps);
        PRINTF(AMAP_INFO_TAG "num of L2 slices = %d\n", conf->numXbarL2Slices);
        PRINTF(AMAP_INFO_TAG "num of L2 sets = %d\n", conf->numL2Sets);
        PRINTF(AMAP_INFO_TAG "num of DRAM banks = %d\n", conf->numDramBanks);
        PRINTF(AMAP_INFO_TAG "num of DRAM ExtBanks = %d\n", conf->numExtDRAMBanks);
        PRINTF(AMAP_INFO_TAG "DRAM page size = %d\n", conf->dramPageSize);
        PRINTF(AMAP_INFO_TAG "num of pseudo channels = %d\n", conf->numDRAMPseudoChannels);
        if (conf->isBalancedLTCFS) {
            PRINTF(AMAP_INFO_TAG "Balanced LTC floor sweeping = %d\n", conf->is2PAsPerFB);
        }
        else {
            PRINTF(AMAP_INFO_TAG "2 partitions per FB = %d\n", conf->is2PAsPerFB);
        }
        PRINTF(AMAP_INFO_TAG "ECC On = %d\n", conf->isECCOn);
        PRINTF(AMAP_INFO_TAG "HBM Dual rank On = %d\n", conf->HBMRankEnable);
        PRINTF(AMAP_INFO_TAG "num HBM banks in rank = %d\n", conf->numHBMBanks);
    }

    void configAmap(const ConfParamsV1 *conf_ptr, AmapConf *tulit2Conf) {

        tulit2Conf->numPartitions   = conf_ptr->numPartitions;
        tulit2Conf->numXbarL2Slices = conf_ptr->numSlices;
        tulit2Conf->numDramBanks    = conf_ptr->numBanks;
        tulit2Conf->numExtDRAMBanks = conf_ptr->numExtBanks;
        tulit2Conf->dramPageSize    = conf_ptr->dramPageSize;
        tulit2Conf->numDRAMPseudoChannels = conf_ptr->numPseudoChannels;
        tulit2Conf->is2PAsPerFB     = conf_ptr->b2PAsPerFb;

        tulit2Conf->isECCOn = conf_ptr->isECCOn;

        // HBM rank configs. Only for ECC register encoding and decoding
        tulit2Conf->HBMRankEnable = false;
        tulit2Conf->numHBMBanks = 0;

        //// Set ext_bank when in dual rank 16 bank case
        //if (conf_ptr->HBMDualRankEnable && (conf_ptr->numHBMRankBanks == 16)) {
        //    tulit2Conf->numExtDRAMBanks = 1;
        //}

        // Hardcoded config
        tulit2Conf->numL2Sets = 64;
        tulit2Conf->numL2SetsBits = 6;
        tulit2Conf->fbDataBusWidth = 32;
        tulit2Conf->numL2Sectors = 4;
        tulit2Conf->numL2LineSizeBits = 7;
        tulit2Conf->numL2Banks = 4;
        tulit2Conf->l2BankSwizzleSetting = true;
        tulit2Conf->numSubps = 2;

        computePartitionInterleave(tulit2Conf);
        computeDramBankBits(tulit2Conf);
        computeDramExtBankBits(tulit2Conf);
        computeDramPseudoChannelBits(tulit2Conf);
        computeDramColBits(tulit2Conf);
        SetEccPageSize(tulit2Conf);

        // Mark cbc and pf not configured
        tulit2Conf->cbcConfigured = false;
        tulit2Conf->pfConfigured = false;

        tulit2Conf->numFBHubPorts = 0;
        tulit2Conf->numAccCounterBanks = 0;

        tulit2Conf->newPitchSwizzle = false;
        tulit2Conf->isBalancedLTCFS = false;


        //printAmapConf(tulit2Conf);
    }

    void configCBC (uint32_t _CBCBase, uint32_t _CBCLineSize, AmapConf *conf) {
        conf->cbcBase = _CBCBase;
        conf->cbcLineSize = _CBCLineSize;
        configCBCParams(conf);
    }
    void configCBCSwizzle(const CbcSwizzleParamsV1 *confParams, AmapConf *conf){  
        configCBC(confParams->cbcBaseAddress, confParams->compCacheLineSize, conf);
        conf->backingStoreStartPA = confParams->backingStoreStartPA;  
        conf->backingStoreAllocPA = confParams->backingStoreAllocPA;
        conf->backingStoreVA = confParams->backingStoreVA;     
        conf->backingStoreChunkOverfetch = confParams->backingStoreChunkOverfetch;      
    }
    void configCBCParams(AmapConf *conf){
        uint32_t GOBs_per_comptagline_per_slice = 0;
        uint32_t gobs_per_comptagline = 0;
        uint32_t comptaglines_per_cache_line = 0;
        // because we have partition interleave (div 2KB). Each partition is going to have num of GOBs in multiple of 4
        gobs_per_comptagline  = (uint32_t)((CEILING_DIV((64 / 2), conf->numPartitions)) * 4);
        GOBs_per_comptagline_per_slice = (uint32_t)CEILING_DIV(gobs_per_comptagline , conf->numXbarL2Slices);
        comptaglines_per_cache_line = conf->cbcLineSize / GOBs_per_comptagline_per_slice;
        conf->comptagLinesPerCacheLine = comptaglines_per_cache_line;
        conf->GOBsPerComptagLinePerSlice = GOBs_per_comptagline_per_slice;
        conf->cbcConfigured = true;
    }

    void configPF(uint32_t _numPFSets, uint32_t _numL2LinesPerPFLine, AmapConf *conf) {
        conf->pfNumSets = _numPFSets;
        conf->numL2LinesPerPFLine = _numL2LinesPerPFLine;
        computePFSetBits(conf);
        computeL2LinesPerPFLineBits(conf);
        conf->pfConfigured = true;
    }
    void CalcPAKSSwizzle(uint64_t upper_address, uint32_t* galois, int num_swizzle_bits, AddressMapV1 *amap){
        // Galois Swizzle       
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }
        amap->swizzle = swizzle;
        amap->swizzleCalc = 1; 
    }
    void CommonCalcPAKSTrcParts1(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;
       
        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(15, PA_value) << 15) |
            (bit(13, PA_value) << 14) |
            (bit(12, PA_value) << 13) |
            (bit(11, PA_value) << 12) |
            (bit(1, amap->swizzle) << 11) |    // bit(10>(PA_value)
            (bit(14, PA_value) << 10) |
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, amap->swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;

        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts2(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;
       
        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(15, PA_value) << 15) |
            (bit(13, PA_value) << 14) |
            (bit(12, PA_value) << 13) |
            (bit(2, amap->swizzle) << 12) |    // bit<11>(PA_value)
            (bit(1, amap->swizzle) << 11) |    // bit<10>(PA_value)
            (bit(14, PA_value) << 10) |
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, amap->swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;

        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts3(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;
      
        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(15, PA_value) << 15) |
            (bit(13, PA_value) << 14) |
            (bit(12, PA_value) << 13) |
            (bit(2, amap->swizzle) << 12) |    // bit<11>(PA_value)
            (bit(1, amap->swizzle) << 11) |    // bit<10>(PA_value)
            (bit(14, PA_value) << 10) |
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, amap->swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;

        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts4(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        //AMAP_INFO_TAG PRINTF(("input pavalue = 0x%x\n", PA_value));
        uint64_t temp = 0;
        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(15, PA_value) << 15) |
            (bit(13, PA_value) << 14) |
            (bit(3, amap->swizzle) << 13) |    // bit<12>(PA_value)
            (bit(2, amap->swizzle) << 12) |    // bit<10>(PA_value)
            (bit(1, amap->swizzle) << 11) |    // bit<11>(PA_value)
            (bit(14, PA_value) << 10) |
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, amap->swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;

        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts7(const AmapConf *conf, AddressMapV1 *amap);

    void CommonCalcPAKSTrcParts5(const AmapConf *conf, AddressMapV1 *amap) {
        CommonCalcPAKSTrcParts7(conf, amap);
    }

    void CommonCalcPAKSTrcParts6(const AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t temp = 0;


		temp =
			(bits(PA_MSB, 16, PA_value) << 16) |
			(bit(15, PA_value) << 15) |
			(bit(13, PA_value) << 14) |
			(bit(12, PA_value) << 13) |
			(bit(2, amap->swizzle) << 12) |    // bit<10>(PA_value)
			(bit(1, amap->swizzle) << 11) |    // bit<11>(PA_value)
			(bit(14, PA_value) << 10) |
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
			(bit(9, PA_value) << 9) |
			(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
#else
			((bit(0, amap->swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
			(bit(8, PA_value) << 8) |
#endif
			(bit(7, PA_value) << 7) |
			(bit(6, PA_value) << 6) |
			(bit(5, PA_value) << 5) |
			(bit(4, PA_value) << 4) |
			(bit(3, PA_value) << 3) |
			(bit(2, PA_value) << 2) |
			(bit(1, PA_value) << 1) |
			(bit(0, PA_value) << 0) |
			0;

		amap->paks = temp;
		return;
    }

    void CommonCalcPAKSTrcParts7(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;
      

        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(15, PA_value) << 15) |
            (bit(4, amap->swizzle) << 14) |    // bit<13>(PA_value)
            (bit(3, amap->swizzle) << 13) |    // bit<10>(PA_value)
            (bit(2, amap->swizzle) << 12) |    // bit<11>(PA_value)
            (bit(1, amap->swizzle) << 11) |    // bit<12>(PA_value)
            (bit(14, PA_value) << 10) |
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, amap->swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;

        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts8(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;

        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(15, PA_value) << 15) |
            (bit(4, amap->swizzle) << 14) |    // bit<13>(PA_value)
            (bit(3, amap->swizzle) << 13) |    // bit<12>(PA_value)
            (bit(2, amap->swizzle) << 12) |    // bit<10>(PA_value)
            (bit(1, amap->swizzle) << 11) |    // bit<11>(PA_value)
            (bit(14, PA_value) << 10) |
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, amap->swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;

        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts15(const AmapConf *conf, AddressMapV1 *amap);

    void CommonCalcPAKSTrcParts9(const AmapConf *conf, AddressMapV1 *amap) {
        CommonCalcPAKSTrcParts15(conf, amap);
    }

    void CommonCalcPAKSTrcParts10(const AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t temp = 0;

		temp =
			(bits(PA_MSB, 16, PA_value) << 16) |
			(bit(15, PA_value) << 15) |
			(bit(4, amap->swizzle) << 14) |    // bit<13>(PA_value)
			(bit(3, amap->swizzle) << 13) |    // bit<12>(PA_value)
			(bit(2, amap->swizzle) << 12) |    // bit<10>(PA_value)
			(bit(1, amap->swizzle) << 11) |    // bit<11>(PA_value)
			(bit(14, PA_value) << 10) |
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
			(bit(9, PA_value) << 9) |
			(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
#else
			((bit(0, amap->swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
			(bit(8, PA_value) << 8) |
#endif
			(bit(7, PA_value) << 7) |
			(bit(6, PA_value) << 6) |
			(bit(5, PA_value) << 5) |
			(bit(4, PA_value) << 4) |
			(bit(3, PA_value) << 3) |
			(bit(2, PA_value) << 2) |
			(bit(1, PA_value) << 1) |
			(bit(0, PA_value) << 0) |
			0;

		amap->paks = temp;
		return;
    }

    void CommonCalcPAKSTrcParts11(const AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t temp = 0;

		temp =
			(bits(PA_MSB, 16, PA_value) << 16) |
			(bit(5, amap->swizzle) << 15) |    // bit<15>(PA_value)
			(bit(4, amap->swizzle) << 14) |    // bit<13>(PA_value)
			(bit(3, amap->swizzle) << 13) |    // bit<12>(PA_value)
			(bit(2, amap->swizzle) << 12) |    // bit<10>(PA_value)
			(bit(1, amap->swizzle) << 11) |    // bit<11>(PA_value)
			(bit(14, PA_value) << 10) |
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
			(bit(9, PA_value) << 9) |
			(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
#else
			((bit(0, amap->swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
			(bit(8, PA_value) << 8) |
#endif
			(bit(7, PA_value) << 7) |
			(bit(6, PA_value) << 6) |
			(bit(5, PA_value) << 5) |
			(bit(4, PA_value) << 4) |
			(bit(3, PA_value) << 3) |
			(bit(2, PA_value) << 2) |
			(bit(1, PA_value) << 1) |
			(bit(0, PA_value) << 0) |
			0;

		amap->paks = temp;
		return;
    }

    void CommonCalcPAKSTrcParts12(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;

        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(5, amap->swizzle) << 15) |    // bit<15>(PA_value)
            (bit(4, amap->swizzle) << 14) |    // bit<13>(PA_value)
            (bit(3, amap->swizzle) << 13) |    // bit<12>(PA_value)
            (bit(2, amap->swizzle) << 12) |    // bit<10>(PA_value)
            (bit(1, amap->swizzle) << 11) |    // bit<11>(PA_value)
            (bit(14, PA_value) << 10) |
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, amap->swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value))  << 9)         |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8)         |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;

        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts13(const AmapConf *conf, AddressMapV1 *amap) {
        CommonCalcPAKSTrcParts15(conf, amap);
    }

    void CommonCalcPAKSTrcParts14(const AmapConf *conf, AddressMapV1 *amap) {
        CommonCalcPAKSTrcParts15(conf, amap);
    }

    void CommonCalcPAKSTrcParts15(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;
           
        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(15, PA_value) << 15) |
            (bit(4, amap->swizzle) << 14) |    // bit<13>(PA_value)
            (bit(3, amap->swizzle) << 13) |    // bit<12>(PA_value)
            (bit(2, amap->swizzle) << 12) |    // bit<10>(PA_value)
            (bit(1, amap->swizzle) << 11) |    // bit<11>(PA_value)
            (bit(14, PA_value) << 10) |
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, amap->swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;

        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts16(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;

        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(5, amap->swizzle) << 15) |    // bit<15>(PA_value)
            (bit(4, amap->swizzle) << 14) |    // bit<13>(PA_value)
            (bit(3, amap->swizzle) << 13) |    // bit<12>(PA_value)
            (bit(2, amap->swizzle) << 12) |    // bit<10>(PA_value)
            (bit(1, amap->swizzle) << 11) |    // bit<11>(PA_value)
            (bit(14, PA_value) << 10) |
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, amap->swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;

        amap->paks = temp;
        return;
    }

    void computeSwizzle(AmapConf *conf, AddressMapV1 *amap);

    void CommonCalcPAKSParts1(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts1(conf, amap);
        return;
    }

    void CommonCalcPAKSParts2(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts2(conf, amap);
        return;
    }

    void CommonCalcPAKSParts3(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts3(conf, amap);
        return;
    }

    void CommonCalcPAKSParts4(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts4(conf, amap);
        return;
    }

    void CommonCalcPAKSParts5(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts5(conf, amap);
        return;
    }

    void CommonCalcPAKSParts6(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts6(conf, amap);
        return;
    }

    // 2 slice part
    // swizzle PAKS bits 12 and above
    void CommonCalcPAKSParts7(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts7(conf, amap);
        return;
    }

    void CommonCalcPAKSParts8(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts8(conf, amap);
        return;
    }

    void CommonCalcPAKSParts9(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts9(conf, amap);
        return;
    }

    void CommonCalcPAKSParts10(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts10(conf, amap);
        return;
    }

    void CommonCalcPAKSParts11(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts11(conf, amap);
        return;
    }

    void CommonCalcPAKSParts12(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts12(conf, amap);
        return;
    }

    void CommonCalcPAKSParts13(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts13(conf, amap);
        return;
    }

    void CommonCalcPAKSParts14(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts14(conf, amap);
        return;
    }

    void CommonCalcPAKSParts15(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts15(conf, amap);
        return;
    }

    void CommonCalcPAKSParts16(const AmapConf *conf, AddressMapV1 *amap) {
        AmapConf tmpConf = *conf;
        computeSwizzle(&tmpConf, amap);
        CommonCalcPAKSTrcParts16(conf, amap);
        return;
    }

    void paks_lower_pitchlinear (AddressMapV1 *amap) {
        amap->lower = (bits(PA_MSB, 10, amap->pa) << 10) |
            (bit(8, amap->pa) << 9) |
            (bit(9, amap->pa) << 8) |
            bits(7, 0, amap->pa);
    }

    void computePAKS(const AmapConf *conf, AddressMapV1 *amap) {
        amap->paks = 0;
        // Only pitch will need to do a swizzle before PAKS
        // We will deal with it in the switch statment below
        amap->lower = amap->pa;
        //AMAP_INFO_TAG PRINTF(("numPartition=%d\n", conf->numPartitions ));

#ifdef AMAP_UNIFIED_SLICE_STRIDE
        if (amap->pteKind == PTE_KIND_BLOCKLINEAR_Z64) {
            paks_lower_pitchlinear(amap);
        }
#endif

        switch (amap->pteKind) {
            case PTE_KIND_PITCH:
#ifndef AMAP_UNIFIED_SLICE_STRIDE
                // we swizzle bit 8 and 9 for pitch address
                if (!conf->newPitchSwizzle || (amap->aperture != APERTURE_LOCAL)) { // The new pitch swizzle will make pitch the same as blocklinear
                    paks_lower_pitchlinear(amap);
                }
                // Intentional fall-through
#endif
            case PTE_KIND_BLOCKLINEAR_GENERIC:
            case PTE_KIND_BLOCKLINEAR_Z64:
            case PTE_KIND_PITCH_NO_SWIZZLE:
                switch (amap->pageSize) {
                    case PAGESIZE_4K:
                    case PAGESIZE_64K:
                    case PAGESIZE_128K:
                        if (conf->numXbarL2Slices == 4) {
                            switch (conf->numPartitions) {
                            case 1:
                                CommonCalcPAKSParts1(conf, amap);
                                break;
                            case 2:
                                CommonCalcPAKSParts2(conf, amap);
                                break;
                            case 3:
                                CommonCalcPAKSParts3(conf, amap);
                                break;
                            case 4:
                                CommonCalcPAKSParts4(conf, amap);
                                break;
                            case 5:
                                CommonCalcPAKSParts5(conf, amap);
                                break;
                            case 6:
                                CommonCalcPAKSParts6(conf, amap);
                                break;
                            case 7:
                                CommonCalcPAKSParts7(conf, amap);
                                break;
                            case 8:
                                CommonCalcPAKSParts8(conf, amap);
                                break;
                            case 9:
                                CommonCalcPAKSParts9(conf, amap);
                                break;
                            case 10:
                                CommonCalcPAKSParts10(conf, amap);
                                break;
                            case 11:
                                CommonCalcPAKSParts11(conf, amap);
                                break;
                            case 12:
                                CommonCalcPAKSParts12(conf, amap);
                                break;
                            case 13:
                                CommonCalcPAKSParts13(conf, amap);
                                break;
                            case 14:
                                CommonCalcPAKSParts14(conf, amap);
                                break;
                            case 15:
                                CommonCalcPAKSParts15(conf, amap);
                                break;
                            case 16:
                                CommonCalcPAKSParts16(conf, amap);
                                break;
                            default:
                                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                                AMAP_ASSERT(0);
                            }
                        }
                        else if (conf->numXbarL2Slices == 2) {
                            switch (conf->numPartitions) {
                            case 1:
                            case 2:
								CommonCalcPAKSParts1(conf, amap);
								break;
                            case 3:
                                CommonCalcPAKSParts6(conf, amap);
                                break;
                            case 4:
								CommonCalcPAKSParts2(conf, amap);
								break;
                            case 5:
                            case 6:
                            case 7:
                                CommonCalcPAKSParts3(conf, amap);
                                break;
                            case 8:
                            case 9:
                                CommonCalcPAKSParts4(conf, amap);
                                break;
                            case 10:
                            case 11:
                                CommonCalcPAKSParts5(conf, amap);
                                break;
                            case 12:
								CommonCalcPAKSParts12(conf, amap);
								break;
                            case 13:
                                CommonCalcPAKSParts6(conf, amap);
                                break;
                            case 14:
                            case 15:
                                CommonCalcPAKSParts7(conf, amap);
                                break;
                            case 16:
                                CommonCalcPAKSParts8(conf, amap);
                                break;
                            default:
                                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                                AMAP_ASSERT(0);
                            }
                        }
                        else {
                            PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of L2 slices: %d\n", conf->numXbarL2Slices);
                            AMAP_ASSERT(0);
                        }
                        break;
                    default:
                        PRINTF_ERROR(AMAP_ERROR_TAG "Invalid page size: %d\n", amap->pageSize);
                        AMAP_ASSERT(0);
                }
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid PteKind: %d\n", amap->pteKind);
                AMAP_ASSERT(0);
        }
        return;
    }
    void computePAKSTrc(const AmapConf *conf, AddressMapV1 *amap) {
        amap->paks = 0;
        // Only pitch will need to do a swizzle before PAKS
        // We will deal with it in the switch statment below
        amap->lower = amap->pa;
        if(conf->swizzleCalc){
            amap->swizzle = conf->swizzle;
            amap->swizzleCalc = conf->swizzleCalc;
        }
        else{
            PRINTF(AMAP_ERROR_TAG "Need to calculate PAKS swizzle on upper bits first.\n");
        }
        if (conf->numXbarL2Slices == 4) {
            switch (conf->numPartitions) {
            case 1:
                CommonCalcPAKSTrcParts1(conf, amap);
                break;
            case 2:
                CommonCalcPAKSTrcParts2(conf, amap);
                break;
            case 3:
                CommonCalcPAKSTrcParts3(conf, amap);
                break;
            case 4:
                CommonCalcPAKSTrcParts4(conf, amap);
                break;
            case 5:
                CommonCalcPAKSTrcParts5(conf, amap);
                break;
            case 6:
                CommonCalcPAKSTrcParts6(conf, amap);
                break;
            case 7:
                CommonCalcPAKSTrcParts7(conf, amap);
                break;
            case 8:
                CommonCalcPAKSTrcParts8(conf, amap);
                break;
            case 9:
                CommonCalcPAKSTrcParts9(conf, amap);
                break;
            case 10:
                CommonCalcPAKSTrcParts10(conf, amap);
                break;
            case 11:
                CommonCalcPAKSTrcParts11(conf, amap);
                break;
            case 12:
                CommonCalcPAKSTrcParts12(conf, amap);
                break;
            case 13:
                CommonCalcPAKSTrcParts13(conf, amap);
                break;
            case 14:
                CommonCalcPAKSTrcParts14(conf, amap);
                break;
            case 15:
                CommonCalcPAKSTrcParts15(conf, amap);
                break;
            case 16:
                CommonCalcPAKSTrcParts16(conf, amap);
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
            }
        }
        else if (conf->numXbarL2Slices == 2) {
            switch (conf->numPartitions) {
            case 1:
            case 2:
				CommonCalcPAKSTrcParts1(conf, amap);
				break;
            case 3:
                CommonCalcPAKSTrcParts6(conf, amap);
                break;
            case 4:
				CommonCalcPAKSTrcParts2(conf, amap);
				break;
            case 5:
            case 6:
            case 7:
                CommonCalcPAKSTrcParts3(conf, amap);
                break;
            case 8:
            case 9:
                CommonCalcPAKSTrcParts4(conf, amap);
                break;
            case 10:
            case 11:
                CommonCalcPAKSTrcParts5(conf, amap);
                break;
            case 12:
				CommonCalcPAKSTrcParts12(conf, amap);
				break;
            case 13:
                CommonCalcPAKSTrcParts6(conf, amap);
                break;
            case 14:
            case 15:
                CommonCalcPAKSTrcParts7(conf, amap);
                break;
            case 16:
                CommonCalcPAKSTrcParts8(conf, amap);
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
            }
        }
        else {
            PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of L2 slices: %d\n", conf->numXbarL2Slices);
            AMAP_ASSERT(0);
        }
        return;
    }

	void commonCalcSwizzlePart1(AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t upper_address;
		uint32_t num_swizzle_bits = 32;
		/*
        gen_galois --title "tu107FS1"       \
        --generate-amap                               \
        --address-bit-pos "0 1 2 3 4 5 6 7 8 9 14 10 11 12 13 15"   \
        --primary-swizzle-mask "- - - - - - - - 1 - - 1 - - - -"    \
        --flip "- - - - - - - - 14 - - - - - - -"                   \
        --no-flip "- - - - - - - - - - - 14 - - - -"                \
        --num-bits-address 40                                       \
        --seed 13                                                   \
        --folding
        */
		upper_address = PA_value >> 8;
		uint32_t galois[32] = { 1, 0, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3 };
		CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
	}

	void commonCalcSwizzlePart2(AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t upper_address;
		uint32_t num_swizzle_bits = 32;
		/*
		gen_galois --title "tu107FS2"       \
		--generate-amap                               \
		--address-bit-pos "0 1 2 3 4 5 6 7 8 9 14 10 11 12 13 15"   \
		--primary-swizzle-mask "- - - - - - - - 1 - - 1 1 - - -"    \
		--flip "- - - - - - - - 14 - - - 10 - - -"                  \
		--flip "- - - - - - - - - - - - 13 - - -"                  \
		--no-flip "- - - - - - - - - - - 14 14 - - -"               \
		--num-bits-address 40                                       \
		--seed 0                                                   \
		--loose-window                                   \
		--folding
		*/
		upper_address = PA_value >> 8;
		uint32_t galois[32] = { 1, 0, 6, 4, 5, 6, 1, 3, 7, 2, 4, 5, 2, 1, 7, 5, 6, 2, 5, 6, 7, 3, 1, 4, 3, 2, 6, 5, 4, 6, 5, 2 };
		CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
	}

	void commonCalcSwizzlePart3(AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t upper_address;
		uint32_t num_swizzle_bits = 32;
		/*
		gen_galois --title "3 LTC"       \
		--generate-amap                               \
		--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 10 11 12 13 15"   \
		--primary-swizzle-mask "- - - - - - - -  1 -  -  1  1  -  -  -"    \
		--flip                 "- - - - - - - - 14 -  -  -  -  -  -  -"  \
		--flip "- - - - - - - - - - - 15 - - - -"                  \
		--flip "- - - - - - - - - - - 16 - - - -"                  \
		--flip "- - - - - - - - 10 - -  - - - - -"                  \
		--no-flip "- - - - - - - - - - - 14 14 - - -"               \
		--swizzle-start-offset 9 \
		--primary-start-offset 11 \
		--num-bits-address 40                                       \
		--seed 0 \
		--folding
		*/
		upper_address = PA_value >> 8;
		uint32_t galois[32] = { 1, 0, 3, 4, 0, 0, 1, 2, 2, 0, 6, 7, 5, 1, 6, 3, 7, 5, 4, 2, 7, 3, 1, 6, 5, 4, 2, 1, 5, 3, 2, 6 };
		CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
	}

	void commonCalcSwizzlePart4(AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t upper_address;
		uint32_t num_swizzle_bits = 32;
		/*
		gen_galois --title "4 LTC"      \
		--generate-amap                               \
		--address-bit-pos "0 1 2 3 4 5 6 7 8 9 14 11 10 12 13 15"   \
		--primary-swizzle-mask "- - - - - - - - 1 - - 1 1 1 - -"    \
		--flip    "- - - - - - - - 14 - - - - 11 - -"               \
		--no-flip "- - - - - - - - - - - 14 14 14 - -"              \
		--num-bits-address 40                                       \
		--seed 0                                                    \
		--folding
		*/
		upper_address = PA_value >> 8;
		uint32_t galois[32] = { 1, 0, 4, 10, 8, 13, 1, 7, 4, 8, 9, 14, 3, 15, 10, 11, 2, 5, 13, 12, 14, 7, 10, 8, 3, 15, 1, 9, 2, 6, 5, 12 };
		CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
	}

	//void commonCalcSwizzlePart5(AmapConf *conf, AddressMapV1 *amap) {
	//	uint64_t PA_value = amap->lower;
	//	uint64_t upper_address;
	//	uint32_t num_swizzle_bits = 32;
	//}

	void commonCalcSwizzlePart6(AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t upper_address;
		uint32_t num_swizzle_bits = 32;
		/*
		gen_galois --title "6 LTC"       \
		--generate-amap                               \
		--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 10 11 12 13 15"   \
		--primary-swizzle-mask "- - - - - - - -  1 -  -  1  1  -  -  -"    \
		--flip                 "- - - - - - - - 14 -  -  -  -  -  -  -"  \
		--flip "- - - - - - - - - - - 15 - - - -"                  \
		--flip    "- - - - - - - - 10 - - - - - - -"            \
		--no-flip "- - - - - - - - - - - 14 14 - - -"               \
		--swizzle-start-offset 11 \
		--primary-start-offset 14 \
		--num-bits-address 40                                       \
		--seed 3 \
		--folding \
		&
		*/
		upper_address = PA_value >> 8;
		uint32_t galois[32] = { 1, 0, 3, 4, 0, 0, 1, 2, 0, 0, 0, 0, 5, 7, 6, 2, 5, 4, 6, 3, 7, 1, 4, 3, 5, 1, 2, 7, 6, 5, 2, 4 };
		CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
	}

	void commonCalcSwizzlePart7(AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t upper_address;
		uint32_t num_swizzle_bits = 32;
		/*
		gen_galois --title "7 LTC"  \
		--generate-amap                             \
		--address-bit-pos      "0 1 2 3 4 5 6 7 8 9 14 12 11 10 13 15" \
		--primary-swizzle-mask "- - - - - - - - 1 -  -  1  1  1  1  -"  \
		--flip    "- - - - - - - - 14 - - - - - - -"            \
		--flip    "- - - - - - - - 10 - - - - - - -"            \
		--no-flip "- - - - - - - - - - - 14 14 14 14 -"           \
		--swizzle-start-offset 12 \
		--primary-start-offset 17 \
		--num-bits-address 40                                     \
		--seed 0
		*/
		upper_address = PA_value >> 8;
		uint32_t galois[32] = { 1, 0, 9, 4, 2, 16, 1, 0, 0, 0, 0, 0, 0, 27, 13, 25, 29, 7, 11, 20, 30, 5, 19, 31, 10, 8, 28, 17, 21, 22, 12, 24 };
		CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
	}

	void commonCalcSwizzlePart8(AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t upper_address;
		uint32_t num_swizzle_bits = 32;
		/*
		gen_galois --title "8 LTC"  \
		--generate-amap                             \
		--address-bit-pos "0 1 2 3 4 5 6 7 8 9 14 11 10 12 13 15" \
		--primary-swizzle-mask "- - - - - - - - 1 - - 1 1 1 1 -"  \
		--flip    "- - - - - - - - 14 - - - - 13 11 -"            \
		--no-flip "- - - - - - - - - - - 14 14 14 14 -"           \
		--num-bits-address 40                                     \
		--seed 11
		*/
		upper_address = PA_value >> 8;
		uint32_t galois[32] = { 1, 0, 4, 18, 8, 24, 1, 20, 11, 29, 6, 21, 18, 22, 15, 23, 8, 4, 30, 24, 13, 10, 2, 19, 16, 28, 9, 17, 3, 12, 7, 5 };
		CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
	}

	//void commonCalcSwizzlePart9(AmapConf *conf, AddressMapV1 *amap) {
	//	uint64_t PA_value = amap->lower;
	//	uint64_t upper_address;
	//	uint32_t num_swizzle_bits = 32;
	//}

	void commonCalcSwizzlePart10(AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t upper_address;
		uint32_t num_swizzle_bits = 32;
		/*
		gen_galois --title "10 LTC 4 slice"       \
		--generate-amap                               \
		--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 10 12 11 13 15"   \
		--primary-swizzle-mask "- - - - - - - -  1 -  -  1  1  1  1  -"    \
		--flip                 "- - - - - - - - 14 -  -  16  -  -  -  -"  \
		--flip                 "- - - - - - - - 10 -  -   -  -  -  -  -"  \
		--no-flip "- - - - - - - - - - - 14 14 14 14 -"               \
		--swizzle-start-offset 10 \
		--primary-start-offset 15 \
		--num-bits-address 40                                       \
		--seed 0 \
		&
		*/
		upper_address = PA_value >> 8;
		uint32_t galois[32] = { 1, 0, 3, 8, 4, 16, 1, 0, 2, 0, 0, 27, 13, 25, 29, 7, 11, 9, 18, 20, 12, 31, 17, 10, 24, 6, 21, 15, 1, 24, 29, 2 };
		CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
	}

	void commonCalcSwizzlePart11(AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t upper_address;
		uint32_t num_swizzle_bits = 32;
		/*
		gen_galois --title "11 LTC 4 slice"       \
		--generate-amap                               \
		--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 12 11 10 13 15"   \
		--primary-swizzle-mask "- - - - - - - -  1 -  -  1  1  1  1  1"    \
		--flip                 "- - - - - - - - 14 -  -  -  -  -  -  -"  \
		--flip                 "- - - - - - - - 15 -  -  -  -  -  -  -"  \
		--flip                 "- - - - - - - - 10 -  -  -  -  -  -  -"  \
		--no-flip "- - - - - - - - - - - 14 14 14 14 14"               \
		--swizzle-start-offset 9 \
		--primary-start-offset 15 \
		--num-bits-address 40                                       \
		--seed 5 \
		&
		*/
		upper_address = PA_value >> 8;
		uint32_t galois[32] = { 1, 0, 9, 4, 2, 16, 1, 33, 0, 0, 0, 18, 3, 63, 6, 10, 29, 32, 20, 25, 24, 62, 41, 30, 21, 54, 47, 8, 34, 61, 35, 51 };
		CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
	}

	void commonCalcSwizzlePart12(AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t upper_address;
		uint32_t num_swizzle_bits = 32;
		/*
		gen_galois --title "12 LTC"  \
		--generate-amap                             \
		--address-bit-pos "0 1 2 3 4 5 6 7 8 9 14 11 10 12 13 15" \
		--primary-swizzle-mask "- - - - - - - - 1 - - 1 1 1 1 1"  \
		--flip    "- - - - - - - - 14 - - 16 - - - 10"            \
		--flip    "- - - - - - - - - - - 15 - - - -"            \
		--no-flip "- - - - - - - - - - - 14 14 14 14 14"           \
		--num-bits-address 40                                     \
		--seed 0
		*/
		upper_address = PA_value >> 8;
		uint32_t galois[32] = { 1, 0, 36, 2, 8, 16, 1, 34, 55, 22, 18, 60, 39, 26, 33, 49, 51, 58, 6, 57, 29, 4, 54, 35, 48, 3, 47, 23, 53, 15, 61, 59 };
		CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
	}

	//void commonCalcSwizzlePart13(AmapConf *conf, AddressMapV1 *amap) {
	//	uint64_t PA_value = amap->lower;
	//	uint64_t upper_address;
	//	uint32_t num_swizzle_bits = 32;
	//}

	//void commonCalcSwizzlePart14(AmapConf *conf, AddressMapV1 *amap) {
	//	uint64_t PA_value = amap->lower;
	//	uint64_t upper_address;
	//	uint32_t num_swizzle_bits = 32;
	//}

	void commonCalcSwizzlePart15(AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t upper_address;
		uint32_t num_swizzle_bits = 32;
		/*
		gen_galois --title "tu104, tu106, tu105"  \
		--generate-amap                             \
		--address-bit-pos "0 1 2 3 4 5 6 7 8 9 14 11 10 12 13 15" \
		--primary-swizzle-mask "- - - - - - - - 1 - - 1 1 1 1 -"  \
		--flip    "- - - - - - - - 14 - - - - 13 11 -"            \
		--no-flip "- - - - - - - - - - - 14 14 14 14 -"           \
		--num-bits-address 40                                     \
		--seed 11
		*/
		upper_address = PA_value >> 8;
		uint32_t galois[32] = { 1, 0, 4, 18, 8, 24, 1, 20, 11, 29, 6, 21, 18, 22, 15, 23, 8, 4, 30, 24, 13, 10, 2, 19, 16, 28, 9, 17, 3, 12, 7, 5 };
		CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
	}

	void commonCalcSwizzlePart16(AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->lower;
		uint64_t upper_address;
		uint32_t num_swizzle_bits = 32;
		/*
		gen_galois --title "tu101"        \
		--generate-amap                             \
		--address-bit-pos "0 1 2 3 4 5 6 7 8 9 14 11 10 12 13 15" \
		--primary-swizzle-mask "- - - - - - - - 1 - - 1 1 1 1 1"  \
		--secondary-swizzle-mask "- - - - - - - - - - - 1 1 1 1 -" \
		--flip    "- - - - - - - - 14 - - - - - - 11"             \
		--no-flip "- - - - - - - - - - - 14 14 14 14 14"          \
		--num-bits-address 40                                     \
		--seed 0
		*/
		upper_address = PA_value >> 8;
		uint32_t galois[32] = { 1, 0, 4, 34, 8, 16, 1, 53, 25, 49, 35, 41, 46, 39, 19, 60, 13, 29, 48, 11, 15, 23, 61, 38, 59, 31, 56, 40, 27, 37, 47, 42 };
		CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
	}

    void computeSwizzle( AmapConf *conf, AddressMapV1 *amap) {
        amap->paks = 0;
        // Only pitch will need to do a swizzle before PAKS
        // We will deal with it in the switch statment below
        amap->lower = amap->pa;
#ifndef AMAP_UNIFIED_SLICE_STRIDE
        // we swizzle bit 8 and 9 for pitch address
        if (amap->pteKind == PTE_KIND_PITCH) {
            paks_lower_pitchlinear(amap);
        }
#else
        if (amap->pteKind == PTE_KIND_BLOCKLINEAR_Z64) {
            paks_lower_pitchlinear(amap);
        }
#endif       
        switch (amap->pageSize) {
            case PAGESIZE_4K:
            case PAGESIZE_64K:
            case PAGESIZE_128K:
                if (conf->numXbarL2Slices == 4) {
                    switch (conf->numPartitions) {
                    case 1:{
						commonCalcSwizzlePart1(conf, amap);
                        break; }
                    case 2:{
						commonCalcSwizzlePart2(conf, amap);
                        break; }
                    case 3:{
						commonCalcSwizzlePart3(conf, amap);
                        break; }
                    case 4:{
						commonCalcSwizzlePart4(conf, amap);
                        break; }
                    case 6:{
						commonCalcSwizzlePart6(conf, amap);
						break; }
					case 5:
                    case 7:{
						commonCalcSwizzlePart7(conf, amap);
                        break; }
                    case 8:{
						commonCalcSwizzlePart8(conf, amap);
                        break; }
					case 10:{
						commonCalcSwizzlePart10(conf, amap);
						break;}
					case 11:{
						commonCalcSwizzlePart11(conf, amap);
						break;}
                    case 12:{
						commonCalcSwizzlePart12(conf, amap);
                        break; }
                    case 9:
                    case 13:
                    case 14:
                    case 15:{
						commonCalcSwizzlePart15(conf, amap);
                        break; }
                    case 16:{
						commonCalcSwizzlePart16(conf, amap);
                        break; }
                    default:
                        PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                        AMAP_ASSERT(0);
                    }
                }
                else if (conf->numXbarL2Slices == 2) {
                    switch (conf->numPartitions) {
                    case 1:
                    case 2:{
						commonCalcSwizzlePart1(conf, amap);
                        break; }
					case 3:{
						commonCalcSwizzlePart6(conf, amap);
						break; }
                    case 4:{
						commonCalcSwizzlePart2(conf, amap);
						break; }
                    case 5:
                    case 6:
                    case 7: {
						commonCalcSwizzlePart3(conf, amap);
						break; }
                    case 8:
                    case 9:{
						commonCalcSwizzlePart4(conf, amap);
                        break; }
					case 12: {
						commonCalcSwizzlePart12(conf, amap);
						break; }
					case 13: {
						commonCalcSwizzlePart6(conf, amap);
						break; }
                    case 10:
                    case 11:
                    case 14:
                    case 15:{
						commonCalcSwizzlePart7(conf, amap);
                        break; }
                    case 16:{
						commonCalcSwizzlePart8(conf, amap);
                        break; }
                    default:
                        PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                        AMAP_ASSERT(0);
                    }
                }
                else {
                    PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of L2 slices: %d\n", conf->numXbarL2Slices);
                    AMAP_ASSERT(0);
                }
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid page size: %d\n", amap->pageSize);
                AMAP_ASSERT(0);
        }
        conf->swizzle = amap->swizzle;
        conf->swizzleCalc = amap->swizzleCalc;
        return;
    }

    void computeQRO (const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t tmp = 0;
        //PRINTF(AMAP_INFO_TAG "conf partitionInterleave=0x%x, paks=0x%x, numPartition=%d\n", conf->partitionInterleave, amap->paks, conf->numPartitions) ;
        amap->offset = (uint32_t) (amap->paks % conf->partitionInterleave);
        tmp = amap->paks / conf->partitionInterleave;
        amap->quotient = tmp / conf->numPartitions;
        amap->remainder = (uint32_t) (tmp % conf->numPartitions);
        //PRINTF(AMAP_INFO_TAG "q=%x, r=%x, o=%x\n", amap->quotient, amap->remainder, amap->offset);
    }

    void computePart (const AmapConf *conf, AddressMapV1 *amap) {
        amap->partition = amap->remainder;
    }

    void commoncalcSlice2Local (const AmapConf *conf, AddressMapV1 *amap) {
#ifdef AMAP_UNIFIED_SLICE_STRIDE
        amap->slice = (uint32_t) bit(8, amap->offset);
        amap->padr = (bits(10, 9, amap->offset) << 1) | bit(7, amap->offset);
#else
        amap->slice = (uint32_t)bit(9, amap->offset);
        amap->padr = (bit(10, amap->offset) << 2) | bits(8, 7, amap->offset);
#endif
        // l2addrin is byte aligned
        amap->padr = (amap->quotient << 3) | amap->padr;
        amap->l2addrin = (amap->padr << 7) | bits(6, 0, amap->offset);
    }

    void commoncalcSlice4Local (const AmapConf *conf, AddressMapV1 *amap) {
#ifdef AMAP_UNIFIED_SLICE_STRIDE
        amap->slice = (uint32_t)bit(8, amap->offset);
        amap->padr = (bits(10, 9, amap->offset) << 1) | bit(7, amap->offset);
#else
        amap->slice = (uint32_t)bit(9, amap->offset);
        amap->padr = (bit(10, amap->offset) << 2) | bits(8, 7, amap->offset);
#endif
        amap->padr = amap->padr | ((amap->quotient >> 1) << 3);

        switch (conf->numPartitions) {
        case 1:
        case 2:
        case 4:
        case 8:
        case 16:
            // Po2 config
            amap->slice = amap->slice | ((uint32_t)bit(0, amap->quotient) << 1);
            break;
        case 3:
        case 5:
        case 6:
        case 7:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
            // non-Po2 using PDS (Post Divide Swizzle) for slice[1].
            uint32_t q0Swizzle = (uint32_t)
                (bit(0, amap->quotient) ^ bit(1, amap->quotient) ^ bit(2, amap->quotient) ^ bit(3, amap->quotient) ^ bit(4, amap->quotient) ^
                bit(5, amap->quotient) ^ bit(6, amap->quotient) ^ bit(7, amap->quotient) ^ bit(8, amap->quotient) ^ bit(9, amap->quotient) ^
                bit(10, amap->quotient) ^ bit(11, amap->quotient) ^ bit(12, amap->quotient) ^ bit(13, amap->quotient) ^ bit(14, amap->quotient) ^
                bit(15, amap->quotient) ^ bit(16, amap->quotient) ^ bit(17, amap->quotient) ^ bit(18, amap->quotient) ^ bit(19, amap->quotient) ^
                bit(20, amap->quotient) ^ bit(21, amap->quotient) ^ bit(22, amap->quotient) ^ bit(23, amap->quotient) ^ bit(24, amap->quotient));

            amap->slice = amap->slice | (q0Swizzle << 1);
            break;
        }

        // Need to make a decision here how L2 is to handle this packed bit in perfsim.

        // strip out the extra bank[0] bit so it doesn't affect L2 set mapping
        amap->l2addrin =
            ((amap->padr) << 7) |
            (bits(6, 0, amap->offset));
    }

    void computeL2Slice (const AmapConf *conf, AddressMapV1 *amap) {
        switch (conf->numXbarL2Slices) {
            case 2:
                commoncalcSlice2Local(conf, amap);
                break;
            case 4:
                commoncalcSlice4Local(conf, amap);
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid L2 slices: %d\n", conf->numXbarL2Slices);
                AMAP_ASSERT(0);
        }
    }

    void calc_L2SECTOR_local (const AmapConf *conf, AddressMapV1 *amap) {
        //sector mapping is just about address offset, not L2 bank.
        amap->l2Sector = (amap->offset / conf->fbDataBusWidth ) % conf->numL2Sectors;

        if(conf->l2BankSwizzleSetting){
            amap->l2Bank = (uint32_t) ((bits(2, 1, amap->l2Set) + bit(3, amap->l2Set) + amap->l2Sector) % conf->numL2Banks);
        }
        else {
            amap->l2Bank = amap->l2Sector % conf->numL2Banks;  // without L2 bank swizzling
        }

        amap->l2Offset = amap->offset % (conf->fbDataBusWidth * conf->numL2Sectors);
        if(amap->pteKind == PTE_KIND_PITCH || amap->pteKind == PTE_KIND_PITCH_NO_SWIZZLE ) {
            amap->l2SectorMask = (1  << ((amap->offset & 0x7F)/conf->fbDataBusWidth) );
            if(amap->padr & 0x1){
                amap->l2SectorMask <<= 4; //padr[0]==1 with pitch will have mask in upper paortion.
            }
        }
        else {
            amap->l2SectorMask = (1  << ((amap->offset & 0xFF)/conf->fbDataBusWidth));
        }
    }

    void commoncalc_l2address_local_set48(const AmapConf *conf, AddressMapV1 *amap) {
        // Galois Swizzle
        const int num_swizzle_bits = 36;
        uint32_t galois[num_swizzle_bits] = { 1, 2, 4, 8, 16, 3, 14, 20, 11, 9, 18, 7, 31, 25, 22, 13, 23, 29, 21, 12, 5, 10, 17, 26, 24, 15, 27, 19, 14, 12, 9, 4, 24, 6, 1, 19 };

        // shift down by l2sets + 128B L2 cacheline size
        amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);

        // generate swizzle
        uint64_t upperAddressBits = amap->l2addrin >> (conf->numL2LineSizeBits);
        uint32_t l2set_swizzle = 0;
        for (int i = 0; i<num_swizzle_bits; ++i){
            l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
        }

        // none pow-2 sets will require a % of the whole address to avoid bias
        uint64_t l2set = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
        amap->l2Set = l2set % conf->numL2Sets;
        calc_L2SECTOR_local(conf, amap);
    }

    void commoncalc_l2address_local_set64 (const AmapConf *conf, AddressMapV1 *amap) {
        // Galois Swizzle
        // FFT ranking, score, 26 randoms
        // 0, 7.9006, 51, 61, 33, 25, 50, 63, 37, 17, 34, 31, 62, 39, 21, 42, 15, 30, 60, 35, 29, 58, 47, 5, 10, 20, 40, 11
        const int num_swizzle_bits = 26;
        uint32_t galois[26] = {51, 61, 33, 25, 50, 63, 37, 17, 34, 31, 62, 39, 21, 42, 15, 30, 60, 35, 29, 58, 47, 5, 10, 20, 40, 11};

        uint32_t l2set_swizzle= 0;
        uint32_t l2set = 0;

        // shift down by l2sets + 128B L2 cacheline size
        amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);
        // generate swizzle
        for(int i=0;i<num_swizzle_bits;++i){
            l2set_swizzle = (uint32_t) (l2set_swizzle ^ (((amap->l2Tag>>i)&1)*galois[i]));
        }

        l2set = (uint32_t) bits(5, 0, amap->l2addrin >> conf->numL2LineSizeBits);
        amap->l2Set = l2set ^ l2set_swizzle;
        calc_L2SECTOR_local(conf, amap);
    }

    void commoncalc_l2address_local_set512 (const AmapConf *conf, AddressMapV1 *amap) {
        // gen_galois --generate-cache --num-sets 512 --num-bits-address 34 --seed 271
        // Galois Swizzle
        const int num_swizzle_bits = 34;
        uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 53, 50, 132, 344, 211, 137, 455, 474, 408, 412, 47, 26, 309, 341, 83, 170, 363, 225, 264, 375, 419, 163, 62, 423, 426};

        uint32_t l2set_swizzle= 0;
        uint32_t l2set = 0;

        // shift down by l2sets + 128B L2 cacheline size
        amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);
        // generate swizzle
        for(int i=0;i<num_swizzle_bits;++i){
            l2set_swizzle = (uint32_t) (l2set_swizzle ^ (((amap->l2Tag>>i)&1)*galois[i]));
        }

        l2set = (uint32_t) bits(conf->numL2SetsBits-1, 0, amap->l2addrin >> conf->numL2LineSizeBits);
        amap->l2Set = l2set ^ l2set_swizzle;
        calc_L2SECTOR_local(conf, amap);
    }


    uint32_t reverse_l2address_local_set48(const AmapConf *conf, AddressMapV1 *amap) {
        // Galois Swizzle
        const int num_swizzle_bits = 36;
        uint32_t galois[num_swizzle_bits] = { 1, 2, 4, 8, 16, 3, 14, 20, 11, 9, 18, 7, 31, 25, 22, 13, 23, 29, 21, 12, 5, 10, 17, 26, 24, 15, 27, 19, 14, 12, 9, 4, 24, 6, 1, 19 };

        // generate swizzle
        uint32_t l2_set_bits = (amap->l2Set + conf->numL2Sets - ((amap->l2Tag << conf->numL2SetsBits) % conf->numL2Sets)) % conf->numL2Sets;
        if (l2_set_bits >= (uint32_t)(1 << conf->numL2SetsBits)) {
            return 1;
        }
        uint64_t upperAddressBits = (amap->l2Tag << conf->numL2SetsBits) | l2_set_bits;
        uint32_t l2set_swizzle = 0;
        for (int i = 0; i<num_swizzle_bits; ++i){
            l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
        }

        amap->padr = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
        return 0;
    }

    uint32_t reverse_l2address_local_set64(const AmapConf *conf, AddressMapV1 *amap) {
        // Galois Swizzle
        const int num_swizzle_bits = 26;
        uint32_t galois[26] = {51, 61, 33, 25, 50, 63, 37, 17, 34, 31, 62, 39, 21, 42, 15, 30, 60, 35, 29, 58, 47, 5, 10, 20, 40, 11};

        // generate swizzle
        uint32_t l2_set_bits = amap->l2Set;
        if (l2_set_bits >= (uint32_t)(1 << conf->numL2SetsBits)) {
            return 1;
        }
        uint64_t upperAddressBits = (amap->l2Tag << conf->numL2SetsBits) | l2_set_bits;
        uint32_t l2set_swizzle = 0;
        for (int i = 0; i<num_swizzle_bits; ++i){
            l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
        }

        amap->padr = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
        return 0;
    }

    uint32_t reverse_l2address_local_set512(const AmapConf *conf, AddressMapV1 *amap) {
        // Galois Swizzle
        const int num_swizzle_bits = 34;
        uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 53, 50, 132, 344, 211, 137, 455, 474, 408, 412, 47, 26, 309, 341, 83, 170, 363, 225, 264, 375, 419, 163, 62, 423, 426};

        // generate swizzle
        uint32_t l2_set_bits = amap->l2Set;
        if (l2_set_bits >= (uint32_t)(1 << conf->numL2SetsBits)) {
            return 1;
        }
        uint64_t upperAddressBits = (amap->l2Tag << conf->numL2SetsBits) | l2_set_bits;
        uint32_t l2set_swizzle = 0;
        for (int i = 0; i<num_swizzle_bits; ++i){
            l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
        }

        amap->padr = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
        return 0;
    }

  uint32_t reverseL2Set(const AmapConf *conf, AddressMapV1 *amap) {
        switch (conf->numL2Sets) {
        case 48:
            return reverse_l2address_local_set48(conf, amap);
            break;
        case 64:
            return reverse_l2address_local_set64(conf, amap);
            break;
        case 512:
            return reverse_l2address_local_set512(conf, amap);
            break;
        default:
            PRINTF_ERROR(AMAP_ERROR_TAG "Invalid L2 sets: %d\n", conf->numL2Sets);
            AMAP_ASSERT(0);
            return 1;
        }
    }

    void computeAmapL2Address (const AmapConf *conf, AddressMapV1 *amap) {
        switch (conf->numL2Sets) {
        case 48:
            commoncalc_l2address_local_set48(conf, amap);
            break;
        case 64:
            commoncalc_l2address_local_set64(conf, amap);
            break;
        case 512:
            commoncalc_l2address_local_set512(conf, amap);
            break;
        default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid L2 sets: %d\n", conf->numL2Sets);
                AMAP_ASSERT(0);
        }
    }

    uint64_t reverseEccAddr(const AmapConf *conf, uint64_t ecc_padr) {
        // For g5x only, strip out slice[1] before ECC recover, then stuff it back in
        // We do this because slice[1] = FT ID, and no xbar between FT inputs from slice wire.
        // The multiply would cause the FT ID to jump to other FT.
        // HBM already has slice[1] stripped out of m_fb_adr, since it maps to subpartition.
        if (!conf->is2PAsPerFB && (conf->numXbarL2Slices == 4)) {
            uint32_t slice = 0;
            uint64_t comp_padr = 0;
            uint64_t fb_padr = 0;

            // strip out slice[1] before ECC recover, then stuff it back in
            comp_padr = ((ecc_padr >> 5) << 4) | (ecc_padr & 0xf);
            slice = ecc_padr & 0x10;

            uint64_t upper_padr = (comp_padr / conf->ltcLinesPerPage) * conf->eccLinesPerPage;
            uint64_t lower_padr = (comp_padr % conf->ltcLinesPerPage);
            uint64_t mult_padr = upper_padr + lower_padr; 

            // Put slice[1] bit back in
                fb_padr = ((mult_padr >> 4) << 5) | 
                    slice |
                    (mult_padr & 0xf);
            return fb_padr;
        } else {
            uint64_t upper_padr = (ecc_padr / conf->ltcLinesPerPage) * conf->eccLinesPerPage;
            uint64_t lower_padr = (ecc_padr % conf->ltcLinesPerPage);
            return (upper_padr + lower_padr);
        }
    }

    uint64_t computeEccAddr(const AmapConf *conf, uint64_t fb_padr) {
        // For g5x only, strip out slice[1] before ECC recover, then stuff it back in
        // We do this because slice[1] = FT ID, and no xbar between FT inputs from slice wire.
        // The multiply would cause the FT ID to jump to other FT.
        // HBM already has slice[1] stripped out of m_fb_adr, since it maps to subpartition.
        uint64_t comp_padr = 0, mult_padr, ecc_padr = 0;
        if (!conf->is2PAsPerFB && (conf->numXbarL2Slices == 4)) {
            // We must group all 2KB of column bits together, do the 16/15 multiply, then put them back.
            // Some of the row bits are actually banks bits.  Done for convenience of coding.
            uint32_t slice = 0;

            // fb_padr is a byte address
            // strip out slice[1] before ECC mulitply, then stuff it back in
            comp_padr = ((fb_padr >> 5) << 4) | (fb_padr & 0xf);
            slice = fb_padr & 0x10;

            mult_padr = (comp_padr / conf->eccLinesPerPage) * conf->ltcLinesPerPage |
                (comp_padr % conf->eccLinesPerPage);

            // Put slice[1] bit back in
                ecc_padr = ((mult_padr >> 4) << 5) | 
                    slice |
                    (mult_padr & 0xf);
        } else {
            comp_padr = fb_padr;
            mult_padr = (comp_padr / conf->eccLinesPerPage) * conf->ltcLinesPerPage |
                (comp_padr % conf->eccLinesPerPage);
            ecc_padr = mult_padr;
        }

        AMAP_ASSERT(fb_padr == reverseEccAddr(conf, ecc_padr));
        // std::cout << "=== ECC CONVERSION fb_addr: " << fb_padr << "  comp_padr: " << comp_padr << "  mult_padr: " << mult_padr << "  ecc_padr: " << ecc_padr << "\n";
        return ecc_padr;  
    }

    void computeFbPadrSubpartition (const AmapConf *conf, AddressMapV1 *amap) {
            amap->fbPadr = amap->padr;

            // calculate subp id.
            if (conf->numXbarL2Slices == 2) {
                if (!conf->is2PAsPerFB) {
                    // 2 slices connects to subp.
                    amap->subPartition = (uint32_t) bit(0, amap->partition);
                }
                else {
                    // 2 PAs per FB will make slice directly connects to subp.
                    amap->subPartition = (uint32_t) bit(0, amap->slice);
                }
            }
            else if (conf->numXbarL2Slices == 1) {
                if (!conf->is2PAsPerFB) {
                    // 2 slices connects to subp.
                    amap->subPartition = (uint32_t) bit(0, amap->partition);
                }
                else {
                    PRINTF_ERROR(AMAP_ERROR_TAG "1 slice config do not work with 2PAs\n");
                    AMAP_ASSERT(0);
                }
            }
            else if (conf->numXbarL2Slices == 4) { // gv100
                if (!conf->is2PAsPerFB) {
                    amap->subPartition = (uint32_t) bit(0, amap->partition);
                }
                else {
                    amap->subPartition = (uint32_t) bit(1, amap->slice);
                }
            }
            else {
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid num of L2 slices: %d\n", conf->numXbarL2Slices);
                AMAP_ASSERT(0);
            }

            // calculate fb_padr
            if (conf->numXbarL2Slices == 2) {
                if (!conf->is2PAsPerFB) {
                    // we need to insert the slice bit back to fb_padr because 2 slices are connected to 1 subp
#ifdef AMAP_UNIFIED_SLICE_STRIDE
                    amap->fbPadr = ((amap->fbPadr >> 1) << 2) | (bit(0, amap->slice) << 1) | bit(0, amap->fbPadr);
#else
                    amap->fbPadr = ((amap->fbPadr >> 2) << 3) | (bit(0, amap->slice) << 2) | bits(1, 0, amap->fbPadr);
#endif

                    //AMAP_INFO_TAG PRINTF(("get fbpadr=%x", amap->fbPadr));
                }
                // 2 PAs per FB will not need the slice bit. fb_padr == padr
            } 
            else if (conf->numXbarL2Slices == 4) {
                // TU104
                // Does not matter if 2 pa is enabled. We always insert lower slice bit to form fbpadr
                // Because for Tu10x, we carry the unswizzled slice bit with padr
#ifdef AMAP_UNIFIED_SLICE_STRIDE
                if (!conf->is2PAsPerFB) {
                    amap->fbPadr = ((amap->fbPadr >> 3) << 5) | (bit(1, amap->slice) << 4) | (bits(2, 1, amap->fbPadr) << 2) | (bit(0, amap->slice) << 1) | bit(0, amap->fbPadr);
                }
                else {
                    amap->fbPadr = ((amap->fbPadr >> 3) << 4) | (bits(2, 1, amap->fbPadr) << 2) | (bit(0, amap->slice) << 1) | bit(0, amap->fbPadr);
                }
#else
                if (!conf->is2PAsPerFB) {
                    amap->fbPadr = ((amap->fbPadr >> 3) << 5) | (bit(1, amap->slice) << 4) | (bit(2, amap->fbPadr) << 3) | (bit(0, amap->slice) << 2) | bits(1, 0, amap->fbPadr);
                }
                else {
                    amap->fbPadr = ((amap->fbPadr >> 3) << 4) | (bit(2, amap->fbPadr) << 3) | (bit(0, amap->slice) << 2) | bits(1, 0, amap->fbPadr);
                }
#endif
            }
            else {
                PRINTF_ERROR(AMAP_ERROR_TAG "Only 2 slices and 1K partition interleave are supported in tulit2\n");
                AMAP_ASSERT(0);
            }

        // ECC multiplies m_fb_padr * 16/15
        if (conf->isECCOn) {
            amap->fbPadr = computeEccAddr(conf, amap->fbPadr);
        }
    }

    uint32_t commoncalc_fb_padr_pseudo_channel (uint64_t fb_padr, uint32_t sector) {
        uint32_t pseudo_channel;

        // m_fb_padr is 128B aligned
        pseudo_channel = (uint32_t)(bit(2, fb_padr) ^ bit(1, fb_padr) ^ bit(0, fb_padr) ^ bit(1, sector) ^ bit(0, sector));
        // tulit2 is adding 1KB swizzle to fix Z64 tests.
        return pseudo_channel;
    }

    void computeRBC8b (const AmapConf *conf, AddressMapV1 *amap) {
        uint32_t aligned_sector =  (amap->l2SectorMask & 0xF) | ((amap->l2SectorMask>>4) & 0xF);
        uint32_t num_col_bits = conf->dramColBits;
        uint64_t rb=0;
        uint64_t tmp = 0;
        uint32_t swizzle_manicured = 0;

        // Swizzle
        // swizzles are tailored to number bank groups.
        const int num_swizzle_bits = NUM_GALOIS_BANK_SWIZZLE_BITS;
        // gen_galois 0 1 0 36 3 2 1
        uint32_t galois[32] = { 3, 6, 2, 5, 3, 7, 5, 6, 2, 7, 4, 6, 3, 4, 6, 3, 7, 5, 3, 4, 6, 3, 4, 6, 5, 2, 4, 7, 2, 4, 7, 5 };
        uint32_t galois_4slice[38] = { 1, 2, 1, 2, 3, 2, 3, 1, 3, 2, 1, 2, 1, 3, 1, 2, 3, 2, 3, 1, 2, 3, 1, 2, 3, 1, 3, 1, 2, 3, 1, 2, 1, 3, 2, 1, 2, 3 };

        // generate swizzle
        uint64_t upper_address = 0;
        //cout << "fwd upper_address=  0x" << std::hex << upper_address << endl;
        uint32_t swizzle= 0;

        int i = 0;

        aligned_sector = log2i(aligned_sector);

        if (num_col_bits == 8) {
            amap->column = (uint32_t) ((bits(2, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector)<<3) |  bits(4, 2, amap->l2Offset));
            rb = bits(PA_MSB, 3, amap->fbPadr);
        }
        else /*if (num_col_bits == 9)*/ {
            amap->column = (uint32_t) ((bits(3, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector)<<3) |  bits(4, 2, amap->l2Offset));
            rb = bits(PA_MSB, 4, amap->fbPadr);
        }
        /*else {
            amap->column = (uint32_t) ((bits(4, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector)<<3) |  bits(4, 2, amap->l2Offset));
            rb = bits(PA_MSB, 5, amap->fbPadr);
        }*/

        tmp = rb % (conf->numDramBanks << conf->numDRAMExtBanksBits);
        // m_extbank will become the HBM rank bit.  Will probably end up keeping it just above bank bits.
        amap->extBank = (uint32_t) bit(3, tmp);

        // Want to step through bank groups.
        // 4 bank groups: BG[1:0] = bank[2:1]
        // 2 bank groups: BG[0] = bank[2]
        amap->bank = (uint32_t) ((bit(0, tmp) << 2) | // LSBs in top bits for BG
            (bit(1, tmp) << 1) | 
            (bit(2, tmp) << 0));
        amap->row = rb / (conf->numDramBanks << conf->numDRAMExtBanksBits); // includes "column-as-row" bits

        if (conf->is2PAsPerFB || conf->numXbarL2Slices == 2) {
            // generate swizzle
            upper_address = amap->row >> 3;
            swizzle = 0;

            for (int i = 0; i < num_swizzle_bits; ++i) {
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
            }

            switch (conf->numPartitions) {
            case 1:
                // part1  -- good to 512
                swizzle_manicured = (uint32_t)(((bit(0, amap->row) ^ bit(2, amap->row)) << 2) |  // can be bit<1>(row)
                    ((bit(1, amap->row)) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 2:
                // part2 -- good to 512 row[1] = 128
                swizzle_manicured = (uint32_t)(((bit(0, amap->row)) << 2) |
                    ((bit(2, tmp)) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 3:
                // part3 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(0, amap->row)) << 2) |
                    ((bit(1, amap->row)) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 4:
                // part4  -- good to 512
                swizzle_manicured = (uint32_t)(((bit(2, tmp) ^ bit(0, amap->row) ^ bit(1, amap->row)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 5:
                // part5 -- can't be made too good
                swizzle_manicured = (uint32_t)(((bit(1, tmp) ^ bit(0, amap->row)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 6:
                // part6 -- good to 512
                swizzle_manicured = (uint32_t)(((0) << 2) |
                    ((bit(0, amap->row)) << 1) |
                    ((0) << 0));
                break;
            case 7:
                // part7 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(0, amap->row)) << 2) |
                    ((bit(1, amap->row)) << 1) |
                    ((0) << 0));
                break;
            case 8:
                // part8 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(1, tmp)) << 2) |
                    ((0) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 9:
                // part9 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(1, tmp) ^ bit(0, amap->row)) << 2) |
                    ((bit(1, amap->row)) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 10:
                // part10 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(2, tmp) ^ bit(0, amap->row)) << 2) |
                    ((bit(0, amap->row)) << 1) |
                    ((0) << 0));
                break;
            case 11:
                // part11 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(0, amap->row)) << 2) |
                    ((bit(1, amap->row)) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 12:
            case 13:
            case 14:
            case 15:
                // part12 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(1, tmp) ^ bit(0, amap->row) ^ bit(2, amap->row)) << 2) |
                    ((bit(2, tmp) ^ bit(2, amap->row)) << 1) |
                    ((0) << 0));
                break;
            case 16:
                // part12 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(1, tmp) ^ bit(0, amap->row) ^ bit(2, amap->row)) << 2) |
                    ((bit(2, tmp) ^ bit(2, amap->row)) << 1) |
                    ((0) << 0));
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
            }
            // Must ^ only against banks to preserve bank group relationships in mapping.
            amap->bank = amap->bank ^ swizzle ^ swizzle_manicured;
        }
        else {
            // generate swizzle
            upper_address = (amap->row << 2) | bits(1, 0, amap->bank);
            //cout << "fwd upper_address=  0x" << std::hex << upper_address << endl;

            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = (uint32_t)(swizzle ^ (((upper_address >> i) & 1)*galois_4slice[i]));
            }

            // Must ^ only against banks to preserve bank group relationships in mapping
            amap->bank = (uint32_t)(bit(2, amap->bank) << 2) | swizzle;
        }
        //cout << "fwd bank (after swizzle)=  0x" << std::hex << amap->bank << endl;
        // extract column as row bits
        // amap->col[c-1:8] = amap->row[c-9:0], where c > 8
        if (num_col_bits == 8){
            amap->column = (uint32_t) (((amap->row << 8) | amap->column) & ((1 << num_col_bits) - 1));
            amap->row = amap->row >> (num_col_bits - 8);
        }
        else /*if (num_col_bits == 9)*/{
            amap->column = (uint32_t) (((amap->row << 9) | amap->column) & ((1 << num_col_bits) - 1));
            amap->row = amap->row >> (num_col_bits - 9);
        }
        //else{
        //    amap->column = (uint32_t) (((amap->row << 10) | amap->column) & ((1 << num_col_bits) - 1));
        //    amap->row = amap->row >> (num_col_bits - 10);
        //}
        //cout << "fwd row=0x" << std::hex << amap->row << " col=0x" << amap->col << " bank=0x" << amap->bank<< endl;

        // Friend tracker needs 2K column bits, but DRAM wants 1K + pseudo channel.
        // Need to generate a 5 bit column address for DRAM.
        // sector[0] is m_col[3]
        if (conf->numDRAMPseudoChannels == 2) {
            // col[3] is PC bit, strip out
            amap->pseudoChannel = commoncalc_fb_padr_pseudo_channel(amap->fbPadr, aligned_sector);
            amap->column = (uint32_t) (((amap->column >> 4) << 3) | bits(2, 0, amap->column));
            //AMAP_INFO_TAG PRINTF(("RBC8b get PC: %d\n", amap->pseudoChannel));
        }
    }

    void computeRBC16b (const AmapConf *conf, AddressMapV1 *amap) {
        uint32_t aligned_sector =  (amap->l2SectorMask & 0xF) | ((amap->l2SectorMask>>4) & 0xF);

        uint32_t num_col_bits = conf->dramColBits;
        uint64_t rb=0;
        uint64_t tmp = 0;
        uint32_t swizzle_manicured = 0;
        // Swizzle
        // Galois Swizzle
        const int num_swizzle_bits = NUM_GALOIS_BANK_SWIZZLE_BITS;
        uint32_t galois_4slice[37] = { 1, 2, 4, 3, 6, 7, 5, 1, 2, 4, 3, 6, 7, 5, 1, 7, 5, 6, 2, 3, 4, 1, 3, 4, 2, 7, 6, 5, 7, 3, 2, 4, 1, 6, 5, 7, 3 };
        uint32_t galois[32] = { 13, 6, 12, 14, 3, 6, 12, 8, 15, 14, 10, 13, 2, 4, 8, 13, 10, 12, 8, 7, 14, 5, 6, 2, 8, 3, 14, 1, 7, 4, 15, 14 };

        // what bit to start galois swizzle
        // Swizzle manicured using m_row[3:0]
        uint64_t upper_address = 0;
        uint32_t swizzle= 0;
        int i = 0;

        aligned_sector = log2i(aligned_sector);
        if (num_col_bits == 8) {
            amap->column = (uint32_t) ((bits(2, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector)<<3) |  bits(4, 2, amap->l2Offset));
            rb = bits(PA_MSB, 3, amap->fbPadr);
        }
        else /*if (num_col_bits == 9)*/ {
            amap->column = (uint32_t) ((bits(3, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector)<<3) |  bits(4, 2, amap->l2Offset));
            rb = bits(PA_MSB, 4, amap->fbPadr);
        }
        //else {
        //    amap->column = (uint32_t) ((bits(4, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector)<<3) |  bits(4, 2, amap->l2Offset));
        //    rb = bits(PA_MSB, 5, amap->fbPadr);
        //}

        tmp = rb % (conf->numDramBanks << conf->numDRAMExtBanksBits);
        amap->extBank = (uint32_t) bit(4, tmp);
        amap->row = rb / (conf->numDramBanks << conf->numDRAMExtBanksBits); // includes "column-as-row" bits

        if (conf->is2PAsPerFB || conf->numXbarL2Slices == 2) {
            // Want to step through bank groups.
            // 4 bank groups: BG[1:0] = bank[2:1]
            // 2 bank groups: BG[0] = bank[2]
            amap->bank = (uint32_t)((bit(1, tmp) << 3) | // LSBs in top bits for BG
                (bit(0, tmp) << 2) |
                (bit(3, tmp) << 1) |
                (bit(2, tmp) << 0));

            upper_address = amap->row >> 1;
            //cout << "fwd upper_address=  0x" << std::hex << upper_address << endl;
            // generate swizzle

            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = (uint32_t)(swizzle ^ (((upper_address >> i) & 1)*galois[i]));
            }

            switch (conf->numPartitions) {
            case 1:
                // part1  -- good to 512
                swizzle_manicured = (uint32_t)(((bit(3, tmp)) << 3) |
                    ((bit(0, amap->row) ^ bit(1, amap->row)) << 2) |
                    ((0) << 1) |
                    ((0/* bit<0>(amap->row) */) << 0));
                break;
            case 2:
                // part2 -- good to 512, OK for 4
                swizzle_manicured = (uint32_t)(((bit(2, tmp) ^ bit(1, amap->row)) << 3) |
                    ((bit(3, tmp)) << 2) |
                    ((0) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 3:
                // part3 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(3, tmp) ^ bit(1, amap->row)) << 3) |
                    ((bit(0, amap->row)) << 2) |
                    ((bit(3, amap->row)) << 1) |
                    ((0) << 0));
                break;
            case 4:
				// TU116 4 LTC 2 slice
                swizzle_manicured = (uint32_t)((bit(2, tmp) << 2));
                break;
            case 5:
                // part5 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(3, tmp)) << 3) |
                    ((bit(3, tmp)) << 2) |
                    ((bit(1, amap->row)) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 6:
				// TU116 6 LTC 2 slice
				swizzle_manicured = (uint32_t)(((bit(2, tmp) ^ bit(1, amap->row)) << 3) |
					((bit(3, tmp) ^ bit(1, amap->row)) << 2));
                break;
            case 7:
                // part7 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(0, amap->row) ^ bit(2, amap->row)) << 3) |
                    ((bit(3, tmp) ^ bit(1, amap->row)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 8:
                // part8 -- good to 512
                swizzle_manicured = (uint32_t)((bit(0, amap->row)) << 3);
                break;
            case 9:
                // part9 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(0, amap->row)) << 3) |
                    ((bit(3, tmp)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 10:
                // part10 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(3, tmp) ^ bit(1, amap->row)) << 3) |
                    ((bit(0, amap->row) ^ bit(1, amap->row)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 11:
                // part11 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(0, amap->row) ^ bit(1, amap->row)) << 3) |
                    ((bit(3, tmp)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 12:
            case 13:
            case 14:
            case 15:
                // part12 -- good to 512
                swizzle_manicured = (uint32_t)(((0) << 3) |
                    ((bit(2, tmp)) << 2) |
                    ((bit(0, amap->row)) << 1) |
                    ((0) << 0));
                break;
            case 16:
                // part16 -- good to 512
                swizzle_manicured = (uint32_t)(((0) << 3) |
                    ((bit(2, tmp)) << 2) |
                    ((bit(0, amap->row)) << 1) |
                    ((0) << 0));
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
            }

            amap->bank = amap->bank ^ swizzle ^ swizzle_manicured;
        }
        else {
            // Want to step through bank groups.
            // 4 bank groups: BG[1:0] = bank[2:1]
            // 2 bank groups: BG[0] = bank[2]
            amap->bank = (uint32_t)((bit(0, tmp) << 3) | // LSBs in top bits for BG
                (bit(1, tmp) << 2) |
                (bit(3, tmp) << 1) |
                (bit(2, tmp) << 0));

			switch (conf->numPartitions) {
			case 1:
			case 2:
			case 3:
			case 4:
			case 9:
			case 13:
			case 14:
			case 15:
			case 16:
				swizzle_manicured = 0;
				break;
			case 5:
				swizzle_manicured = (uint32_t)(bit(0, amap->row) << 2);
				break;
			case 6:
				swizzle_manicured = (uint32_t)((bit(3, tmp) ^ bit(0, amap->row)) << 2);
				break;
			case 7:
				swizzle_manicured = (uint32_t)((bit(0, amap->row)) << 2);
				break;
			case 8:
				swizzle_manicured = (uint32_t)((bit(2, tmp) ^ bit(0, amap->row)) << 2);
				break;
			case 10:
                swizzle_manicured = (uint32_t)((bit(2, tmp) ^ bit(0, amap->row)) << 2);
				break;
			case 11:
                swizzle_manicured = (uint32_t)((bit(0, amap->row)) << 2);
				break;
			case 12:
                swizzle_manicured = (uint32_t)((bit(2, tmp) ^ bit(0, amap->row)) << 2);

				break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
				AMAP_ASSERT(0);
			}

            // Swizzle
            // Galois Swizzle
            // what bit to start galois swizzle
            // Swizzle manicured using m_row[3:0]
            // Leave out bank[3] because it's slice[1] and already swizzled.
            upper_address = (amap->row << 3) | bits(2, 0, amap->bank);
            //cout << "fwd upper_address=  0x" << std::hex << upper_address << endl;
            // generate swizzle

            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = (uint32_t)(swizzle ^ (((upper_address >> i) & 1)*galois_4slice[i]));
            }

            // Must ^ only against banks to preserve bank group relationships in mapping
            amap->bank = (uint32_t)((bit(3, amap->bank) << 3) | swizzle) ^ swizzle_manicured;
        }
        //cout << "fwd bank (after swizzle)=  0x" << std::hex << amap->bank << endl;
        // extract column as row bits
        // cout << "Partition: " << fwd_fb.partition() << " :: " << partition << endl;
        // cout << "Slice: " << fwd_fb.slice() << " :: " << slice << endl;
        // cout << "Padr: " << fwd_fb.padr() << " :: " << padr << endl;
        // cout << "PA: " << rev_map.pa() << " :: " << pa << endl;

        // cout << "Partition: " << fwd_fb.partition() << " :: " << partition << endl;
        // cout << "Slice: " << fwd_fb.slice() << " :: " << slice << endl;
        // cout << "Padr: " << fwd_fb.padr() << " :: " << padr << endl;
        // cout << "PA: " << rev_map.pa() << " :: " << pa << endl;

        // cout << "Partition: " << fwd_fb.partition() << " :: " << partition << endl;
        // cout << "Slice: " << fwd_fb.slice() << " :: " << slice << endl;
        // cout << "Padr: " << fwd_fb.padr() << " :: " << padr << endl;
        // cout << "PA: " << rev_map.pa() << " :: " << pa << endl;

        // cout << "Partition: " << fwd_fb.partition() << " :: " << partition << endl;
        // cout << "Slice: " << fwd_fb.slice() << " :: " << slice << endl;
        // cout << "Padr: " << fwd_fb.padr() << " :: " << padr << endl;
        // cout << "PA: " << rev_map.pa() << " :: " << pa << endl;

        // cout << "Partition: " << fwd_fb.partition() << " :: " << partition << endl;
        // cout << "Slice: " << fwd_fb.slice() << " :: " << slice << endl;
        // cout << "Padr: " << fwd_fb.padr() << " :: " << padr << endl;
        // cout << "PA: " << rev_map.pa() << " :: " << pa << endl;

        // amap->col[c-1:9] = amap->row[c-10:0], where c > 9
        // cout << "Partition: " << fwd_fb.partition() << " :: " << partition << endl;
        // cout << "Slice: " << fwd_fb.slice() << " :: " << slice << endl;
        // cout << "Padr: " << fwd_fb.padr() << " :: " << padr << endl;
        // cout << "PA: " << rev_map.pa() << " :: " << pa << endl;

        if (num_col_bits == 8){
            amap->column = (uint32_t) (((amap->row << 8) | amap->column) & ((1 << num_col_bits) - 1));
            amap->row = amap->row >> (num_col_bits - 8);
        }
        else /*if (num_col_bits == 9)*/{
            amap->column = (uint32_t) (((amap->row << 9) | amap->column) & ((1 << num_col_bits) - 1));
            amap->row = amap->row >> (num_col_bits - 9);
        }
        //else{
        //    amap->column = (uint32_t) (((amap->row << 10) | amap->column) & ((1 << num_col_bits) - 1));
        //    amap->row = amap->row >> (num_col_bits - 10);
        //}
        // cout << "Partition: " << fwd_fb.partition() << " :: " << partition << endl;
        // cout << "Slice: " << fwd_fb.slice() << " :: " << slice << endl;
        // cout << "Padr: " << fwd_fb.padr() << " :: " << padr << endl;
        // cout << "PA: " << rev_map.pa() << " :: " << pa << endl;

        //cout << "fwd row=0x" << std::hex << amap->row << " col=0x" << amap->col << " bank=0x" << amap->bank<< endl;

        // Friend tracker needs 2K column bits, but DRAM wants 1K + pseudo channel.
        // Need to generate a 5 bit column address for DRAM.
        // sector[0] is m_col[3]
        if (conf->numDRAMPseudoChannels == 2) {
            // col[3] is PC bit, strip out
            amap->pseudoChannel = commoncalc_fb_padr_pseudo_channel(amap->fbPadr, aligned_sector);
            amap->column = (uint32_t) (((amap->column >> 4) << 3) | bits(2, 0, amap->column));
            //AMAP_INFO_TAG PRINTF(("RBC16b get PC: %d\n", amap->pseudoChannel));
        }
    }

    void computeRBC (const AmapConf *conf, AddressMapV1 *amap) {
        switch (conf->numDramBanks) {
            case 8:
                computeRBC8b(conf, amap);
                break;
            case 16:
                computeRBC16b(conf, amap);
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of banks: %d\n", conf->numDramBanks);
                AMAP_ASSERT(0);
        }
    }

    void computeRBSC (const AmapConf *conf, AddressMapV1 *amap) {
        computeFbPadrSubpartition(conf, amap);
        computeRBC(conf, amap);
    }

    void reverseRBC2XBar (const AmapConf *conf, AddressMapV1 *amap); // the real code is at below

    void computeRBSC2Ramif (const AmapConf *conf, AddressMapV1 *amap) {
        // Tegra has this lame requirement that physical_address = RAMIF
        //      cout << "RAMIF mapping " << endl;
        // make ramif linear even with 2 PCs
        // AMAP_INFO_TAG PRINTF(("computeRBSC to RAMIF subp=%d", amap->subPartition));
        uint64_t col_temp = 0;
        uint64_t rval = 0;
        if (conf->numDRAMPseudoChannels > 1) {
            // KF: get the PC swizzled back to bit<3> of col so we will get linear address patern within 128B block.
            reverseRBC2XBar(conf, amap); // needs to get FbPadr
            col_temp = commoncalc_fb_padr_pseudo_channel(amap->fbPadr, (uint32_t)((bit(3, amap->column) << 1) | amap->pseudoChannel));
            col_temp = (((amap->column >> 3 << 1) | col_temp) << 3) | bits(2, 0, amap->column);
            //col_temp = (((amap->column >> 3 << 1) | bit(0, amap->l2Sector)) << 3) | bits(2, 0, amap->column);
        }
        else {
            col_temp = amap->column;
        }
        //AMAP_INFO_TAG PRINTF(("col_temp=%x\n", col_temp));

        if (conf->isECCOn && conf->eccPageSize > 1024) {
            rval = ((uint64_t)amap->row << (10 + conf->dramBankBits + conf->dramColBitsAbove8 + (conf->numDRAMExtBanksBits ? 1 : 0)))
                | ((uint64_t)(conf->numDRAMExtBanksBits ? amap->extBank : 0) << (10 + conf->dramColBitsAbove8 + conf->dramBankBits))
                | ((uint64_t)amap->bank << (10 + conf->dramColBitsAbove8))
                //| ((uint64_t)(conf->pseudoChannelBits > 0 ? amap->pseudoChannel : 0) << (10 + conf->dramColBitsAbove8 - conf->pseudoChannelBits)) 
                | (((uint64_t)col_temp >> 8) << 10)
                | ((uint64_t)bits(7, 0, col_temp) << 2);
        } else {
            rval = ((uint64_t)amap->row           << (10 + conf->dramColBitsAbove8 + conf->dramBankBits + (conf->numDRAMExtBanksBits?1:0))) |
                   (((uint64_t)col_temp >> 8)     << (10 + conf->dramBankBits + (conf->numDRAMExtBanksBits?1:0))) |
                   ((uint64_t)(conf->numDRAMExtBanksBits?amap->extBank:0)     << (10 + conf->dramBankBits)) |
                   ((uint64_t)amap->bank          <<  10) |
                   ((uint64_t)bits(7,0, col_temp) << 2);
        }
        rval |= ((uint64_t)amap->partition << RAMIF_ADDR_PART_BITS);
        if (conf->is2PAsPerFB) {
            rval |= ((uint64_t)amap->subPartition << (RAMIF_ADDR_PART_BITS - 1));
        }
        amap->ramif = rval;
    }

    void computeRamif (const AmapConf *conf, AddressMapV1 *amap) {
        switch (amap->aperture) {
            case APERTURE_PEER:
            case APERTURE_SYSTEM:
                amap->ramif = amap->pa;
                break;
            case APERTURE_LOCAL:
                computeRBSC2Ramif(conf, amap);
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid aperture: %d\n", amap->aperture);
                AMAP_ASSERT(0);
        }
    }

    /*=====================================Reverse Mapping==========================================*/

    void reverseRamif2RBSC (const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t ramif = amap->ramif;
//#if (!defined(AMAP_TESTBENCH) && defined(NV_CHIP_SUPPORTS_MIXED_DENSITY_MODE))
//        if (conf->is2PAsPerFB) {
//            if(conf->numXbarL2Slices == 2) {
//                amap->partition = ramif >> (RAMIF_ADDR_PART_BITS + 1);
//                amap->slice = ramif >> RAMIF_ADDR_PART_BITS & 0x1;
//            } else { // 4 slice GV100
//                amap->partition = ramif >> RAMIF_ADDR_PART_BITS;
//            }
//        } else {
//            amap->partition = ramif >> RAMIF_ADDR_PART_BITS;
//        }
//#else
        amap->partition = ramif >> RAMIF_ADDR_PART_BITS;

        uint64_t tmp_ramif = (ramif - ((uint64_t)amap->partition << RAMIF_ADDR_PART_BITS));

        if (conf->is2PAsPerFB) {
            amap->subPartition = (ramif >> (RAMIF_ADDR_PART_BITS - 1)) & 1;
            tmp_ramif = tmp_ramif - ((uint64_t)amap->subPartition << (RAMIF_ADDR_PART_BITS - 1));
        }
        else {
            amap->subPartition = amap->partition & 1;
        }

        tmp_ramif = tmp_ramif >> 2; // >> 2 for word addressing 

//#endif

//#if (!defined(AMAP_TESTBENCH) && defined(NV_CHIP_SUPPORTS_MIXED_DENSITY_MODE))
//        if(conf->is2PAsPerFB) {
//            if (conf->numXbarL2Slices == 2) {
//                tmp_ramif = (ramif - ((((uint64_t)amap->partition << 1) | (uint64_t)amap->slice) << RAMIF_ADDR_PART_BITS)) >> 2;
//            } else {
//                tmp_ramif = (ramif - ((uint64_t)amap->partition << RAMIF_ADDR_PART_BITS)) >> 2; // >> 2 for word addressing
//            }
//        } else {
//            tmp_ramif = (ramif - ((uint64_t)amap->partition << RAMIF_ADDR_PART_BITS)) >> 2; // >> 2 for word addressing
//        }
//#else
//        tmp_ramif = (ramif - ( (uint64_t)amap->partition << RAMIF_ADDR_PART_BITS)) >> 2;
//#endif

        //AMAP_INFO_TAG PRINTF(("get tmp_ramif=0x%x\n", tmp_ramif));

        // ECC 2KB page
        if (conf->isECCOn && conf->eccPageSize > 1024) {
            // extract column
            amap->column = (uint32_t)(tmp_ramif & 255);
            tmp_ramif = tmp_ramif >> 8;

            // extract column upper bits
            amap->column = (uint32_t)(((tmp_ramif & ((1<<conf->dramColBitsAbove8) - 1)) << 8) | amap->column);
            tmp_ramif = (tmp_ramif >> conf->dramColBitsAbove8);

            // extract bank
            amap->bank = (uint32_t)(tmp_ramif & ((1<<conf->dramBankBits) - 1));
            tmp_ramif = tmp_ramif >> conf->dramBankBits; // >> m_fba_drambankbits for 4/8/16 dram banks

            // extract external bank
            if(conf->numDRAMExtBanksBits){
                amap->extBank = ((uint32_t)tmp_ramif & 1);
                tmp_ramif = (tmp_ramif>>1);
            } else{
                amap->extBank = 0;
            }

            // rest is row
            amap->row = (uint32_t)(tmp_ramif);
            //AMAP_INFO_TAG PRINTF(("ecc on row=0x%x, bank=0x%x,column=0x%x, extB=0x%x, part=0x%x, subpart=0x%x, pc=0x%x\n", amap->row, amap->bank, amap->column, amap->extBank, amap->partition, amap->subPartition, amap->pseudoChannel));
        }
        else {
            // Regular RAMIF
            // extract column
            amap->column = (uint32_t)(tmp_ramif & 255);
            tmp_ramif = tmp_ramif >> 8;

            // extract subpartition
            //amap->subPartition = (uint32_t)(tmp_ramif & 1);
            //tmp_ramif = tmp_ramif>>1; // >> 1 for 2 subpartition

            // extract bank
            amap->bank = (uint32_t)(tmp_ramif & ((1 << conf->dramBankBits) - 1));
            tmp_ramif = tmp_ramif >> conf->dramBankBits; // >> m_fba_drambankbits for 4/8/16 dram banks

            // extract external bank
            if (conf->numDRAMExtBanksBits){
                amap->extBank = ((uint32_t)tmp_ramif & 1);
                tmp_ramif = (tmp_ramif >> 1);
            }
            else{
                amap->extBank = 0;
            }

            // extract column upper bits
            amap->column = (uint32_t)(((tmp_ramif & ((1 << conf->dramColBitsAbove8) - 1)) << 8) | amap->column);
            tmp_ramif = (tmp_ramif >> (conf->dramColBitsAbove8));

            // rest is row
            amap->row = (uint32_t)(tmp_ramif);
        }

        if (conf->numDRAMPseudoChannels == 2) {
            amap->pseudoChannel = ~0;
        }
        //AMAP_INFO_TAG PRINTF(("column: 0x%x, row: 0x%x, bank: 0x%x, par: 0x%x, subp: 0x%, psdo: 0x%x, extB: 0x%x\n",
        //            amap->column, amap->row, amap->bank, amap->partition, amap->subPartition, amap->pseudoChannel, amap->extBank));
    }

    void reversefbpadr2padr(const AmapConf *conf, AddressMapV1 *amap) {
        // Tu10x we carry the unswizzled upper slice bit in padr even 2 pa is not defined.
        if (!conf->is2PAsPerFB) {
            if (conf->numXbarL2Slices == 4) {
#ifdef AMAP_UNIFIED_SLICE_STRIDE
                amap->padr = ((amap->fbPadr >> 5) << 3) | (bits(3, 2, amap->fbPadr) << 1) | (amap->fbPadr & 0x1);
                amap->slice = (uint32_t)(bit(1, amap->fbPadr) | (bit(4, amap->fbPadr) << 1));
#else
                amap->padr = ((amap->fbPadr >> 5) << 3) | (bit(3, amap->fbPadr) << 2) | (amap->fbPadr & 0x3);
                amap->slice = (uint32_t)(bit(2, amap->fbPadr) | (bit(4, amap->fbPadr) << 1));
#endif
            }
            else {
#ifdef AMAP_UNIFIED_SLICE_STRIDE
                amap->padr = ((amap->fbPadr >> 2) << 1) | (amap->fbPadr & 0x1);
                amap->slice = (uint32_t)bit(1, amap->fbPadr);
#else
                amap->padr = ((amap->fbPadr >> 3) << 2) | (amap->fbPadr & 0x3);
                amap->slice = (uint32_t)bit(2, amap->fbPadr);
#endif
            }
        }
        else {
            if (conf->numXbarL2Slices == 4) {
#ifdef AMAP_UNIFIED_SLICE_STRIDE
                amap->padr = ((amap->fbPadr >> 2) << 1) | (amap->fbPadr & 0x1);
                amap->slice = (amap->subPartition << 1) | ((uint32_t)bit(1, amap->fbPadr));
#else
                amap->padr = ((amap->fbPadr >> 3) << 2) | (amap->fbPadr & 0x3);
                amap->slice = (amap->subPartition << 1) | ((uint32_t)bit(2, amap->fbPadr));
#endif
            }
            else {
                amap->padr = amap->fbPadr;
                amap->slice = amap->subPartition;
            }
        }
    }

    void reverseRBC2Xbar8b (const AmapConf *conf, AddressMapV1 *amap) {
        uint32_t tmp_col = amap->column;
        uint32_t num_col_bits = conf->dramColBits;
        uint64_t row = 0;
        const int num_swizzle_bits = NUM_GALOIS_BANK_SWIZZLE_BITS;
        uint32_t galois_4slice[38] = { 1, 2, 1, 2, 3, 2, 3, 1, 3, 2, 1, 2, 1, 3, 1, 2, 3, 2, 3, 1, 2, 3, 1, 2, 3, 1, 3, 1, 2, 3, 1, 2, 1, 3, 2, 1, 2, 3 };
        uint32_t galois[32] = { 3, 6, 2, 5, 3, 7, 5, 6, 2, 7, 4, 6, 3, 4, 6, 3, 7, 5, 3, 4, 6, 3, 4, 6, 5, 2, 4, 7, 2, 4, 7, 5 };

        //AMAP_INFO_TAG PRINTF(("+++ input tmp column: 0x%x\n", tmp_col));

        uint64_t upper_address = 0;
        //cout << "rev upper_address=  0x" << std::hex << upper_address << endl;
        // generate swizzle
        uint32_t swizzle= 0;
        int i = 0;
        uint32_t bank = 0;
        uint32_t row_swizzle = 0;
        uint32_t bnk_swizzle = 0;
        uint64_t tmp = 0;
        uint32_t bank_prime = 0;
        uint64_t rb = 0;
        bool fromRamif = false;

        // KF: ramif is made linear within 256B block, it will not contain the PC bit and the column bit is in 2KB format
        // If we are at this call path from ramif reverse mapping, the PC field shoud be ~0
        // Else, we are reverse mapping from RBC which will have 1KB format column and PC set
        if (conf->numDRAMPseudoChannels == 2 && amap->pseudoChannel != (uint32_t)~0) {
            // Put zero back in column[3].
            // Will unswizzle pseudo channel into this bit below when we have enough of fb_padr
            tmp_col = (uint32_t) (((amap->column >> 3) << 4) | 
                (0 << 3) |
                bits(2, 0, amap->column));
        }
        // inputs: row, bank, extbank, col
        // want to recover fb_padr
        // Assuming at least 9 column bits, 2KB pages
        // Put upper column bits back into row
        //cout << "rev row=0x" << std::hex << this->row << " col=0x" << this->col << " bank=0x" << this->bank<< endl;

        if (num_col_bits == 8) {
            row = amap->row << (num_col_bits - 8) | (tmp_col >> 8) ;
        }
        else /*if (num_col_bits == 9)*/ {
            row = amap->row << (num_col_bits - 9) | (tmp_col >> 9) ;
        }
        //else {
        //    row = amap->row << (num_col_bits - 10) | (tmp_col >> 10) ;
        //}

        if (conf->is2PAsPerFB || conf->numXbarL2Slices == 2) {

            // Galois Swizzle - make sure this is the same as forward swizzling

            upper_address = row >> 3;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = (uint32_t)(swizzle ^ (((upper_address >> i) & 1)*galois[i]));
            }
            //cout << "rev swizzle=  0x" << std::hex << swizzle << endl;

            // reverse swizzle the bank
            bank = amap->bank ^ swizzle;
            //bank = bank ^ ( (bit<1>(bank) ^ bit<0>(bank)) << 2);
            //cout << "rev bank=  0x" << std::hex << bank << endl;
            // undo bank grouping arranging

            // It's a hack using common module for all partitions, after all this templating, but there is no clean
            // way to separate out intermediate terms that comprise the swizzle without a lot of replication.

            // forward mapping tmp->bank is this:
            /*
               this->bank = (bit<0>(tmp) << 2) | // LSBs in top bits for BG
               (bit<1>(tmp) << 1) |
               (bit<2>(tmp) << 0);

               I'll use this to convert tmp->bank in the manicured swizzle,
               apply that to bank, then reverse transform that bank->tmp.
               */

            switch (conf->numPartitions) {
            case 1:
                // part1  -- good to 512
                row_swizzle = (uint32_t)(((bit(0, row) ^ bit(2, row)) << 2) |  // can be bit<1>(row)
                    ((bit(1, row)) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 2:
                // part2 -- good to 512 row[1] = 128
                row_swizzle = (uint32_t)(((bit(0, row)) << 2) |
                    ((0) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 3:
                // part3 -- good to 512
                row_swizzle = (uint32_t)(((bit(0, row)) << 2) |
                    ((bit(1, row)) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 4:
                // part4  -- good to 512
                row_swizzle = (uint32_t)(((bit(0, row) ^ bit(1, row)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 5:
                // part5 -- can't be made too good
                row_swizzle = (uint32_t)(((bit(0, row)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 6:
                // part6 -- good to 512
                row_swizzle = (uint32_t)(((0) << 2) |
                    ((bit(0, row)) << 1) |
                    ((0) << 0));
                break;
            case 7:
                // part7 -- good to 512
                row_swizzle = (uint32_t)(((bit(0, row)) << 2) |
                    ((bit(1, row)) << 1) |
                    ((0) << 0));
                break;
            case 8:
                // part8 -- good to 512
                row_swizzle = (uint32_t)(((0) << 2) |
                    ((0) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 9:
                // part9 -- good to 512
                row_swizzle = (uint32_t)(((bit(0, row)) << 2) |
                    ((bit(1, row)) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 10:
                // part10 -- good to 512
                row_swizzle = (uint32_t)(((bit(0, row)) << 2) |
                    ((bit(0, row)) << 1) |
                    ((0) << 0));
                break;
            case 11:
                // part11 -- good to 512
                row_swizzle = (uint32_t)(((bit(0, row)) << 2) |
                    ((bit(1, row)) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 12:
            case 13:
            case 14:
            case 15:
                // part12 -- good to 512
                row_swizzle = (uint32_t)(((bit(0, row) ^ bit(2, row)) << 2) |
                    ((bit(2, row)) << 1) |
                    ((0) << 0));
                break;
            case 16:
                // part12 -- good to 512
                row_swizzle = (uint32_t)(((bit(0, row) ^ bit(2, row)) << 2) |
                    ((bit(2, row)) << 1) |
                    ((0) << 0));
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
            }

            bank_prime = (uint32_t)(((bit(2, bank) ^ bit(2, row_swizzle)) << 2) |
                ((bit(1, bank) ^ bit(1, row_swizzle)) << 1) |
                ((bit(0, bank) ^ bit(0, row_swizzle)) << 0));


            switch (conf->numPartitions) {
            case 1:
                // part1  -- good to 512
                bnk_swizzle = 0;
                break;
            case 2:
                // part2 -- good to 512 row[1] = 128
                bnk_swizzle = (uint32_t)((bit(0, bank_prime)) << 1);
                break;
            case 3:
                // part3 -- good to 512
                bnk_swizzle = 0;
                break;
                // Doing all even cases as 4 partition bank mapping.
            case 4:
                // part4  -- good to 512
                bnk_swizzle = (uint32_t)((bit(0, bank_prime)) << 2) |
                    ((0) << 1) |
                    ((0) << 0);
                break;
            case 5:
                // part5 -- can't be made too good
                bnk_swizzle = (uint32_t)((bit(1, bank_prime)) << 2) |
                    ((0) << 1) |
                    ((0) << 0);
                break;
            case 6:
                // part6 -- good to 512
                bnk_swizzle = 0;
                break;
            case 7:
                // part7 -- good to 512
                bnk_swizzle = 0;
                break;
            case 8:
                // part8 -- good to 512
                bnk_swizzle = (uint32_t)((bit(1, bank_prime)) << 2);
                break;
            case 9:
                // part9 -- good to 512
                bnk_swizzle = (uint32_t)((bit(1, bank_prime)) << 2);
                break;
            case 10:
                // part10 -- good to 512
                bnk_swizzle = (uint32_t)((bit(0, bank_prime)) << 2);
                break;
            case 11:
                // part11 -- good to 512
                bnk_swizzle = 0;
                break;
            case 12:
            case 13:
            case 14:
            case 15:
                // part12 -- good to 512
                bnk_swizzle = (uint32_t)(((bit(1, bank_prime) ^ bit(0, bank_prime)) << 2) | // messy exception
                    ((bit(0, bank_prime)) << 1) |
                    ((0) << 0));
                break;
            case 16:
                // part12 -- good to 512
                bnk_swizzle = (uint32_t)(((bit(1, bank_prime) ^ bit(0, bank_prime)) << 2) | // messy exception
                    ((bit(0, bank_prime)) << 1) |
                    ((0) << 0));
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
            }

            tmp =
                ((bit(0, bank_prime) ^ bit(0, bnk_swizzle)) << 2) |
                ((bit(1, bank_prime) ^ bit(1, bnk_swizzle)) << 1) |
                ((bit(2, bank_prime) ^ bit(2, bnk_swizzle)) << 0);

        }
        else {
            upper_address = (row << 2) | bits(1, 0, amap->bank);

            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = (uint32_t)(swizzle ^ (((upper_address >> i) & 1)*galois_4slice[i]));
            }

            // reverse swizzle the bank
            bank = ((uint32_t)bit(2, amap->bank) << 2) | swizzle;

            tmp = ((bit(0, bank)) << 2) |
                ((bit(1, bank)) << 1) |
                ((bit(2, bank)) << 0);
        }

        // recover column bit 8
        //tmp = tmp | (((tmp_col >> 8) & 1) << 1); not required

        // recover extbank
        tmp = tmp | (amap->extBank << 3);
        //cout << "rev tmp=  0x" << std::hex << tmp << endl;
        // recover rb
        rb = row * (conf->numDramBanks << conf->numDRAMExtBanksBits) | tmp;
        //cout << "rev rb=  0x" << std::hex << rb << endl;
        // recover O[9:7] from column
        if (num_col_bits == 8) {
            amap->fbPadr = (rb << 3) | bits(7, 5, tmp_col);
        }
        else /*if (num_col_bits == 9)*/ {
            amap->fbPadr = (rb << 4) | bits(8, 5, tmp_col);
        }
        //else {
        //    amap->fbPadr = (rb << 5) | bits(9, 5, tmp_col);
        //}

        uint64_t tmp_fb_padr = amap->fbPadr;
        if (conf->isECCOn) {
            amap->fbPadr = reverseEccAddr(conf, amap->fbPadr);
        }

        // recover O[8:7] from column
        /*if(conf->numXbarL2Slices == 2){
            if (conf->partitionInterleave == 4096 || conf->is2PAsPerFB) {
                amap->padr = amap->fbPadr;
                amap->slice = amap->subPartition;
            } else {
                amap->padr = ((amap->fbPadr >>3) << 2) | bits(1,0, amap->fbPadr);
                amap->slice = (uint32_t)(bit(7, amap->fbPadr)); // set slice0

            }
        }
        else if(conf->numXbarL2Slices == 4){
            if (conf->is2PAsPerFB) {
                amap->padr = ((amap->fbPadr >> 3) << 2) | (amap->fbPadr & 0x3); 
                amap->slice = (uint32_t)(bit(2, amap->fbPadr) | (amap->subPartition << 1));
            } else {
                amap->padr = ((amap->fbPadr >> 4) << 2) | (amap->fbPadr & 0x3);
                amap->slice = (uint32_t)bits(3,2, amap->fbPadr);
            }
        }*/ //Move to new function for HAL stand_sim test
        reversefbpadr2padr(conf, amap);
        //cout << "rev fb_padr=0x" << std::hex << this->fb_padr << " m_padr=0x" << this->padr << " Q=0x" << this->q << " R=0x" << this->r << " O=0x" << this->o << endl;

        // since the forward map winds up with the ecc fb_padr and without the upper bit fiddling, make the reverse map match
        // must be before the pc calc.
        amap->fbPadr = tmp_fb_padr;

        //AMAP_INFO_TAG PRINTF(("numpseudochannels=0x%x\n", conf->numDRAMPseudoChannels));
        if (conf->numDRAMPseudoChannels == 2) {
            //AMAP_INFO_TAG PRINTF(("pc: 0x%x\n", amap->pseudoChannel));
            if (amap->pseudoChannel == (uint32_t)~0) {
                // KF: we will now get the pseudo channel here since column is in 2K format in ramif.
                amap->pseudoChannel = commoncalc_fb_padr_pseudo_channel(tmp_fb_padr, (uint32_t) bits(4, 3, tmp_col));
                fromRamif = true;
            }
            else {
                // reverse mapping from RBC where column is 1KB and has PC info
                uint32_t col_bit3 = commoncalc_fb_padr_pseudo_channel(tmp_fb_padr, (uint32_t) ((bit(4, tmp_col) << 1) | amap->pseudoChannel));
                tmp_col = tmp_col | (col_bit3 << 3);
            }
        }

        amap->l2SectorMask = 1 << bits(4, 3, tmp_col);
        amap->l2Offset = (uint32_t) ((bits(4, 3, tmp_col)<<5) | bits(2, 0, tmp_col)<<2);
        //this->l2offset = bits<2,0>(tmp_col)<<2;

        // KF: we need to return the column field to 1KB format to be correct with pseudo channel
        if (conf->numDRAMPseudoChannels == 2 && fromRamif) {
            amap->column = (uint32_t) (amap->column >> 4 << 3 | bits(2, 0, amap->column));
            //AMAP_INFO_TAG PRINTF(("recal column =0x%x\n", amap->column));
        }
        //AMAP_INFO_TAG PRINTF(("reverse_RBCToXbar_part16 8 bank fb_padr=0x%x, padr=0x%x, column=0x%x, Q=0x%x,R=0x%x, O=0x%x\n", amap->fbPadr, amap->padr, amap->column, amap->quotient, amap->remainder, amap->offset));
    }

    void reverseRBC2Xbar16b(const AmapConf *conf, AddressMapV1 *amap) {
        uint32_t tmp_col = amap->column;
        uint32_t num_col_bits = conf->dramColBits;
        uint64_t row = 0;

        const int num_swizzle_bits = NUM_GALOIS_BANK_SWIZZLE_BITS;
        uint32_t galois_4slice[37] = { 1, 2, 4, 3, 6, 7, 5, 1, 2, 4, 3, 6, 7, 5, 1, 7, 5, 6, 2, 3, 4, 1, 3, 4, 2, 7, 6, 5, 7, 3, 2, 4, 1, 6, 5, 7, 3 };
        uint32_t galois[32] = { 13, 6, 12, 14, 3, 6, 12, 8, 15, 14, 10, 13, 2, 4, 8, 13, 10, 12, 8, 7, 14, 5, 6, 2, 8, 3, 14, 1, 7, 4, 15, 14 };

        uint64_t upper_address = 0;
        //cout << "rev upper_address=  0x" << std::hex << upper_address << endl;
        // generate swizzle
        uint32_t swizzle = 0;
        int i = 0;
        uint32_t bank = 0;
        uint32_t row_swizzle = 0;
        uint32_t bank_prime = 0;
        uint32_t bnk_swizzle = 0;
		uint32_t swizzle_manicured = 0;
        uint64_t tmp = 0;
        uint64_t rb = 0;
        bool fromRamif = false;

        // KF: ramif is made linear within 256B block, it will not contain the PC bit and the column bit is in 2KB format
        // If we are at this call path from ramif reverse mapping, the PC field shoud be ~0
        // Else, we are reverse mapping from RBC which will have 1KB format column and PC set
        if (conf->numDRAMPseudoChannels == 2 && amap->pseudoChannel != (uint32_t)~0) {
            // Put zero back in column[3].
            // Will unswizzle pseudo channel into this bit below when we have enough of fb_padr
            tmp_col = (uint32_t)(((amap->column >> 3) << 4) |
                (0 << 3) |
                bits(2, 0, amap->column));
        }
        // inputs: row, bank, extbank, col
        // want to recover fb_padr
        // Assuming at least 9 column bits, 2KB pages
        // Put upper column bits back into row
        //cout << "rev row=0x" << std::hex << this->row << " col=0x" << this->col << " bank=0x" << this->bank<< endl;

        if (num_col_bits == 8) {
            row = amap->row << (num_col_bits - 8) | (tmp_col >> 8);
        }
        else /*if (num_col_bits == 9)*/ {
            row = amap->row << (num_col_bits - 9) | (tmp_col >> 9);
        }
        //else {
        //    row = amap->row << (num_col_bits - 10) | (tmp_col >> 10) ;
        //}

        if (conf->is2PAsPerFB || conf->numXbarL2Slices == 2) {
            // Galois Swizzle - make sure this is the same as forward swizzling
            upper_address = row >> 1;

            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = (uint32_t)(swizzle ^ (((upper_address >> i) & 1)*galois[i]));
            }
            //cout << "rev swizzle=  0x" << std::hex << swizzle << endl;

            // reverse swizzle the bank
            bank = amap->bank ^ swizzle;
            //bank = bank ^ ( (bit<1>(bank) ^ bit<0>(bank)) << 2);
            //cout << "rev bank=  0x" << std::hex << bank << endl;
            // undo bank grouping arranging

            // It's a hack using common module for all partitions, after all this templating, but there is no clean
            // way to separate out intermediate terms that comprise the swizzle without a lot of replication.

            switch (conf->numPartitions) {
            case 1:
                // part1  -- good to 512
                row_swizzle = (uint32_t)(((bit(0, row) ^ bit(1, row)) << 2) |
                    ((0) << 1) |
                    ((0/* bit<0>(row) */) << 0));
                break;
            case 2:
                // part2 -- good to 512 OK for 4
                row_swizzle = (uint32_t)(((bit(1, row)) << 3) |
                    ((0) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 3:
                // part3 -- good to 512
                row_swizzle = (uint32_t)(((bit(1, row)) << 3) |
                    ((bit(0, row)) << 2) |
                    ((bit(3, row)) << 1) |
                    ((0) << 0));
                break;
            case 4:
                // part4  -- good to 512
                row_swizzle = 0;
                break;
            case 5:
                // part5 -- good to 512
                row_swizzle = (uint32_t)(((bit(1, row)) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 6:
                // part6 -- good to 512
                row_swizzle = (uint32_t)(((bit(1, row)) << 3) |
					((bit(1, row)) << 2) |
					((0) << 1) |
					((0) << 0));
                break;
            case 7:
                // part7 -- good to 512
                row_swizzle = (uint32_t)(((bit(0, row) ^ bit(2, row)) << 3) |
                    ((bit(1, row)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 8:
                // part8 -- good to 512
                row_swizzle = (uint32_t)(((bit(0, row)) << 3) |
                    ((0) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 9:
                // part9 -- good to 512
                row_swizzle = (uint32_t)(((bit(0, row)) << 3) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 10:
                // part10 -- good to 512
                row_swizzle = (uint32_t)(((bit(1, row)) << 3) |
                    ((bit(0, row) ^ bit(1, row)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 11:
                // part11 -- good to 512
                row_swizzle = (uint32_t)(((bit(0, row) ^ bit(1, row)) << 3) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 12:
            case 13:
            case 14:
            case 15:
                // part12 -- good to 512
                row_swizzle = (uint32_t)(((0) << 3) |
                    ((bit(0, row)) << 1) |
                    ((0) << 0));
                break;
            case 16:
                // part12 -- good to 512
                row_swizzle = (uint32_t)(((0) << 3) |
                    ((bit(0, row)) << 1) |
                    ((0) << 0));
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
            }

            bank_prime = (uint32_t)(((bit(3, bank) ^ bit(3, row_swizzle)) << 3) |
                ((bit(2, bank) ^ bit(2, row_swizzle)) << 2) |
                ((bit(1, bank) ^ bit(1, row_swizzle)) << 1) |
                ((bit(0, bank) ^ bit(0, row_swizzle)) << 0));

            switch (conf->numPartitions) {
            case 1:
                // part1  -- good to 512
                bnk_swizzle = (uint32_t)(((bit(1, bank_prime)) << 3) |
                    ((0) << 1));
                break;
            case 2:
                // part2 -- good to 512 OK for 4
                bnk_swizzle = (uint32_t)(((bit(0, bank_prime)) << 3) |
                    ((bit(1, bank_prime)) << 2) |
                    ((0) << 1));
                break;
            case 3:
                // part3 -- good to 512
                bnk_swizzle = (uint32_t)(((bit(1, bank_prime)) << 3) |
                    ((0) << 0));
                break;
            case 4:
                // part4  -- good to 512
                bnk_swizzle = (uint32_t)(((bit(0, bank_prime)) << 2));
                break;
            case 5:
                // part5 -- good to 512
                bnk_swizzle = (uint32_t)(((bit(1, bank_prime)) << 3) |
                    ((bit(1, bank_prime)) << 2));
                break;
            case 6:
                // part6 -- good to 512
                bnk_swizzle = (uint32_t)(((bit(0, bank_prime)) << 3) |
                    ((bit(1, bank_prime)) << 2) |
                    ((0) << 1));
                break;
            case 7:
                // part7 -- good to 512
                bnk_swizzle = (uint32_t)(((bit(1, bank_prime)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 8:
                // part8 -- good to 512
                bnk_swizzle = (((0) << 3) |
                    ((0) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 9:
                // part9 -- good to 512
                bnk_swizzle = (uint32_t)(((bit(1, bank_prime)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 10:
                // part10 -- good to 512
                bnk_swizzle = (uint32_t)(((bit(1, bank_prime)) << 3) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 11:
                // part11 -- good to 512
                bnk_swizzle = (uint32_t)(((bit(1, bank_prime)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 12:
            case 13:
            case 14:
            case 15:
                // part12 -- good to 512
                bnk_swizzle = (uint32_t)(((0) << 3) |
                    ((bit(0, bank_prime)) << 2) |
                    ((0) << 0));
                break;
            case 16:
                // part12 -- good to 512
                bnk_swizzle = (uint32_t)(((0) << 3) |
                    ((bit(0, bank_prime)) << 2) |
                    ((0) << 0));
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
            }


            tmp =
                ((bit(1, bank_prime) ^ bit(1, bnk_swizzle)) << 3) |
                ((bit(0, bank_prime) ^ bit(0, bnk_swizzle)) << 2) |
                ((bit(3, bank_prime) ^ bit(3, bnk_swizzle)) << 1) |
                ((bit(2, bank_prime) ^ bit(2, bnk_swizzle)) << 0);
        }
        else {
			// Have a little messiness in reverse mapping from manicured swizzle and matrix multiplication being non-commutative.
			// what bit to start galois swizzle
			// Swizzle manicured using m_row[3:0]
			// Leave out bank[3] because it's slice[1] and already swizzled.
			upper_address = (row << 3) | bits(2, 0, amap->bank);

            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = (uint32_t)(swizzle ^ (((upper_address >> i) & 1)*galois_4slice[i]));
            }
            //cout << "rev swizzle=  0x" << std::hex << swizzle << endl;

            // reverse swizzle the bank
            //bank = ((uint32_t)bit(3, amap->bank) << 3) | swizzle;// ^ swizzle20_minus_bank;

			// Recover tmp[3:2]
			tmp = bits(1, 0, swizzle) << 2;

			// Undo manicured swizzle.
			switch (conf->numPartitions) {
			case 1:
			case 2:
			case 3:
			case 4:
			case 9:
			case 13:
			case 14:
			case 15:
			case 16:
				swizzle_manicured = 0;
				break;
			case 5:
				swizzle_manicured = (uint32_t)((bit(0, row) << 2));
				break;
			case 6:
				swizzle_manicured = (uint32_t)((bit(3, tmp) ^ bit(0, row)) << 2);
				break;
			case 7:
				swizzle_manicured = (uint32_t)((bit(0, row)) << 2);
				break;
			case 8:
				swizzle_manicured = (uint32_t)((bit(2, tmp) ^ bit(0, row)) << 2);
				break;
			case 10:
                swizzle_manicured = (uint32_t)((bit(2, tmp) ^ bit(0, row)) << 2);
				break;
			case 11:
                swizzle_manicured = (uint32_t)(bit(0, row) << 2);
				break;
			case 12:
                swizzle_manicured = (uint32_t)((bit(2, tmp) ^ bit(0, row)) << 2);

				break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
				AMAP_ASSERT(0);
			}

			// Recover tmp[0]
			tmp = tmp | bit(3, amap->bank ^ swizzle_manicured);

			// Recover tmp[1]
			tmp = tmp | (bit(2, swizzle_manicured ^ swizzle) << 1);
        }

        // recover column bit 8
        //tmp = tmp | (((tmp_col >> 8) & 1) << 1); not required

        // recover extbank
        tmp = tmp | (amap->extBank << 4);
        //cout << "rev tmp=  0x" << std::hex << tmp << endl;
        // recover rb
        rb = row * (conf->numDramBanks << conf->numDRAMExtBanksBits) | tmp;
        //cout << "rev rb=  0x" << std::hex << rb << endl;
        // recover O[9:7] from column
        if (num_col_bits == 8) {
            amap->fbPadr = (rb << 3) | bits(7, 5, tmp_col);
        }
        else /*if (num_col_bits == 9)*/ {
            amap->fbPadr = (rb << 4) | bits(8, 5, tmp_col);
        }
        //else {
        //    amap->fbPadr = (rb << 5) | bits(9, 5, tmp_col);
        //}

        // For ECC calculation, we need fb_padr without the 16/15 multiplication
        uint64_t tmp_fb_padr = amap->fbPadr;
        if (conf->isECCOn) {
            amap->fbPadr = reverseEccAddr(conf, amap->fbPadr);
        }

        // recover O[8:7] from column
        /*if(conf->numXbarL2Slices == 2){
            if (conf->is2PAsPerFB) {
                amap->padr = amap->fbPadr;
                amap->slice = amap->subPartition;
            } else {
                amap->padr =  ((amap->fbPadr >> 3)  << 2) | bits(1, 0, amap->fbPadr); 
                amap->slice = (uint32_t) bit(2, amap->fbPadr);//set slice0
                //cout << "m_padr reverse =0x" << hex << this->padr << endl;
            }
        }
        else if (conf->numXbarL2Slices == 4) {
            if (conf->is2PAsPerFB) {
                amap->padr = ((amap->fbPadr >> 3) << 2) | (amap->fbPadr & 0x3);
                amap->slice = (uint32_t)(bit(2, amap->fbPadr) | (amap->subPartition << 1));
            } else {
                amap->padr = ((amap->fbPadr >> 4) << 2) | (amap->fbPadr & 0x3);
                amap->slice = (uint32_t)bits(3,2,amap->fbPadr);
            }
        }*/ //Move to new function for HAL stand_sim test
        reversefbpadr2padr(conf, amap);
        //cout << "rev fb_padr=0x" << std::hex << this->fb_padr << " m_padr=0x" << this->padr << " Q=0x" << this->q << " R=0x" << this->r << " O=0x" << this->o << endl;

        // since the forward map winds up with the ecc fb_padr and without the upper bit fiddling, make the reverse map match
        // must be before the pc calc.
        amap->fbPadr = tmp_fb_padr;

        fromRamif = false;
        if (conf->numDRAMPseudoChannels == 2) {
            if (amap->pseudoChannel == (uint32_t)~0) {
                // KF: we will now get the pseudo channel here since column is in 2K format in ramif.
                amap->pseudoChannel = commoncalc_fb_padr_pseudo_channel(tmp_fb_padr, (uint32_t) bits(4, 3, tmp_col));
                fromRamif = true;
            }
            else {
                // reverse mapping from RBC where column is 1KB and has PC info
                uint32_t col_bit3 = commoncalc_fb_padr_pseudo_channel(tmp_fb_padr, (uint32_t)((bit(4, tmp_col) << 1) | amap->pseudoChannel));
                tmp_col = tmp_col | (col_bit3 << 3);
            }
        }

        amap->l2SectorMask = 1 << bits(4, 3, tmp_col);
        amap->l2Offset = (uint32_t) ((bits(4, 3, tmp_col)<<5) | bits(2, 0, tmp_col)<<2);
        //this->l2offset = bits<2,0>(tmp_col)<<2;

        // KF: we need to return the column field to 1KB format to be correct with pseudo channel
        if (conf->numDRAMPseudoChannels == 2 && fromRamif) {
            amap->column = (uint32_t) (amap->column >> 4 << 3 | bits(2, 0, amap->column));
        }
        //cout << "reverse_RBCToXbar_part16 8 bank fb_padr=0x" << std::hex << this->fb_padr << " m_padr=0x" << this->padr << " Q=0x" << this->q << " R=0x" << this->r << " O=0x" << this->o << " slice=0x" << this->slice << " l2offset=0x" << this->l2offset << " sector_mask=0x" << this->sector_msk << endl;        
    }

    void reverseRBC2XBar (const AmapConf *conf, AddressMapV1 *amap) {
        if (amap->aperture != APERTURE_LOCAL) {
            PRINTF_ERROR(AMAP_ERROR_TAG "Can't reverse DRAM address using non-local aperture\n");
            AMAP_ASSERT(0);
        }

        switch (conf->numDramBanks) {
            case 8:
                reverseRBC2Xbar8b(conf, amap);
                break;
            case 16:
                reverseRBC2Xbar16b(conf, amap);
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of banks: %d\n", conf->numDramBanks);
                AMAP_ASSERT(0);
        }
    }

    void reverseXbar2PAKSLocal (const AmapConf *conf, AddressMapV1 *amap) {
        uint32_t hacksector;
        switch (amap->l2SectorMask) {
            case 1: hacksector = 0; break;
            case 2: hacksector = 1; break;
            case 4: hacksector = 2; break;
            case 8: hacksector = 3; break;            
            case 16: hacksector = 4; break;
            case 32: hacksector = 5; break;
            case 64: hacksector = 6; break;
            case 128: hacksector = 7; break;
            case 256: hacksector = 8; break;
            case 512: hacksector = 9; break;
            case 1024: hacksector = 10; break;
            case 2048: hacksector = 11; break;
            default: hacksector = 0; 
                     //          PRINTF(("Sector mask needs to be 1, 2, 4, 8\n"));
                     //          exit(1);
        }

        // Generate q, r, o
        AMAP_ASSERT(amap->slice < conf->numXbarL2Slices);
        if(conf->numXbarL2Slices == 2){
            // PartitionInterleave 2048
            amap->remainder = amap->partition;
#ifdef AMAP_UNIFIED_SLICE_STRIDE
            amap->quotient = amap->padr >> 3;
            amap->offset = (uint32_t) (((bits(2, 1, amap->padr))<< 9) |
                (amap->slice << 8) |
                (bit(0, amap->padr) << 7) |
                (hacksector << 5) |
                (amap->l2Offset & 31)) ;
#else
            amap->quotient = amap->padr >> 3;
            amap->offset = (uint32_t)(((bit(2, amap->padr)) << 10) |
                (amap->slice << 9) |
                (bits(1, 0, amap->padr) << 7) |
                (hacksector << 5) |
                (amap->l2Offset & 31));
#endif
        }
        else if (conf->numXbarL2Slices == 4) {
            amap->remainder = amap->partition;
#ifdef AMAP_UNIFIED_SLICE_STRIDE
            // quotient[0] is slice[1]
            amap->quotient = ((amap->padr >> 3) << 1) | bit(1, amap->slice);
            amap->offset =
                (uint32_t)((bits(2, 1, amap->padr) << 9) |
                ((amap->slice & 1) << 8) |
                (bit(0, amap->padr) << 7) |
                (hacksector << 5) |
                (amap->l2Offset & 31));
#else
            // quotient[0] is slice[1]
            amap->quotient = ((amap->padr >> 3) << 1) | bit(1, amap->slice);
            amap->offset =
                (uint32_t)( (bit(2, amap->padr) << 10) |
                ((amap->slice & 1) << 9) |
                (bits(1, 0, amap->padr) << 7) |
                (hacksector << 5) |
                (amap->l2Offset & 31));
#endif
        }
        else {
            PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of slices: %d\n", conf->numXbarL2Slices);
            AMAP_ASSERT(0);
        }

        // If no slice[1], don't unswizzle
        if (conf->numXbarL2Slices == 4) {
            uint64_t Q;
            uint64_t q0Swizzle;
            switch (conf->numPartitions) {
            case 3:
            case 5:
            case 6:
            case 7:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
                Q = amap->quotient;
                q0Swizzle =
                    bit(0, Q) ^ bit(1, Q) ^ bit(2, Q) ^ bit(3, Q) ^ bit(4, Q) ^
                    bit(5, Q) ^ bit(6, Q) ^ bit(7, Q) ^ bit(8, Q) ^ bit(9, Q) ^
                    bit(10, Q) ^ bit(11, Q) ^ bit(12, Q) ^ bit(13, Q) ^ bit(14, Q) ^
                    bit(15, Q) ^ bit(16, Q) ^ bit(17, Q) ^ bit(18, Q) ^ bit(19, Q) ^
                    bit(20, Q) ^ bit(21, Q) ^ bit(22, Q) ^ bit(23, Q) ^ bit(24, Q);

                amap->quotient = ((amap->quotient >> 1) << 1) | q0Swizzle;
                break;
            default:
                break;
            }
        }

        // Generate PAKS from q, r, o
        amap->paks = (amap->quotient * conf->numPartitions + amap->remainder) * conf->partitionInterleave | amap->offset;
    }

    void reverseXbar2PAKS (const AmapConf *conf, AddressMapV1 *amap) {
        switch (amap->aperture) {
            case APERTURE_LOCAL:
            case APERTURE_SYSTEM:
            case APERTURE_PEER:
                reverseXbar2PAKSLocal(conf, amap);
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid Aperture: %d\n", amap->aperture);
                AMAP_ASSERT(0);
        }
    }

    void ReverseCommonCalcPAKSParts1 (const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;

        // Galois Swizzle
        int num_swizzle_bits = 32;

        uint32_t galois[32] = { 1, 0, 1, 2, 1, 3, 2, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3 };
        uint64_t upper_address = PA_value >> 8;
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(15, PA_value) << 15) |
            (bit(10, PA_value) << 14) |
            (bit(14, PA_value) << 13) |
            (bit(13, PA_value) << 12) |
            (bit(12, PA_value) << 11) |
            (bit(1, swizzle) << 10) |    // bit<11>(PA_value)
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;

        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts2(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;

        const int num_swizzle_bits = 32;

        uint32_t galois[32] = { 1, 0, 1, 6, 4, 5, 2, 7, 3, 6, 4, 5, 6, 1, 3, 5, 2, 6, 5, 2, 3, 7, 1, 4, 7, 6, 2, 5, 4, 2, 5, 6 };

        uint64_t upper_address = PA_value >> 8;   // start at bit 17 because 128KB is the minimum block that steps across all drams horizontally
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(15, PA_value) << 15) |
            (bit(10, PA_value) << 14) |
            (bit(14, PA_value) << 13) |
            (bit(13, PA_value) << 12) |
            (bit(2, swizzle) << 11) |    // bit<12>(PA_value)
            (bit(1, swizzle) << 10) |    // bit<11>(PA_value)
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;

        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts3(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;
        // james do galois
        // Galois Swizzle
        const int num_swizzle_bits = 32;

        uint32_t galois[32] = { 1, 0, 1, 3, 4, 0, 0, 3, 3, 0, 7, 6, 5, 1, 7, 2, 6, 5, 4, 3, 6, 2, 1, 7, 5, 4, 3, 1, 5, 2, 3, 7 };

        uint64_t upper_address = PA_value >> 8;
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0;i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(15, PA_value) << 15) |
            (bit(10, PA_value) << 14) |
            (bit(14, PA_value) << 13) |
            (bit(13, PA_value) << 12) |
            (bit(2, swizzle) << 11) |    // bit<12>(PA_value)
            (bit(1, swizzle) << 10) |    // bit<11>(PA_value)
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;
        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts4(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;

        const int num_swizzle_bits = 32;

        uint32_t galois[32] = { 1, 0, 1, 10, 4, 8, 13, 15, 4, 8, 9, 6, 11, 7, 2, 3, 10, 5, 13, 12, 6, 15, 2, 8, 11, 7, 1, 9, 10, 14, 5, 12 };

        uint64_t upper_address = PA_value >> 8;
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0;i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(15, PA_value) << 15) |
            (bit(10, PA_value) << 14) |
            (bit(14, PA_value) << 13) |
            (bit(3, swizzle) << 12) |    // bit<13>(PA_value)
            (bit(1, swizzle) << 11) |    // bit<11>(PA_value)
            (bit(2, swizzle) << 10) |    // bit<12>(PA_value)
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;

        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts7(const AmapConf *conf, AddressMapV1 *amap);

    void ReverseCommonCalcPAKSParts5(const AmapConf *conf, AddressMapV1 *amap) {
        ReverseCommonCalcPAKSParts7(conf, amap);
    }

    void ReverseCommonCalcPAKSParts6(const AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->paks;
		uint64_t temp = 0;

		// Galois Swizzle
		const int num_swizzle_bits = 32;
		uint32_t galois[32] = { 1, 0, 1, 3, 4, 0, 0, 3, 0, 0, 0, 0, 5, 6, 7, 3, 5, 4, 7, 2, 6, 1, 4, 2, 5, 1, 3, 6, 7, 5, 3, 4 };
		// start at bit 15 to rotate 32KB
		uint64_t upper_address = PA_value >> 8;
		// generate swizzle
		uint64_t swizzle = 0;
		int i = 0;
		for (i = 0; i < num_swizzle_bits; ++i) {
			swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
		}

		temp =
			(bits(PA_MSB, 16, PA_value) << 16) |
			(bit(15, PA_value) << 15) |
			(bit(10, PA_value) << 14) |
			(bit(14, PA_value) << 13) |
			(bit(13, PA_value) << 12) |    // bit<13>(PA_value)
			(bit(2, swizzle) << 11) |    // bit<11>(PA_value)
			(bit(1, swizzle) << 10) |    // bit<12>(PA_value)
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
			(bit(9, PA_value) << 9) |
			(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
#else
			((bit(0, swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
			(bit(8, PA_value) << 8) |
#endif
			(bit(7, PA_value) << 7) |
			(bit(6, PA_value) << 6) |
			(bit(5, PA_value) << 5) |
			(bit(4, PA_value) << 4) |
			(bit(3, PA_value) << 3) |
			(bit(2, PA_value) << 2) |
			(bit(1, PA_value) << 1) |
			(bit(0, PA_value) << 0) |
			0;
		amap->lower = temp;
		return;
    }

    void ReverseCommonCalcPAKSParts7(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;

        // Galois Swizzle
        const int num_swizzle_bits = 32;
        uint32_t galois[32] = { 1, 0, 1, 2, 4, 9, 16, 0, 0, 0, 0, 0, 0, 26, 12, 24, 28, 7, 10, 20, 31, 5, 19, 30, 11, 9, 29, 17, 21, 22, 13, 25 };
        // start at bit 15 to rotate 32KB
        uint64_t upper_address = PA_value >> 8;
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(15, PA_value) << 15) |
            (bit(10, PA_value) << 14) |
            (bit(4, swizzle) << 13) |    // bit<14>(PA_value)
            (bit(1, swizzle) << 12) |    // bit<11>(PA_value)
            (bit(2, swizzle) << 11) |    // bit<12>(PA_value)
            (bit(3, swizzle) << 10) |    // bit<13>(PA_value)
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;
        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts8(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;
        // Galois Swizzle
        const int num_swizzle_bits = 32;
        uint32_t galois[32] = { 1, 0, 1, 26, 4, 8, 24, 28, 19, 21, 30, 29, 2, 6, 23, 7, 8, 4, 14, 16, 13, 18, 26, 3, 24, 20, 9, 25, 27, 12, 31, 5 };
        uint64_t upper_address = PA_value >> 8;
        // generate swizzle
        uint32_t swizzle= 0;
        for(int i=0;i<num_swizzle_bits;++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(15, PA_value) << 15) |
            (bit(10, PA_value) << 14) |
            (bit(4, swizzle) << 13) |    // bit<14>(PA_value)
            (bit(3, swizzle) << 12) |    // bit<13>(PA_value)
            (bit(1, swizzle) << 11) |    // bit<11>(PA_value)
            (bit(2, swizzle) << 10) |    // bit<12>(PA_value)
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;
           
        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts15(const AmapConf *conf, AddressMapV1 *amap);

    void ReverseCommonCalcPAKSParts9(const AmapConf *conf, AddressMapV1 *amap) {
        ReverseCommonCalcPAKSParts15(conf, amap);
    }

    void ReverseCommonCalcPAKSParts10(const AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->paks;
		uint64_t temp = 0;
		// galois swizzle
		const int num_swizzle_bits = 32;
		uint32_t galois[32] = { 1, 0, 1, 3, 4, 8, 16, 0, 3, 0, 0, 26, 13, 25, 29, 6, 10, 9, 19, 20, 12, 30, 17, 11, 24, 7, 21, 14, 1, 24, 29, 3 };

		uint64_t upper_address = PA_value >> 8;
		// generate swizzle
		uint64_t swizzle = 0;
		int i = 0;
		for (i = 0; i < num_swizzle_bits; ++i) {
			swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
		}

		temp =
			(bits(PA_MSB, 16, PA_value) << 16) |
			(bit(15, PA_value) << 15) |
			(bit(10, PA_value) << 14) |
			(bit(4, swizzle) << 13) |    // bit<14>(PA_value)
			(bit(2, swizzle) << 12) |    // bit<12>(PA_value)
			(bit(3, swizzle) << 11) |    // bit<13>(PA_value)
			(bit(1, swizzle) << 10) |    // bit<11>(PA_value)
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
			(bit(9, PA_value) << 9) |
			(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
#else
			((bit(0, swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
			(bit(8, PA_value) << 8) |
#endif
			(bit(7, PA_value) << 7) |
			(bit(6, PA_value) << 6) |
			(bit(5, PA_value) << 5) |
			(bit(4, PA_value) << 4) |
			(bit(3, PA_value) << 3) |
			(bit(2, PA_value) << 2) |
			(bit(1, PA_value) << 1) |
			(bit(0, PA_value) << 0) |
			0;
		amap->lower = temp;
		return;
    }

    void ReverseCommonCalcPAKSParts11(const AmapConf *conf, AddressMapV1 *amap) {
		uint64_t PA_value = amap->paks;
		uint64_t temp = 0;
		// galois swizzle
		const int num_swizzle_bits = 32;
		uint32_t galois[32] = { 1, 0, 1, 2, 4, 9, 16, 33, 0, 0, 0, 18, 3, 63, 6, 11, 28, 33, 20, 24, 25, 62, 41, 31, 21, 55, 47, 9, 35, 61, 34, 50 };

		uint64_t upper_address = PA_value >> 8;
		// generate swizzle
		uint64_t swizzle = 0;
		int i = 0;
		for (i = 0; i < num_swizzle_bits; ++i) {
			swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
		}

		temp =
			(bits(PA_MSB, 16, PA_value) << 16) |
			(bit(5, swizzle) << 15) |    // bit<15>(PA_value)
			(bit(10, PA_value) << 14) |
			(bit(4, swizzle) << 13) |    // bit<14>(PA_value)
			(bit(1, swizzle) << 12) |    // bit<11>(PA_value)
			(bit(2, swizzle) << 11) |    // bit<12>(PA_value)
			(bit(3, swizzle) << 10) |    // bit<13>(PA_value)
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
			(bit(9, PA_value) << 9) |
			(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
#else
			((bit(0, swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
			(bit(8, PA_value) << 8) |
#endif
			(bit(7, PA_value) << 7) |
			(bit(6, PA_value) << 6) |
			(bit(5, PA_value) << 5) |
			(bit(4, PA_value) << 4) |
			(bit(3, PA_value) << 3) |
			(bit(2, PA_value) << 2) |
			(bit(1, PA_value) << 1) |
			(bit(0, PA_value) << 0) |
			0;
		amap->lower = temp;
		return;
    }

    void ReverseCommonCalcPAKSParts12(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;
        // galois swizzle
        const int num_swizzle_bits = 32;
        uint32_t galois[32] = { 1, 0, 1, 2, 38, 8, 16, 34, 23, 52, 18, 28, 7, 26, 35, 51, 49, 56, 36, 59, 63, 38, 22, 33, 50, 3, 15, 53, 21, 45, 29, 57 };

        uint64_t upper_address = PA_value >> 8;
        // generate swizzle
        uint64_t swizzle = 0;
        int i = 0;
        for (i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
        }

        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(5, swizzle) << 15) |    // bit<15>(PA_value)
            (bit(10, PA_value) << 14) |
            (bit(4, swizzle) << 13) |    // bit<14>(PA_value)
            (bit(3, swizzle) << 12) |    // bit<13>(PA_value)
            (bit(1, swizzle) << 11) |    // bit<11>(PA_value)
            (bit(2, swizzle) << 10) |    // bit<12>(PA_value)
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value))  << 9)         |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8)         |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;
        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts13(const AmapConf *conf, AddressMapV1 *amap) {
        ReverseCommonCalcPAKSParts15(conf, amap);
    }
 
    void ReverseCommonCalcPAKSParts14(const AmapConf *conf, AddressMapV1 *amap) {
        ReverseCommonCalcPAKSParts15(conf, amap);
    }

    void ReverseCommonCalcPAKSParts15(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;
        // galois swizzle
        const int num_swizzle_bits = 32;
        uint32_t galois[32] = { 1, 0, 1, 26, 4, 8, 24, 28, 19, 21, 30, 29, 2, 6, 23, 7, 8, 4, 14, 16, 13, 18, 26, 3, 24, 20, 9, 25, 27, 12, 31, 5 };
            
        uint64_t upper_address = PA_value >> 8;
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(15, PA_value) << 15) |
            (bit(10, PA_value) << 14) |
            (bit(4, swizzle) << 13) |    // bit<14>(PA_value)
            (bit(3, swizzle) << 12) |    // bit<13>(PA_value)
            (bit(1, swizzle) << 11) |    // bit<11>(PA_value)
            (bit(2, swizzle) << 10) |    // bit<12>(PA_value)
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;
        amap->lower = temp;
        return;
    }


    void ReverseCommonCalcPAKSParts16(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;
        // Galois Swizzle
        const int num_swizzle_bits = 32;

        uint32_t galois[32] = { 1, 0, 1, 55, 4, 8, 16, 53, 25, 36, 3, 60, 14, 7, 38, 41, 13, 29, 37, 62, 58, 34, 40, 6, 27, 42, 45, 61, 46, 48, 15, 10 };
        uint64_t upper_address = PA_value >> 8;
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        temp =
            (bits(PA_MSB, 16, PA_value) << 16) |
            (bit(5, swizzle) << 15) |
            (bit(10, PA_value) << 14) |
            (bit(4, swizzle) << 13) |    // bit<14>(PA_value)
            (bit(3, swizzle) << 12) |    // bit<13>(PA_value)
            (bit(1, swizzle) << 11) |    // bit<11>(PA_value)
            (bit(2, swizzle) << 10) |    // bit<12>(PA_value)
#if defined(AMAP_UNIFIED_SLICE_STRIDE)
            (bit(9, PA_value) << 9) |
            (bit(0, swizzle) << 8) |    // bit<8>(PA_value)
#else
            ((bit(0, swizzle) ^ bit(8, PA_value) ^ bit(9, PA_value)) << 9) |    // bit<9>(PA_value)
            (bit(8, PA_value) << 8) |
#endif
            (bit(7, PA_value) << 7) |
            (bit(6, PA_value) << 6) |
            (bit(5, PA_value) << 5) |
            (bit(4, PA_value) << 4) |
            (bit(3, PA_value) << 3) |
            (bit(2, PA_value) << 2) |
            (bit(1, PA_value) << 1) |
            (bit(0, PA_value) << 0) |
            0;

        amap->lower = temp;
        return;
    }

    void getFBConfParamsLitter(const AmapConf *conf, AddressMapV1 *amap) {
        amap->dramBankBits      = conf->dramBankBits;
        amap->pseudoChannelBits = conf->pseudoChannelBits;
        amap->colBitsAboveBit8  = conf->dramColBitsAbove8;
    } 

    void reversepaks_lower_pitchlinear (AddressMapV1 *amap) {
        amap->pa = (bits(PA_MSB, 10, amap->lower) << 10) |
            (bit(8, amap->lower) << 9) |
            (bit(9, amap->lower) << 8) |
            bits(7, 0, amap->lower);
    }

    void transPA2Paks (const AmapConf *conf, AddressMapV1 *amap) {
        computePAKS(conf, amap);
        computeQRO(conf, amap);
    }

    void transXbar2Paks (const AmapConf *conf, AddressMapV1 *amap) {
        reverseXbar2PAKS(conf, amap);
    }

    void reversePAKS2PA(const AmapConf *conf, AddressMapV1 *amap) {
        amap->pa = 0;
        //AMAP_INFO_TAG PRINTF(("--------numpartitions=%d\n", conf->numPartitions));

        switch (amap->pteKind) {
        case PTE_KIND_PITCH:
        case PTE_KIND_BLOCKLINEAR_GENERIC:
        case PTE_KIND_BLOCKLINEAR_Z64:
        case PTE_KIND_PITCH_NO_SWIZZLE:
            switch (amap->pageSize) {
            case PAGESIZE_4K:
            case PAGESIZE_64K:
            case PAGESIZE_128K:
                if (conf->numXbarL2Slices == 4) {
                    switch (conf->numPartitions) {
                    case 1:
                        ReverseCommonCalcPAKSParts1(conf, amap);
                        break;
                    case 2:
                        ReverseCommonCalcPAKSParts2(conf, amap);
                        break;
                    case 3:
                        ReverseCommonCalcPAKSParts3(conf, amap);
                        break;
                    case 4:
                        ReverseCommonCalcPAKSParts4(conf, amap);
                        break;
                    case 5:
                        ReverseCommonCalcPAKSParts5(conf, amap);
                        break;
                    case 6:
                        ReverseCommonCalcPAKSParts6(conf, amap);
                        break;
                    case 7:
                        ReverseCommonCalcPAKSParts7(conf, amap);
                        break;
                    case 8:
                        ReverseCommonCalcPAKSParts8(conf, amap);
                        break;
                    case 9:
                        ReverseCommonCalcPAKSParts9(conf, amap);
                        break;
                    case 10:
                        ReverseCommonCalcPAKSParts10(conf, amap);
                        break;
                    case 11:
                        ReverseCommonCalcPAKSParts11(conf, amap);
                        break;
                    case 12:
                        ReverseCommonCalcPAKSParts12(conf, amap);
                        break;
                    case 13:
                        ReverseCommonCalcPAKSParts13(conf, amap);
                        break;
                    case 14:
                        ReverseCommonCalcPAKSParts14(conf, amap);
                        break;
                    case 15:
                        ReverseCommonCalcPAKSParts15(conf, amap);
                        break;
                    case 16:
                        ReverseCommonCalcPAKSParts16(conf, amap);
                        break;
                    default:
                        PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                        AMAP_ASSERT(0);
                    }
                }
                else if (conf->numXbarL2Slices == 2) {
                    switch (conf->numPartitions) {
                    case 1:
                    case 2:
						ReverseCommonCalcPAKSParts1(conf, amap);
						break;
                    case 3:
                        ReverseCommonCalcPAKSParts6(conf, amap);
                        break;
                    case 4:
						ReverseCommonCalcPAKSParts2(conf, amap);
						break;
                    case 5:
                    case 6:
                    case 7:
                        ReverseCommonCalcPAKSParts3(conf, amap);
                        break;
                    case 8:
                    case 9:
                        ReverseCommonCalcPAKSParts4(conf, amap);
                        break;
                    case 10:
                    case 11:
                        ReverseCommonCalcPAKSParts5(conf, amap);
                        break;
                    case 12:
						ReverseCommonCalcPAKSParts12(conf, amap);
						break;
                    case 13:
                        ReverseCommonCalcPAKSParts6(conf, amap);
                        break;
                    case 14:
                    case 15:
                        ReverseCommonCalcPAKSParts7(conf, amap);
                        break;
                    case 16:
                        ReverseCommonCalcPAKSParts8(conf, amap);
                        break;
                    default:
                        PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                        AMAP_ASSERT(0);
                    }
                }
                else {
                    PRINTF_ERROR(AMAP_ERROR_TAG "Invalid num of L2 slices: %d\n", conf->numXbarL2Slices);
                    AMAP_ASSERT(0);
                }
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid page size: %d\n", amap->pageSize);
                AMAP_ASSERT(0);
            }
            break;
        default:
            PRINTF_ERROR(AMAP_ERROR_TAG "Invalid PteKind: %d\n", amap->pteKind);
            AMAP_ASSERT(0);
        }

#ifndef AMAP_UNIFIED_SLICE_STRIDE
        // Will need to swizzle the bit 8 9 for pitch kind
        if (amap->pteKind == PTE_KIND_PITCH) {
            reversepaks_lower_pitchlinear(amap);
        }
        else {
            amap->pa = amap->lower;
        }
#else
        if (amap->pteKind == PTE_KIND_BLOCKLINEAR_Z64) {
            reversepaks_lower_pitchlinear(amap);
        }
        else {
            amap->pa = amap->lower;
        }
#endif
        return;
    }

    void transPadr2RBC (const AmapConf *conf, AddressMapV1 *amap) {
        computeRBSC(conf, amap);
        computeRamif(conf, amap);
    }

    void transRBC2Padr (const AmapConf *conf, AddressMapV1 *amap) {
        reverseRBC2XBar(conf, amap);
    }

    void transPA2RBC (const AmapConf *conf, AddressMapV1 *amap) {
        computePAKS(conf, amap);
        computeQRO(conf, amap);
        computePart(conf, amap);
        computeL2Slice(conf, amap);
        computeAmapL2Address(conf, amap);
        transPadr2RBC(conf, amap);
    }

    void transPadr2PA (const AmapConf *conf, AddressMapV1 *amap) {
        reverseXbar2PAKS(conf, amap);
        reversePAKS2PA(conf, amap);
    }

    void transPA2Padr (const AmapConf *conf, AddressMapV1 *amap) {
        computePAKS(conf, amap);
        computeQRO(conf, amap);
        computePart(conf, amap);
        computeL2Slice(conf, amap);
        computeAmapL2Address(conf, amap);
    }
    void transSwizzleTrc(AmapConf *conf, AddressMapV1 *amap){
        computeSwizzle(conf, amap);
    }
   void transPA2PadrTrc (const AmapConf *conf, AddressMapV1 *amap) {
        computePAKSTrc(conf, amap);
        computeQRO(conf, amap);
        computePart(conf, amap);
        computeL2Slice(conf, amap);        
    }

    void transRBC2PA (const AmapConf *conf, AddressMapV1 *amap) {
        //AMAP_INFO_TAG PRINTF(("----- transRBC2PA input param-----\n"));
        //debugAmap(conf, amap);
        reverseRBC2XBar(conf, amap);
        //AMAP_INFO_TAG PRINTF(("----- transRBC2PA 2 after rev RBC2Xbar-----\n"));
        //debugAmap(conf, amap);

        transPadr2PA(conf, amap);
        //AMAP_INFO_TAG PRINTF(("----- transRBC2PA 3 after transPadr2PA-----\n"));
        //debugAmap(conf, amap);

    }

    void transRamif2PA (const AmapConf *conf, AddressMapV1 *amap) {
        reverseRamif2RBSC(conf, amap);
        transRBC2PA(conf, amap);
    }

    void transSlice2FBHubPort(const AmapConf *conf, AddressMapV1 *amap) {
        AMAP_ASSERT(conf->numFBHubPorts && "amaplib: FBHub ports not configured. Configure it first!\n");
        amap->fbHubPort = amap->slice % conf->numFBHubPorts;
#ifdef NV_FBHUB_SENDS_FULL_FBP_PORT
        //fbpId is same as slice from GA100 onwards. FIXME: The define protection can be removed once NV_FBHUB_SENDS_FULL_FBP_PORT is enabled for all litters.
        amap->fbpId = amap->slice;
#else
        amap->fbpId = amap->slice / conf->numFBHubPorts;
#endif
    }

    void transFBHubPort2Slice(const AmapConf *conf, AddressMapV1 *amap) {
        AMAP_ASSERT(conf->numFBHubPorts && "amaplib: FBHub ports not configured. Configure it first!\n");
#ifdef NV_FBHUB_SENDS_FULL_FBP_PORT
        //fbpId is same as slice from GA100 onwards. FIXME: The define protection can be removed once NV_FBHUB_SENDS_FULL_FBP_PORT is enabled for all litters.
        amap->slice = amap->fbpId;
#else
        amap->slice = amap->fbpId * conf->numFBHubPorts + amap->fbHubPort;
#endif
    }

    void transPA2RAW(const AmapConf *conf, AddressMapV1 *amap, uint32_t l2bypassMode) {
        AmapConf tmpConf = *conf;
        if (l2bypassMode == 1) {
            tmpConf.numPartitions = 1;
            tmpConf.numXbarL2Slices = 4;
        }
        else if (l2bypassMode == 2) {
            tmpConf.numPartitions = 1;
            tmpConf.numXbarL2Slices = 4;
        }

        transPA2Padr(&tmpConf, amap);

        switch (amap->partition) {
        case 0: amap->nodeId = (l2bypassMode > 0) ? ENUM_node_id_t_NODE_HUB_0 : ENUM_node_id_t_NODE_FBP_0; break;
        case 1: amap->nodeId = (l2bypassMode > 0) ? ENUM_node_id_t_NODE_HUB_1 : ENUM_node_id_t_NODE_FBP_1; break;
        case 2: amap->nodeId = (l2bypassMode > 0) ? ENUM_node_id_t_NODE_HUB_2 : ENUM_node_id_t_NODE_FBP_2; break;
        case 3: amap->nodeId = (l2bypassMode > 0) ? ENUM_node_id_t_NODE_HUB_3 : ENUM_node_id_t_NODE_FBP_3; break;
        case 4: amap->nodeId = ENUM_node_id_t_NODE_FBP_4; break;
        case 5: amap->nodeId = ENUM_node_id_t_NODE_FBP_5; break;
        case 6: amap->nodeId = ENUM_node_id_t_NODE_FBP_6; break;
        case 7: amap->nodeId = ENUM_node_id_t_NODE_FBP_7; break;
        case 8: amap->nodeId = ENUM_node_id_t_NODE_FBP_8; break;
        case 9: amap->nodeId = ENUM_node_id_t_NODE_FBP_9; break;
        case 10: amap->nodeId = ENUM_node_id_t_NODE_FBP_10; break;
        case 11: amap->nodeId = ENUM_node_id_t_NODE_FBP_11; break;
        case 12: amap->nodeId = ENUM_node_id_t_NODE_FBP_12; break;
        case 13: amap->nodeId = ENUM_node_id_t_NODE_FBP_13; break;
        case 14: amap->nodeId = ENUM_node_id_t_NODE_FBP_14; break;
        case 15: amap->nodeId = ENUM_node_id_t_NODE_FBP_15; break;
        default:
            AMAP_ASSERT(0 && "amaplib:  unexpected partition ID");
            break;
        }
    }

    void transRAW2PA(const AmapConf *conf, AddressMapV1 *amap, uint32_t l2bypassMode) {
        AmapConf tmpConf = *conf;
        if (l2bypassMode == 1) {
            tmpConf.numPartitions = 1;
            tmpConf.numXbarL2Slices = 4;
        }
        else if (l2bypassMode == 2) {
            tmpConf.numPartitions = 2;
            tmpConf.numXbarL2Slices = 4;
        }

        amap->partition = amap->nodeId >> 1;

        transPadr2PA(&tmpConf, amap);
    }


// Access Counters tulit2 specific defines (Changes to //hw/nvgpu/manuals/pri_fb.ref must be reflected here!)
#define NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MIMC_GRANULARITY_64K                 0x00000000 /* RW--V */
#define NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MIMC_GRANULARITY_2M                  0x00000001 /* RW--V */
#define NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MIMC_GRANULARITY_16M                 0x00000002 /* RW--V */
#define NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MIMC_GRANULARITY_16G                 0x00000003 /* RW--V */
#define NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MOMC_GRANULARITY_64K                 0x00000000 /* RW--V */
#define NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MOMC_GRANULARITY_2M                  0x00000001 /* RW--V */
#define NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MOMC_GRANULARITY_16M                 0x00000002 /* RW--V */
#define NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MOMC_GRANULARITY_16G                 0x00000003 /* RW--V */

    uint32_t galoisActrs(const uint64_t addr) {
        const uint32_t galois[] = {1, 2, 4, 3, 6, 7, 5, 6, 2, 3, 4, 1, 7, 5, 1, 7, 5, 6, 2, 3, 4, 2, 7, 4, 5, 3, 1, 6, 2, 7, 4, 5};
        uint32_t bank = 0;
        for(uint32_t i = 0; i < sizeof(galois)/sizeof(uint32_t); ++i) {
            bank ^= (((addr >> i) & 1) * galois[i]);  
        }
        return bank;
    }

    void calcMimcBank(const AmapConf *conf, const uint64_t page_addr, bool ut, uint32_t granularity, uint32_t * bank) {
        uint64_t map_addr = 0;
        if(conf->numAccCounterBanks != 8) {
            PRINTF(AMAP_ERROR_TAG "number of banks (%d) must be 8\n", conf->numAccCounterBanks);
            AMAP_ASSERT(0);
        }
        map_addr = ((uint32_t)ut << 31) | page_addr;
        switch(granularity) {
            case NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MIMC_GRANULARITY_64K:
                break;
            case NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MIMC_GRANULARITY_2M:
                map_addr >>= 5ull;
                break;
            case NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MIMC_GRANULARITY_16M:
                map_addr >>= 8ull;
                break;
            case NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MIMC_GRANULARITY_16G:
                map_addr >>= 18ull;
                break;
            default:
                PRINTF(AMAP_ERROR_TAG "MIMC Granularity (%d) must be %d-%d\n", granularity,
                       NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MIMC_GRANULARITY_64K, NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MIMC_GRANULARITY_16G);
                AMAP_ASSERT(0);
                break;
        }
        *bank = galoisActrs(map_addr);
    }

    void calcMomcBank(const AmapConf *conf, const uint64_t page_addr, uint32_t granularity, uint32_t * bank) {
        uint64_t map_addr = 0;
        if(conf->numAccCounterBanks != 8) {
            PRINTF(AMAP_ERROR_TAG "number of banks (%d) must be 8\n", conf->numAccCounterBanks);
            AMAP_ASSERT(0);
        }
        map_addr = page_addr;
        switch(granularity) {
            case NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MOMC_GRANULARITY_64K:
                break;
            case NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MOMC_GRANULARITY_2M:
                map_addr >>= 5ull;
                break;
            case NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MOMC_GRANULARITY_16M:
                map_addr >>= 8ull;
                break;
            case NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MOMC_GRANULARITY_16G:
                map_addr >>= 18ull;
                break;
            default:
                PRINTF(AMAP_ERROR_TAG "MIMC Granularity (%d) must be %d-%d\n", granularity,
                       NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MOMC_GRANULARITY_64K, NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MOMC_GRANULARITY_16G);
                AMAP_ASSERT(0);
                break;
        }
        *bank = galoisActrs(map_addr);
    }

#undef NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MIMC_GRANULARITY_64K
#undef NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MIMC_GRANULARITY_2M
#undef NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MIMC_GRANULARITY_16M
#undef NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MIMC_GRANULARITY_16G
#undef NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MOMC_GRANULARITY_64K
#undef NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MOMC_GRANULARITY_2M 
#undef NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MOMC_GRANULARITY_16M
#undef NV_PFB_NISO_ACCESS_COUNTER_CONFIG_MOMC_GRANULARITY_16G
// End Access Counters


    void transPA2ECCInj(const AmapConf *conf, AddressMapV1 *amap) {
        transPA2RBC(conf, amap);
        if (bits(31, 5, amap->EccErrInjection4BOffset)) {
            PRINTF_ERROR(AMAP_ERROR_TAG "Offset larger than 4B: %d\n", amap->EccErrInjection4BOffset);
            AMAP_ASSERT(0);
        }
        amap->ECC_ERR_INJECTION_ADDR = 0;
        //if (conf->numDRAMPseudoChannels == 2) {
        //    PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_COL, ((amap->column / 8) << 1)); // Bug 1596224
        //} else {
            PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_COL, (amap->column / 8));
        //}
        PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_PC, amap->pseudoChannel);
        uint64_t tmpRow = amap->row;
        uint32_t tmpBank = amap->bank;
        uint32_t tmpRank = 0;
        if (conf->HBMRankEnable) {
            if (conf->numHBMBanks == 16) {
                tmpRank = (uint32_t)bit(0, amap->extBank);
            }
            else {
                tmpRank = (uint32_t)bit(3, amap->bank);
                tmpBank = (uint32_t)bits(2, 0, amap->bank);
            }
        }
        PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_ROW, tmpRow);
        PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_BANK, tmpBank);
        PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_EXTBANK, tmpRank);
        amap->ECC_CONTROL_WRITE_KILL_PTR0 = ((uint32_t)bits(2, 0, amap->column) * 32) | amap->EccErrInjection4BOffset;
    }

    //Todo Fix this function
    void transPA2ECCAddr(const AmapConf *conf, AddressMapV1 *amap) {
        transPA2RBC(conf, amap);
        if (bits(31, 5, amap->EccErrInjection4BOffset)) {
            PRINTF_ERROR(AMAP_ERROR_TAG "Offset larger than 4B: %d\n", amap->EccErrInjection4BOffset);
            AMAP_ASSERT(0);
        }
        
        uint32_t col_in_bits = (amap->column << 5) | amap->EccErrInjection4BOffset;
        //if (conf->numDRAMPseudoChannels == 2) {
        //    //HBM2 mode, handle the COL[5] bit specially
        //    //Insert a new bit as COL[5] and make it 0
        //    col_in_bits = ((col_in_bits >> 8) << 9) | (uint32_t)bits(7, 0, col_in_bits);
        //}

        uint32_t addr_col = (col_in_bits >> (conf->dramColBits + 5 - 11 - (conf->numDRAMPseudoChannels == 2 ? 1 : 0)));
        uint32_t addr_ext_col = (uint32_t)bits(conf->dramColBits + 5 - 11 - 1 - (conf->numDRAMPseudoChannels == 2 ? 1 : 0), 0, col_in_bits);

        amap->ECC_ADDR = 0;
        PACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_COL, addr_col);
        uint64_t tmpRow = amap->row;
        uint32_t tmpBank = amap->bank;
        uint32_t tmpRank = 0;
        if (conf->HBMRankEnable) {
            if (conf->numHBMBanks == 8) {
                tmpRank = (uint32_t)bit(3, amap->bank);
                tmpBank = (uint32_t)bits(2, 0, amap->bank);
            }
            else {
                tmpRank = (uint32_t)bit(0, amap->extBank);
            }
        }
        PACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_ROW, tmpRow);
        PACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_BANK, tmpBank);
        amap->ECC_ADDR_EXT = 0;
        PACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_COL, addr_ext_col);
        PACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_PSEUDO_CHANNEL, amap->pseudoChannel);
        PACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_EXTBANK, tmpRank);
    }

    void transECCAddr2PA(const AmapConf *conf, AddressMapV1 *amap) {
        uint32_t addr_col = UNPACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_COL);
        uint32_t addr_ext_col = UNPACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_COL);
        uint32_t col_in_bits = ((uint32_t)bits(10, 0, addr_col) << (conf->dramColBits + 5 - 11 - (conf->numDRAMPseudoChannels == 2 ? 1 : 0))) | (uint32_t)bits(conf->dramColBits + 5 - 11 - 1 - (conf->numDRAMPseudoChannels == 2 ? 1 : 0), 0, addr_ext_col);

        //if (conf->numDRAMPseudoChannels == 2) {
        //    //HBM2 mode, handle the COL[5] bit specially
        //    if(bit(8, col_in_bits)) {
        //        PRINTF_ERROR(AMAP_ERROR_TAG "COL[5] should be 0 in HBM2 mode, ECC_ADDR_COL %d\n", addr_col);
        //        AMAP_ASSERT(0);
        //    }
        //    //Remove COL[5] bit
        //    col_in_bits = ((col_in_bits >> 9) << 8) | (uint32_t)bits(7, 0, col_in_bits);
        //}

        amap->row = UNPACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_ROW);
        amap->bank = UNPACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_BANK);
        amap->pseudoChannel = UNPACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_PSEUDO_CHANNEL);
        amap->extBank = UNPACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_EXTBANK);
        amap->column = (col_in_bits >> 5);//Convert bits to 4B aligned
        amap->EccErrInjection4BOffset = (uint32_t)bits(4, 0, col_in_bits);

        if (conf->HBMRankEnable) {
            if (conf->numHBMBanks == 8) {
                amap->bank = (uint32_t)((bit(0, amap->extBank) << 3) | bits(2, 0, amap->bank));
                amap->extBank = 0;
            }
        }

        transRBC2PA(conf, amap);
    }

    void transCBC (const AmapConf *conf, AddressMapV1 *amap) {
        transCBCTrc (conf, amap);
        
        uint64_t ByteOffset = 0;
        
        ByteOffset = (amap->compTagLine * conf->GOBsPerComptagLinePerSlice * 2) + (((amap->padr % GOB_SIZE) >> 1) % (conf->GOBsPerComptagLinePerSlice * 2)); // right shift 2 because m_padr is 128B aligned
        amap->cbcSector = (uint32_t) ((ByteOffset % 128) / 32);
        amap->cbcWord = (uint32_t) ((ByteOffset % 32) / 4);
        amap->cbcByte = (uint32_t) (ByteOffset % 4);
        // calculate ramif for CBC
        transCBC2Ramif(conf, amap);
        // calculate PA for CBC
        transCBC2PA(conf, amap);
        return;
    }
    void transCBCTrc (const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t ByteOffset = 0;

        if (!conf->cbcConfigured) {
            PRINTF(AMAP_ERROR_TAG "CBC calculation without config CBC first.\n");
        }

        ByteOffset = (amap->compTagLine * conf->GOBsPerComptagLinePerSlice * 2) + (((amap->padr % GOB_SIZE) >> 1) % (conf->GOBsPerComptagLinePerSlice * 2)); // right shift 2 because m_padr is 128B aligned
          uint64_t PadrOffset = ByteOffset >> 7;
          if (conf->numXbarL2Slices == 4) {
             amap->cbcPadr = (conf->cbcBase << 2) + PadrOffset; // CBC base is 2KB aligned. In slice it is 512B aligned because 4 slices per partition
         }
         else {
             amap->cbcPadr = (conf->cbcBase << 3) + PadrOffset; // CBC base is 2KB aligned. In slice it is 1KB aligned because 2 slices per partition
         }
          amap->GOBs_per_comptagline_per_slice = conf->GOBsPerComptagLinePerSlice;
          amap->ComptaglinesPerCacheline = conf->comptagLinesPerCacheLine;
        return;
    }
    
    void calcBackingStore (const AmapConf *conf, AddressMapV1 *amap) {
        // Only need the GOBs_per_comptagline_per_slice for backing store calculation.
        transCBC(conf, amap);
        uint32_t actualSize = ((uint32_t)CEILING_DIV(amap->GOBs_per_comptagline_per_slice * amap->maxNumCompTagLines, conf->cbcLineSize)) *
                                conf->cbcLineSize * conf->numXbarL2Slices * conf->numPartitions;
        // Make it to cover whole 64KB page.
        amap->BackingStoreSize = ((actualSize >> 16) + 1) << 16;
    }

    void calcComptaglineLimitFromBS(const AmapConf *conf, AddressMapV1 *amap) {
        // Only need the GOBs_per_comptagline_per_slice for backing store calculation.
        transCBC(conf, amap);
        //
        // This order of calculation is desired. A page is shared by all the 
        // slices. The actual used backing store must be multiple of 
        // (CBC_line_size * total_num_slices). Use partial CBC line at the end 
        // of backing store is not supported in HW. Hence, we perform the 
        // FLOOR_DIV() first and then multiply it by CBC_line_size to calculate 
        // the useful backing store size per slice.
        //
        amap->maxNumCompTagLines = (uint32_t)(FLOOR_DIV(amap->BackingStoreSize, conf->cbcLineSize * conf->numXbarL2Slices * conf->numPartitions) *
                                    conf->cbcLineSize / amap->GOBs_per_comptagline_per_slice);
    }

    void transCBC2Ramif (const AmapConf *conf, AddressMapV1 *amap) {
        AddressMapV1 Gplit3CBCMap;
        Gplit3CBCMap.pteKind = PTE_KIND_PITCH;
        Gplit3CBCMap.pageSize = amap->pageSize;
        Gplit3CBCMap.aperture = amap->aperture;
        Gplit3CBCMap.partition = amap->partition;
        Gplit3CBCMap.slice = amap->slice;
        Gplit3CBCMap.padr = amap->cbcPadr;
        Gplit3CBCMap.l2SectorMask = (1 << amap->cbcSector);
        Gplit3CBCMap.l2Offset = amap->cbcByte + (amap->cbcWord * 4);
        transPadr2RBC(conf, &Gplit3CBCMap);
        amap->cbcRamif = Gplit3CBCMap.ramif;
    }

    void transCBC2PA (const AmapConf *conf, AddressMapV1 *amap) {
        AddressMapV1 Gplit3CBCMap;
        Gplit3CBCMap.pteKind = PTE_KIND_PITCH;
        Gplit3CBCMap.pageSize = amap->pageSize;
        Gplit3CBCMap.aperture = amap->aperture;
        Gplit3CBCMap.partition = amap->partition;
        Gplit3CBCMap.slice = amap->slice;
        Gplit3CBCMap.padr = amap->cbcPadr;
        Gplit3CBCMap.l2SectorMask = (1 << amap->cbcSector);
        Gplit3CBCMap.l2Offset = amap->cbcByte + (amap->cbcWord * 4);
        transPadr2PA(conf, &Gplit3CBCMap);
        amap->cbcPa = Gplit3CBCMap.pa;
    }

    void transPFSet256(const AmapConf *conf, AddressMapV1 *amap) {
        if (!conf->pfConfigured) {
            PRINTF(AMAP_ERROR_TAG "Probe Filter calculation without config PF first.\n");
        }

        // Galois Swizzle
        // FFT ranking, score, 24 randoms
        // 0, 3.78199, 34, 17, 206, 103, 245, 188, 94, 47, 209, 174, 87, 237, 176, 88, 44, 22, 11, 195, 167, 149, 140, 70, 35, 215
        const int num_swizzle_bits = 24;
        uint32_t galois[24] = { 34, 17, 206, 103, 245, 188, 94, 47, 209, 174, 87, 237, 176, 88, 44, 22, 11, 195, 167, 149, 140, 70, 35, 215 };

        uint32_t pfset_swizzle = 0;

        int i = 0;
        uint32_t pfset = 0;

        // shift down by pfsets + pf cacheline size
        amap->PFTag = amap->padr >> (conf->pfNumSetsBits + conf->numL2LinesPerPFLineBits);
        // generate swizzle
        for (i = 0; i < num_swizzle_bits; ++i){
            pfset_swizzle = (uint32_t)(pfset_swizzle ^ (((amap->PFTag >> i) & 1)*galois[i]));
        }

        pfset = (uint32_t)bits(conf->pfNumSetsBits - 1, 0, amap->padr >> conf->numL2LinesPerPFLineBits);
        amap->PFSet = pfset ^ pfset_swizzle;
    }

    void reversePFSet256(const AmapConf *conf, AddressMapV1 *amap) {
        if (!conf->pfConfigured) {
            PRINTF(AMAP_ERROR_TAG "Probe Filter calculation without config PF first.\n");
        }

        // Galois Swizzle
        // FFT ranking, score, 24 randoms
        // 0, 3.78199, 34, 17, 206, 103, 245, 188, 94, 47, 209, 174, 87, 237, 176, 88, 44, 22, 11, 195, 167, 149, 140, 70, 35, 215
        const int num_swizzle_bits = 24;
        uint32_t galois[24] = { 34, 17, 206, 103, 245, 188, 94, 47, 209, 174, 87, 237, 176, 88, 44, 22, 11, 195, 167, 149, 140, 70, 35, 215 };

        uint32_t pfset_swizzle = 0;

        int i = 0;

        // generate swizzle
        for (i = 0; i < num_swizzle_bits; ++i){
            pfset_swizzle = (uint32_t)(pfset_swizzle ^ (((amap->PFTag >> i) & 1)*galois[i]));
        }

        uint32_t pfset = amap->PFSet ^ pfset_swizzle;

        amap->padr = (amap->PFTag << (conf->pfNumSetsBits + conf->numL2LinesPerPFLineBits)) | (pfset << conf->numL2LinesPerPFLineBits);
    }

    void transPFSet(const AmapConf *conf, AddressMapV1 *amap) {
        switch (conf->pfNumSets) {
            case 256:
                transPFSet256(conf, amap);
                break;
            default:
                PRINTF(AMAP_ERROR_TAG "Invalid L2 sets: %d\n", conf->numL2Sets);
                AMAP_ASSERT(0);
        }
    }

    void reversePFSet(const AmapConf *conf, AddressMapV1 *amap) {
        switch (conf->pfNumSets) {
            case 256:
                reversePFSet256(conf, amap);
                break;
            default:
                PRINTF(AMAP_ERROR_TAG "Invalid L2 sets: %d\n", conf->numL2Sets);
                AMAP_ASSERT(0);
        }
    }

    void transFBin2PA(const AmapConf *conf, AddressMapV1 *amap) {
        reversefbpadr2padr(conf, amap);
        transPadr2PA(conf, amap);
    }

    void addFBRawInToDRAM(const AmapConf *conf, AddressMapV1 *amap) {
        if (!((amap->pteKind == PTE_KIND_PITCH) || (amap->pteKind == PTE_KIND_PITCH_NO_SWIZZLE) || (amap->pteKind == PTE_KIND_BLOCKLINEAR_GENERIC))) {
            reverseRBC2XBar(conf, amap);
            if ((amap->padr & 1) == 0) {
                switch (amap->l2Sector) {
                case 0:
                    amap->l2Sector = 1;
                    break;
                case 1:
                    amap->l2Sector = 0;
                    break;
                    // no change to sector 2 and 3
                }
            }
            else {
                switch (amap->l2Sector) {
                case 0:
                    amap->l2Sector = 3;
                    break;
                case 1:
                    amap->l2Sector = 2;
                    break;
                case 2:
                    amap->l2Sector = 0;
                    break;
                case 3:
                    amap->l2Sector = 1;
                    break;
                }
            }
            amap->l2SectorMask = 1 << amap->l2Sector;
            transPadr2RBC(conf, amap);
        }
    }

    void removeFBRawFromDRAM(const AmapConf *conf, AddressMapV1 *amap) {
        if (!((amap->pteKind == PTE_KIND_PITCH) || (amap->pteKind == PTE_KIND_PITCH_NO_SWIZZLE) || (amap->pteKind == PTE_KIND_BLOCKLINEAR_GENERIC))) {
            reverseRBC2XBar(conf, amap);
            if ((amap->padr & 1) == 0) {
                switch (amap->l2Sector) {
                case 0:
                    amap->l2Sector = 1;
                    break;
                case 1:
                    amap->l2Sector = 0;
                    break;
                    // no change to sector 2 and 3
                }
            }
            else {
                switch (amap->l2Sector) {
                case 0:
                    amap->l2Sector = 2;
                    break;
                case 1:
                    amap->l2Sector = 3;
                    break;
                case 2:
                    amap->l2Sector = 1;
                    break;
                case 3:
                    amap->l2Sector = 0;
                    break;
                }
            }
            amap->l2SectorMask = 1 << amap->l2Sector;
            transPadr2RBC(conf, amap);
        }
    }

    // Anchor mapping. This is very simple address manipulation and output will overwrite input in the amap structure.
    void transAnchor(const AmapConf *conf, AddressMapV1 *amap) {
        const uint64_t gmk_padr_mask[8] = { 0,1,0,1,2,3,2,3 };
        const uint32_t gmk_slice_mask[8] = { 0,0,1,1,0,0,1,1 };
        const uint64_t z64_padr_mask[8] = { 0,1,2,3,0,1,2,3 };
        const uint32_t z64_slice_mask[8] = { 0,0,0,0,1,1,1,1 };

        if (amap->pteKind == PTE_KIND_BLOCKLINEAR_Z64) {
            amap->padr = amap->padr ^ z64_padr_mask[amap->offset >> 7];
            amap->slice = amap->slice ^ z64_slice_mask[amap->offset >> 7];
        }
        else {
            amap->padr = amap->padr ^ gmk_padr_mask[amap->offset >> 7];
            amap->slice = amap->slice ^ gmk_slice_mask[amap->offset >> 7];
        }
    }

    int32_t nvlink_id(uint64_t addr, uint32_t nvlink_cnt, uint32_t data) {
        int32_t virtual_link_id = 0;
        switch (nvlink_cnt) {
        case 0:
            // output to pcie
            virtual_link_id = -1;
            break;
        case 1:
            virtual_link_id = 0;
            break;
        case 2:
            // Yuck, but we have to do a full swizzle here.
            // We're not even allowed to use the slice bit.
            // Number of swizzle bits are negotiable.
            // addr = physical address
        {
            // Galois Swizzle
            const int32_t num_swizzle_bits = 28;

            uint32_t galois[28] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

            uint64_t upper_address = addr >> 12;
            // generate swizzle
            uint32_t swizzle = 0;
            for (int32_t i = 0; i<num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
            }
            virtual_link_id = (int32_t)(bit(8, addr) ^ swizzle);
        }
        break;
        case 3:
            // with modulo 3 I can punt on swizzling and not have problems with power of 2.
            virtual_link_id = (int32_t)(bits(32, 8, addr) % 3);
            break;
        case 4:
        {
            // Number of swizzle bits are negotiable.
            // addr = physical address

            // Galois Swizzle
            const int32_t num_swizzle_bits = 28;

            uint32_t galois[num_swizzle_bits] = { 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1 };

            uint64_t upper_address = addr >> 12;
            // generate swizzle
            uint32_t swizzle = 0;
            for (int32_t i = 0; i<num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
            }
            virtual_link_id = (int32_t)(bits(9, 8, addr) ^ swizzle);
        }
        break;
        case 5:
        {
            // with modulo 3 I can punt on swizzling and not have problems with power of 2.
            const int32_t num_swizzle_bits = 32;

            uint32_t galois[num_swizzle_bits] = { 1, 2, 4, 8, 3, 6, 12, 8, 15, 14, 11, 7, 15, 5, 12, 8, 6, 13, 2, 8, 6, 7, 4, 15, 6, 12, 11, 5, 10, 7, 14, 5 };
            // 1, 2, 4, 8, 3, 6, 12, 8, 15, 14, 11, 7, 15, 5, 12, 8, 6, 13, 2, 8, 6, 7, 4, 15, 6, 12, 11, 5, 10, 7, 14, 5, 4, 9, 10, 8,

            uint64_t upper_address = addr >> 8;
            // generate swizzle
            uint32_t swizzle = 0;
            for (int32_t i = 0; i<num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 0x1)*galois[i]);
            }
            virtual_link_id = (int32_t)((((upper_address >> 4) << 4) | swizzle) % 5);
        }
        break;
        case 6: {
            // with modulo 3 I can punt on swizzling and not have problems with power of 2.
            const int32_t num_swizzle_bits = 32;

            uint32_t galois[num_swizzle_bits] = { 1, 2, 4, 3, 6, 7, 3, 6, 4, 5, 6, 1, 5, 6, 1, 5, 7, 4, 2, 3, 6, 1, 5, 7, 1, 2, 7, 3, 5, 4, 6, 5 }; // , 2, 6, 7
            uint64_t upper_address = addr >> 8;
            // generate swizzle
            uint32_t swizzle = 0;
            for (int32_t i = 0; i<num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 0x1)*galois[i]);
            }
            virtual_link_id = (int32_t)((((upper_address >> 3) << 3) | swizzle) % 6);
        }
                break;
        default:
            PRINTF(AMAP_ERROR_TAG "Invalid nvlink count: %d\n", nvlink_cnt);
            AMAP_ASSERT(0);
        }

        // map virtual to physical using table
        uint32_t link_mask = data;

        uint32_t link_table[32];
        int32_t i = 0;
        int32_t j = 0;
        while (link_mask) {
            if (link_mask & 1) {
                link_table[i] = j;
                ++i;
            }
            link_mask = link_mask >> 1;
            ++j;
        }

        if (virtual_link_id == -1)
            // use PCIE
            return -1;
        else
            return link_table[virtual_link_id];
        //return virtual_link_id;
    }

    const char* aperture_string(enum AmapAperture _aperture) {
        switch (_aperture) {
            case APERTURE_LOCAL: return "VIDMEM"; break;
            case APERTURE_SYSTEM: return "SYSMEM"; break;
            case APERTURE_PEER: return "PEER"; break;
            default:
                                return "APERTURE_ERROR";
        }
    }

    const char* kind_string(enum AmapPteKind _kind) {
        switch (_kind) {
            case PTE_KIND_PITCH: return "PITCH"; break;
            case PTE_KIND_BLOCKLINEAR_GENERIC: return "BLOCKLINEAR"; break;
            case PTE_KIND_BLOCKLINEAR_Z64: return "Z64"; break;
            case PTE_KIND_PITCH_NO_SWIZZLE: return "PITCH_NO_SWIZZLE"; break;
            default:
                                            return "KIND_ERROR";
        }
    }

    const char* pagesize_string(enum AmapPageSize _pagesize) {
        switch (_pagesize) {
            case PAGESIZE_4K: return "4K"; break;
            case PAGESIZE_64K: return "64K"; break;
            case PAGESIZE_128K: return "128K"; break;
            default:
                                return "PAGESIZE_ERROR";
        }
    }

    void debugAmap (const AmapConf *conf, AddressMapV1 *amap, const char *caller) {
#if DEBUG_MODE==1
        PRINTF(("\n==========================================================================\n"));
        PRINTF(AMAP_INFO_TAG "Called function: %s\n", caller);
        PRINTF(AMAP_INFO_TAG "Aperture = %s\n", aperture_string(amap->aperture));
        PRINTF(AMAP_INFO_TAG "Kind = %s\n", kind_string(amap->pteKind));
        PRINTF(AMAP_INFO_TAG "PageSize = %s\n", pagesize_string(amap->pageSize));
        PRINTF(AMAP_INFO_TAG "PA = 0X%016llx\n", amap->pa);
        PRINTF(AMAP_INFO_TAG "PAKS = 0X%016llx\n", amap->paks);
        PRINTF(AMAP_INFO_TAG "partition interleave = %d\n", conf->partitionInterleave);
        PRINTF(AMAP_INFO_TAG "Q = 0X%016llx, R = 0X%016x, O = 0X%016x\n", amap->quotient, amap->remainder, amap->offset);
        PRINTF(AMAP_INFO_TAG "Partition = %d\n", amap->partition);
        PRINTF(AMAP_INFO_TAG "Slice = %d\n", amap->slice);
        PRINTF(AMAP_INFO_TAG "L2addrin = 0X%016llx\n", amap->l2addrin);
        PRINTF(AMAP_INFO_TAG "L2Sector = 0X%016llx L2Sector_Msk = 0x%x\n", amap->l2Sector, amap->l2SectorMask);
        PRINTF(AMAP_INFO_TAG "Padr = 0X%016llx\n", amap->padr);
        PRINTF(AMAP_INFO_TAG "fb_padr = 0X%016llx\n", amap->fbPadr);
        PRINTF(AMAP_INFO_TAG "Subp = %d, Row = 0X%016llx, Bank = %d, Column = 0X%016x, PC = %d\n", amap->subPartition, amap->row, amap->bank, amap->column, amap->pseudoChannel);
        PRINTF(AMAP_INFO_TAG "ramif = 0X%016llx\n", amap->ramif);
        //PRINTF(AMAP_INFO_TAG "CBCTag = 0X%016llx, CBCPadr = 0X%016llx, CBCRamif = 0X%016llx, CBCPA= 0X%016llx\n", amap->cbcTag, amap->cbcPadr, amap->cbcRamif, amap->cbcPhysAddr);
#endif
    }


    void configAmapPartitions(AmapConf *tulit2Conf, uint32_t numPartitions) {
        tulit2Conf->numPartitions   = numPartitions;
        computePartitionInterleave(tulit2Conf);
    }

    void configAmapL2Slices(AmapConf *tulit2Conf, uint32_t numL2Slices) {
        tulit2Conf->numXbarL2Slices = numL2Slices;
    }

    void configAmapL2Sectors(AmapConf *tulit2Conf, uint32_t numL2Sectors) {
        tulit2Conf->numL2Sectors = numL2Sectors;
        switch (numL2Sectors) {
        case 4:
            tulit2Conf->numL2LineSizeBits = 7;
            break;
        case 8:
            tulit2Conf->numL2LineSizeBits = 8;
            break;
        default:
            PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of l2 sectors: %d\n", numL2Sectors);
            AMAP_ASSERT(0);
            break;
        }
    }

        void configAmapL2Sets(AmapConf *conf, uint32_t numL2Sets) {
            conf->numL2Sets = numL2Sets;
            switch (numL2Sets) {
            case 48:
                conf->numL2SetsBits = 5;
                break;
            case 64:
                conf->numL2SetsBits = 6;
                break;
            case 128:
                conf->numL2SetsBits = 7;
                break;
            case 256:
                conf->numL2SetsBits = 8;
                break;
            case 512:
                conf->numL2SetsBits = 9;
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of l2 sectors: %d\n", numL2Sets);
                AMAP_ASSERT(0);
                break;
            }
        }

    void configAmapDramBanks(AmapConf *tulit2Conf, uint32_t numDramBanks) {
        tulit2Conf->numDramBanks = numDramBanks;
        computeDramBankBits(tulit2Conf);
    }

    void configAmapExtDramBanks(AmapConf *tulit2Conf, uint32_t numExtDramBanks) {
        tulit2Conf->numExtDRAMBanks = numExtDramBanks;
        computeDramExtBankBits(tulit2Conf);
    }

    void configAmapDramPageSize(AmapConf *tulit2Conf, uint32_t dramPageSize) {
        tulit2Conf->dramPageSize = dramPageSize;
        computeDramColBits(tulit2Conf);
    }

    void configAmapPseudoChannels(AmapConf *tulit2Conf, uint32_t numPseudoChannels) {
        tulit2Conf->numDRAMPseudoChannels = numPseudoChannels;
        computeDramPseudoChannelBits(tulit2Conf);
    }

    void configAmap2PasPerFb(AmapConf *tulit2Conf, bool b2PAsPerFb) {
        tulit2Conf->is2PAsPerFB = b2PAsPerFb;
        AMAP_ASSERT(!((tulit2Conf->isBalancedLTCFS == true) && (tulit2Conf->is2PAsPerFB == true)));
    }

    void configBalancedLTCFS(AmapConf *tulit2Conf, bool bBalanceLTCFS) {
        tulit2Conf->is2PAsPerFB = bBalanceLTCFS;
        //AMAP_ASSERT(!((tulit2Conf->isBalancedLTCFS == true) && (tulit2Conf->is2PAsPerFB == true)));
        tulit2Conf->isBalancedLTCFS = bBalanceLTCFS;
    }

    void configAmapDramRanks(AmapConf *tulit2Conf, bool bdualRank, uint32_t numBanksPerRank) {
        tulit2Conf->HBMRankEnable = bdualRank;
        tulit2Conf->numHBMBanks = numBanksPerRank;
        if (bdualRank && numBanksPerRank == 16) {
            tulit2Conf->numExtDRAMBanks = 1;
        }
        else {
            tulit2Conf->numExtDRAMBanks = 0;
        }
        computeDramExtBankBits(tulit2Conf);
    }

    void configAmapEccOn(AmapConf *tulit2Conf, bool bEccOn) {
        tulit2Conf->isECCOn = bEccOn;
    }

    void configAmapEccPageSize(AmapConf *tulit2Conf, uint32_t eccPageSize) {
        tulit2Conf->eccPageSize = eccPageSize;
        tulit2Conf->ltcLinesPerPage = tulit2Conf->eccPageSize / (1 << tulit2Conf->numL2LineSizeBits);  // 128 should be replaced with a proper line size

        uint32_t line_size_check_bits = (1 << tulit2Conf->numL2LineSizeBits) + 8;
        tulit2Conf->eccLinesPerPage = tulit2Conf->eccPageSize / line_size_check_bits;
    }

    void configAmapFBHubPorts(AmapConf *tulit2Conf, uint32_t numFBHubPorts, uint32_t numAccCounterBanks) {
        tulit2Conf->numFBHubPorts = numFBHubPorts;
        tulit2Conf->numAccCounterBanks = numAccCounterBanks;
    }

} //namespace tulit2
#ifdef USE_LOCAL_AMAPLIB
}
#endif

