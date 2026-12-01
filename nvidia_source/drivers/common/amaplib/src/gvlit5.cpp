/*
* NVIDIA_COPYRIGHT_BEGIN
*
* Copyright 2014-2016 by NVIDIA Corporation.  All rights reserved.  All
* information contained herein is proprietary and confidential to NVIDIA
* Corporation.  Any use, reproduction, or disclosure without the written
* permission of NVIDIA Corporation is prohibited.
*
* NVIDIA_COPYRIGHT_END
*/

#define DEBUG_MODE 0

#include "gvlit5.h"

#define PA_MSB 39
#define NUM_GALOIS_BANK_SWIZZLE_BITS 17
#define NUM_GALOIS_PSEUDO_CHANNEL_SWIZZLE_BITS 25
#define RAMIF_ADDR_PART_BITS 37
#define GOB_SIZE 512

#ifdef USE_LOCAL_AMAPLIB
namespace AMAPLIB_HW {
#endif
    namespace gvlit5 {

        //These defines are specific to each litter
#define NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_COL                        9:0 /* RWIVF */ 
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
            uint64_t bits(int msb, int lsb, uint64_t address) {
#if DEBUG_MODE==1
            AMAP_ASSERT(msb >= 0 && lsb >= 0 && msb > lsb && msb < 64);
#endif
            return (msb == 63 && lsb == 0) ? address : ((address >> lsb) & (((uint64_t)1 << (uint64_t)(msb - lsb + 1)) - 1));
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
            while (x >>= 1) {
                ret++;
            }
            return ret;
        }


        void computePartitionInterleave(AmapConf *Conf) {
            switch (Conf->numPartitions) {
            case 16:
            case 15:
            case 14:
            case 13:
            case 12:
            case 11:
            case 10:
            case 9:
            case 8:
            case 7:
            case 6:
            case 5:
            case 4:
            case 3:
            case 2:
            case 1:
                Conf->partitionInterleave = 2048; // 1KB partition interleave
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", Conf->numPartitions);
                AMAP_ASSERT(0);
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
            PRINTF(AMAP_INFO_TAG "litter name = GVLIT5\n");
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
        }

        void configAmap(const ConfParamsV1 *conf_ptr, AmapConf *Conf) {

            Conf->numPartitions = conf_ptr->numPartitions;
            Conf->numXbarL2Slices = conf_ptr->numSlices;
            Conf->numDramBanks = conf_ptr->numBanks;
            Conf->numExtDRAMBanks = conf_ptr->numExtBanks;
            Conf->dramPageSize = conf_ptr->dramPageSize;
            Conf->numDRAMPseudoChannels = conf_ptr->numPseudoChannels;
            Conf->is2PAsPerFB = conf_ptr->b2PAsPerFb;

            Conf->isECCOn = conf_ptr->isECCOn;

            // Hardcoded config
            Conf->numL2Sets = 64;
            Conf->numL2SetsBits = 6;
            Conf->fbDataBusWidth = 32;
            Conf->numL2Sectors = 4;
            Conf->numL2LineSizeBits = 7;
            Conf->numL2Banks = 4;
            Conf->l2BankSwizzleSetting = true;
            Conf->numSubps = 2;

            computePartitionInterleave(Conf);
            computeDramBankBits(Conf);
            computeDramExtBankBits(Conf);
            computeDramPseudoChannelBits(Conf);
            computeDramColBits(Conf);
            SetEccPageSize(Conf);

            // Mark cbc and pf not configured
            Conf->cbcConfigured = false;
            Conf->pfConfigured = false;

            Conf->numFBHubPorts = 0;

            Conf->newPitchSwizzle = false;

            //printAmapConf(gplit3Conf);
        }

        void configCBC(uint32_t _CBCBase, uint32_t _CBCLineSize, AmapConf *conf) {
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
            //Assuming 64K page size for now, add calculations for other page sizes later
            uint32_t GOBs_per_comptagline_per_slice = 0;
            uint32_t gobs_per_comptagline = 0;
            uint32_t comptaglines_per_cache_line = 0;

            // because we have partition interleave (div 2KB). Each partition is going to have num of GOBs in multiple of 4
            gobs_per_comptagline = (uint32_t)((CEILING_DIV((64 / 2), conf->numPartitions)) * 4);
            GOBs_per_comptagline_per_slice = (uint32_t)CEILING_DIV(gobs_per_comptagline, conf->numXbarL2Slices);
            comptaglines_per_cache_line = conf->cbcLineSize / GOBs_per_comptagline_per_slice;
            // also pass out so TRS can use them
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
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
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
                (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3 || conf->numXbarL2Slices == 1) ? bit(9, PA_value) :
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
                // ((bit<10>(PA_value) ^ bit<1>(swizzle) ^ bit<13>(PA_value)) << 11) |
                ((bit(10, PA_value) ^ bit(1, amap->swizzle) ^ bit(13, PA_value) ^ bit(15, PA_value)) << 11) |
                // 2K column bit
                (bit(14, PA_value) << 10) |
                // slice0
                (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3) ? bit(9, PA_value) :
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
                (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3) ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(14, PA_value) ^ bit(0, amap->swizzle)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part3 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
            amap->paks = temp;
            return;
        }

        void CommonCalcPAKSTrcParts4(const AmapConf *conf, AddressMapV1 *amap) {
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
                (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3) ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(14, PA_value) ^ bit(0, amap->swizzle)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part3 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
            amap->paks = temp;
            return;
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part5 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part6 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part7 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
            amap->paks = temp;
            return;
        }

        void CommonCalcPAKSTrcParts8(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;
            uint64_t temp = 0;

            // Any swizzling done with bits PA[16] and above must be common to pitch and blocklinear
            // to satisfy kind agnostic copy for sparse textures.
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
                bits(8, 0, PA_value);

            //cout << "commoncalc_paks_part8 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part9 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
                bits(8, 0, PA_value);

            //cout << "commoncalc_paks_part10 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part11 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
            amap->paks = temp;
            return;
        }

        void CommonCalcPAKSTrcParts12(const AmapConf *conf, AddressMapV1 *amap) {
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part12 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
            amap->paks = temp;
            return;
        }

        void CommonCalcPAKSTrcParts16(const AmapConf *conf, AddressMapV1 *amap) {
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, amap->swizzle) ^ bit(14, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part16 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
            amap->paks = temp;
            return;
        }

        void CommonCalcPAKSParts1(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;

            // Galois Swizzle
            int num_swizzle_bits = 30;

            //7 bit overlap in sliding window on address range, no consecutive two randoms repeat
            // Can't do dynamic allocation and init easily in C99
            uint32_t galois[30] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
            uint64_t upper_address = PA_value >> 16;
            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
            CommonCalcPAKSTrcParts1(conf, amap);
            return;
        }

        void CommonCalcPAKSParts2(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;

            const int num_swizzle_bits = 30;

            // Want to swizzle 3 bit wide field.
            // { part[0], slice[1:0] }
            //  gen_galois 0 1 1 30 2 1 1
            uint32_t galois[30] = { 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3 };

            uint64_t upper_address = PA_value >> 16;   // start at bit 17 because 128KB is the minimum block that steps across all drams horizontally
            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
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
            uint32_t galois[30] = { 7, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6 };

            uint64_t upper_address = PA_value >> 18;
            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
            CommonCalcPAKSTrcParts3(conf, amap);
            return;
        }

        void CommonCalcPAKSParts4(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;

            // james do galois
            // Galois Swizzle
            const int num_swizzle_bits = 30;

            // Want to swizzle 3 bit wide field.
            // { part[0], slice[1:0] }
            //  gen_galois 0 1 0 39 2 2 1,  start at 5th element
            uint32_t galois[30] = { 6, 5, 7, 6, 3, 2, 7, 6, 3, 2, 5, 3, 2, 7, 6, 3, 2, 7, 6, 5, 7, 6, 3, 2, 7, 6, 5, 2, 3, 6 };

            uint64_t upper_address = PA_value >> 17;    // start at bit 17 because 128KB is the minimum block that steps across all drams horizontally
            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
            CommonCalcPAKSTrcParts4(conf, amap);
            return;
        }

        void CommonCalcPAKSParts5(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;

            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 0 1 0 30 2 3 1
            uint32_t galois[30] = { 13, 6, 9, 14, 11, 13, 7, 2, 9, 6, 5, 11, 9, 10, 7, 5, 3, 9, 7, 2, 13, 3, 9, 6, 13, 7, 2, 9, 10, 13 };

            // start at bit 15 to rotate 32KB
            uint64_t upper_address = PA_value >> 17;
            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
            CommonCalcPAKSTrcParts5(conf, amap);
            return;
        }

        void CommonCalcPAKSParts6(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;

            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 0 1 0 30 2 3 1
            uint32_t galois[30] = { 13, 6, 9, 14, 11, 13, 7, 2, 9, 6, 5, 11, 9, 10, 7, 5, 3, 9, 7, 2, 13, 3, 9, 6, 13, 7, 2, 9, 10, 13 };

            // start at bit 15 to rotate 32KB
            uint64_t upper_address = PA_value >> 17;
            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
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
            uint32_t galois[30] = { 9, 6, 5, 14, 7, 13, 6, 9, 3, 14, 5, 10, 3, 14, 5, 7, 10, 9, 2, 13, 3, 6, 9, 7, 13, 11, 2, 5, 10, 3 };
            // start at bit 15 to rotate 32KB
            uint64_t upper_address = PA_value >> 18;
            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
            CommonCalcPAKSTrcParts7(conf, amap);
            return;
        }

        void CommonCalcPAKSParts8(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;

            const int num_swizzle_bits = 30;
            uint32_t galois[30] = { 5, 15, 14, 7, 5, 15, 6, 1, 11, 9, 14, 1, 2, 9, 15, 1, 2, 7, 9, 10, 1, 14, 7, 10, 11, 5, 2, 15, 1, 6 };

            uint64_t upper_address = PA_value >> 17;
            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
            CommonCalcPAKSTrcParts8(conf, amap);
            return;
        }

        void CommonCalcPAKSParts9(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;

            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] = { 17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7 };
            uint64_t upper_address = PA_value >> 18;
            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
            CommonCalcPAKSTrcParts9(conf, amap);
            return;
        }

