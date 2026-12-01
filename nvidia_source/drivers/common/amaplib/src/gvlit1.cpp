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

#include "gvlit1.h"

#define PA_MSB 39
#define NUM_GALOIS_BANK_SWIZZLE_BITS 17
#define NUM_GALOIS_PSEUDO_CHANNEL_SWIZZLE_BITS 25
#define RAMIF_ADDR_PART_BITS 36
#define GOB_SIZE 512

#ifdef USE_LOCAL_AMAPLIB
namespace AMAPLIB_HW {
#endif
namespace gvlit1 {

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


    void computePartitionInterleave (AmapConf *gvlit1Conf) {
        if (gvlit1Conf->numXbarL2Slices == 4) {// gv100
            //gvlit1Conf->partitionInterleave = (gvlit1Conf->is2PAsPerFB ? 4096 : 2048);
            gvlit1Conf->partitionInterleave = 4096;
        }
        else { // 2 slice, not gv100 POR.
            gvlit1Conf->partitionInterleave = 2048;
        }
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
        PRINTF(AMAP_INFO_TAG "litter name = GVLIT1\n");
        PRINTF(AMAP_INFO_TAG "num of partition = %d\n", conf->numPartitions);
        PRINTF(AMAP_INFO_TAG "num of sub partition = %d\n", conf->numSubps);
        PRINTF(AMAP_INFO_TAG "num of L2 slices = %d\n", conf->numXbarL2Slices);
        PRINTF(AMAP_INFO_TAG "num of L2 sets = %d\n", conf->numL2Sets);
        PRINTF(AMAP_INFO_TAG "num of DRAM banks = %d\n", conf->numDramBanks);
        PRINTF(AMAP_INFO_TAG "num of DRAM ExtBanks = %d\n", conf->numExtDRAMBanks);
        PRINTF(AMAP_INFO_TAG "DRAM page size = %d\n", conf->dramPageSize);
        PRINTF(AMAP_INFO_TAG "num of pseudo channels = %d\n", conf->numDRAMPseudoChannels);
        PRINTF(AMAP_INFO_TAG "2 partitions per FB = %d\n", conf->is2PAsPerFB);
        PRINTF(AMAP_INFO_TAG "ECC On = %d\n", conf->isECCOn);
        PRINTF(AMAP_INFO_TAG "HBM Dual rank On = %d\n", conf->HBMRankEnable);
        PRINTF(AMAP_INFO_TAG "num HBM banks in rank = %d\n", conf->numHBMBanks);
    }