        void CommonCalcPAKSParts10(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;

            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] = { 17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7 };
            uint64_t upper_address = PA_value >> 18;
            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
            CommonCalcPAKSTrcParts10(conf, amap);
            return;
        }

        void CommonCalcPAKSParts11(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;

            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] = { 17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7 };
            uint64_t upper_address = PA_value >> 18;
            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
            CommonCalcPAKSTrcParts11(conf, amap);
            return;
        }

        void CommonCalcPAKSParts12(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;

            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] = { 17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7 };
            uint64_t upper_address = PA_value >> 18;

            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
            CommonCalcPAKSTrcParts12(conf, amap);
            return;
        }

        void CommonCalcPAKSParts16(const AmapConf *conf, AddressMapV1 *amap) {
            // 2 site HBM looks like Maxwell mapping
            // 2 slices per subPartition.  16 subpartitions.  This mode for 2 site HBM, but we use all the L2 slices to FB.
            // 512B slice
            uint64_t PA_value = amap->lower;
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] = { 17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7 };
            uint64_t upper_address = PA_value >> 18;
            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
            CommonCalcPAKSTrcParts16(conf, amap);

            return;
        }

        void paks_lower_pitchlinear(AddressMapV1 *amap) {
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

            switch (amap->pteKind) {
            case PTE_KIND_PITCH:
                // we swizzle bit 8 and 9 for pitch address
#ifndef AMAP_UNIFIED_SLICE_STRIDE
                paks_lower_pitchlinear(amap);
#endif
                // Intentional fall-through
            case PTE_KIND_BLOCKLINEAR_GENERIC:
#ifdef AMAP_UNIFIED_SLICE_STRIDE
                paks_lower_pitchlinear(amap);
#endif
                // Intentional fall-through
            case PTE_KIND_PITCH_NO_SWIZZLE:
            case PTE_KIND_BLOCKLINEAR_Z64:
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
                        CommonCalcPAKSParts12(conf, amap);
                        break;
                    case 14:
                        CommonCalcPAKSParts12(conf, amap);
                        break;
                    case 15:
                        CommonCalcPAKSParts12(conf, amap);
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
            if (conf->swizzleCalc){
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
                CommonCalcPAKSTrcParts12(conf, amap);
                break;
            case 14:
                CommonCalcPAKSTrcParts12(conf, amap);
                break;
            case 15:
                CommonCalcPAKSTrcParts12(conf, amap);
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

        void computeSwizzle(AmapConf *conf, AddressMapV1 *amap) {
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
                    uint32_t galois[30] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
                    CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
                    break; }
                case 2:{
                    upper_address = PA_value >> 16;
                    uint32_t galois[30] = { 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3 };
                    CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
                    break; }
                case 3:{
                    upper_address = PA_value >> 18;
                    uint32_t galois[30] = { 7, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6 };
                    CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
                    break; }
                case 4:{
                    upper_address = PA_value >> 17;
                    uint32_t galois[30] = { 6, 5, 7, 6, 3, 2, 7, 6, 3, 2, 5, 3, 2, 7, 6, 3, 2, 7, 6, 5, 7, 6, 3, 2, 7, 6, 5, 2, 3, 6 };
                    CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
                    break; }
                case 5:{
                    upper_address = PA_value >> 17;
                    uint32_t galois[30] = { 13, 6, 9, 14, 11, 13, 7, 2, 9, 6, 5, 11, 9, 10, 7, 5, 3, 9, 7, 2, 13, 3, 9, 6, 13, 7, 2, 9, 10, 13 };
                    CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
                    break; }
                case 6:{
                    upper_address = PA_value >> 17;
                    uint32_t galois[30] = { 13, 6, 9, 14, 11, 13, 7, 2, 9, 6, 5, 11, 9, 10, 7, 5, 3, 9, 7, 2, 13, 3, 9, 6, 13, 7, 2, 9, 10, 13 };
                    CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
                    break; }
                case 7:{
                    upper_address = PA_value >> 18;
                    uint32_t galois[30] = { 9, 6, 5, 14, 7, 13, 6, 9, 3, 14, 5, 10, 3, 14, 5, 7, 10, 9, 2, 13, 3, 6, 9, 7, 13, 11, 2, 5, 10, 3 };
                    CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
                    break; }
                case 8:{
                    upper_address = PA_value >> 17;
                    uint32_t galois[30] = { 5, 15, 14, 7, 5, 15, 6, 1, 11, 9, 14, 1, 2, 9, 15, 1, 2, 7, 9, 10, 1, 14, 7, 10, 11, 5, 2, 15, 1, 6 };
                    CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
                    break; }
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                case 15:
                case 16:{
                    upper_address = PA_value >> 18;
                    uint32_t galois[30] = { 17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7 };
                    CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
                    break; }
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

        AMAPLIB_INLINE void computeQRO(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t tmp = 0;
            amap->offset = (uint32_t)(amap->paks % conf->partitionInterleave);
            tmp = amap->paks / conf->partitionInterleave;
            amap->quotient = tmp / conf->numPartitions;
            amap->remainder = (uint32_t)(tmp % conf->numPartitions);
        }

        AMAPLIB_INLINE void computePart(const AmapConf *conf, AddressMapV1 *amap) {
            amap->partition = amap->remainder;
        }

        AMAPLIB_INLINE void commoncalcSlice2Local(const AmapConf *conf, AddressMapV1 *amap) {
            amap->slice = (uint32_t)bit(9, amap->offset);

            // Padr is 128B aligned
            // O[10] is PA[14], which is col[8]
            amap->padr = (amap->quotient << 3) | (bit(10, amap->offset) << 2) | bits(8, 7, amap->offset);
            // l2addrin is byte aligned
            amap->l2addrin = (amap->quotient << 10) | (bit(10, amap->offset) << 9) | bits(8, 0, amap->offset);
        }

        AMAPLIB_INLINE void computeL2Slice(const AmapConf *conf, AddressMapV1 *amap) {
            switch (conf->numXbarL2Slices) {
            case 2:
                commoncalcSlice2Local(conf, amap);
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid L2 slices: %d\n", conf->numXbarL2Slices);
                AMAP_ASSERT(0);
            }
        }

        void calc_L2SECTOR_local(const AmapConf *conf, AddressMapV1 *amap) {
            //sector mapping is just about address offset, not L2 bank.
            amap->l2Sector = (amap->offset / conf->fbDataBusWidth) % conf->numL2Sectors;

            if (conf->l2BankSwizzleSetting){
                amap->l2Bank = (uint32_t)((bits(2, 1, amap->l2Set) + bit(3, amap->l2Set) + amap->l2Sector) % conf->numL2Banks);
            }
            else {
                amap->l2Bank = amap->l2Sector % conf->numL2Banks;  // without L2 bank swizzling
            }

            amap->l2Offset = amap->offset % (conf->fbDataBusWidth * conf->numL2Sectors);
            if (amap->pteKind == PTE_KIND_PITCH || amap->pteKind == PTE_KIND_PITCH_NO_SWIZZLE) {
                amap->l2SectorMask = (1 << ((amap->offset & 0x7F) / conf->fbDataBusWidth));
                if (amap->padr & 0x1){
                    amap->l2SectorMask <<= 4; //padr[0]==1 with pitch will have mask in upper paortion.
                }
            }
            else {
                amap->l2SectorMask = (1 << ((amap->offset & 0xFF) / conf->fbDataBusWidth));
            }
        }

        void commoncalc_l2address_local_set64(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            // FFT ranking, score, 26 randoms
            // 0, 7.9006, 51, 61, 33, 25, 50, 63, 37, 17, 34, 31, 62, 39, 21, 42, 15, 30, 60, 35, 29, 58, 47, 5, 10, 20, 40, 11
            const int num_swizzle_bits = 26;
            uint32_t galois[26] = { 51, 61, 33, 25, 50, 63, 37, 17, 34, 31, 62, 39, 21, 42, 15, 30, 60, 35, 29, 58, 47, 5, 10, 20, 40, 11 };

            uint32_t l2set_swizzle = 0;

            int i = 0;
            uint32_t l2set = 0;

            // shift down by l2sets + 128B L2 cacheline size
            amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);
            // generate swizzle
            for (i = 0; i<num_swizzle_bits; ++i){
                l2set_swizzle = (uint32_t)(l2set_swizzle ^ (((amap->l2Tag >> i) & 1)*galois[i]));
            }

            l2set = (uint32_t)bits(5, 0, amap->l2addrin >> conf->numL2LineSizeBits);
            amap->l2Set = l2set ^ l2set_swizzle;
            calc_L2SECTOR_local(conf, amap);
        }

        void computeAmapL2Address(const AmapConf *conf, AddressMapV1 *amap) {
            switch (conf->numL2Sets) {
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

        void computeFbPadrSubpartition(const AmapConf *conf, AddressMapV1 *amap) {
            amap->fbPadr = amap->padr;

            // calculate subp id.
            if (conf->numXbarL2Slices == 2) {
                if (!conf->is2PAsPerFB) {
                    // 2 slices connects to subp.
                    amap->subPartition = (uint32_t)bit(0, amap->partition);
                }
                else {
                    // 2 PAs per FB will make slice directly connects to subp.
                    amap->subPartition = (uint32_t)bit(0, amap->slice);
                }
            }
            else if (conf->numXbarL2Slices == 1) {
                if (!conf->is2PAsPerFB) {
                    // 2 slices connects to subp.
                    amap->subPartition = (uint32_t)bit(0, amap->partition);
                }
                else {
                    PRINTF_ERROR(AMAP_ERROR_TAG "1 slice config do not work with 2PAs\n");
                    AMAP_ASSERT(0);
                }
            }
            else {
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid num of L2 slices: %d\n", conf->numXbarL2Slices);
                AMAP_ASSERT(0);
            }

            // calculate fb_padr
            if (conf->numXbarL2Slices == 2 && conf->partitionInterleave == 2048) {
                if (!conf->is2PAsPerFB) {
                    // we need to insert the slice bit back to fb_padr because 2 slices are connected to 1 subp
                    amap->fbPadr = ((amap->fbPadr & ~3) << 1) | (bit(0, amap->slice) << 2) | bits(1, 0, amap->fbPadr);
                }
                // 2 PAs per FB will not need the slice bit. fb_padr == padr
            }
            else {
                PRINTF_ERROR(AMAP_ERROR_TAG "Only 2 slices and 1K partition interleave are supported in gplit3\n");
                AMAP_ASSERT(0);
            }

            // ECC multiplies m_fb_padr * 16/15
            if (conf->isECCOn) {
                amap->fbPadr = computeEccAddr(conf, amap->fbPadr);
            }
        }

        uint32_t commoncalc_fb_padr_pseudo_channel(uint64_t fb_padr, uint32_t sector) {
            uint32_t pseudo_channel;

            uint64_t upper_address = fb_padr >> 11; // 64KB/(16 LTCs * 2 slice/LTC)

            const int num_swizzle_bits = NUM_GALOIS_PSEUDO_CHANNEL_SWIZZLE_BITS;
            uint32_t galois[25] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i<num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
            }

            // m_fb_padr is 128B aligned
            //pseudo_channel = bit<6>(fb_padr) ^ bit<5>(fb_padr) ^ bit<1>(sector)^ bit<0>(sector) ^ swizzle;
            // gplit3 is adding 1KB swizzle to fix Z64 tests.
            pseudo_channel = (uint32_t)(bit(2, fb_padr) ^ bit(1, fb_padr) ^ bit(0, fb_padr) ^ bit(0, sector)); // (Praveen's mapping)
            return pseudo_channel;
        }

        void computeRBC8b(const AmapConf *conf, AddressMapV1 *amap) {
            uint32_t aligned_sector = (amap->l2SectorMask & 0xF) | ((amap->l2SectorMask >> 4) & 0xF);
            uint32_t num_col_bits = conf->dramColBits;
            uint64_t rb = 0;
            uint64_t tmp = 0;
            uint32_t swizzle_manicured = 0;

            // Swizzle
            // swizzles are tailored to number bank groups.
            const int num_swizzle_bits = NUM_GALOIS_BANK_SWIZZLE_BITS;
            // gen_galois 0 1 0 36 3 2 1
            uint32_t galois_4BG[32] = { 3, 6, 2, 5, 3, 7, 5, 6, 2, 7, 4, 6, 3, 4, 6, 3, 7, 5, 3, 4, 6, 3, 4, 6, 5, 2, 4, 7, 2, 4, 7, 5 };

            // generate swizzle
            uint64_t upper_address = 0;
            //cout << "fwd upper_address=  0x" << std::hex << upper_address << endl;
            uint32_t swizzle = 0;

            int i = 0;

            aligned_sector = log2i(aligned_sector);

            if (num_col_bits == 8) {
                amap->column = (uint32_t)((bits(2, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector) << 3) | bits(4, 2, amap->l2Offset));
                rb = bits(PA_MSB, 3, amap->fbPadr);
            }
            else {
                amap->column = (uint32_t)((bits(3, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector) << 3) | bits(4, 2, amap->l2Offset));
                rb = bits(PA_MSB, 4, amap->fbPadr);
            }

            tmp = rb % (conf->numDramBanks << conf->numDRAMExtBanksBits);
            // m_extbank will become the HBM rank bit.  Will probably end up keeping it just above bank bits.
            amap->extBank = (uint32_t)bit(3, tmp);

            // Want to step through bank groups.
            // 4 bank groups: BG[1:0] = bank[2:1]
            // 2 bank groups: BG[0] = bank[2]
            amap->bank = (uint32_t)((bit(0, tmp) << 2) | // LSBs in top bits for BG
                (bit(1, tmp) << 1) |
                (bit(2, tmp) << 0));
            amap->row = rb / (conf->numDramBanks << conf->numDRAMExtBanksBits); // includes "column-as-row" bits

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

            // generate swizzle
            upper_address = amap->row >> 3;
            //cout << "fwd upper_address=  0x" << std::hex << upper_address << endl;

            for (i = 0; i<num_swizzle_bits; ++i){
                swizzle = (uint32_t)(swizzle ^ (((upper_address >> i) & 1)*galois_4BG[i]));
            }

            // Must ^ only against banks to preserve bank group relationships in mapping
            amap->bank = amap->bank ^ swizzle ^ swizzle_manicured;
            //cout << "fwd bank (after swizzle)=  0x" << std::hex << amap->bank << endl;
            // extract column as row bits
            // amap->col[c-1:8] = amap->row[c-9:0], where c > 8
            if (num_col_bits == 8){
                amap->column = (uint32_t)(((amap->row << 8) | amap->column) & ((1 << num_col_bits) - 1));
                amap->row = amap->row >> (num_col_bits - 8);
            }
            else{
                amap->column = (uint32_t)(((amap->row << 9) | amap->column) & ((1 << num_col_bits) - 1));
                amap->row = amap->row >> (num_col_bits - 9);
            }
            //cout << "fwd row=0x" << std::hex << amap->row << " col=0x" << amap->col << " bank=0x" << amap->bank<< endl;

            // Friend tracker needs 2K column bits, but DRAM wants 1K + pseudo channel.
            // Need to generate a 5 bit column address for DRAM.
            // sector[0] is m_col[3]
            if (conf->numDRAMPseudoChannels == 2) {
                // col[3] is PC bit, strip out
                amap->pseudoChannel = commoncalc_fb_padr_pseudo_channel(amap->fbPadr, aligned_sector);
                amap->column = (uint32_t)(((amap->column >> 4) << 3) | bits(2, 0, amap->column));
            }
        }

        void computeRBC16b(const AmapConf *conf, AddressMapV1 *amap) {
            uint32_t aligned_sector = (amap->l2SectorMask & 0xF) | ((amap->l2SectorMask >> 4) & 0xF);

            uint32_t num_col_bits = conf->dramColBits;
            uint64_t rb = 0;
            uint64_t tmp = 0;
            uint32_t swizzle_manicured = 0;
            // Swizzle
            // Galois Swizzle
            const int num_swizzle_bits = NUM_GALOIS_BANK_SWIZZLE_BITS;
            uint32_t galois[32] = { 13, 6, 12, 14, 3, 6, 12, 8, 15, 14, 10, 13, 2, 4, 8, 13, 10, 12, 8, 7, 14, 5, 6, 2, 8, 3, 14, 1, 7, 4, 15, 14 };
            //uint32_t galois[] = {1, 2, 4, 8, 9, 11, 15, 7, 14, 5, 10, 13, 3, 6, 12, 1, 2, 4, 8, 9, 11, 15, 7, 14, 5, 10, 13, 3};

            // what bit to start galois swizzle
            // Swizzle manicured using m_row[3:0]
            uint64_t upper_address = 0;
            uint32_t swizzle = 0;
            int i = 0;

            aligned_sector = log2i(aligned_sector);
            if (num_col_bits == 8) {
                amap->column = (uint32_t)((bits(2, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector) << 3) | bits(4, 2, amap->l2Offset));
                rb = bits(PA_MSB, 3, amap->fbPadr);
            }
            else {
                amap->column = (uint32_t)((bits(3, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector) << 3) | bits(4, 2, amap->l2Offset));
                rb = bits(PA_MSB, 4, amap->fbPadr);
            }

            tmp = rb % (conf->numDramBanks << conf->numDRAMExtBanksBits);
            amap->extBank = (uint32_t)bit(4, tmp);

            // Want to step through bank groups.
            // 4 bank groups: BG[1:0] = bank[2:1]
            // 2 bank groups: BG[0] = bank[2]
            amap->bank = (uint32_t)((bit(1, tmp) << 3) | // LSBs in top bits for BG
                (bit(0, tmp) << 2) |
                (bit(3, tmp) << 1) |
                (bit(2, tmp) << 0));
            amap->row = rb / (conf->numDramBanks << conf->numDRAMExtBanksBits); // includes "column-as-row" bits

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
                // part4  -- good to 512
                swizzle_manicured = (uint32_t)(((bit(3, tmp) ^ bit(0, amap->row)) << 3) |
                    ((bit(2, tmp) ^ bit(0, amap->row) ^ bit(2, amap->row)) << 2) |
                    ((bit(2, amap->row)) << 1) |
                    ((bit(1, amap->row)) << 0));
                break;
            case 5:
                // part5 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(3, tmp)) << 3) |
                    ((bit(3, tmp)) << 2) |
                    ((bit(1, amap->row)) << 1) |
                    ((bit(2, amap->row)) << 0));
                break;
            case 6:
                // part6 -- good to 512
                swizzle_manicured = (uint32_t)(((bit(3, tmp)) << 3) |
                    ((bit(1, amap->row)) << 2) |
                    ((bit(2, tmp)) << 1) |
                    ((0) << 0));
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
                swizzle_manicured = (uint32_t)(((0) << 3) |
                    ((0) << 2) |
                    ((0) << 1) |
                    ((0) << 0));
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

            // Swizzle
            // Galois Swizzle
            // what bit to start galois swizzle
            // Swizzle manicured using m_row[3:0]
            upper_address = amap->row >> 1; // start at adr[18] because of vertical bank stacking, part is already swizzled on Adr[17]
            //cout << "fwd upper_address=  0x" << std::hex << upper_address << endl;
            // generate swizzle

            for (i = 0; i<num_swizzle_bits; ++i){
                swizzle = (uint32_t)(swizzle ^ (((upper_address >> i) & 1)*galois[i]));
            }

            // Must ^ only against banks to preserve bank group relationships in mapping
            amap->bank = (uint32_t)bits(3, 0, amap->bank) ^ swizzle ^ swizzle_manicured;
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
                amap->column = (uint32_t)(((amap->row << 8) | amap->column) & ((1 << num_col_bits) - 1));
                amap->row = amap->row >> (num_col_bits - 8);
            }
            else{
                amap->column = (uint32_t)(((amap->row << 9) | amap->column) & ((1 << num_col_bits) - 1));
                amap->row = amap->row >> (num_col_bits - 9);
            }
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
                amap->column = (uint32_t)(((amap->column >> 4) << 3) | bits(2, 0, amap->column));
            }
        }

        void computeRBC(const AmapConf *conf, AddressMapV1 *amap) {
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

        void computeRBSC(const AmapConf *conf, AddressMapV1 *amap) {
            computeFbPadrSubpartition(conf, amap);
            computeRBC(conf, amap);
        }

        void reverseRBC2XBar(const AmapConf *conf, AddressMapV1 *amap); // the real code is at below

        void computeRBSC2Ramif(const AmapConf *conf, AddressMapV1 *amap) {
            // Tegra has this lame requirement that physical_address = RAMIF
            //      cout << "RAMIF mapping " << endl;
            // make ramif linear even with 2 PCs
            uint64_t col_temp = 0;
            uint64_t rval = 0;
            if (conf->numDRAMPseudoChannels > 1) {
                // KF: get the PC swizzled back to bit<3> of col so we will get linear address patern within 128B block.
                reverseRBC2XBar(conf, amap); // needs to get FbPadr
                col_temp = commoncalc_fb_padr_pseudo_channel(amap->fbPadr, amap->pseudoChannel);
                col_temp = (((amap->column >> 3 << 1) | col_temp) << 3) | bits(2, 0, amap->column);
            }
            else {
                col_temp = amap->column;
            }

            if (conf->isECCOn && conf->eccPageSize > 1024) {
                rval = ((uint64_t)amap->row << (10 + conf->dramBankBits + conf->dramColBitsAbove8 + (conf->numDRAMExtBanksBits ? 1 : 0)))
                    | ((uint64_t)(conf->numDRAMExtBanksBits ? amap->extBank : 0) << (10 + conf->dramColBitsAbove8 + conf->dramBankBits))
                    | ((uint64_t)amap->bank << (10 + conf->dramColBitsAbove8))
                    //| ((uint64_t)(conf->pseudoChannelBits > 0 ? amap->pseudoChannel : 0) << (10 + conf->dramColBitsAbove8 - conf->pseudoChannelBits)) 
                    | (((uint64_t)col_temp >> 8) << 10)
                    | ((uint64_t)bits(7, 0, col_temp) << 2);
            }
            else {
                rval = ((uint64_t)amap->row << (10 + conf->dramBankBits + (conf->numDRAMExtBanksBits ? conf->numDRAMExtBanksBits : 0) + conf->dramColBitsAbove8))
                    | (((uint64_t)col_temp >> 8) << (10 + conf->dramBankBits + (conf->numDRAMExtBanksBits ? conf->numDRAMExtBanksBits : 0)))
                    | ((uint64_t)(conf->numDRAMExtBanksBits ? amap->extBank : 0) << (10 + conf->dramBankBits))
                    | ((uint64_t)amap->bank << 10)
                    | ((uint64_t)bits(7, 0, col_temp) << 2);
            }
            rval |= ((uint64_t)amap->partition << RAMIF_ADDR_PART_BITS);
            if (conf->is2PAsPerFB) {
                rval |= ((uint64_t)amap->subPartition << (RAMIF_ADDR_PART_BITS - 1));
            }
            amap->ramif = rval;
        }

        void computeRamif(const AmapConf *conf, AddressMapV1 *amap) {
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

        void reverseRamif2RBSC(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t ramif = amap->ramif;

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
                }
                else{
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
                if (conf->is2PAsPerFB) {
                    amap->padr = amap->fbPadr;
                    amap->slice = amap->subPartition;
                }
                else {
                    amap->padr = ((amap->fbPadr >> 3) << 2) | bits(1, 0, amap->fbPadr);
                    amap->slice = (uint32_t)bit(2, amap->fbPadr);//set slice0
                    //cout << "m_padr reverse =0x" << hex << this->padr << endl;
                }
            }
        }

        void reverseRBC2Xbar8b(const AmapConf *conf, AddressMapV1 *amap) {
            uint32_t tmp_col = amap->column;
            uint32_t num_col_bits = conf->dramColBits;
            uint64_t row = 0;
            const int num_swizzle_bits = NUM_GALOIS_BANK_SWIZZLE_BITS;
            uint32_t galois_4BG[32] = { 3, 6, 2, 5, 3, 7, 5, 6, 2, 7, 4, 6, 3, 4, 6, 3, 7, 5, 3, 4, 6, 3, 4, 6, 5, 2, 4, 7, 2, 4, 7, 5 };

            uint64_t upper_address = 0;
            //cout << "rev upper_address=  0x" << std::hex << upper_address << endl;
            // generate swizzle
            uint32_t swizzle = 0;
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
            else {
                row = amap->row << (num_col_bits - 9) | (tmp_col >> 9);
            }

            // Galois Swizzle - make sure this is the same as forward swizzling

            upper_address = row >> 3;
            for (i = 0; i<num_swizzle_bits; ++i){
                swizzle = (uint32_t)(swizzle ^ (((upper_address >> i) & 1)*galois_4BG[i]));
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
            else {
                amap->fbPadr = (rb << 4) | bits(8, 5, tmp_col);
            }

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
            }*/ //Move to new function for HAL stand_sim test
            reversefbpadr2padr(conf, amap);
            //cout << "rev fb_padr=0x" << std::hex << this->fb_padr << " m_padr=0x" << this->padr << " Q=0x" << this->q << " R=0x" << this->r << " O=0x" << this->o << endl;

            // since the forward map winds up with the ecc fb_padr and without the upper bit fiddling, make the reverse map match
            // must be before the pc calc.
            amap->fbPadr = tmp_fb_padr;

            if (conf->numDRAMPseudoChannels == 2) {
                if (amap->pseudoChannel == (uint32_t)~0) {
                    // KF: we will now get the pseudo channel here since column is in 2K format in ramif.
                    amap->pseudoChannel = commoncalc_fb_padr_pseudo_channel(amap->fbPadr, (uint32_t)bit(3, tmp_col));
                    fromRamif = true;
                }
                else {
                    // reverse mapping from RBC where column is 1KB and has PC info
                    uint32_t col_bit3 = commoncalc_fb_padr_pseudo_channel(amap->fbPadr, amap->pseudoChannel);
                    tmp_col = tmp_col | (col_bit3 << 3);
                }
            }

            amap->l2SectorMask = 1 << bits(4, 3, tmp_col);
            amap->l2Offset = (uint32_t)((bits(4, 3, tmp_col) << 5) | bits(2, 0, tmp_col) << 2);
            //this->l2offset = bits<2,0>(tmp_col)<<2;

            // KF: we need to return the column field to 1KB format to be correct with pseudo channel
            if (conf->numDRAMPseudoChannels == 2 && fromRamif) {
                amap->column = (uint32_t)(amap->column >> 4 << 3 | bits(2, 0, amap->column));
            }
            //cout << "reverse_RBCToXbar_part16 8 bank fb_padr=0x" << std::hex << this->fb_padr << " m_padr=0x" << this->padr << " Q=0x" << this->q << " R=0x" << this->r << " O=0x" << this->o << " slice=0x" << this->slice << " l2offset=0x" << this->l2offset << " sector_mask=0x" << this->sector_msk << endl;
        }

        void reverseRBC2Xbar16b(const AmapConf *conf, AddressMapV1 *amap) {
            uint32_t tmp_col = amap->column;
            uint32_t num_col_bits = conf->dramColBits;
            uint64_t row = 0;

            const int num_swizzle_bits = NUM_GALOIS_BANK_SWIZZLE_BITS;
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
            else {
                row = amap->row << (num_col_bits - 9) | (tmp_col >> 9);
            }

            // Galois Swizzle - make sure this is the same as forward swizzling
            upper_address = row >> 1;
            for (i = 0; i<num_swizzle_bits; ++i){
                swizzle = (uint32_t)(swizzle ^ (((upper_address >> i) & 1)*galois[i]));
            }
            //cout << "rev swizzle=  0x" << std::hex << swizzle << endl;

            // reverse swizzle the bank
            bank = amap->bank ^ swizzle;// ^ swizzle20_minus_bank;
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
                row_swizzle = (uint32_t)(((bit(0, row)) << 3) |
                    ((bit(0, row) ^ bit(2, row)) << 2) |
                    ((bit(2, row)) << 1) |
                    ((bit(1, row)) << 0));
                break;
            case 5:
                // part5 -- good to 512
                row_swizzle = (uint32_t)(((bit(1, row)) << 1) |
                    ((bit(2, row)) << 0));
                break;
            case 6:
                // part6 -- good to 512
                row_swizzle = (uint32_t)(((bit(1, row)) << 2) |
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
                row_swizzle = (uint32_t)(((0) << 3) |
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
                bnk_swizzle = (uint32_t)(((bit(1, bank_prime)) << 3) |
                    ((bit(0, bank_prime)) << 2));
                break;
            case 5:
                // part5 -- good to 512
                bnk_swizzle = (uint32_t)(((bit(1, bank_prime)) << 3) |
                    ((bit(1, bank_prime)) << 2));
                break;
            case 6:
                // part6 -- good to 512
                bnk_swizzle = (uint32_t)(((bit(1, bank_prime) ^ bit(0, bank_prime)) << 3) |  // messy exception here
                    ((bit(0, bank_prime)) << 1) |
                    ((0) << 0));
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
            else {
                amap->fbPadr = (rb << 4) | bits(8, 5, tmp_col);
            }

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
                    amap->pseudoChannel = commoncalc_fb_padr_pseudo_channel(amap->fbPadr, (uint32_t)bit(3, tmp_col));
                    fromRamif = true;
                }
                else {
                    // reverse mapping from RBC where column is 1KB and has PC info
                    uint32_t col_bit3 = commoncalc_fb_padr_pseudo_channel(amap->fbPadr, amap->pseudoChannel);
                    tmp_col = tmp_col | (col_bit3 << 3);
                }
            }

            amap->l2SectorMask = 1 << bits(4, 3, tmp_col);
            amap->l2Offset = (uint32_t)((bits(4, 3, tmp_col) << 5) | bits(2, 0, tmp_col) << 2);
            //this->l2offset = bits<2,0>(tmp_col)<<2;

            // KF: we need to return the column field to 1KB format to be correct with pseudo channel
            if (conf->numDRAMPseudoChannels == 2 && fromRamif) {
                amap->column = (uint32_t)(amap->column >> 4 << 3 | bits(2, 0, amap->column));
            }
            //cout << "reverse_RBCToXbar_part16 8 bank fb_padr=0x" << std::hex << this->fb_padr << " m_padr=0x" << this->padr << " Q=0x" << this->q << " R=0x" << this->r << " O=0x" << this->o << " slice=0x" << this->slice << " l2offset=0x" << this->l2offset << " sector_mask=0x" << this->sector_msk << endl;        
        }

        void reverseRBC2XBar(const AmapConf *conf, AddressMapV1 *amap) {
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

        void reverseXbar2PAKSLocal(const AmapConf *conf, AddressMapV1 *amap) {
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
                //          PRINTF("Sector mask needs to be 1, 2, 4, 8\n");
                //          exit(1);
            }

            // Generate q, r, o
            if (conf->numXbarL2Slices == 2){
                // PartitionInterleave 2048
                amap->remainder = amap->partition;
                amap->quotient = amap->padr >> 3;
                amap->offset = (uint32_t)(((bit(2, amap->padr)) << 10) |
                    (amap->slice << 9) |
                    (bits(1, 0, amap->padr) << 7) |
                    (hacksector << 5) |
                    (amap->l2Offset & 31));
            }
            else {
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of slices: %d\n", conf->numXbarL2Slices);
                AMAP_ASSERT(0);
            }

            // Generate PAKS from q, r, o
            amap->paks = (amap->quotient * conf->numPartitions + amap->remainder) * conf->partitionInterleave | amap->offset;
        }

        void reverseXbar2PAKS(const AmapConf *conf, AddressMapV1 *amap) {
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

        void ReverseCommonCalcPAKSParts1(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;


            // Galois Swizzle
            int num_swizzle_bits = 30;

            //7 bit overlap in sliding window on address range, no consecutive two randoms repeat
            // Can't do dynamic allocation and init easily in C99
            uint32_t galois[30] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
            uint64_t upper_address = PA_value >> 16;
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
            }

            temp = (bits(PA_MSB, 15, PA_value) << 15) |
                (bit(10, PA_value) << 14) |
                (bits(14, 11, PA_value) << 10) |
                // slice0
                (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3 || conf->numXbarL2Slices == 1) ? bit(9, PA_value) :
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
            uint32_t galois[30] = { 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3 };

            uint64_t upper_address = PA_value >> 16;   // start at bit 17 because 128KB is the minimum block that steps across all drams horizontally
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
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
                (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3) ? bit(9, PA_value) :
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
            uint32_t galois[30] = { 7, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6, 7, 6, 7, 7, 6, 7, 6, 7, 6 };

            uint64_t upper_address = PA_value >> 18;
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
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
                (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3) ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(10, PA_value) ^ bit(0, swizzle)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part3 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
            amap->lower = temp;
            return;
        }

        void ReverseCommonCalcPAKSParts4(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // james do galois
            // Galois Swizzle
            const int num_swizzle_bits = 30;

            // Want to swizzle 3 bit wide field.
            // { part[0], slice[1:0] }
            //  gen_galois 0 1 0 39 2 2 1,  start at 5th element
            uint32_t galois[30] = { 6, 5, 7, 6, 3, 2, 7, 6, 3, 2, 5, 3, 2, 7, 6, 3, 2, 7, 6, 5, 7, 6, 3, 2, 7, 6, 5, 2, 3, 6 };

            uint64_t upper_address = PA_value >> 17;    // start at bit 17 because 128KB is the minimum block that steps across all drams horizontally
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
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
                (((conf->numXbarL2Slices == 6 || conf->numXbarL2Slices == 3) ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(10, PA_value) ^ bit(0, swizzle)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part3 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
            amap->lower = temp;
            return;
        }

        void ReverseCommonCalcPAKSParts5(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 0 1 0 30 2 3 1
            uint32_t galois[30] = { 13, 6, 9, 14, 11, 13, 7, 2, 9, 6, 5, 11, 9, 10, 7, 5, 3, 9, 7, 2, 13, 3, 9, 6, 13, 7, 2, 9, 10, 13 };

            // start at bit 15 to rotate 32KB
            uint64_t upper_address = PA_value >> 17;
            // generate swizzle
            int i = 0;
            uint64_t swizzle = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
                bits(8, 0, PA_value);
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
            uint32_t galois[30] = { 13, 6, 9, 14, 11, 13, 7, 2, 9, 6, 5, 11, 9, 10, 7, 5, 3, 9, 7, 2, 13, 3, 9, 6, 13, 7, 2, 9, 10, 13 };

            // start at bit 15 to rotate 32KB
            uint64_t upper_address = PA_value >> 17;
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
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
            uint32_t galois[30] = { 9, 6, 5, 14, 7, 13, 6, 9, 3, 14, 5, 10, 3, 14, 5, 7, 10, 9, 2, 13, 3, 6, 9, 7, 13, 11, 2, 5, 10, 3 };
            // start at bit 15 to rotate 32KB
            uint64_t upper_address = PA_value >> 18;
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part7 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
            amap->lower = temp;
            return;
        }

        void ReverseCommonCalcPAKSParts8(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // Galois Swizzle
            const int num_swizzle_bits = 30;
            uint32_t galois[30] = { 5, 15, 14, 7, 5, 15, 6, 1, 11, 9, 14, 1, 2, 9, 15, 1, 2, 7, 9, 10, 1, 14, 7, 10, 11, 5, 2, 15, 1, 6 };

            uint64_t upper_address = PA_value >> 17;
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
                bits(8, 0, PA_value);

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
            uint32_t galois[30] = { 17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7 };
            uint64_t upper_address = PA_value >> 18;
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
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
            uint32_t galois[30] = { 17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7 };
            uint64_t upper_address = PA_value >> 18;
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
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
            uint32_t galois[30] = { 17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7 };
            uint64_t upper_address = PA_value >> 18;
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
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
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part11 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
            amap->lower = temp;
            return;
        }

        void ReverseCommonCalcPAKSParts12(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] = { 17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7 };
            uint64_t upper_address = PA_value >> 18;
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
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
                ((bit(12, PA_value) ^ bit(2, swizzle) ^ bit(16, PA_value)) << 11) |
                // subpartition
                ((bit(11, PA_value) ^ bit(1, swizzle) ^ bit(14, PA_value) ^ bit(4, swizzle)) << 10) |
                // bit 9 is slice
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part12 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
            amap->lower = temp;
            return;
        }

        void ReverseCommonCalcPAKSParts16(const AmapConf *conf, AddressMapV1 *amap) {
            // 2 site HBM looks like Maxwell mapping
            // 2 slices per subPartition.  16 subpartitions.  This mode for 2 site HBM, but we use all the L2 slices to FB.
            // 512B slice
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;

            // Galois Swizzle
            const int num_swizzle_bits = 30;
            // gen_galois 22 0 0 30 2 4 1
            uint32_t galois[30] = { 17, 26, 13, 15, 18, 3, 22, 19, 13, 2, 23, 5, 27, 17, 19, 6, 3, 25, 23, 30, 17, 27, 13, 3, 5, 10, 25, 27, 21, 7 };
            uint64_t upper_address = PA_value >> 18;
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i){
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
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
                ((bit(12, PA_value) ^ bit(2, swizzle) ^ bit(16, PA_value)) << 11) |
                // subpartition
                ((bit(11, PA_value) ^ bit(1, swizzle) ^ bit(14, PA_value) ^ bit(4, swizzle)) << 10) |

                // bit 9 is slice
                ((conf->numXbarL2Slices == 6 ? bit(9, PA_value) :
                bit(9, PA_value) ^ bit(0, swizzle) ^ bit(10, PA_value)) << 9) |
                bits(8, 0, PA_value);
            //cout << "commoncalc_paks_part16 swizzle=0x" << std::hex << swizzle << " PAKS=0x" << temp << endl;
            amap->lower = temp;
            return;
        }

        void reversepaks_lower_pitchlinear(AddressMapV1 *amap) {
            amap->pa = (bits(PA_MSB, 10, amap->lower) << 10) |
                (bit(8, amap->lower) << 9) |
                (bit(9, amap->lower) << 8) |
                bits(7, 0, amap->lower);
        }

        void transPA2Paks(const AmapConf *conf, AddressMapV1 *amap) {
            computePAKS(conf, amap);
            computeQRO(conf, amap);
        }

        void transXbar2Paks(const AmapConf *conf, AddressMapV1 *amap) {
            reverseXbar2PAKS(conf, amap);
        }

        void reversePAKS2PA(const AmapConf *conf, AddressMapV1 *amap) {
            amap->pa = 0;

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
                        ReverseCommonCalcPAKSParts12(conf, amap);
                        break;
                    case 14:
                        ReverseCommonCalcPAKSParts12(conf, amap);
                        break;
                    case 15:
                        ReverseCommonCalcPAKSParts12(conf, amap);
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
#ifndef AMAP_UNIFIED_SLICE_STRIDE
            if (amap->pteKind == PTE_KIND_PITCH) {
#else
            if ((amap->pteKind != PTE_KIND_BLOCKLINEAR_Z64) && (amap->pteKind != PTE_KIND_PITCH_NO_SWIZZLE)) {
#endif
                reversepaks_lower_pitchlinear(amap);
            }
            else {
                amap->pa = amap->lower;
            }

            return;
        }

        void transPadr2RBC(const AmapConf *conf, AddressMapV1 *amap) {
            computeRBSC(conf, amap);
            computeRamif(conf, amap);
        }

        void transRBC2Padr(const AmapConf *conf, AddressMapV1 *amap) {
            reverseRBC2XBar(conf, amap);
        }

        void transPA2RBC(const AmapConf *conf, AddressMapV1 *amap) {
            computePAKS(conf, amap);
            computeQRO(conf, amap);
            computePart(conf, amap);
            computeL2Slice(conf, amap);
            computeAmapL2Address(conf, amap);
            transPadr2RBC(conf, amap);
        }

        void transPadr2PA(const AmapConf *conf, AddressMapV1 *amap) {
            reverseXbar2PAKS(conf, amap);
            reversePAKS2PA(conf, amap);
        }

        void transPA2Padr(const AmapConf *conf, AddressMapV1 *amap) {
            computePAKS(conf, amap);
            computeQRO(conf, amap);
            computePart(conf, amap);
            computeL2Slice(conf, amap);
            computeAmapL2Address(conf, amap);
        }

        void transSwizzleTrc(AmapConf *conf, AddressMapV1 *amap){
            computeSwizzle(conf, amap);
        }
        void transPA2PadrTrc(const AmapConf *conf, AddressMapV1 *amap) {
            computePAKSTrc(conf, amap);
            computeQRO(conf, amap);
            computePart(conf, amap);
            computeL2Slice(conf, amap);
        }
        void transRBC2PA(const AmapConf *conf, AddressMapV1 *amap) {
            reverseRBC2XBar(conf, amap);
            transPadr2PA(conf, amap);
        }

        void transRamif2PA(const AmapConf *conf, AddressMapV1 *amap) {
            reverseRamif2RBSC(conf, amap);
            transRBC2PA(conf, amap);
        }

        void transSlice2FBHubPort(const AmapConf *conf, AddressMapV1 *amap) {
            AMAP_ASSERT(conf->numFBHubPorts && "FBHub ports not configured. Configure it first!\n");
            amap->fbHubPort = amap->slice % conf->numFBHubPorts;
            amap->fbpId = amap->slice / conf->numFBHubPorts;
        }

        void transFBHubPort2Slice(const AmapConf *conf, AddressMapV1 *amap) {
            AMAP_ASSERT(conf->numFBHubPorts && "FBHub ports not configured. Configure it first!\n");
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
            const uint32_t galois[] = { 1, 2, 4, 3, 6, 7, 5, 6, 2, 3, 4, 1, 7, 5, 1, 7, 5, 6, 2, 3, 4, 2, 7, 4, 5, 3, 1, 6, 2, 7, 4, 5 };
            uint32_t bank = 0;
            for (uint32_t i = 0; i < sizeof(galois) / sizeof(uint32_t); ++i) {
                bank ^= (((addr >> i) & 1) * galois[i]);
            }
            return bank;
        }

        void calcMimcBank(const AmapConf *conf, const uint64_t page_addr, bool ut, uint32_t granularity, uint32_t * bank) {
            uint64_t map_addr = 0;
            if (conf->numAccCounterBanks != 8) {
                PRINTF(AMAP_ERROR_TAG "number of banks (%d) must be 8\n", conf->numAccCounterBanks);
                AMAP_ASSERT(0);
            }
            map_addr = ((uint32_t)ut << 31) | page_addr;
            switch (granularity) {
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
            if (conf->numAccCounterBanks != 8) {
                PRINTF(AMAP_ERROR_TAG "number of banks (%d) must be 8\n", conf->numAccCounterBanks);
                AMAP_ASSERT(0);
            }
            map_addr = page_addr;
            switch (granularity) {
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
            PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_COL, (amap->column / 8));
            PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_ROW, amap->row);
            PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_BANK, amap->bank);
            PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_EXTBANK, amap->pseudoChannel); // EXTBANK field is used for Pseudo-Channel
            amap->ECC_CONTROL_WRITE_KILL_PTR0 = ((uint32_t)bits(2, 0, amap->column) * 32) | amap->EccErrInjection4BOffset;
        }

        //Todo Fix this function
        void transPA2ECCAddr(const AmapConf *conf, AddressMapV1 *amap) {
            transPA2RBC(conf, amap);
            if (bits(31, 5, amap->EccErrInjection4BOffset)) {
                PRINTF_ERROR(AMAP_ERROR_TAG "Offset larger than 4B: %d\n", amap->EccErrInjection4BOffset);
                AMAP_ASSERT(0);
            }
            amap->ECC_ADDR = 0;
            PACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_COL, amap->column);
            PACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_ROW, amap->row);
            PACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_BANK, amap->bank);
            amap->ECC_ADDR_EXT = 0;
            PACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_COL, amap->column);
            PACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_PSEUDO_CHANNEL, amap->pseudoChannel);
            PACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_EXTBANK, amap->extBank);
        }

        void transECCAddr2PA(const AmapConf *conf, AddressMapV1 *amap) {
            uint32_t addr_col = UNPACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_COL);
            amap->row = UNPACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_ROW);
            amap->bank = UNPACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_BANK);
            uint32_t addr_ext_col = UNPACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_COL);
            amap->pseudoChannel = UNPACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_PSEUDO_CHANNEL);
            amap->extBank = UNPACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_EXTBANK);

            uint32_t col_in_bits = ((uint32_t)bits(10, 0, addr_col) << (conf->dramColBits + 5 - 11)) | (uint32_t)bits(conf->dramColBits + 5 - 11 - 1, 0, addr_ext_col);
            if (conf->numDRAMPseudoChannels != 2) {
                amap->column = (uint32_t)bits(18, 5, col_in_bits);
            }
            else {
                amap->column = (uint32_t)bits(10, 1, addr_col);
            }
            transRBC2PA(conf, amap);
            if (conf->numDRAMPseudoChannels != 2) {
                amap->EccErrInjection4BOffset = (uint32_t)bits(4, 0, col_in_bits);
            }
            else {
                amap->EccErrInjection4BOffset = ((uint32_t)bit(0, addr_col) << 4) | (uint32_t)bits(3, 0, addr_ext_col);
            }
        }

        void transCBC(const AmapConf *conf, AddressMapV1 *amap) {
            transCBCTrc(conf, amap);
            uint64_t ByteOffset = 0;

            ByteOffset = (amap->compTagLine * conf->GOBsPerComptagLinePerSlice) + (((amap->padr % GOB_SIZE) >> 2) % conf->GOBsPerComptagLinePerSlice); // right shift 2 because m_padr is 128B aligned
            amap->cbcSector = (uint32_t)((ByteOffset % 128) / 32);
            amap->cbcWord = (uint32_t)((ByteOffset % 32) / 4);
            amap->cbcByte = (uint32_t)(ByteOffset % 4);
            // calculate ramif for CBC
            transCBC2Ramif(conf, amap);
            // calculate PA for CBC
            transCBC2PA(conf, amap);
            return;
        }

        void transCBCTrc(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t ByteOffset = 0;

            if (!conf->cbcConfigured) {
                PRINTF(AMAP_ERROR_TAG "CBC calculation without config CBC first.\n");
            }

            ByteOffset = (amap->compTagLine * conf->GOBsPerComptagLinePerSlice) + (((amap->padr % GOB_SIZE) >> 2) % conf->GOBsPerComptagLinePerSlice); // right shift 2 because m_padr is 128B aligned
            uint64_t PadrOffset = ByteOffset >> 7;

            amap->cbcPadr = (conf->cbcBase << 3) + PadrOffset; // CBC base is 2KB aligned. In slice it is 1KB aligned because 2 slices per partition
            amap->GOBs_per_comptagline_per_slice = conf->GOBsPerComptagLinePerSlice;
            amap->ComptaglinesPerCacheline = conf->comptagLinesPerCacheLine;
            return;
        }
        void calcBackingStore(const AmapConf *conf, AddressMapV1 *amap) {
            // Only need the GOBs_per_comptagline_per_slice for backing store calculation.
            transCBC(conf, amap);

            // This order of calculation is desired for hardware algorithm.
            uint32_t actualSize = ((uint32_t)CEILING_DIV(amap->GOBs_per_comptagline_per_slice * amap->maxNumCompTagLines, conf->cbcLineSize) *
                conf->cbcLineSize * conf->numXbarL2Slices * conf->numPartitions);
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

        void transCBC2Ramif(const AmapConf *conf, AddressMapV1 *amap) {
            AddressMapV1 CBCMap;
            CBCMap.pteKind = amap->pteKind;
            CBCMap.pageSize = amap->pageSize;
            CBCMap.aperture = amap->aperture;
            CBCMap.partition = amap->partition;
            CBCMap.slice = amap->slice;
            CBCMap.padr = amap->cbcPadr;
            CBCMap.l2SectorMask = (1 << amap->cbcSector);
            CBCMap.l2Offset = 0;
            transPadr2RBC(conf, &CBCMap);
            amap->cbcRamif = CBCMap.ramif;
        }

        void transCBC2PA(const AmapConf *conf, AddressMapV1 *amap) {
            AddressMapV1 CBCMap;
            CBCMap.pteKind = amap->pteKind;
            CBCMap.pageSize = amap->pageSize;
            CBCMap.aperture = amap->aperture;
            CBCMap.partition = amap->partition;
            CBCMap.slice = amap->slice;
            CBCMap.padr = amap->cbcPadr;
            CBCMap.l2SectorMask = (1 << amap->cbcSector);
            CBCMap.l2Offset = 0;
            transPadr2PA(conf, &CBCMap);
            amap->cbcPa = CBCMap.pa;
        }

        void getFBConfParamsLitter(const AmapConf *conf, AddressMapV1 *amap) {
            amap->dramBankBits = conf->dramBankBits;
            amap->pseudoChannelBits = conf->pseudoChannelBits;
            amap->colBitsAboveBit8 = conf->dramColBitsAbove8;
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

        void transPFSet(const AmapConf *conf, AddressMapV1 *amap) {
            switch (conf->pfNumSets) {
            case 256:
                transPFSet256(conf, amap);
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid L2 sets: %d\n", conf->numL2Sets);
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

        void debugAmap(const AmapConf *conf, AddressMapV1 *amap, const char *caller) {
#if DEBUG_MODE==1
            PRINTF("\n==========================================================================\n");
            PRINTF(AMAP_INFO_TAG "Called function: %s\n", caller);
            PRINTF(AMAP_INFO_TAG "Aperture = %s\n", aperture_string(amap->aperture));
            PRINTF(AMAP_INFO_TAG "Kind = %s\n", kind_string(amap->pteKind));
            PRINTF(AMAP_INFO_TAG "PageSize = %s\n", pagesize_string(amap->pageSize));
            PRINTF(AMAP_INFO_TAG "PA = 0x%016llx\n", (unsigned long long) amap->pa);
            PRINTF(AMAP_INFO_TAG "PAKS = 0x%016llx\n", (unsigned long long)amap->paks);
            PRINTF(AMAP_INFO_TAG "partition interleave = %d\n", conf->partitionInterleave);
            PRINTF(AMAP_INFO_TAG "Q = 0x%016llx, R = 0x%016x, O = 0x%016x\n", (unsigned long long)amap->quotient, (unsigned int)amap->remainder, (unsigned int)amap->offset);
            PRINTF(AMAP_INFO_TAG "Partition = %d\n", amap->partition);
            PRINTF(AMAP_INFO_TAG "Slice = %d\n", amap->slice);
            PRINTF(AMAP_INFO_TAG "L2addrin = 0x%016llx\n", (unsigned long long)amap->l2addrin);
            PRINTF(AMAP_INFO_TAG "L2Sector = 0x%016llx L2Sector_Msk = 0x%x\n", (unsigned long long)amap->l2Sector, amap->l2SectorMask);
            PRINTF(AMAP_INFO_TAG "Padr = 0x%016llx\n", (unsigned long long)amap->padr);
            PRINTF(AMAP_INFO_TAG "fb_padr = 0x%016llx\n", (unsigned long long)amap->fbPadr);
            PRINTF(AMAP_INFO_TAG "Subp = %d, Row = 0x%016llx, Bank = %d, Column = 0x%016x, PC = %d\n", amap->subPartition, (unsigned long long)amap->row, amap->bank, (unsigned int)amap->column, (unsigned int)amap->pseudoChannel);
            PRINTF(AMAP_INFO_TAG "ramif = 0x%016llx\n", (unsigned long long)amap->ramif);
            PRINTF(AMAP_INFO_TAG "CBCTag = 0x%016llx, CBCPadr = 0x%016llx, CBCRamif = 0x%016llx, CBCPA= 0x%016llx\n", (unsigned long long)amap->cbcTag, (unsigned long long)amap->cbcPadr, (unsigned long long)amap->cbcRamif, (unsigned long long)amap->cbcPa);
#endif
        }


        void configAmapPartitions(AmapConf *gplit3Conf, uint32_t numPartitions) {
            gplit3Conf->numPartitions = numPartitions;
            computePartitionInterleave(gplit3Conf);
        }

        void configAmapPitchAsBlocklinear(AmapConf *gplit3Conf, bool pitchAsBlock) {
            gplit3Conf->newPitchSwizzle = pitchAsBlock;
        }

        void configAmapL2Slices(AmapConf *gplit3Conf, uint32_t numL2Slices) {
            gplit3Conf->numXbarL2Slices = numL2Slices;
        }

        void configAmapL2Sectors(AmapConf *gplit3Conf, uint32_t numL2Sectors) {
            gplit3Conf->numL2Sectors = numL2Sectors;
            switch (numL2Sectors) {
            case 4:
                gplit3Conf->numL2LineSizeBits = 7;
                break;
            case 8:
                gplit3Conf->numL2LineSizeBits = 8;
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of l2 sectors: %d\n", numL2Sectors);
                AMAP_ASSERT(0);
                break;
            }
        }

        void configAmapDramBanks(AmapConf *gplit3Conf, uint32_t numDramBanks) {
            gplit3Conf->numDramBanks = numDramBanks;
            computeDramBankBits(gplit3Conf);
        }

        void configAmapExtDramBanks(AmapConf *gplit3Conf, uint32_t numExtDramBanks) {
            gplit3Conf->numExtDRAMBanks = numExtDramBanks;
            computeDramExtBankBits(gplit3Conf);
        }

        void configAmapDramPageSize(AmapConf *gplit3Conf, uint32_t dramPageSize) {
            gplit3Conf->dramPageSize = dramPageSize;
            computeDramColBits(gplit3Conf);
        }

        void configAmapPseudoChannels(AmapConf *gplit3Conf, uint32_t numPseudoChannels) {
            gplit3Conf->numDRAMPseudoChannels = numPseudoChannels;
            computeDramPseudoChannelBits(gplit3Conf);
        }

        void configAmap2PasPerFb(AmapConf *gplit3Conf, bool b2PAsPerFb) {
            gplit3Conf->is2PAsPerFB = b2PAsPerFb;
        }

        void configAmapDramRanks(AmapConf *gplit3Conf, bool bdualRank, uint32_t numBanksPerRank) {
            gplit3Conf->HBMRankEnable = bdualRank;
            gplit3Conf->numHBMBanks = numBanksPerRank;
            if (bdualRank && numBanksPerRank == 16) {
                gplit3Conf->numExtDRAMBanks = 1;
            }
            else {
                gplit3Conf->numExtDRAMBanks = 0;
            }
            computeDramExtBankBits(gplit3Conf);
        }

        void configAmapEccOn(AmapConf *gplit3Conf, bool bEccOn) {
            gplit3Conf->isECCOn = bEccOn;
        }

        void configAmapEccPageSize(AmapConf *gplit3Conf, uint32_t eccPageSize) {
            gplit3Conf->eccPageSize = eccPageSize;
            gplit3Conf->ltcLinesPerPage = gplit3Conf->eccPageSize / (1 << gplit3Conf->numL2LineSizeBits);  // 128 should be replaced with a proper line size

            uint32_t line_size_check_bits = (1 << gplit3Conf->numL2LineSizeBits) + 8;
            gplit3Conf->eccLinesPerPage = gplit3Conf->eccPageSize / line_size_check_bits;
        }

        void configAmapFBHubPorts(AmapConf *gplit3Conf, uint32_t numFBHubPorts, uint32_t numAccCounterBanks) {
            gplit3Conf->numFBHubPorts = numFBHubPorts;
            gplit3Conf->numAccCounterBanks = numAccCounterBanks;
        }

    } //namespace gvlit5
#ifdef USE_LOCAL_AMAPLIB
}
#endif