    void configAmap(const ConfParamsV1 *conf_ptr, AmapConf *gvlit1Conf) {

        gvlit1Conf->numPartitions   = conf_ptr->numPartitions;
        gvlit1Conf->numXbarL2Slices = conf_ptr->numSlices;
        gvlit1Conf->numDramBanks    = conf_ptr->numBanks;
        gvlit1Conf->numExtDRAMBanks = conf_ptr->numExtBanks;
        gvlit1Conf->dramPageSize    = conf_ptr->dramPageSize;
        gvlit1Conf->numDRAMPseudoChannels = conf_ptr->numPseudoChannels;
        gvlit1Conf->is2PAsPerFB     = conf_ptr->b2PAsPerFb;

        gvlit1Conf->isECCOn = conf_ptr->isECCOn;

        // HBM rank configs. Only for ECC register encoding and decoding
        gvlit1Conf->HBMRankEnable = false;
        gvlit1Conf->numHBMBanks = 0;

        //// Set ext_bank when in dual rank 16 bank case
        //if (conf_ptr->HBMDualRankEnable && (conf_ptr->numHBMRankBanks == 16)) {
        //    gvlit1Conf->numExtDRAMBanks = 1;
        //}

        // Hardcoded config
        gvlit1Conf->numL2Sets = 48;
        gvlit1Conf->numL2SetsBits = 5;
        gvlit1Conf->fbDataBusWidth = 32;
        gvlit1Conf->numL2Sectors = 4;
        gvlit1Conf->numL2LineSizeBits = 7;
        gvlit1Conf->numL2Banks = 4;
        gvlit1Conf->l2BankSwizzleSetting = true;
        gvlit1Conf->numSubps = 2;

        computePartitionInterleave(gvlit1Conf);
        computeDramBankBits(gvlit1Conf);
        computeDramExtBankBits(gvlit1Conf);
        computeDramPseudoChannelBits(gvlit1Conf);
        computeDramColBits(gvlit1Conf);
        SetEccPageSize(gvlit1Conf);

        // Mark cbc and pf not configured
        gvlit1Conf->cbcConfigured = false;
        gvlit1Conf->pfConfigured = false;

        gvlit1Conf->numFBHubPorts = 0;
        gvlit1Conf->numAccCounterBanks = 0;
        gvlit1Conf->newPitchSwizzle = false;

        //printAmapConf(gvlit1Conf);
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
        // because we have partition interleave (div 4KB). Each partition is going to have num of GOBs in multiple of 8
        gobs_per_comptagline  = (uint32_t)((CEILING_DIV((64 / 4), conf->numPartitions)) * 8);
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
       
        temp = (bits(PA_MSB, 15, PA_value) << 15) |
            (bits(13, 10, PA_value) << 11) |
            // 2K column bit
            (bit(14, PA_value) << 10) |
            // slice0
            (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3 || conf->numXbarL2Slices == 1) ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(13, PA_value) ^ bit(0, amap->swizzle)) << 9) |
            bits(8, 0, PA_value);

        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts2(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;
       
        temp = (bits(PA_MSB, 15, PA_value) << 15) |
            (bits(13, 11, PA_value) << 12) |
            // subpartition
            // It's a judgment call whether to include bit<15>(PA_value), need to run perf compares
            // ((bit<10>(PA_value) ^ bit<1>(amap->swizzle) ^ bit<13>(PA_value)) << 11) |
            ((bit(10, PA_value) ^ bit(1, amap->swizzle) ^ bit(13, PA_value) ^ bit(15, PA_value)) << 11) |
            // 2K column bit
            (bit(14, PA_value) << 10) |
            // slice0
            (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3) ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(14, PA_value) ^ bit(0, amap->swizzle)) << 9) |
            bits(8, 0, PA_value);

        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts3(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;
      

        // Swizzling above 4KB must be identical for blocklinear, pitch.
        // This means bit 12 and up must be swizzled identically, manicured and Galois.
        // I'm swizzling bits [12:11] here because swizzling all partition bits together results in better swizzling.
        temp = (bits(PA_MSB, 15, PA_value) << 15) |
            ((bits(13, 12, PA_value)) << 13) |
            // part
            ((bit(11, PA_value) ^ bit(2, amap->swizzle)) << 12) |
            // supb
            ((bit(10, PA_value) ^ bit(1, amap->swizzle)) << 11) |
            (bit(14, PA_value) << 10) |
            // slice0
            (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3) ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(14, PA_value) ^ bit(0, amap->swizzle)) << 9) |
            bits(8, 0, PA_value);
        //cout << "commoncalc_paks_part3 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts4(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->lower;
            //AMAP_INFO_TAG PRINTF(("input pavalue = 0x%x\n", PA_value));
            uint64_t temp = 0;
          
            temp = (bits(PA_MSB,15, PA_value) << 15) |
                (bit(13, PA_value) << 14) |
                // FB_part 1
                ((bit(11, PA_value) ^ bit(2, amap->swizzle) ^ bit(13, PA_value)) << 13) |
                // FB part 0
                ((bit(10, PA_value) ^ bit(1, amap->swizzle) ^ bit(15, PA_value)) << 12) |
                // slice 1
                ((bit(12, PA_value) ^ bit(3, amap->swizzle) ^ bit(10, PA_value) ^ bit(13, PA_value) ^ bit(16, PA_value)) << 11) |            
                // 2K column bit
                (bit(14, PA_value) << 10) |
                // slice0
                ((bit(9, PA_value) ^ bit(14, PA_value) ^ bit(0, amap->swizzle)) << 9) |
                    bits(8,0, PA_value);
            //cout << "commoncalc_paks_part4 swizzle=0x" << std::hex << amap->swizzle << " PAKS=0x" << temp << endl;
            amap->paks = temp;
            //AMAP_INFO_TAG PRINTF(("calParts4 get paks 0x%x, swizzle=0x%x, PAMSB=%d\n", amap->paks, amap->swizzle, PA_MSB));
            return;
        } else {
            uint64_t PA_value = amap->lower;
            uint64_t temp = 0;
          
            temp = (bits(PA_MSB, 15, PA_value) << 15) |
                ((bits(13, 12, PA_value)) << 13) |
                // FB_part 0
                ((bit(11, PA_value) ^ bit(2, amap->swizzle) ^ bit(13, PA_value)) << 12) |
                // subpartition
                ((bit(10, PA_value) ^ bit(1, amap->swizzle) ^ bit(13, PA_value) ^ bit(15, PA_value)) << 11) |
                // 2K column bit
                (bit(14, PA_value) << 10) |
                // slice0
                (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3) ? bit(9, PA_value):
                  bit(9, PA_value) ^ bit(14, PA_value) ^ bit(0, amap->swizzle)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part4 swizzle=0x" << std::hex << amap->swizzle << " PAKS=0x" << temp << endl;
            amap->paks = temp;
            return;
        }
    }

    void CommonCalcPAKSTrcParts5(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;
       

        temp = (bits(PA_MSB, 15, PA_value) << 15) |
            (bit(13, PA_value) << 14) |
            // FB part 1
            ((bit(12, PA_value) ^ bit(3, amap->swizzle)) << 13) |
            // FB_part 0
            ((bit(11, PA_value) ^ bit(2, amap->swizzle)) << 12) |
            // subpartition
            ((bit(10, PA_value) ^ bit(1, amap->swizzle)) << 11) |
            // 2K column bit
            (bit(14, PA_value) << 10) |
            // bit 9 is slice
            ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
            bits(8,0, PA_value);
        //cout << "commoncalc_paks_part5 amap->swizzle=0x" << std::hex << amap->swizzle << " PAKS=0x" << temp << endl;
        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts6(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;
      
        temp = (bits(PA_MSB, 15, PA_value) << 15) |
            (bit(13, PA_value) << 14) |
            // FB part 1
            ((bit(12, PA_value) ^ bit(3, amap->swizzle) ^ bit(13, PA_value)) << 13) |
            // FB_part 0
            ((bit(11, PA_value) ^ bit(2, amap->swizzle) ^ bit(13, PA_value)) << 12) |
            // subpartition
            ((bit(10, PA_value) ^ bit(1, amap->swizzle) ^ bit(13, PA_value)) << 11) |
            // 2K column bit
            (bit(14, PA_value) << 10) |
            // bit 9 is slice
            ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
            bits(8, 0, PA_value);
        //cout << "commoncalc_paks_part6 amap->swizzle=0x" << std::hex << amap->swizzle << " PAKS=0x" << temp << endl;
        amap->paks = temp;
        return;
    }

    // 2 slice part
    // swizzle PAKS bits 12 and above
    void CommonCalcPAKSTrcParts7(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;
      

        temp = (bits(PA_MSB, 15, PA_value) << 15) |
            (bit(13, PA_value) << 14) |
            // FB part 1
            ((bit(12, PA_value) ^ bit(3, amap->swizzle)) << 13) |
            // FB_part 0
            ((bit(11, PA_value) ^ bit(2, amap->swizzle)) << 12) |
            // subpartition
            ((bit(10, PA_value) ^ bit(1, amap->swizzle)) << 11) |
            // 2K column bit
            (bit(14, PA_value) << 10) |
            // bit 9 is slice
            ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
            bits(8, 0, PA_value);
        //cout << "commoncalc_paks_part7 swizzle=0x" << std::hex << amap->swizzle << " PAKS=0x" << temp << endl;
        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts8(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;

        // All 4 slice mappings
        // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
        // to satisfy kind agnostic copy for sparse textures.
        if (conf->numXbarL2Slices == 4) {
            if (1/*conf->is2PAsPerFB*/) {
                temp =
                    (bits(PA_MSB, 16, PA_value) << 16) |
                    ((bit(13,PA_value)) << 15) |
                    // FB part 2
                    ((bit(10, PA_value) ^ bit(1, amap->swizzle) ^ bit(16, PA_value)) << 14) |
                    // FB part 1
                    ((bit(15, PA_value) ^ bit(4, amap->swizzle) ^ bit(11, PA_value)) << 13) |
                    // FB_part 0
                    ((bit(12, PA_value) ^ bit(3, amap->swizzle) ^ bit(13, PA_value)) << 12) |
                    // slice 1
                    ((bit(11, PA_value) ^ bit(2, amap->swizzle) ^ bit(13, PA_value) ^ bit(17, PA_value)) << 11) |
                    // column
                    // bit<14>(PA_value) gets 2K bank hit horizontally in coarse raster path
                    (bit(14, PA_value) << 10) |
                    // slice 0
                    ((bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
                    bits(8, 0, PA_value);
            } else {
                temp =
                    (bits(PA_MSB, 16, PA_value) << 16) |
                    ((bit(15, PA_value)) << 15) |
                    ((bit(13, PA_value)) << 14) |
                    // FB part 2
                    ((bit(12, PA_value) ^ bit(3, amap->swizzle) ^ bit(13, PA_value)) << 13) |
                    // FB part 1
                    ((bit(10, PA_value) ^ bit(1, amap->swizzle) ^ bit(11, PA_value) ^ bit(15, PA_value)) << 12) |
                    // FB part 0, subpart
                    ((bit(11, PA_value) ^ bit(2, amap->swizzle) ^ bit(16, PA_value)) << 11) |
                    // column
                    // bit(14, PA_value) gets 2K bank hit horizontally in coarse raster path
                    // slice 1
                    ((bit(14, PA_value) ^ bit(4, amap->swizzle) ^ bit(10, PA_value)) << 10) |
                    // slice 0
                    ((bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(13, PA_value)) << 9) |
                    bits(8, 0, PA_value);
            }
        } else {
            // 2 slices
            temp = (bits(PA_MSB, 15, PA_value) << 15) |
                (bit(13, PA_value) << 14) |
                // FB part 1
                ((bit(12, PA_value) ^ bit(3, amap->swizzle) ^ bit(13, PA_value)) << 13) |
                // FB_part 0
                ((bit(11, PA_value) ^ bit(2, amap->swizzle) ^ bit(15, PA_value)) << 12) |
                // subpartition
                ((bit(10, PA_value) ^ bit(1, amap->swizzle) ^ bit(13, PA_value) ^ bit(16, PA_value)) << 11) |
                // 2K column bit
                (bit(14, PA_value) << 10) |
                // bit 9 is slice
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
                  bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
                    bits(8,0, PA_value);
        }

        //cout << "commoncalc_paks_part8 swizzle=0x" << std::hex << amap->swizzle << " PAKS=0x" << temp << endl;
        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts9(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;
    
        // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
        // to satisfy kind agnostic copy for sparse textures.
        temp = ((bits(PA_MSB, 15, PA_value)) << 15) |
            // FB part 2
            ((bit(13, PA_value) ^ bit(4, amap->swizzle)) << 14) |
            // FB part 1
            ((bit(12, PA_value) ^ bit(3, amap->swizzle) ^ bit(13, PA_value)) << 13) |
            // FB_part 0
            ((bit(11, PA_value) ^ bit(2, amap->swizzle)) << 12) |
            // subpartition
            ((bit(10, PA_value) ^ bit(1, amap->swizzle)) << 11) |
            // 2K column bit
            (bit(14, PA_value) << 10) |
            // bit 9 is slice
            ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
            bits(8, 0, PA_value);
        //cout << "commoncalc_paks_part9 swizzle=0x" << std::hex << amap->swizzle << " PAKS=0x" << temp << endl;
        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts10(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;
       
        // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
        // to satisfy kind agnostic copy for sparse textures.
        temp = (bits(PA_MSB, 15, PA_value) << 15) |
            // FB part 2
            ((bit(13, PA_value) ^ bit(4, amap->swizzle)) << 14) |
            // FB part 1
            ((bit(12, PA_value) ^ bit(3, amap->swizzle)) << 13) |
            // FB_part 0
            ((bit(11, PA_value) ^ bit(2, amap->swizzle)) << 12) |
            // subpartition
            ((bit(10, PA_value) ^ bit(1, amap->swizzle) ^ bit(13, PA_value)) << 11) |
            // 2K column bit
            (bit(14, PA_value) << 10) |
            // bit 9 is slice
            ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
            bits(8, 0, PA_value);

        //cout << "commoncalc_paks_part10 swizzle=0x" << std::hex << amap->swizzle << " PAKS=0x" << temp << endl;
        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts11(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t temp = 0;
       
        // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
        // to satisfy kind agnostic copy for sparse textures.
        temp = ((bits(PA_MSB, 15, PA_value) ^ bit(13, PA_value)) << 15) |
            // FB part 2
            ((bit(13, PA_value) ^ bit(4, amap->swizzle)) << 14) |
            // FB part 1
            ((bit(12, PA_value) ^ bit(3, amap->swizzle)) << 13) |
            // FB_part 0
            ((bit(11, PA_value) ^ bit(2, amap->swizzle)) << 12) |
            // subpartition
            ((bit(10, PA_value) ^ bit(1, amap->swizzle)) << 11) |
            // 2K column bit
            (bit(14, PA_value) << 10) |
            // bit 9 is slice
            ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
            bits(8, 0, PA_value);
        //cout << "commoncalc_paks_part11 swizzle=0x" << std::hex << amap->swizzle << " PAKS=0x" << temp << endl;
        amap->paks = temp;
        return;
    }

    void CommonCalcPAKSTrcParts12(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->lower;
            uint64_t temp = 0;           

            temp = (bits(PA_MSB, 16, PA_value) << 16) |
                // Putting PA[10] in part[2] because that maps left/right crossbar halves, hence half of GNIC ports
                // FB part 3
                ((bit(15, PA_value) ^ bit(5, amap->swizzle)) << 15) |
                // FB part 2
                ((bit(10, PA_value) ^ bit(1, amap->swizzle)) << 14) |
                // FB_part 1
                ((bit(13, PA_value) ^ bit(4, amap->swizzle) ^ bit(11, PA_value)) << 13) |
                // FB_part 0
                ((bit(12, PA_value) ^ bit(3, amap->swizzle) ^ bit(15, PA_value)) << 12) |
                // slice 1
                ((bit(11, PA_value) ^ bit(2, amap->swizzle) ^ bit(15, PA_value) ^ bit(12, PA_value) ^ bit(16, PA_value) ^ bit(18, PA_value)) << 11) |
                // column 
                // bit<14>(PA_value) gets 2K bank hit horizontally in coarse raster pat
                (bit(14, PA_value) << 10) |
                // slice0
                ((bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value) ^ bit(18, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part4 amap->swizzle=0x" << std::hex << amap->swizzle << " PAKS=0x" << temp << endl;
            amap->paks = temp;
            return;
        } else {
            uint64_t PA_value = amap->lower;
            uint64_t temp = 0;          

            // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            temp = (bits(PA_MSB, 15, PA_value) << 15) |
                // FB part 2
                ((bit(13, PA_value) ^ bit(4, amap->swizzle)) << 14) |
                // FB part 1
                ((bit(12, PA_value) ^ bit(3, amap->swizzle)) << 13) |
                // FB_part 0
                ((bit(11, PA_value) ^ bit(2, amap->swizzle) ^ bit(16, PA_value)) << 12) |
                // subpartition
                ((bit(10, PA_value) ^ bit(1, amap->swizzle) ^ bit(13, PA_value)) << 11) |
                // 2K column bit
                (bit(14, PA_value) << 10) |
                // bit 9 is slice
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
                  bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part12 amap->swizzle=0x" << std::hex << amap->swizzle << " PAKS=0x" << temp << endl;
            amap->paks = temp;
            return;
        }
    }

    void CommonCalcPAKSTrcParts13(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->lower;
            uint64_t temp = 0;
          
            // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            temp = (bits(PA_MSB, 16, PA_value) << 16) |
                // Putting PA[10] in part[2] because that maps left/right crossbar halves, hence half of GNIC ports
                // FB part 3
                ((bit(15, PA_value) ^ bit(5, amap->swizzle) ^ bit(11, PA_value)) << 15) |
                // FB part 2
                ((bit(10, PA_value) ^ bit(1, amap->swizzle) ^ bit(13, PA_value)) << 14) |
                // FB part 1
                ((bit(13, PA_value) ^ bit(4, amap->swizzle)) << 13) |
                // FB_part 0
                ((bit(12, PA_value) ^ bit(3, amap->swizzle)) << 12) |
                // slice 1
                ((bit(11, PA_value) ^ bit(2, amap->swizzle) ^ bit(13, PA_value) ^ bit(17, PA_value)) << 11) |
                // column
                // bit<14>(PA_value) gets 2K bank hit horizontally in coarse raster path
                (bit(14, PA_value) << 10) |
                // slice 0
                ((bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
                bits(8, 0, PA_value);

            amap->paks = temp;
            return;
        } else {
            CommonCalcPAKSTrcParts12(conf, amap);
        }
    }

    void CommonCalcPAKSTrcParts14(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->lower;
            uint64_t temp = 0;
        
            // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            temp = (bits(PA_MSB, 16, PA_value) << 16) |
                    // Putting PA[10] in part[2] because that maps left/right crossbar halves, hence half of GNIC ports
                    // FB part 3
                    ((bit(15, PA_value) ^ bit(5, amap->swizzle) ^ bit(11, PA_value)) << 15) |
                    // FB part 2
                    ((bit(10, PA_value) ^ bit(1, amap->swizzle) ^ bit(13, PA_value)) << 14) |
                    // FB part 1
                    ((bit(13, PA_value) ^ bit(4, amap->swizzle)) << 13) |
                    // FB_part 0
                    ((bit(12, PA_value) ^ bit(3, amap->swizzle) ^ bit(15, PA_value)) << 12) |
                    // slice 1
                    ((bit(11, PA_value) ^ bit(2, amap->swizzle) ^ bit(13, PA_value) ^ bit(17, PA_value)) << 11) |
                    // column
                    // bit<14>(PA_value) gets 2K bank hit horizontally in coarse raster path
                    (bit(14, PA_value) << 10) |
                    // slice 0
                    ((bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value) ^ bit(16, PA_value)) << 9) |
                    bits(8,0, PA_value);

            amap->paks = temp;
            return;
        } else {
            CommonCalcPAKSTrcParts12(conf, amap);
        }
    }

    void CommonCalcPAKSTrcParts15(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->lower;
            uint64_t temp = 0;
           
            // Debatable whether to keep Galois swizzle here as divide is by 15 = 3 * 5, both prime numbers for partitions.
            // But still need to swizzle slices.

            // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            temp = (bits(PA_MSB,16, PA_value) << 16) |
                    // Putting PA[10] in part[2] because that maps left/right crossbar halves, hence half of GNIC ports
                    // FB part 3
                    ((bit(15, PA_value) ^ bit(5, amap->swizzle) ^ bit(11, PA_value)) << 15) |
                    // FB part 2
                    ((bit(10, PA_value) ^ bit(1, amap->swizzle)) << 14) |
                    // FB part 1
                    ((bit(13, PA_value) ^ bit(4, amap->swizzle)) << 13) | //   ^ bit<16>(PA_value)
                    // FB_part 0
                    ((bit(12, PA_value) ^ bit(3, amap->swizzle)) << 12) |
                    // slice 1
                    ((bit(11, PA_value) ^ bit(2, amap->swizzle) ^ bit(13, PA_value) ^ bit(16, PA_value)) << 11) | //  ^ bit<16>(PA_value)
                    // column
                    // bit<14>(PA_value) gets 2K bank hit horizontally in coarse raster path
                    (bit(14, PA_value) << 10) |
                    // slice 0
                    ((bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value) ^ bit(17, PA_value)) << 9) |
                    bits(8,0, PA_value);

            amap->paks = temp;
            return;
        } else {
            CommonCalcPAKSTrcParts12(conf, amap);
        }
    }

    void CommonCalcPAKSTrcParts16(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {// gv100

            //AMAP_INFO_TAG PRINTF(("4 slice mapping\n"));
            uint64_t PA_value = amap->lower;
            //AMAP_INFO_TAG PRINTF(("PA_value=%x\n", PA_value));
                     
            //AMAP_INFO_TAG PRINTF(("mid pavalue=%x, swizzle=%x\n", PA_value, swizzle));
            // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            // PartTable in gvlit1_chip remps xbar half ot use part[0]
            //
            uint64_t temp = (bits(PA_MSB,16, PA_value) << 16) |
                    // FB part 3
                    ((bit(15, PA_value) ^ bit(5, amap->swizzle) ^ bit(11, PA_value)) << 15) |
                    // FB part 2
                    ((bit(10, PA_value) ^ bit(1, amap->swizzle) ^ bit(17, PA_value)) << 14) |
                    // FB part 1
                    ((bit(12, PA_value) ^ bit(3, amap->swizzle) ^ bit(16, PA_value)) << 13) |
                    // FB_part 0
                    ((bit(13, PA_value) ^ bit(4, amap->swizzle)) << 12) |
                    // slice 1
                    ((bit(11, PA_value) ^ bit(2, amap->swizzle) ^ bit(13, PA_value)^ bit(18, PA_value)) << 11) |
                    // column
                    // bit<14>(PA_value) gets 2K bank hit horizontally in coarse raster path
                    (bit(14, PA_value) << 10) |
                    // slice 0
                    ((bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(13, PA_value) ^ bit(14, PA_value) ^ bit(16, PA_value)) << 9) |
                    bits(8,0, PA_value);

            amap->paks = temp;
            //AMAP_INFO_TAG PRINTF(("paks=%x, pamsb=%x\n", amap->paks, PA_MSB));
            return;
        }
        // 4 sit HBM not added in amaplib
        else {
            // 2 site HBM looks like Maxwell mapping
            // 2 slices per subPartition.  16 subpartitions.  This mode for 2 site HBM, but we use all the L2 slices to FB.
            // 512B slice
            uint64_t PA_value = amap->lower;
            uint64_t temp = 0;
           
            // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            temp = (bits(PA_MSB, 15, PA_value) << 15) |
                // FB part 2
                ((bit(13, PA_value) ^ bit(4, amap->swizzle)) << 14) |
                // FB part 1
                ((bit(12, PA_value) ^ bit(3, amap->swizzle)) << 13) |
                // FB_part 0
                ((bit(11, PA_value) ^ bit(2, amap->swizzle) ^ bit(16, PA_value)) << 12) |
                // subpartition
                ((bit(10, PA_value) ^ bit(1, amap->swizzle) ^ bit(13, PA_value)) << 11) |
                // 2K column bit
                (bit(14, PA_value) << 10) |
                // bit 9 is slice
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
                  bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part16 amap->swizzle=0x" << std::hex << amap->swizzle << " PAKS=0x" << temp << endl;
            amap->paks = temp;
            return;
        }
    }

    void CommonCalcPAKSParts1(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
       
        // Galois Swizzle
        int num_swizzle_bits = 30;

        //7 bit overlap in sliding window on address range, no consecutive two randoms repeat
        // Can't do dynamic allocation and init easily in C99
        uint32_t galois[30] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
        uint64_t upper_address = PA_value >> 16;
        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
        CommonCalcPAKSTrcParts1(conf, amap);
        return;
    }

    void CommonCalcPAKSParts2(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
       
        const int num_swizzle_bits = 30;
        uint64_t upper_address = PA_value >> 16;
        uint32_t galois[30] = {2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3};
        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
        CommonCalcPAKSTrcParts2(conf, amap);
        return;
    }

    void CommonCalcPAKSParts3(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        // james do galois
        // Galois Swizzle
        const int num_swizzle_bits = 30;

        //  gen_galois 0 1 0 30 2 2 1
        //          uint32_t galois[num_swizzle_bits] = {5, 3, 2, 7, 6, 5, 7, 6, 3, 2, 7, 6, 3, 2, 5, 3, 2, 7, 6, 3, 2, 7, 6, 5, 7, 6, 3, 2, 7, 6};
        // If I flip both part bits, the pattern is much nicer, at the expense of randomness of some rows of partitions
        uint32_t galois[30] = {7, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6};

        uint64_t upper_address = PA_value >> 18;
        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
        CommonCalcPAKSTrcParts3(conf, amap);
        return;
    }

    void CommonCalcPAKSParts4(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->lower;
            //AMAP_INFO_TAG PRINTF(("input pavalue = 0x%x\n", PA_value));
            // jampes to galois
            // Galois Swizzle
            const int num_swizzle_bits = 30;

            // Want to swizzle 3 bit wide field.
            // { part[0], slice[1:0] }
            // gen_galois 0 1 0 39 2 2 1, start at 5th element
            uint32_t galois[30] = {3, 6, 12, 8, 15, 14, 11, 7, 15, 5, 12, 8, 6, 13, 2, 8, 6, 7, 4, 15, 6, 12, 11, 5, 10, 7, 14, 5, 4, 9};
            uint64_t upper_address = PA_value >> 17; // start at bit 17 because 128KB is the minimum block that steps across all drams horizontally
            CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
            CommonCalcPAKSTrcParts4(conf, amap);
            //AMAP_INFO_TAG PRINTF(("calParts4 get paks 0x%x, swizzle=0x%x, PAMSB=%d\n", amap->paks, swizzle, PA_MSB));
            return;
        } else {
            uint64_t PA_value = amap->lower;
            // james do galois
            // Galois Swizzle
            const int num_swizzle_bits = 30;

            // Want to swizzle 3 bit wide field.
            // { part[0], slice[1:0] }
            //  gen_galois 0 1 0 39 2 2 1,  start at 5th element
            uint32_t galois[30] = {6, 5, 7, 6, 3, 2, 7, 6, 3, 2, 5, 3, 2, 7, 6, 3, 2, 7, 6, 5, 7, 6, 3, 2, 7, 6, 5, 2, 3, 6};

            uint64_t upper_address = PA_value >> 17;    // start at bit 17 because 128KB is the minimum block that steps across all drams horizontally
            CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
            CommonCalcPAKSTrcParts4(conf, amap);
            return;
        }
    }

    void CommonCalcPAKSParts5(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        // Galois Swizzle
        const int num_swizzle_bits = 30;
        // gen_galois 0 1 0 30 2 3 1
        uint32_t galois[30] = {13, 6, 9, 14, 11, 13, 7, 2, 9, 6, 5, 11, 9, 10, 7, 5, 3, 9, 7, 2, 13, 3, 9, 6, 13, 7, 2, 9, 10, 13};

        // start at bit 15 to rotate 32KB
        uint64_t upper_address = PA_value >> 17;
        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
        CommonCalcPAKSTrcParts5(conf, amap);
        return;
    }

    void CommonCalcPAKSParts6(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        // Galois Swizzle
        const int num_swizzle_bits = 30;
        // gen_galois 0 1 0 30 2 3 1
        uint32_t galois[30] = {13, 6, 9, 14, 11, 13, 7, 2, 9, 6, 5, 11, 9, 10, 7, 5, 3, 9, 7, 2, 13, 3, 9, 6, 13, 7, 2, 9, 10, 13};

        // start at bit 15 to rotate 32KB
        uint64_t upper_address = PA_value >> 17;
        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
        CommonCalcPAKSTrcParts6(conf, amap);
        return;
    }

    // 2 slice part
    // swizzle PAKS bits 12 and above
    void CommonCalcPAKSParts7(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        // Galois Swizzle
        const int num_swizzle_bits = 30;
        // gen_galois 7 1 0 30 2 3 1
        uint32_t galois[30] = {9, 6, 5, 14, 7, 13, 6, 9, 3, 14, 5, 10, 3, 14, 5, 7, 10, 9, 2, 13, 3, 6, 9, 7, 13, 11, 2, 5, 10, 3};
        // start at bit 15 to rotate 32KB
        uint64_t upper_address = PA_value >> 18;
        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
        CommonCalcPAKSTrcParts7(conf, amap);
        return;
    }

    void CommonCalcPAKSParts8(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        uint64_t upper_address;
        // 4 slices
        if (conf->numXbarL2Slices == 4) {
            if (1/*conf->is2PAsPerFB*/) {
                const int num_swizzle_bits = 36;
                // gen_galois 2 0 0 0 36 5
                uint32_t galois[num_swizzle_bits] = {3, 14, 20, 11, 9, 18, 7, 31, 25, 22, 13, 23, 29, 21, 12, 5, 10, 17, 26, 24, 15, 27, 19, 14, 12, 9, 4, 24, 6, 1, 19};
                upper_address = PA_value >> 18;
                CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);
            } else {
                const int num_swizzle_bits = 36;
                // gen_galois 2 0 0 0 36 5
                uint32_t galois[num_swizzle_bits] = {3, 14, 20, 11, 9, 18, 7, 31, 25, 22, 13, 23, 29, 21, 12, 5, 10, 17, 26, 24, 15, 27, 19, 14, 12, 9, 4, 24, 6, 1, 19};
                upper_address = PA_value >> 17;
                CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);
            }
        } else {
            // 2 slices
            // Galois Swizzle
            const int num_swizzle_bits = 30;
            uint32_t galois[30] = { 5, 15, 14, 7, 5, 15, 6, 1, 11, 9, 14, 1, 2, 9, 15, 1, 2, 7, 9, 10, 1, 14, 7, 10, 11, 5, 2, 15, 1, 6};
            upper_address = PA_value >> 17;
            CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);
        }

        CommonCalcPAKSTrcParts8(conf, amap);
        return;
    }

    void CommonCalcPAKSParts9(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        // Galois Swizzle
        const int num_swizzle_bits = 30;
        // gen_galois 22 0 0 30 2 4 1
        uint32_t galois[30] = {17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7};
        uint64_t upper_address = PA_value >> 18;
        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
        CommonCalcPAKSTrcParts9(conf, amap);
        return;
    }

    void CommonCalcPAKSParts10(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        // Galois Swizzle
        const int num_swizzle_bits = 30;
        // gen_galois 22 0 0 30 2 4 1
        uint32_t galois[30] = {17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7};
        uint64_t upper_address = PA_value >> 18;
        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
        CommonCalcPAKSTrcParts10(conf, amap);
        return;
    }

    void CommonCalcPAKSParts11(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->lower;
        // Galois Swizzle
        const int num_swizzle_bits = 30;
        // gen_galois 22 0 0 30 2 4 1
        uint32_t galois[30] = {17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7};
        uint64_t upper_address = PA_value >> 18;
        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
        CommonCalcPAKSTrcParts11(conf, amap);
        return;
    }

    void CommonCalcPAKSParts12(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->lower;
            // jampes to galois
            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1 
            uint32_t galois[30] = {49, 58, 9, 63, 33, 39, 49, 34, 23, 58, 17, 35, 41, 15, 14, 7, 50, 11, 33, 51, 9, 30, 57, 38, 63, 37, 47, 62, 57, 18};
            uint64_t upper_address = PA_value >> 19;
            CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
            CommonCalcPAKSTrcParts12(conf, amap);
            return;
        } else {
            uint64_t PA_value = amap->lower;
            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] = {17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7};
            uint64_t upper_address = PA_value >> 18;
            CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
            CommonCalcPAKSTrcParts12(conf, amap);
            return;
        }
    }

    void CommonCalcPAKSParts13(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->lower;
            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] ={49, 58, 9, 63, 33, 39, 49, 34, 23, 58, 17, 35, 41, 15, 14, 7, 50, 11, 33, 51, 9, 30, 57, 38, 63, 37, 47, 62, 57, 18}; 

            uint64_t upper_address = PA_value >> 19;
            CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
            CommonCalcPAKSTrcParts13(conf, amap);
            return;
        } else {
            CommonCalcPAKSParts12(conf, amap);
        }
    }

    void CommonCalcPAKSParts14(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->lower;
            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] ={49, 58, 9, 63, 33, 39, 49, 34, 23, 58, 17, 35, 41, 15, 14, 7, 50, 11, 33, 51, 9, 30, 57, 38, 63, 37, 47, 62, 57, 18};

            uint64_t upper_address = PA_value >> 19;
            CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
            CommonCalcPAKSTrcParts14(conf, amap);
            return;
        } else {
            CommonCalcPAKSParts12(conf, amap);
        }
    }

    void CommonCalcPAKSParts15(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->lower;
            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] = {49, 58, 9, 63, 33, 39, 49, 34, 23, 58, 17, 35, 41, 15, 14, 7, 50, 11, 33, 51, 9, 30, 57, 38, 63, 37, 47, 62, 57, 18};

            uint64_t upper_address = PA_value >> 19;
            CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
            CommonCalcPAKSTrcParts15(conf, amap);
            return;
        } else {
            CommonCalcPAKSParts12(conf, amap);
        }
    }

    void CommonCalcPAKSParts16(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {// gv100

            //AMAP_INFO_TAG PRINTF(("4 slice mapping\n"));
            uint64_t PA_value = amap->lower;
            //AMAP_INFO_TAG PRINTF(("PA_value=%x\n", PA_value));

            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[num_swizzle_bits] = {49, 58, 9, 63, 33, 39, 49, 34, 23, 58, 17, 35, 41, 15, 14, 7, 50, 11, 33, 51, 9, 30, 57, 38, 63, 37, 47, 62, 57, 18};
            uint64_t upper_address = PA_value >> 19;
            CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
            CommonCalcPAKSTrcParts16(conf, amap);
            //AMAP_INFO_TAG PRINTF(("paks=%x, pamsb=%x\n", amap->paks, PA_MSB));
            return;
        }
        // 4 sit HBM not added in amaplib
        else {
            // 2 site HBM looks like Maxwell mapping
            // 2 slices per subPartition.  16 subpartitions.  This mode for 2 site HBM, but we use all the L2 slices to FB.
            // 512B slice
            uint64_t PA_value = amap->lower;
            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] = {17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7};
            uint64_t upper_address = PA_value >> 18;
            CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);       
            CommonCalcPAKSTrcParts16(conf, amap);
            return;
        }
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

        switch (amap->pteKind) {
            case PTE_KIND_PITCH:
                // we swizzle bit 8 and 9 for pitch address
                if (!conf->newPitchSwizzle || (amap->aperture != APERTURE_LOCAL)) { // The new pitch swizzle will make pitch the same as blocklinear
                    paks_lower_pitchlinear(amap);
                }
                // Intentional fall-through
            case PTE_KIND_BLOCKLINEAR_GENERIC:
            case PTE_KIND_BLOCKLINEAR_Z64:
            case PTE_KIND_PITCH_NO_SWIZZLE:
                switch (amap->pageSize) {
                    case PAGESIZE_4K:
                    case PAGESIZE_64K:
                    case PAGESIZE_128K:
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
        return;
    }

    void computeSwizzle( AmapConf *conf, AddressMapV1 *amap) {
        amap->paks = 0;
        // Only pitch will need to do a swizzle before PAKS
        // We will deal with it in the switch statment below
        amap->lower = amap->pa;
        uint64_t PA_value = amap->lower;
        uint64_t upper_address; 
        uint32_t num_swizzle_bits = 30;       
        switch (amap->pageSize) {
            case PAGESIZE_4K:
            case PAGESIZE_64K:
            case PAGESIZE_128K:
                switch (conf->numPartitions) {
                    case 1:{
                        upper_address = PA_value >> 16;
                        uint32_t galois[30] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
                        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);
                        break;}
                    case 2:{
                        upper_address = PA_value >> 16;
                        uint32_t galois[30] = {2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3};
                        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);
                        break;}
                    case 3:{
                        upper_address = PA_value >> 18;
                        uint32_t galois[30] = {7, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6};
                        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);
                        break;}
                    case 4:{
                        upper_address = PA_value >> 17;
                        if(conf->numXbarL2Slices == 4){
                          uint32_t galois[30] = {3, 6, 12, 8, 15, 14, 11, 7, 15, 5, 12, 8, 6, 13, 2, 8, 6, 7, 4, 15, 6, 12, 11, 5, 10, 7, 14, 5, 4, 9};
                          CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);
                        }
                        else{                          
                          uint32_t galois[30] = {6, 5, 7, 6, 3, 2, 7, 6, 3, 2, 5, 3, 2, 7, 6, 3, 2, 7, 6, 5, 7, 6, 3, 2, 7, 6, 5, 2, 3, 6};
                          CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);
                        }                        
                        break;}
                    case 5:{
                        upper_address = PA_value >> 17;
                        uint32_t galois[30] = {13, 6, 9, 14, 11, 13, 7, 2, 9, 6, 5, 11, 9, 10, 7, 5, 3, 9, 7, 2, 13, 3, 9, 6, 13, 7, 2, 9, 10, 13};
                        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);
                        break;}
                    case 6:{
                        upper_address = PA_value >> 17;
                        uint32_t galois[30] = {13, 6, 9, 14, 11, 13, 7, 2, 9, 6, 5, 11, 9, 10, 7, 5, 3, 9, 7, 2, 13, 3, 9, 6, 13, 7, 2, 9, 10, 13};
                        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);
                        break;}
                    case 7:{
                        upper_address = PA_value >> 18;
                        uint32_t galois[30] = {9, 6, 5, 14, 7, 13, 6, 9, 3, 14, 5, 10, 3, 14, 5, 7, 10, 9, 2, 13, 3, 6, 9, 7, 13, 11, 2, 5, 10, 3};
                        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);
                        break;}
                    case 8:{
                        upper_address = PA_value >> 17;
                        uint32_t galois[30] = { 5, 15, 14, 7, 5, 15, 6, 1, 11, 9, 14, 1, 2, 9, 15, 1, 2, 7, 9, 10, 1, 14, 7, 10, 11, 5, 2, 15, 1, 6};
                        CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);
                        break;}
                    case 9:
                    case 10:
                    case 11:
                    case 12:
                    case 13:
                    case 14:
                    case 15:
                    case 16:{
                        if(conf->numXbarL2Slices == 4){
                          uint32_t galois[30] ={49, 58, 9, 63, 33, 39, 49, 34, 23, 58, 17, 35, 41, 15, 14, 7, 50, 11, 33, 51, 9, 30, 57, 38, 63, 37, 47, 62, 57, 18}; 
                          upper_address = PA_value >> 19;
                          CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);
                        }
                        else{
                          upper_address = PA_value >> 18;
                          uint32_t galois[30] = {17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7};
                          CalcPAKSSwizzle( upper_address,  galois,  num_swizzle_bits, amap);
                        }                        
                        break;}
                    default:
                        PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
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
        amap->slice = (uint32_t) bit(9, amap->offset);

        // Padr is 128B aligned
        // O[10] is PA[14], which is col[8]
        amap->padr = (amap->quotient << 3) | (bit(10, amap->offset) << 2) | bits(8, 7, amap->offset);
        // l2addrin is byte aligned
        amap->l2addrin = (amap->quotient << 10) | (bit(10, amap->offset) << 9) | bits(8, 0, amap->offset);
    }

    void commoncalcSlice4Local (const AmapConf *conf, AddressMapV1 *amap) {
        if (1/*conf->is2PAsPerFB*/) {
            // 4 slice
            // offset[11],[9] are slice[1:0]
            // 4KB partition interleave
            //
            // address into the L2 slice
            amap->slice = (uint32_t) ((bit(11,amap->offset) << 1) | bit(9, amap->offset));
            
            // other testbenches use padr (xbar addr)
            amap->padr = (amap->quotient << 3) | (bit(10, amap->offset) << 2) | bits(8, 7, amap->offset);
        } else {
            // O[10:9] are slice[1:0]
            // 2KB partition interleave
                
            // address into the L2 slice
            amap->slice = (uint32_t) bits(10, 9, amap->offset);
                
            // other testbenches use padr (xbar addr)
            amap->padr = (amap->quotient << 2) | bits(8, 7, amap->offset);
        }
            
        // we need to agree on changing these at the same time in perfsim
        amap->l2addrin = (amap->padr << 7) | bits(6, 0, amap->offset);
    }



    void computeL2Slice (const AmapConf *conf, AddressMapV1 *amap) {
        switch (conf->numXbarL2Slices) {
            case 2:
                commoncalcSlice2Local(conf, amap);
                break;
            case 4:
                commoncalcSlice4Local(conf, amap);//FIXME: double check 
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

    void commoncalc_l2address_local_set64 (const AmapConf *conf, AddressMapV1 *amap) {
        // Galois Swizzle
        // FFT ranking, score, 26 randoms
        // 0, 7.9006, 51, 61, 33, 25, 50, 63, 37, 17, 34, 31, 62, 39, 21, 42, 15, 30, 60, 35, 29, 58, 47, 5, 10, 20, 40, 11
        const int num_swizzle_bits = 26;
        uint32_t galois[26] = {51, 61, 33, 25, 50, 63, 37, 17, 34, 31, 62, 39, 21, 42, 15, 30, 60, 35, 29, 58, 47, 5, 10, 20, 40, 11};

        uint32_t l2set_swizzle= 0;

        int i = 0;
        uint32_t l2set = 0;

        // shift down by l2sets + 128B L2 cacheline size
        amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);
        // generate swizzle
        for(i=0;i<num_swizzle_bits;++i){
            l2set_swizzle = (uint32_t) (l2set_swizzle ^ (((amap->l2Tag>>i)&1)*galois[i]));
        }

        l2set = (uint32_t) bits(5, 0, amap->l2addrin >> conf->numL2LineSizeBits);
        amap->l2Set = l2set ^ l2set_swizzle;
        calc_L2SECTOR_local(conf, amap);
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

    uint32_t reverseL2Set(const AmapConf *conf, AddressMapV1 *amap) {
        switch (conf->numL2Sets) {
        case 48:
            return reverse_l2address_local_set48(conf, amap);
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
        default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid L2 sets: %d\n", conf->numL2Sets);
                AMAP_ASSERT(0);
        }
    }

    uint64_t reverseEccAddr(const AmapConf *conf, uint64_t ecc_padr) {
        uint64_t upper_padr = (ecc_padr / conf->ltcLinesPerPage) * conf->eccLinesPerPage;
        uint64_t lower_padr = (ecc_padr % conf->ltcLinesPerPage);
        return upper_padr + lower_padr;
    }

    uint64_t computeEccAddr(const AmapConf *conf, uint64_t fb_padr) {
        // We must group all 2KB of column bits together, do the 16/15 multiply, then put them back.
        // Some of the row bits are actually banks bits.  Done for convenience of coding.
        uint64_t comp_padr = 0, mult_padr, ecc_padr = 0;

        // fb_padr is a byte address
        comp_padr = fb_padr;
        mult_padr = (comp_padr / conf->eccLinesPerPage) * conf->ltcLinesPerPage |
            (comp_padr % conf->eccLinesPerPage);
        ecc_padr = mult_padr;
        //std::cout << "=== ECC CONVERSION fb_addr: " << fb_padr << "  comp_padr: " << comp_padr << "  mult_padr: " << mult_padr << "  ecc_padr: " << ecc_padr << "\n";

        AMAP_ASSERT(fb_padr == reverseEccAddr(conf, ecc_padr));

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
                    amap->fbPadr =  ((amap->fbPadr & ~3) << 1) | (bit(0, amap->slice) << 2) | bits(1, 0, amap->fbPadr);

                    //AMAP_INFO_TAG PRINTF(("get fbpadr=%x", amap->fbPadr));
                }
                // 2 PAs per FB will not need the slice bit. fb_padr == padr
            } 
            else if (conf->numXbarL2Slices == 4) {
                if (!conf->is2PAsPerFB) {
                    amap->fbPadr = ((amap->fbPadr >> 3) << 5) | (bit(1, amap->slice) << 4) | (bit(2, amap->fbPadr) << 3) | (bit(0, amap->slice) << 2) | bits(1, 0, amap->fbPadr);
                } else {
                    amap->fbPadr = ((amap->fbPadr & ~3) << 1) | (bit(0, amap->slice) << 2) | bits(1, 0, amap->fbPadr);
                }
            }
            else {
                PRINTF_ERROR(AMAP_ERROR_TAG "Only 2 slices and 1K partition interleave are supported in gvlit1\n");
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
        pseudo_channel = (uint32_t) (bit(2, fb_padr) ^ bit(1, fb_padr) ^ bit(0, fb_padr)^ bit(0, sector));
        // gvlit1 is adding 1KB swizzle to fix Z64 tests.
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
        uint32_t galois_4BG[32] = {3, 6, 2, 5, 3, 7, 5, 6, 2, 7, 4, 6, 3, 4, 6, 3, 7, 5, 3, 4, 6, 3, 4, 6, 5, 2, 4, 7, 2, 4, 7, 5};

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

        switch (conf->numPartitions) {
            case 1:
                // part1  -- good to 512
                swizzle_manicured = (uint32_t) (((bit(0, amap->row) ^ bit(2, amap->row)) << 2) |  // can be bit<1>(row)
                    ((bit(1, amap->row)) << 1) | 
                    ((bit(2, amap->row)) << 0));
                break;
            case 2:
                // part2 -- good to 512 row[1] = 128
                swizzle_manicured = (uint32_t) (((bit(0, amap->row)) << 2) | 
                    ((bit(2, tmp)) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 3:
                // part3 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(0, amap->row)) << 2) | 
                    ((bit(1, amap->row)) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 4:
                // part4  -- good to 512
                swizzle_manicured = (uint32_t) (((bit(2, tmp) ^ bit(0, amap->row) ^ bit(1, amap->row)) << 2) | 
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 5:
                // part5 -- can't be made too good
                swizzle_manicured = (uint32_t) (((bit(1, tmp) ^ bit(0, amap->row)) << 2) | 
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 6:
                // part6 -- good to 512
                swizzle_manicured = (uint32_t) (((0) << 2) | 
                    ((bit(0, amap->row)) << 1) |
                    ((0) << 0));
                break;
            case 7:
                // part7 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(0, amap->row)) << 2) | 
                    ((bit(1, amap->row)) << 1) |
                    ((0) << 0));
                break;
            case 8:
                // part8 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(1, tmp)) << 2) | 
                    ((0) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 9:
                // part9 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(1, tmp) ^ bit(0, amap->row)) << 2) | 
                    ((bit(1, amap->row)) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 10:
                // part10 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(2, tmp) ^ bit(0, amap->row)) << 2) | 
                    ((bit(0, amap->row)) << 1) |
                    ((0) << 0));
                break;
            case 11:
                // part11 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(0, amap->row)) << 2) | 
                    ((bit(1, amap->row)) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 12:
            case 13:
            case 14:
            case 15:
                // part12 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(1, tmp) ^ bit(0, amap->row) ^ bit(2, amap->row)) << 2) |
                    ((bit(2, tmp) ^ bit(2, amap->row)) << 1) |
                    ((0) << 0));
                break;
            case 16:
                // part12 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(1, tmp) ^ bit(0, amap->row) ^ bit(2, amap->row)) << 2) |
                    ((bit(2, tmp) ^ bit(2, amap->row)) << 1) |
                    ((0) << 0));
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
        }

        // generate swizzle
        upper_address = amap->row >> 3;
        //cout << "fwd upper_address=  0x" << std::hex << upper_address << endl;

        for(i=0;i<num_swizzle_bits;++i){
            swizzle = (uint32_t) (swizzle ^ (((upper_address>>i)&1)*galois_4BG[i]));
        }

        // Must ^ only against banks to preserve bank group relationships in mapping
        amap->bank = amap->bank ^ swizzle ^ swizzle_manicured;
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
        uint32_t galois[32] = {13, 6, 12, 14, 3, 6, 12, 8, 15, 14, 10, 13, 2, 4, 8, 13, 10, 12, 8, 7, 14, 5, 6, 2, 8, 3, 14, 1, 7, 4, 15, 14};
        //uint32_t galois[] = {1, 2, 4, 8, 9, 11, 15, 7, 14, 5, 10, 13, 3, 6, 12, 1, 2, 4, 8, 9, 11, 15, 7, 14, 5, 10, 13, 3};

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

        // Want to step through bank groups.
        // 4 bank groups: BG[1:0] = bank[2:1]
        // 2 bank groups: BG[0] = bank[2]
        amap->bank = (uint32_t) ((bit(1, tmp) << 3) | // LSBs in top bits for BG
            (bit(0, tmp) << 2) | 
            (bit(3, tmp) << 1) |
            (bit(2, tmp) << 0));
        amap->row = rb / (conf->numDramBanks << conf->numDRAMExtBanksBits); // includes "column-as-row" bits

        switch (conf->numPartitions) {
            case 1:
                // part1  -- good to 512
                swizzle_manicured = (uint32_t) (((bit(3, tmp)) << 3) |
                    ((bit(0, amap->row) ^ bit(1, amap->row)) << 2) |
                    ((0) << 1) |
                    ((0/* bit<0>(amap->row) */) << 0));
                break;
            case 2:
                // part2 -- good to 512, OK for 4
                swizzle_manicured = (uint32_t) (((bit(2, tmp) ^ bit(1, amap->row)) << 3) |
                    ((bit(3, tmp)) << 2) |
                    ((0) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 3:
                // part3 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(3, tmp) ^ bit(1, amap->row)) << 3) |
                    ((bit(0, amap->row)) << 2) |
                    ((bit(3, amap->row)) << 1) |
                    ((0) << 0));
                break;
            case 4:
                // part4  -- good to 512
                swizzle_manicured = (uint32_t) (((bit(3, tmp) ^ bit(0, amap->row)) << 3) |
                    ((bit(2, tmp) ^ bit(0, amap->row) ^ bit(2, amap->row)) << 2) |
                    ((bit(2, amap->row)) << 1) |
                    ((bit(1, amap->row)) << 0));
                break;
            case 5:
                // part5 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(3, tmp)) << 3) |
                    ((bit(3, tmp)) << 2) |
                    ((bit(1, amap->row)) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 6:
                // part6 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(3, tmp)) << 3) |
                    ((bit(1, amap->row)) << 2) |
                    ((bit(2, tmp)) << 1) |
                    ((0) << 0));
                break;
            case 7:
                // part7 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(0, amap->row) ^ bit(2, amap->row)) << 3) |
                    ((bit(3, tmp) ^ bit(1, amap->row)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 8:
                // part8 -- good to 512
                swizzle_manicured = (uint32_t) (((0) << 3) |
                    ((0) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 9:
                // part9 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(0, amap->row)) << 3) |
                    ((bit(3, tmp)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 10:
                // part10 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(3, tmp) ^ bit(1, amap->row)) << 3) |
                    ((bit(0, amap->row) ^ bit(1, amap->row)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 11:
                // part11 -- good to 512
                swizzle_manicured = (uint32_t) (((bit(0, amap->row) ^ bit(1, amap->row)) << 3) |
                    ((bit(3, tmp)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 12:
            case 13:
            case 14:
            case 15:
                // part12 -- good to 512
                swizzle_manicured = (uint32_t) (((0) << 3) |
                    ((bit(2, tmp)) << 2) |
                    ((bit(0, amap->row)) << 1) |
                    ((0) << 0));
                break;
            case 16:
                // part16 -- good to 512
                swizzle_manicured = (uint32_t) (((0) << 3) |
                    ((bit(2, tmp)) << 2) |
                    ((bit(0, amap->row)) << 1) |
                    ((0) << 0));
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
        }

        // Swizzle
        // Galois Swizzle
        // what bit to start galois swizzle
        // Swizzle manicured using m_row[3:0]
        upper_address = amap->row >> 1; // start at adr[18] because of vertical bank stacking, part is already swizzled on Adr[17]
        //cout << "fwd upper_address=  0x" << std::hex << upper_address << endl;
        // generate swizzle

        for(i=0;i<num_swizzle_bits;++i){
            swizzle = (uint32_t) (swizzle ^ (((upper_address>>i)&1)*galois[i]));
        }

        // Must ^ only against banks to preserve bank group relationships in mapping
        amap->bank = (uint32_t) bits(3, 0, amap->bank) ^ swizzle ^ swizzle_manicured;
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
            col_temp = commoncalc_fb_padr_pseudo_channel(amap->fbPadr, amap->pseudoChannel);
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
        if (conf->numXbarL2Slices == 2){
            if (conf->partitionInterleave == 4096 || conf->is2PAsPerFB) {
                amap->padr = amap->fbPadr;
                amap->slice = amap->subPartition;
            }
            else {
                amap->padr = ((amap->fbPadr >> 3) << 2) | bits(1, 0, amap->fbPadr);
                amap->slice = (uint32_t)(bit(7, amap->fbPadr)); // set slice0

            }
        }
        else if (conf->numXbarL2Slices == 4){
            if (conf->is2PAsPerFB) {
                amap->padr = ((amap->fbPadr >> 3) << 2) | (amap->fbPadr & 0x3);
                amap->slice = (uint32_t)(bit(2, amap->fbPadr) | (amap->subPartition << 1));
            }
            else {
                amap->padr = ((amap->fbPadr >> 5) << 3) | (bit(3, amap->fbPadr) << 2) | (amap->fbPadr & 0x3);
                amap->slice = (uint32_t)((bit(4, amap->fbPadr) << 1) | bit(2, amap->fbPadr));
            }
        }
    }

    void reverseRBC2Xbar8b (const AmapConf *conf, AddressMapV1 *amap) {
        uint32_t tmp_col = amap->column;
        uint32_t num_col_bits = conf->dramColBits;
        uint64_t row = 0;
        const int num_swizzle_bits = NUM_GALOIS_BANK_SWIZZLE_BITS;
        uint32_t galois_4BG[32] = {3, 6, 2, 5, 3, 7, 5, 6, 2, 7, 4, 6, 3, 4, 6, 3, 7, 5, 3, 4, 6, 3, 4, 6, 5, 2, 4, 7, 2, 4, 7, 5};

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

        // Galois Swizzle - make sure this is the same as forward swizzling

        upper_address = row >> 3;
        for(i=0;i<num_swizzle_bits;++i){
            swizzle = (uint32_t) (swizzle ^ (((upper_address>>i)&1)*galois_4BG[i]));
        }
        //cout << "rev swizzle=  0x" << std::hex << swizzle << endl;

        // reverse swizzle the bank
        bank = amap->bank ^ swizzle;// ^ swizzle20_minus_bank;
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

        switch(conf->numPartitions) {
            case 1:
                // part1  -- good to 512
                row_swizzle = (uint32_t) (((bit(0, row) ^ bit(2, row)) << 2) |  // can be bit<1>(row)
                    ((bit(1, row)) << 1) | 
                    ((bit(2, row)) << 0));
                break;
            case 2:
                // part2 -- good to 512 row[1] = 128
                row_swizzle = (uint32_t) (((bit(0, row)) << 2) | 
                    ((0) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 3:
                // part3 -- good to 512
                row_swizzle = (uint32_t) (((bit(0, row)) << 2) | 
                    ((bit(1, row)) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 4:
                // part4  -- good to 512
                row_swizzle = (uint32_t) (((bit(0, row) ^ bit(1, row)) << 2) | 
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 5:
                // part5 -- can't be made too good
                row_swizzle = (uint32_t) (((bit(0, row)) << 2) | 
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 6:
                // part6 -- good to 512
                row_swizzle = (uint32_t) (((0) << 2) | 
                    ((bit(0, row)) << 1) |
                    ((0) << 0));
                break;
            case 7:
                // part7 -- good to 512
                row_swizzle = (uint32_t) (((bit(0, row)) << 2) | 
                    ((bit(1, row)) << 1) |
                    ((0) << 0));
                break;
            case 8:
                // part8 -- good to 512
                row_swizzle = (uint32_t) (((0) << 2) | 
                    ((0) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 9:
                // part9 -- good to 512
                row_swizzle = (uint32_t) (((bit(0, row)) << 2) | 
                    ((bit(1, row)) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 10:
                // part10 -- good to 512
                row_swizzle = (uint32_t) (((bit(0, row)) << 2) | 
                    ((bit(0, row)) << 1) |
                    ((0) << 0));
                break;
            case 11:
                // part11 -- good to 512
                row_swizzle = (uint32_t) (((bit(0, row)) << 2) | 
                    ((bit(1, row)) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 12:
            case 13:
            case 14:
            case 15:
                // part12 -- good to 512
                row_swizzle = (uint32_t) (((bit(0, row) ^ bit(2, row)) << 2) |
                    ((bit(2, row)) << 1) |
                    ((0) << 0));
                break;
            case 16:
                // part12 -- good to 512
                row_swizzle = (uint32_t) (((bit(0, row) ^ bit(2, row)) << 2) |
                    ((bit(2, row)) << 1) |
                    ((0) << 0));
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
        }

        bank_prime = (uint32_t) (((bit(2, bank) ^ bit(2, row_swizzle)) << 2) |
            ((bit(1, bank) ^ bit(1, row_swizzle)) << 1) |
            ((bit(0, bank) ^ bit(0, row_swizzle)) << 0));


        switch(conf->numPartitions) {
            case 1:
                // part1  -- good to 512
                bnk_swizzle = 0;
                break;
            case 2:
                // part2 -- good to 512 row[1] = 128
                bnk_swizzle = (uint32_t) ((bit(0, bank_prime)) << 1);
                break;
            case 3:
                // part3 -- good to 512
                bnk_swizzle = 0;
                break;
                // Doing all even cases as 4 partition bank mapping.
            case 4:
                // part4  -- good to 512
                bnk_swizzle = (uint32_t) ((bit(0, bank_prime)) << 2) | 
                    ((0) << 1) |
                    ((0) << 0);
                break;
            case 5:
                // part5 -- can't be made too good
                bnk_swizzle = (uint32_t) ((bit(1, bank_prime)) << 2) | 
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
                bnk_swizzle = (uint32_t) ((bit(1, bank_prime)) << 2);
                break;
            case 9:
                // part9 -- good to 512
                bnk_swizzle = (uint32_t) ((bit(1, bank_prime)) << 2);
                break;
            case 10:
                // part10 -- good to 512
                bnk_swizzle = (uint32_t) ((bit(0, bank_prime)) << 2);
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
                bnk_swizzle = (uint32_t) (((bit(1, bank_prime) ^ bit(0, bank_prime)) << 2) | // messy exception
                    ((bit(0, bank_prime)) << 1) |
                    ((0) << 0));
                break;
            case 16:
                // part12 -- good to 512
                bnk_swizzle = (uint32_t) (((bit(1, bank_prime) ^ bit(0, bank_prime)) << 2) | // messy exception
                    ((bit(0, bank_prime)) << 1) |
                    ((0) << 0));
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
        }

        tmp = ((bit(0, bank_prime) ^ bit(0, bnk_swizzle)) << 2) |
            ((bit(1, bank_prime) ^ bit(1, bnk_swizzle)) << 1) |
            ((bit(2, bank_prime) ^ bit(2, bnk_swizzle)) << 0);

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
                amap->pseudoChannel = commoncalc_fb_padr_pseudo_channel(tmp_fb_padr, (uint32_t) bit(3, tmp_col));
                fromRamif = true;
            }
            else {
                // reverse mapping from RBC where column is 1KB and has PC info
                uint32_t col_bit3 = commoncalc_fb_padr_pseudo_channel(tmp_fb_padr, amap->pseudoChannel);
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

    void reverseRBC2Xbar16b (const AmapConf *conf, AddressMapV1 *amap) {
        uint32_t tmp_col = amap->column;
        uint32_t num_col_bits = conf->dramColBits;
        uint64_t row = 0;

        const int num_swizzle_bits = NUM_GALOIS_BANK_SWIZZLE_BITS;
        uint32_t galois[32] = {13, 6, 12, 14, 3, 6, 12, 8, 15, 14, 10, 13, 2, 4, 8, 13, 10, 12, 8, 7, 14, 5, 6, 2, 8, 3, 14, 1, 7, 4, 15, 14};

        uint64_t upper_address = 0;
        //cout << "rev upper_address=  0x" << std::hex << upper_address << endl;
        // generate swizzle
        uint32_t swizzle= 0;
        int i = 0;
        uint32_t bank = 0;
        uint32_t row_swizzle = 0;
        uint32_t bank_prime = 0;
        uint32_t bnk_swizzle = 0;
        uint64_t tmp = 0;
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

        // Galois Swizzle - make sure this is the same as forward swizzling
        upper_address = row >> 1;
        for(i=0;i<num_swizzle_bits;++i){
            swizzle = (uint32_t) (swizzle ^ (((upper_address>>i)&1)*galois[i]));
        }
        //cout << "rev swizzle=  0x" << std::hex << swizzle << endl;

        // reverse swizzle the bank
        bank = amap->bank ^ swizzle;// ^ swizzle20_minus_bank;
        //bank = bank ^ ( (bit<1>(bank) ^ bit<0>(bank)) << 2);
        //cout << "rev bank=  0x" << std::hex << bank << endl;
        // undo bank grouping arranging

        // It's a hack using common module for all partitions, after all this templating, but there is no clean
        // way to separate out intermediate terms that comprise the swizzle without a lot of replication.

        switch(conf->numPartitions) {
            case 1:
                // part1  -- good to 512
                row_swizzle = (uint32_t) (((bit(0, row) ^ bit(1, row)) << 2) |
                    ((0) << 1) |
                    ((0/* bit<0>(row) */) << 0));
                break;
            case 2:
                // part2 -- good to 512 OK for 4
                row_swizzle = (uint32_t) (((bit(1, row)) << 3) |
                    ((0) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 3:
                // part3 -- good to 512
                row_swizzle = (uint32_t) (((bit(1, row)) << 3) |
                    ((bit(0, row)) << 2) |
                    ((bit(3, row)) << 1) |
                    ((0) << 0));
                break;
            case 4:
                // part4  -- good to 512
                row_swizzle = (uint32_t) (((bit(0, row)) << 3) |
                    ((bit(0, row) ^ bit(2, row)) << 2) |
                    ((bit(2, row)) << 1) |
                    ((bit(1, row)) << 0));
                break;
            case 5:
                // part5 -- good to 512
                row_swizzle = (uint32_t) (((bit(1, row)) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 6:
                // part6 -- good to 512
                row_swizzle = (uint32_t) (((bit(1, row)) << 2) |
                    ((0) << 0));
                break;
            case 7:
                // part7 -- good to 512
                row_swizzle = (uint32_t) (((bit(0, row) ^ bit(2, row)) << 3) |
                    ((bit(1, row)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 8:
                // part8 -- good to 512
                row_swizzle = (uint32_t) (((0) << 3) |
                    ((0) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 9:
                // part9 -- good to 512
                row_swizzle = (uint32_t) (((bit(0, row)) << 3) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 10:
                // part10 -- good to 512
                row_swizzle = (uint32_t) (((bit(1, row)) << 3) |
                    ((bit(0, row) ^ bit(1, row)) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 11:
                // part11 -- good to 512
                row_swizzle = (uint32_t) (((bit(0, row) ^ bit(1, row)) << 3) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 12:
            case 13:
            case 14:
            case 15:
                // part12 -- good to 512
                row_swizzle = (uint32_t) (((0) << 3) |
                    ((bit(0, row)) << 1) |
                    ((0) << 0));
                break;
            case 16:
                // part12 -- good to 512
                row_swizzle = (uint32_t) (((0) << 3) |
                    ((bit(0, row)) << 1) |
                    ((0) << 0));
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
        }

        bank_prime = (uint32_t) (((bit(3, bank) ^ bit(3, row_swizzle)) << 3) |
            ((bit(2, bank) ^ bit(2, row_swizzle)) << 2) |
            ((bit(1, bank) ^ bit(1, row_swizzle)) << 1) |
            ((bit(0, bank) ^ bit(0, row_swizzle)) << 0));

        switch(conf->numPartitions) {
            case 1:
                // part1  -- good to 512
                bnk_swizzle = (uint32_t) (((bit(1, bank_prime)) << 3) |
                    ((0) << 1));
                break;
            case 2:
                // part2 -- good to 512 OK for 4
                bnk_swizzle = (uint32_t) (((bit(0, bank_prime)) << 3) |
                    ((bit(1, bank_prime)) << 2) | 
                    ((0) << 1));
                break;
            case 3:
                // part3 -- good to 512
                bnk_swizzle = (uint32_t) (((bit(1, bank_prime)) << 3) |
                    ((0) << 0));
                break;
            case 4:
                // part4  -- good to 512
                bnk_swizzle = (uint32_t) (((bit(1, bank_prime)) << 3) |
                    ((bit(0, bank_prime)) << 2));
                break;
            case 5:
                // part5 -- good to 512
                bnk_swizzle = (uint32_t) (((bit(1, bank_prime)) << 3) |
                    ((bit(1, bank_prime)) << 2));
                break;
            case 6:
                // part6 -- good to 512
                bnk_swizzle = (uint32_t) (((bit(1, bank_prime) ^ bit(0, bank_prime)) << 3) |  // messy exception here
                    ((bit(0, bank_prime)) << 1) |
                    ((0) << 0));
                break;
            case 7:
                // part7 -- good to 512
                bnk_swizzle = (uint32_t) (((bit(1, bank_prime)) << 2) | 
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
                bnk_swizzle = (uint32_t) (((bit(1, bank_prime)) << 2) | 
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 10:
                // part10 -- good to 512
                bnk_swizzle = (uint32_t) (((bit(1, bank_prime)) << 3) |
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 11:
                // part11 -- good to 512
                bnk_swizzle = (uint32_t) (((bit(1, bank_prime)) << 2) | 
                    ((0) << 1) |
                    ((0) << 0));
                break;
            case 12:
            case 13:
            case 14:
            case 15:
                // part12 -- good to 512
                bnk_swizzle = (uint32_t) (((0) << 3) |
                    ((bit(0, bank_prime)) << 2) | 
                    ((0) << 0));
                break;
            case 16:
                // part12 -- good to 512
                bnk_swizzle = (uint32_t) (((0) << 3) |
                    ((bit(0, bank_prime)) << 2) | 
                    ((0) << 0));
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
        }

        tmp = ((bit(1, bank_prime) ^ bit(1, bnk_swizzle)) << 3) |
            ((bit(0, bank_prime) ^ bit(0, bnk_swizzle)) << 2) |
            ((bit(3, bank_prime) ^ bit(3, bnk_swizzle)) << 1) |
            ((bit(2, bank_prime) ^ bit(2, bnk_swizzle)) << 0);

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
                amap->pseudoChannel = commoncalc_fb_padr_pseudo_channel(tmp_fb_padr, (uint32_t) bit(3, tmp_col));
                fromRamif = true;
            }
            else {
                // reverse mapping from RBC where column is 1KB and has PC info
                uint32_t col_bit3 = commoncalc_fb_padr_pseudo_channel(tmp_fb_padr, amap->pseudoChannel);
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
        if(conf->numXbarL2Slices == 2){
            // PartitionInterleave 2048
            amap->remainder = amap->partition;
            amap->quotient = amap->padr >> 3;
            amap->offset = (uint32_t) (((bit(2, amap->padr))<< 10) |
                (amap->slice << 9) |
                (bits(1, 0, amap->padr) << 7) |
                (hacksector << 5) |
                (amap->l2Offset & 31)) ;
        }
        else if (conf->numXbarL2Slices == 4) {
            if (1/*conf->is2PAsPerFB*/) {
                // 4KB partition stride
                amap->remainder = amap->partition;
                // quotient[0] is slice[1]
                amap->quotient = amap->padr >> 3;
                amap->offset = (uint32_t) (((bit(1, amap->slice))<< 11) |
                                           (bit(2, amap->padr) << 10) |
                                           ((amap->slice & 1) << 9) |
                                           (bits(1, 0, amap->padr) << 7) |
                                           (hacksector << 5) |
                                           (amap->l2Offset & 31)); // FIXME: this should call commoncalcSlice4Local
            }
            else {
                // 4KB partition stride
                amap->remainder = amap->partition;
                // quotient[0] is slice[1]
                amap->quotient = amap->padr >> 2;
                amap->offset = (uint32_t) ((amap->slice << 9) |
                                           (bits(1, 0, amap->padr) << 7) |
                                           (hacksector << 5) |
                                           (amap->l2Offset & 31)); // FIXME: this should call commoncalcSlice4Local
            }
        }
        else {
            PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of slices: %d\n", conf->numXbarL2Slices);
            AMAP_ASSERT(0);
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
        int num_swizzle_bits = 30;

        //7 bit overlap in sliding window on address range, no consecutive two randoms repeat
        // Can't do dynamic allocation and init easily in C99
        uint32_t galois[30] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
        uint64_t upper_address = PA_value >> 16;
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        temp = (bits(PA_MSB, 15, PA_value) << 15) |
            (bit(10, PA_value) << 14) |
            (bits(14, 11, PA_value) << 10) |
            // slice0
            (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3 || conf->numXbarL2Slices == 1) ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(14, PA_value) ^ bit(0, swizzle)) << 9) |
            bits(8, 0, PA_value);

        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts2(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;

        const int num_swizzle_bits = 30;

        // Want to swizzle 3 bit wide field.
        // { part[0], slice[1:0] }
        //  gen_galois 0 1 1 30 2 1 1
        uint32_t galois[30] = {2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3};

        uint64_t upper_address = PA_value >> 16;   // start at bit 17 because 128KB is the minimum block that steps across all drams horizontally
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        temp = (bits(PA_MSB, 15, PA_value) << 15) |
            // 2K column bit
            (bit(10, PA_value) << 14) |
            (bits(14, 12, PA_value) << 11) |
            // subpartition
            // It's a judgment call whether to include bit<15>(PA_value), need to run perf compares
            // ((bit<10>(PA_value) ^ bit<1>(swizzle) ^ bit<13>(PA_value)) << 11) |
            ((bit(11, PA_value) ^ bit(1, swizzle) ^ bit(14, PA_value) ^ bit(15, PA_value)) << 10) |
            // slice0
            (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3) ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(10, PA_value) ^ bit(0, swizzle)) << 9) |
            bits(8, 0, PA_value);

        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts3(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;
        // james do galois
        // Galois Swizzle
        const int num_swizzle_bits = 30;

        //  gen_galois 0 1 0 30 2 2 1
        //          uint32_t galois[num_swizzle_bits] = {5, 3, 2, 7, 6, 5, 7, 6, 3, 2, 7, 6, 3, 2, 5, 3, 2, 7, 6, 3, 2, 7, 6, 5, 7, 6, 3, 2, 7, 6};
        // If I flip both part bits, the pattern is much nicer, at the expense of randomness of some rows of partitions
        uint32_t galois[30] = {7, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6};

        uint64_t upper_address = PA_value >> 18;
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0;i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        // Swizzling above 4KB must be identical for blocklinear, pitch.
        // This means bit 12 and up must be swizzled identically, manicured and Galois.
        // I'm swizzling bits [12:11] here because swizzling all partition bits together results in better swizzling.
        temp = (bits(PA_MSB, 15, PA_value) << 15) |
            (bit(10, PA_value) << 14) |
            ((bits(14, 13, PA_value)) << 12) |
            // part
            ((bit(12, PA_value) ^ bit(2, swizzle)) << 11) |
            // supb
            ((bit(11, PA_value) ^ bit(1, swizzle)) << 10) |
            // slice0
            (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3) ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(10, PA_value) ^ bit(0, swizzle)) << 9) |
            bits(8, 0, PA_value);
        //cout << "commoncalc_paks_part3 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts4(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // james do galois
            // Galois Swizzle
            const int num_swizzle_bits = 30;

            // Want to swizzle 3 bit wide field.
            // { part[0], slice[1:0] }
            //  gen_galois 0 1 0 39 2 2 1,  start at 5th element
            uint32_t galois[30] = {3, 6, 12, 8, 15, 14, 11, 7, 15, 5, 12, 8, 6, 13, 2, 8, 6, 7, 4, 15, 6, 12, 11, 5, 10, 7, 14, 5, 4, 9};

            uint64_t upper_address = PA_value >> 17;    // start at bit 17 because 128KB is the minimum block that steps across all drams horizontally
            // generate swizzle
            uint64_t swizzle= 0;
            int i = 0;
            for(i = 0;i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
            }

            temp = (bits(PA_MSB,15, PA_value) << 15) |
                (bit(10, PA_value) << 14) |
                // FB_part 1
                ((bit(14, PA_value)) << 13) |
                // FB part 0
                ((bit(11, PA_value) ^ bit(3, swizzle) ^ 
                  bit(12, PA_value) ^ bit(1, swizzle) ^ bit(15, PA_value) ^
                  bit(14, PA_value) ^ bit(16, PA_value)) << 12) |
                // slice 1
                ((bit(13, PA_value) ^ bit(2, swizzle) ^ bit(14, PA_value)) << 11) |            
                // 2K column bit
                ((bit(12, PA_value) ^ bit(1, swizzle) ^ bit(15, PA_value)) << 10) |
                // slice0
                ((bit(9, PA_value) ^ bit(10, PA_value) ^ bit(0, swizzle)) << 9) |
                bits(8,0, PA_value);

            amap->lower = temp;
            return;
        } else {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // james do galois
            // Galois Swizzle
            const int num_swizzle_bits = 30;

            // Want to swizzle 3 bit wide field.
            // { part[0], slice[1:0] }
            //  gen_galois 0 1 0 39 2 2 1,  start at 5th element
            uint32_t galois[30] = {6, 5, 7, 6, 3, 2, 7, 6, 3, 2, 5, 3, 2, 7, 6, 3, 2, 7, 6, 5, 7, 6, 3, 2, 7, 6, 5, 2, 3, 6};

            uint64_t upper_address = PA_value >> 17;    // start at bit 17 because 128KB is the minimum block that steps across all drams horizontally
            // generate swizzle
            uint64_t swizzle= 0;
            int i = 0;
            for(i = 0;i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
            }

            temp = (bits(PA_MSB, 15, PA_value) << 15) |
                // 2K column bit
                (bit(10, PA_value) << 14) |
                ((bits(14, 13, PA_value)) << 12) |
                // FB_part 0
                ((bit(12, PA_value) ^ bit(2, swizzle) ^ bit(14, PA_value)) << 11) |
                // subpartition
                ((bit(11, PA_value) ^ bit(1, swizzle) ^ bit(14, PA_value) ^ bit(15, PA_value)) << 10) |
                // slice0
                (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3) ? bit(9, PA_value):
                  bit(9, PA_value) ^ bit(10, PA_value) ^ bit(0, swizzle)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part3 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
            amap->lower = temp;
            return;
        }
    }

    void ReverseCommonCalcPAKSParts5(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;
        // Galois Swizzle
        const int num_swizzle_bits = 30;
        // gen_galois 0 1 0 30 2 3 1
        uint32_t galois[30] = {13, 6, 9, 14, 11, 13, 7, 2, 9, 6, 5, 11, 9, 10, 7, 5, 3, 9, 7, 2, 13, 3, 9, 6, 13, 7, 2, 9, 10, 13};

        // start at bit 15 to rotate 32KB
        uint64_t upper_address = PA_value >> 17;
        // generate swizzle
        int i = 0;
        uint64_t swizzle= 0;
        for(i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        temp = (bits(PA_MSB, 15, PA_value) << 15) |
            // 2K column bit
            (bit(10, PA_value) << 14) |
            (bit(14, PA_value) << 13) |
            // FB part 1
            ((bit(13, PA_value) ^ bit(3, swizzle)) << 12) |
            // FB_part 0
            ((bit(12, PA_value) ^ bit(2, swizzle)) << 11) |
            // subpartition
            ((bit(11, PA_value) ^ bit(1, swizzle)) << 10) |
            // bit 9 is slice
            ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
            bits(8,0, PA_value);
        //cout << "commoncalc_paks_part5 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts6(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;
        // Galois Swizzle
        const int num_swizzle_bits = 30;
        // gen_galois 0 1 0 30 2 3 1
        uint32_t galois[30] = {13, 6, 9, 14, 11, 13, 7, 2, 9, 6, 5, 11, 9, 10, 7, 5, 3, 9, 7, 2, 13, 3, 9, 6, 13, 7, 2, 9, 10, 13};

        // start at bit 15 to rotate 32KB
        uint64_t upper_address = PA_value >> 17;
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        temp = (bits(PA_MSB, 15, PA_value) << 15) |
            // 2K column bit
            (bit(10, PA_value) << 14) |
            (bit(14, PA_value) << 13) |
            // FB part 1
            ((bit(13, PA_value) ^ bit(3, swizzle) ^ bit(14, PA_value)) << 12) |
            // FB_part 0
            ((bit(12, PA_value) ^ bit(2, swizzle) ^ bit(14, PA_value)) << 11) |
            // subpartition
            ((bit(11, PA_value) ^ bit(1, swizzle) ^ bit(14, PA_value)) << 10) |
            // bit 9 is slice
            ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
            bits(8, 0, PA_value);
        //cout << "commoncalc_paks_part6 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
        amap->lower = temp;
        return;
    }

    // 2 slice part
    // swizzle PAKS bits 12 and above
    void ReverseCommonCalcPAKSParts7(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;
        // Galois Swizzle
        const int num_swizzle_bits = 30;
        // gen_galois 7 1 0 30 2 3 1
        uint32_t galois[30] = {9, 6, 5, 14, 7, 13, 6, 9, 3, 14, 5, 10, 3, 14, 5, 7, 10, 9, 2, 13, 3, 6, 9, 7, 13, 11, 2, 5, 10, 3};
        // start at bit 15 to rotate 32KB
        uint64_t upper_address = PA_value >> 18;
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        temp = (bits(PA_MSB, 15, PA_value) << 15) |
            // 2K column bit
            (bit(10, PA_value) << 14) |
            (bit(14, PA_value) << 13) |
            // FB part 1
            ((bit(13, PA_value) ^ bit(3, swizzle)) << 12) |
            // FB_part 0
            ((bit(12, PA_value) ^ bit(2, swizzle)) << 11) |
            // subpartition
            ((bit(11, PA_value) ^ bit(1, swizzle)) << 10) |
            // bit 9 is slice
            ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
            bits(8, 0, PA_value);
        //cout << "commoncalc_paks_part7 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts8(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;
        if (conf->numXbarL2Slices == 4) {
            if (1/*conf->is2PAsPerFB*/) {
                // Galois Swizzle
                const int num_swizzle_bits = 36;
                // gen_galois 2 0 0 0 36 5
                // Galois = 1, 2, 4, 8, 16, 3, 14, 20, 11, 9, 18, 7, 31, 25, 22, 13, 23, 29, 21, 12, 5, 10, 17, 26, 24, 15, 27, 19, 14, 12, 9, 4, 24, 6, 1, 19, 
                uint32_t galois[num_swizzle_bits] = {3, 14, 20, 11, 9, 18, 7, 31, 25, 22, 13, 23, 29, 21, 12, 5, 10, 17, 26, 24, 15, 27, 19, 14, 12, 9, 4, 24, 6, 1, 19};
                uint64_t upper_address = PA_value >> 18;
                // generate swizzle
                uint32_t swizzle= 0;
                for(int i=0;i<num_swizzle_bits;++i){
                    swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
                }
                temp =
                    (bits(PA_MSB, 16, PA_value) << 16) |
                        
                    ((bit(13, PA_value) ^ bit(4, swizzle) ^ bit(11, PA_value) ^ bit(2, swizzle) ^ bit(15, PA_value) ^ bit(17, PA_value)) << 15) |
                    // FB part 2
                    (bit(10, PA_value) << 14) |
                    // FB part 1
                    (bit(15, PA_value) << 13) |
                    // FB_part 0
                    ((bit(12, PA_value) ^ bit(3, swizzle) ^ bit(15, PA_value)) << 12) |
                    // slice 1
                    ((bit(11, PA_value) ^ bit(2, swizzle) ^ bit(15, PA_value) ^ bit(17, PA_value)) << 11) |
                    // column
                    // bit(14, PA_value) gets 2K bank hit horizontally in coarse raster path
                    ((bit(14, PA_value) ^ bit(1, swizzle) ^ bit(16, PA_value)) << 10) |
                    // slice 0
                    ((bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
                    bits(8, 0, PA_value);
            } else {
                // FermiPhysicalAddress::m_2PartitionsPerFB) = 0
                // Galois Swizzle
                const int num_swizzle_bits = 36;
                // gen_galois 2 0 0 0 36 5
                uint32_t galois[num_swizzle_bits] = {3, 14, 20, 11, 9, 18, 7, 31, 25, 22, 13, 23, 29, 21, 12, 5, 10, 17, 26, 24, 15, 27, 19, 14, 12, 9, 4, 24, 6, 1, 19};
                uint64_t upper_address = PA_value >> 17;
                // generate swizzle
                uint32_t swizzle= 0;
                for(int i=0;i<num_swizzle_bits;++i){
                    swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
                }
                temp =
                    (bits(PA_MSB, 16, PA_value) << 16) |
                        
                    ((bit(15, PA_value)) << 15) |
                    ((bit(10, PA_value) ^ bit(4, swizzle) ^ bit(12, PA_value) ^ bit(1, swizzle) ^ bit(11, PA_value) ^ bit(2, swizzle) ^ bit(16, PA_value) ^ bit(15, PA_value)) << 14) |
                    // FB part 2
                    ((bit(14, PA_value)) << 13) |
                    // FB part 1
                    ((bit(13, PA_value) ^ bit(3, swizzle) ^ bit(14, PA_value)) << 12) |
                    // FB part 0, subpart
                    ((bit(11, PA_value) ^ bit(2, swizzle) ^ bit(16, PA_value)) << 11) |
                    // column
                    // bit(14, PA_value) gets 2K bank hit horizontally in coarse raster path
                    // slice 1
                    ((bit(12, PA_value) ^ bit(1, swizzle) ^ bit(11, PA_value) ^ bit(2, swizzle) ^ bit(16, PA_value) ^ bit(15, PA_value)) << 10) |
                    // slice 0
                    ((bit(9, PA_value) ^ bit(0, swizzle) ^ bit(14, PA_value)) << 9) |
                    bits(8, 0, PA_value);
            }

            // no pseudo channel swizzling in paks, POR
            // used for 1, 2 pseudo channels
            
        } else {
            // slices = 2
            // Galois Swizzle
            const int num_swizzle_bits = 30;
            uint32_t galois[30] = { 5, 15, 14, 7, 5, 15, 6, 1, 11, 9, 14, 1, 2, 9, 15, 1, 2, 7, 9, 10, 1, 14, 7, 10, 11, 5, 2, 15, 1, 6};

            uint64_t upper_address = PA_value >> 17;
            // generate swizzle
            uint64_t swizzle= 0;
            int i = 0;
            for(i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
            }

            // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            temp = (bits(PA_MSB, 15, PA_value) << 15) |
                // 2K column bit
                (bit(10, PA_value) << 14) |
                (bit(14, PA_value) << 13) |
                // FB part 1
                ((bit(13, PA_value) ^ bit(3, swizzle) ^ bit(14, PA_value)) << 12) |
                // FB_part 0
                ((bit(12, PA_value) ^ bit(2, swizzle) ^ bit(15, PA_value)) << 11) |
                // subpartition
                ((bit(11, PA_value) ^ bit(1, swizzle) ^ bit(14, PA_value) ^ bit(16, PA_value)) << 10) |
                // bit 9 is slice
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
                  bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
                bits(8,0, PA_value);
        }
        
        //cout << "commoncalc_paks_part8 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts9(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;
        // Galois Swizzle
        const int num_swizzle_bits = 30;
        // gen_galois 22 0 0 30 2 4 1
        uint32_t galois[30] = {17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7};
        uint64_t upper_address = PA_value >> 18;
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
        // to satisfy kind agnostic copy for sparse textures.
        temp = ((bits(PA_MSB, 15, PA_value)) << 15) |
            // 2K column bit
            (bit(10, PA_value) << 14) |
            // FB part 2
            ((bit(14, PA_value) ^ bit(4, swizzle)) << 13) |
            // FB part 1
            ((bit(13, PA_value) ^ bit(3, swizzle) ^ bit(14, PA_value) ^ bit(4, swizzle)) << 12) |
            // FB_part 0
            ((bit(12, PA_value) ^ bit(2, swizzle)) << 11) |
            // subpartition
            ((bit(11, PA_value) ^ bit(1, swizzle)) << 10) |
            // bit 9 is slice
            ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
            bits(8, 0, PA_value);
        //cout << "commoncalc_paks_part9 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts10(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;
        // Galois Swizzle
        const int num_swizzle_bits = 30;
        // gen_galois 22 0 0 30 2 4 1
        uint32_t galois[30] = {17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7};
        uint64_t upper_address = PA_value >> 18;
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
        // to satisfy kind agnostic copy for sparse textures.
        temp = (bits(PA_MSB, 15, PA_value) << 15) |
            // 2K column bit
            (bit(10, PA_value) << 14) |
            // FB part 2
            ((bit(14, PA_value) ^ bit(4, swizzle)) << 13) |
            // FB part 1
            ((bit(13, PA_value) ^ bit(3, swizzle)) << 12) |
            // FB_part 0
            ((bit(12, PA_value) ^ bit(2, swizzle)) << 11) |
            // subpartition
            ((bit(11, PA_value) ^ bit(1, swizzle) ^ bit(14, PA_value) ^ bit(4, swizzle)) << 10) |
            // bit 9 is slice
            ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
            bits(8, 0, PA_value);

        //cout << "commoncalc_paks_part10 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts11(const AmapConf *conf, AddressMapV1 *amap) {
        uint64_t PA_value = amap->paks;
        uint64_t temp = 0;
        // Galois Swizzle
        const int num_swizzle_bits = 30;
        // gen_galois 22 0 0 30 2 4 1
        uint32_t galois[30] = {17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7};
        uint64_t upper_address = PA_value >> 18;
        // generate swizzle
        uint64_t swizzle= 0;
        int i = 0;
        for(i = 0; i < num_swizzle_bits; ++i){
            swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
        }

        // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
        // to satisfy kind agnostic copy for sparse textures.
        temp = ((bits(PA_MSB, 15, PA_value) ^ bit(14, PA_value) ^ bit(4, swizzle)) << 15) |
            // 2K column bit
            (bit(10, PA_value) << 14) |
            // FB part 2
            ((bit(14, PA_value) ^ bit(4, swizzle)) << 13) |
            // FB part 1
            ((bit(13, PA_value) ^ bit(3, swizzle)) << 12) |
            // FB_part 0
            ((bit(12, PA_value) ^ bit(2, swizzle)) << 11) |
            // subpartition
            ((bit(11, PA_value) ^ bit(1, swizzle)) << 10) |
            // bit 9 is slice
            ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
              bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
            bits(8, 0, PA_value);
        //cout << "commoncalc_paks_part11 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
        amap->lower = temp;
        return;
    }

    void ReverseCommonCalcPAKSParts12(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // galois swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] ={49, 58, 9, 63, 33, 39, 49, 34, 23, 58, 17, 35, 41, 15, 14, 7, 50, 11, 33, 51, 9, 30, 57, 38, 63, 37, 47, 62, 57, 18}; 

            uint64_t upper_address = PA_value >> 19;
            // generate swizzle
            uint64_t swizzle= 0;
            int i = 0;
            for(i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
            }

            // any swizzling done with bits pa[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            temp = (bits(PA_MSB,16, PA_value) << 16) |
                // Putting PA[10] in part[2] because that maps left/right crossbar halves, hence half of GNIC ports
                // FB part 3
                ((bit(15, PA_value) ^ bit(5, swizzle)) << 15) |
                // FB part 2
                ((bit(10, PA_value)) << 14) |
                // FB part 1
                ((bit(13, PA_value) ^ bit(4, swizzle)
                  ^ bit(11, PA_value) ^ bit(2, swizzle)
                  ^ bit(12, PA_value) ^ bit(3, swizzle)
                  ^ bit(16, PA_value) ^ bit(18, PA_value)) << 13) |
                // FB_part 0
                ((bit(12, PA_value) ^ bit(3, swizzle) ^ bit(15, PA_value) ^ bit(5, swizzle)) << 12) |
                // column
                ((bit(11, PA_value) ^ bit(2, swizzle)
                  ^ bit(12, PA_value) ^ bit(3, swizzle)
                  ^ bit(16, PA_value) ^ bit(18, PA_value)) << 11) |
                // slice 1
                ((bit(14, PA_value) ^ bit(1, swizzle)) << 10) |
                // slice 0
                ((bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value) ^ bit(18, PA_value)) << 9) |
                bits(8,0, PA_value);
            amap->lower = temp;
            return;
 
        } else {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // galois swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] = {17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7};
            uint64_t upper_address = PA_value >> 18;
            // generate swizzle
            uint64_t swizzle= 0;
            int i = 0;
            for(i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
            }

            // any swizzling done with bits pa[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            temp = (bits(PA_MSB, 15, PA_value) << 15) |
                // 2k column bit
                (bit(10, PA_value) << 14) |
                // fb part 2
                ((bit(14, PA_value) ^ bit(4, swizzle)) << 13) |
                // fb part 1
                ((bit(13, PA_value) ^ bit(3, swizzle)) << 12) |
                // fb_part 0
                ((bit(12, PA_value) ^ bit(2, swizzle) ^ bit(16, PA_value)) << 11) |
                // subpartition
                ((bit(11, PA_value) ^ bit(1, swizzle) ^ bit(14, PA_value) ^ bit(4, swizzle)) << 10) |
                // bit 9 is slice
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
                  bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part12 swizzle=0x" << std::hex << swizzle << " paks=0x" << temp << endl;
            amap->lower = temp;
            return;
        }
    }

    void ReverseCommonCalcPAKSParts13(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // galois swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] ={49, 58, 9, 63, 33, 39, 49, 34, 23, 58, 17, 35, 41, 15, 14, 7, 50, 11, 33, 51, 9, 30, 57, 38, 63, 37, 47, 62, 57, 18};

            uint64_t upper_address = PA_value >> 19;
            // generate swizzle
            uint64_t swizzle= 0;
            int i = 0;
            for(i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
            }

            // any swizzling done with bits pa[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            temp = (bits(PA_MSB,16, PA_value) << 16) |
                // Putting PA[10] in part[2] because that maps left/right crossbar halves, hence half of GNIC ports
                // FB part 3
                ((bit(15, PA_value) ^ bit(5, swizzle) ^ bit(11, PA_value) ^ bit(2, swizzle) ^ bit(13, PA_value) ^ bit(4, swizzle) ^ bit(17, PA_value)) << 15) |
                // FB part 2
                ((bit(10, PA_value)) << 14) |
                // FB part 1
                ((bit(13, PA_value) ^ bit(4, swizzle)) << 13) |
                // FB_part 0
                ((bit(12, PA_value) ^ bit(3, swizzle)) << 12) |
                // column
                ((bit(11, PA_value) ^ bit(2, swizzle) ^ bit(13, PA_value) ^ bit(4, swizzle) ^ bit(17, PA_value)) << 11) |
                // slice 1
                ((bit(14, PA_value) ^ bit(1, swizzle) ^ bit(13, PA_value) ^ bit(4, swizzle)) << 10) |
                // slice 0
                 ((bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
                bits(8,0, PA_value);
            amap->lower = temp;
            return;
 
        } else {
            ReverseCommonCalcPAKSParts12(conf, amap);
        }
    }
 
    void ReverseCommonCalcPAKSParts14(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // galois swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] = {49, 58, 9, 63, 33, 39, 49, 34, 23, 58, 17, 35, 41, 15, 14, 7, 50, 11, 33, 51, 9, 30, 57, 38, 63, 37, 47, 62, 57, 18};
            
            uint64_t upper_address = PA_value >> 19;
            // generate swizzle
            uint64_t swizzle= 0;
            int i = 0;
            for(i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
            }

            // any swizzling done with bits pa[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            temp = (bits(PA_MSB,16, PA_value) << 16) |
                // Putting PA[10] in part[2] because that maps left/right crossbar halves, hence half of GNIC ports
                // FB part 3
                ((bit(15, PA_value) ^ bit(5, swizzle) ^ bit(11, PA_value) ^ bit(2, swizzle) ^ bit(13, PA_value) ^ bit(4, swizzle) ^ bit(17, PA_value)) << 15) |
                // FB part 2
                ((bit(10, PA_value)) << 14) |
                // FB part 1
                ((bit(13, PA_value) ^ bit(4, swizzle)) << 13) |
                // FB_part 0
                ((bit(12, PA_value) ^ bit(3, swizzle) ^ bit(15, PA_value) ^ bit(5, swizzle) ^ bit(11, PA_value) ^ bit(2, swizzle) ^ bit(13, PA_value) ^ bit(4, swizzle) ^ bit(17, PA_value)) << 12) |
                // column
                ((bit(11, PA_value) ^ bit(2, swizzle) ^ bit(13, PA_value) ^ bit(4, swizzle) ^ bit(17, PA_value)) << 11) |
                // slice 1
                ((bit(14, PA_value) ^ bit(1, swizzle) ^ bit(13, PA_value ) ^ bit(4, swizzle)) << 10) |
                // slice 0
                ((bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value) ^ bit(16, PA_value)) << 9) |
                bits(8,0, PA_value);
            amap->lower = temp;
            return;
 
        } else {
            ReverseCommonCalcPAKSParts12(conf, amap);
        }
    }

    void ReverseCommonCalcPAKSParts15(const AmapConf *conf, AddressMapV1 *amap) {
        if (conf->numXbarL2Slices == 4) {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // galois swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] = {49, 58, 9, 63, 33, 39, 49, 34, 23, 58, 17, 35, 41, 15, 14, 7, 50, 11, 33, 51, 9, 30, 57, 38, 63, 37, 47, 62, 57, 18};
            
            uint64_t upper_address = PA_value >> 19;
            // generate swizzle
            uint64_t swizzle= 0;
            int i = 0;
            for(i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
            }

            // any swizzling done with bits pa[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            temp = (bits(PA_MSB,16, PA_value) << 16) |
                // Putting PA[10] in part[2] because that maps left/right crossbar halves, hence half of GNIC ports
                // FB part 3
                ((bit(15, PA_value) ^ bit(5, swizzle) ^ bit(11, PA_value) ^ bit(2, swizzle) ^ bit(13, PA_value) ^ bit(4, swizzle) ^ bit(16, PA_value)) << 15) |
                // FB part 2
                ((bit(10, PA_value)) << 14) |
                // FB part 1
                ((bit(13, PA_value) ^ bit(4, swizzle)) << 13) |
                // FB_part 0
                ((bit(12, PA_value) ^ bit(3, swizzle)) << 12) |
                // column
                ((bit(11, PA_value) ^ bit(2, swizzle) ^ bit(13, PA_value) ^ bit(4, swizzle) ^ bit(16, PA_value)) << 11) |
                // slice 1
                ((bit(14, PA_value) ^ bit(1, swizzle)) << 10) |
                // slice 0
                 ((bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value) ^ bit(17, PA_value)) << 9) |
                bits(8,0, PA_value);
            amap->lower = temp;
            return;
 
        } else {
            ReverseCommonCalcPAKSParts12(conf, amap);
        }
    }


    void ReverseCommonCalcPAKSParts16(const AmapConf *conf, AddressMapV1 *amap) {
        // 2 site HBM looks like Maxwell mapping
        // 2 slices per subPartition.  16 subpartitions.  This mode for 2 site HBM, but we use all the L2 slices to FB.
        // 512B slice
        if (conf->numXbarL2Slices == 2) {

            //AMAP_INFO_TAG PRINTF(("2 slices mapping\n"));
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] = {17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7};
            uint64_t upper_address = PA_value >> 18;
            // generate swizzle
            uint64_t swizzle= 0;
            int i = 0;
            for(i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
            }

            // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            temp = (bits(PA_MSB,15, PA_value) << 15) |
                ((bit(10, PA_value)) << 14) |
                ((bit(14, PA_value) ^ bit(4, swizzle)) << 13) |
                ((bit(13, PA_value) ^ bit(3, swizzle)) << 12) |
                ((bit(12, PA_value) ^ bit(2, swizzle) ^ bit(16, PA_value)) << 11) |
                ((bit(11, PA_value) ^ bit(1, swizzle) ^ bit(14, PA_value) ^ bit(4, swizzle)) << 10) |
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value):
                        bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) | 
                        bits(8,0, PA_value);

            amap->lower = temp;
            //AMAP_INFO_TAG PRINTF(("reversePAKSParts16 get lower=%x\n", amap->lower));
            return;
        }
        if (conf->numXbarL2Slices == 4) {

            //AMAP_INFO_TAG PRINTF(("4 slices mapping\n"));
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[num_swizzle_bits] = {49, 58, 9, 63, 33, 39, 49, 34, 23, 58, 17, 35, 41, 15, 14, 7, 50, 11, 33, 51, 9, 30, 57, 38, 63, 37, 47, 62, 57, 18};

            uint64_t upper_address = PA_value >> 19;
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
            }
            // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
            //
            temp = (bits(PA_MSB,16, PA_value) << 16) |
                // Putting PA[10] in part[2] because that maps left/right crossbar halves, hence half of GNIC ports
                // FB part 3
                ((bit(15, PA_value) ^ bit(5, swizzle) ^ bit(11, PA_value) ^ bit(2, swizzle) ^ bit(12, PA_value) ^ bit(4, swizzle) ^ bit(18, PA_value)) << 15) |
                // FB part 2
                ((bit(10, PA_value)) << 14) |
                // FB part 1
                ((bit(12, PA_value) ^ bit(4, swizzle)) << 13) |
                // FB_part 0
                ((bit(13, PA_value) ^ bit(3, swizzle) ^ bit(16, PA_value)) << 12) |
                // column
                ((bit(11, PA_value) ^ bit(2, swizzle) ^ bit(12, PA_value) ^ bit(4, swizzle) ^ bit(18, PA_value)) << 11) |
                // slice 1
                ((bit(14, PA_value) ^ bit(17, PA_value) ^ bit(1, swizzle)) << 10) |
                // slice 0
                 ((bit(9, PA_value) ^ bit(0, swizzle) ^ bit(12, PA_value) ^ bit(4, swizzle) ^ bit(10, PA_value) ^ bit(16, PA_value)) << 9) |
                bits(8,0, PA_value);

            amap->lower = temp;

            //AMAP_INFO_TAG PRINTF(("lower=%x\n", amap->lower));
            return;
        }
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

    void reversePAKS2PA (const AmapConf *conf, AddressMapV1 *amap) {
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

        // Will need to swizzle the bit 8 9 for pitch kind
        if (amap->pteKind == PTE_KIND_PITCH) {
            reversepaks_lower_pitchlinear(amap);
        }
        else {
            amap->pa = amap->lower;
        }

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
        amap->fbpId = amap->slice / conf->numFBHubPorts;
    }

    void transFBHubPort2Slice(const AmapConf *conf, AddressMapV1 *amap) {
        AMAP_ASSERT(conf->numFBHubPorts && "amaplib: FBHub ports not configured. Configure it first!\n");
        amap->slice = amap->fbpId * conf->numFBHubPorts + amap->fbHubPort;
    }

    void transPA2RAW(const AmapConf *conf, AddressMapV1 *amap, bool throughNVLink) {
        AmapConf tmpConf = *conf;
        if (throughNVLink) {
            tmpConf.numPartitions = 1;
        }

        transPA2Padr(&tmpConf, amap);

        switch (amap->partition) {
        case 0: amap->nodeId = throughNVLink ? ENUM_node_id_t_NODE_HUB_0 : ENUM_node_id_t_NODE_FBP_0; break;
        case 1: amap->nodeId = throughNVLink ? ENUM_node_id_t_NODE_HUB_1 : ENUM_node_id_t_NODE_FBP_1; break;
        case 2: amap->nodeId = throughNVLink ? ENUM_node_id_t_NODE_HUB_2 : ENUM_node_id_t_NODE_FBP_2; break;
        case 3: amap->nodeId = throughNVLink ? ENUM_node_id_t_NODE_HUB_3 : ENUM_node_id_t_NODE_FBP_3; break;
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

    void transRAW2PA(const AmapConf *conf, AddressMapV1 *amap, bool throughNVLink) {
        AmapConf tmpConf = *conf;
        if (throughNVLink) {
            tmpConf.numPartitions = 1;
        }

        amap->partition = amap->nodeId >> 1;

        transPadr2PA(&tmpConf, amap);
    }


// Access Counters gvlit1 specific defines (Changes to //hw/nvgpu/manuals/pri_fb.ref must be reflected here!)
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
        if (conf->numDRAMPseudoChannels == 2) {
            PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_COL, ((amap->column / 8) << 1)); // Bug 1596224
        } else {
            PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_COL, (amap->column / 8));
        }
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
        if (conf->numDRAMPseudoChannels == 2) {
            //HBM2 mode, handle the COL[5] bit specially
            //Insert a new bit as COL[5] and make it 0
            col_in_bits = ((col_in_bits >> 8) << 9) | (uint32_t)bits(7, 0, col_in_bits);
        }

        uint32_t addr_col = (col_in_bits >> (conf->dramColBits + 5 - 11));
        uint32_t addr_ext_col = (uint32_t)bits(conf->dramColBits + 5 - 11 - 1, 0, col_in_bits); 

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
        uint32_t col_in_bits = ((uint32_t)bits(10, 0, addr_col) << (conf->dramColBits + 5 - 11)) | (uint32_t)bits(conf->dramColBits + 5 - 11 - 1, 0, addr_ext_col);

        if (conf->numDRAMPseudoChannels == 2) {
            //HBM2 mode, handle the COL[5] bit specially
            if(bit(8, col_in_bits)) {
                PRINTF_ERROR(AMAP_ERROR_TAG "COL[5] should be 0 in HBM2 mode, ECC_ADDR_COL %d\n", addr_col);
                AMAP_ASSERT(0);
            }
            //Remove COL[5] bit
            col_in_bits = ((col_in_bits >> 9) << 8) | (uint32_t)bits(7, 0, col_in_bits);
        }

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
        
        ByteOffset = (amap->compTagLine * conf->GOBsPerComptagLinePerSlice) + (((amap->padr % GOB_SIZE) >> 2) % conf->GOBsPerComptagLinePerSlice); // right shift 2 because m_padr is 128B aligned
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

        ByteOffset = (amap->compTagLine * conf->GOBsPerComptagLinePerSlice) + (((amap->padr % GOB_SIZE) >> 2) % conf->GOBsPerComptagLinePerSlice); // right shift 2 because m_padr is 128B aligned
        uint64_t PadrOffset = ByteOffset >> 7;
        
        amap->cbcPadr = (conf->cbcBase << 2) + PadrOffset; // CBC base is 2KB aligned. In slice it is 512B aligned because 4 slices per partition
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
        Gplit3CBCMap.pteKind = amap->pteKind;
        Gplit3CBCMap.pageSize = amap->pageSize;
        Gplit3CBCMap.aperture = amap->aperture;
        Gplit3CBCMap.partition = amap->partition;
        Gplit3CBCMap.slice = amap->slice;
        Gplit3CBCMap.padr = amap->cbcPadr;
        Gplit3CBCMap.l2SectorMask = (1 << amap->cbcSector);
        Gplit3CBCMap.l2Offset = 0;
        transPadr2RBC(conf, &Gplit3CBCMap);
        amap->cbcRamif = Gplit3CBCMap.ramif;
    }

    void transCBC2PA (const AmapConf *conf, AddressMapV1 *amap) {
        AddressMapV1 Gplit3CBCMap;
        Gplit3CBCMap.pteKind = amap->pteKind;
        Gplit3CBCMap.pageSize = amap->pageSize;
        Gplit3CBCMap.aperture = amap->aperture;
        Gplit3CBCMap.partition = amap->partition;
        Gplit3CBCMap.slice = amap->slice;
        Gplit3CBCMap.padr = amap->cbcPadr;
        Gplit3CBCMap.l2SectorMask = (1 << amap->cbcSector);
        Gplit3CBCMap.l2Offset = 0;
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
        if (!((amap->pteKind == PTE_KIND_PITCH) || (amap->pteKind == PTE_KIND_PITCH_NO_SWIZZLE))) {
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
        if (!((amap->pteKind == PTE_KIND_PITCH) || (amap->pteKind == PTE_KIND_PITCH_NO_SWIZZLE))) {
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


    void configAmapPartitions(AmapConf *gvlit1Conf, uint32_t numPartitions) {
        gvlit1Conf->numPartitions   = numPartitions;
        computePartitionInterleave(gvlit1Conf);
    }

    void configAmapL2Slices(AmapConf *gvlit1Conf, uint32_t numL2Slices) {
        gvlit1Conf->numXbarL2Slices = numL2Slices;
    }

    void configAmapL2Sectors(AmapConf *gvlit1Conf, uint32_t numL2Sectors) {
        gvlit1Conf->numL2Sectors = numL2Sectors;
        switch (numL2Sectors) {
        case 4:
            gvlit1Conf->numL2LineSizeBits = 7;
            break;
        case 8:
            gvlit1Conf->numL2LineSizeBits = 8;
            break;
        default:
            PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of l2 sectors: %d\n", numL2Sectors);
            AMAP_ASSERT(0);
            break;
        }
    }

    void configAmapDramBanks(AmapConf *gvlit1Conf, uint32_t numDramBanks) {
        gvlit1Conf->numDramBanks = numDramBanks;
        computeDramBankBits(gvlit1Conf);
    }

    void configAmapExtDramBanks(AmapConf *gvlit1Conf, uint32_t numExtDramBanks) {
        gvlit1Conf->numExtDRAMBanks = numExtDramBanks;
        computeDramExtBankBits(gvlit1Conf);
    }

    void configAmapDramPageSize(AmapConf *gvlit1Conf, uint32_t dramPageSize) {
        gvlit1Conf->dramPageSize = dramPageSize;
        computeDramColBits(gvlit1Conf);
    }

    void configAmapPseudoChannels(AmapConf *gvlit1Conf, uint32_t numPseudoChannels) {
        gvlit1Conf->numDRAMPseudoChannels = numPseudoChannels;
        computeDramPseudoChannelBits(gvlit1Conf);
    }

    void configAmap2PasPerFb(AmapConf *gvlit1Conf, bool b2PAsPerFb) {
        gvlit1Conf->is2PAsPerFB = b2PAsPerFb;
    }

    void configAmapDramRanks(AmapConf *gvlit1Conf, bool bdualRank, uint32_t numBanksPerRank) {
        gvlit1Conf->HBMRankEnable = bdualRank;
        gvlit1Conf->numHBMBanks = numBanksPerRank;
        if (bdualRank && numBanksPerRank == 16) {
            gvlit1Conf->numExtDRAMBanks = 1;
        }
        else {
            gvlit1Conf->numExtDRAMBanks = 0;
        }
        computeDramExtBankBits(gvlit1Conf);
    }

    void configAmapEccOn(AmapConf *gvlit1Conf, bool bEccOn) {
        gvlit1Conf->isECCOn = bEccOn;
    }

    void configAmapEccPageSize(AmapConf *gvlit1Conf, uint32_t eccPageSize) {
        gvlit1Conf->eccPageSize = eccPageSize;
        gvlit1Conf->ltcLinesPerPage = gvlit1Conf->eccPageSize / (1 << gvlit1Conf->numL2LineSizeBits);  // 128 should be replaced with a proper line size

        uint32_t line_size_check_bits = (1 << gvlit1Conf->numL2LineSizeBits) + 8;
        gvlit1Conf->eccLinesPerPage = gvlit1Conf->eccPageSize / line_size_check_bits;
    }

    void configAmapFBHubPorts(AmapConf *gvlit1Conf, uint32_t numFBHubPorts, uint32_t numAccCounterBanks) {
        gvlit1Conf->numFBHubPorts = numFBHubPorts;
        gvlit1Conf->numAccCounterBanks = numAccCounterBanks;
    }

} //namespace gvlit1
#ifdef USE_LOCAL_AMAPLIB
}
#endif

