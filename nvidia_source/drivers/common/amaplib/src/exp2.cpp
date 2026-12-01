/*
* NVIDIA_COPYRIGHT_BEGIN
*
* Copyright 2019 by NVIDIA Corporation.  All rights reserved.  All
* information contained herein is proprietary and confidential to NVIDIA
* Corporation.  Any use, reproduction, or disclosure without the written
* permission of NVIDIA Corporation is prohibited.
*
* NVIDIA_COPYRIGHT_END
*/

// gb100 6 slice

#define DEBUG_MODE 0

#include "exp2.h"

#define PA_MSB 39
#define NUM_GALOIS_BANK_SWIZZLE_BITS 17
#define NUM_GALOIS_PSEUDO_CHANNEL_SWIZZLE_BITS 25
#define RAMIF_ADDR_PART_BITS 40
#define GOB_SIZE 512

#ifndef REMOTE_SWIZID_BIT_IN_PADR
#define REMOTE_SWIZID_BIT_IN_PADR 1
#endif
#ifndef REMOTE_SWIZID_BIT_IN_PADR_OFFSET
#define REMOTE_SWIZID_BIT_IN_PADR_OFFSET 31 // 40 (max_memory) - 7 (padr alignment) - 2 (4 slice gpu)
#endif

#ifndef PADR_BITWIDTH
#define PADR_BITWIDTH (REMOTE_SWIZID_BIT_IN_PADR_OFFSET + REMOTE_SWIZID_BIT_IN_PADR)
#endif

#ifdef NV_LITTER_EXTRA_ADDRESS_BITS_OFFSET
#define PA_BYPASS_ADDRESS_SHIFT NV_LITTER_EXTRA_ADDRESS_BITS_OFFSET
#else
#define PA_BYPASS_ADDRESS_SHIFT 40
#endif
#ifdef PADDR_EXTRA_ADDRESS_BITS_OFFSET
#define PADR_BYPASS_ADDRESS_SHIFT PADDR_EXTRA_ADDRESS_BITS_OFFSET
#else
#define PADR_BYPASS_ADDRESS_SHIFT (REMOTE_SWIZID_BIT_IN_PADR_OFFSET + REMOTE_SWIZID_BIT_IN_PADR)
#endif

#ifndef NV_MMU_SMC_NUM_LTC_MULTIPLE
#define NV_MMU_SMC_NUM_LTC_MULTIPLE 4
#endif

#ifdef USE_LOCAL_AMAPLIB
namespace AMAPLIB_HW {
#endif
	namespace exp2 {

		//These defines are specific to each litter
#define NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_COL                        8:0 /* RWIVF */ 
#define NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_PC                         9:9 /* RWIVF */ 
#define NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_ROW                      26:10 /* RWIVF */ 
#define NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_BANK                     30:27 /* RWIVF */ 
#define NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_EXTBANK                  31:31 /* RWIVF */ 

#define NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_EXT_SID                    2:0 /* RWIVF */ 

#define NV_PFB_FBPA_ECC_ADDR_COL                                    10:0 /* R-IVF */ 
#define NV_PFB_FBPA_ECC_ADDR_ROW                                   27:11 /* R-IVF */ 
#define NV_PFB_FBPA_ECC_ADDR_BANK                                  31:28 /* R-IVF */ 

#define NV_PFB_FBPA_ECC_ADDR_EXT_COL                                 7:0 /* R-IVF */ 
#define NV_PFB_FBPA_ECC_ADDR_EXT_PSEUDO_CHANNEL                    30:30 /* R-IVF */ 
#define NV_PFB_FBPA_ECC_ADDR_EXT_EXTBANK                           31:31 /* R-IVF */ 

#define NV_PFB_FBPA_ECC_ADDR_EXT2_SID                                2:0 /* R-IVF */
#define NV_PFB_FBPA_ECC_ADDR_EXT2_CHANNEL                        3:3 /* R-IVF */ 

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
#define  ENUM_node_id_t_NODE_FBP_16 33
#define  ENUM_node_id_t_NODE_FBP_17 35
#define  ENUM_node_id_t_NODE_FBP_18 37
#define  ENUM_node_id_t_NODE_FBP_19 39
#define  ENUM_node_id_t_NODE_FBP_20 41
#define  ENUM_node_id_t_NODE_FBP_21 43
#define  ENUM_node_id_t_NODE_FBP_22 45
#define  ENUM_node_id_t_NODE_FBP_23 47
#define  ENUM_node_id_t_NODE_FBP_24 49
#define  ENUM_node_id_t_NODE_FBP_25 51
#define  ENUM_node_id_t_NODE_FBP_26 53
#define  ENUM_node_id_t_NODE_FBP_27 55
#define  ENUM_node_id_t_NODE_FBP_28 57
#define  ENUM_node_id_t_NODE_FBP_29 59
#define  ENUM_node_id_t_NODE_FBP_SYS_0 60
#define  ENUM_node_id_t_NODE_FBP_30 61
#define  ENUM_node_id_t_NODE_FBP_SYS_1 62
#define  ENUM_node_id_t_NODE_FBP_31 63

		//defines for SMC to use
#define  NUM_SMC_PARTITIONS 8
#define  MAX_NUM_PARTITIONS 24
#define  MAX_NUM_SLICES 4
#define  MAX_SMC_SHAPES 15

		// For row remapping
#define MAX_NUM_BANKS 16
#define MAX_NUM_RANKS 3
#define MAX_NUM_CHANNELS 4
#define MAX_NUM_TABLE_ENTRIES 8

		// The row remapping table
		uint32_t rowRemappingTable[MAX_NUM_PARTITIONS][MAX_NUM_CHANNELS][MAX_NUM_RANKS][MAX_NUM_BANKS][MAX_NUM_TABLE_ENTRIES];


		static int PBE_change_count = 100;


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


		void computePartitionInterleave(AmapConf *conf) {
            if (conf->numXbarL2Slices == 6)
            // Must be 512 each partition, no PC
                conf->partitionInterleave = 512;
            else
                conf->partitionInterleave = 1024;                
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
			case 2:
				conf->numDRAMExtBanksBits = 1;
				break;
			case 3:
				// this is how many bits we use in swizzle.
				// the real rank is going to be calculated by concat this bit with row and then % 3.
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
			case 4:
				conf->pseudoChannelBits = 2;
				break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of PCs: %d\n", conf->numDRAMPseudoChannels);
				AMAP_ASSERT(0);
			}
		}

		void computeDramColBits(AmapConf *conf) {
			switch (conf->dramPageSize) {
			case 1024:
				conf->dramColBits = 8;
				conf->dramColBitsAbove8 = 0;
				break;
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
			case 512:
				conf->pfNumSetsBits = 9;
				break;
			case 1024:
				conf->pfNumSetsBits = 10;
				break;
			case 4096:
				conf->pfNumSetsBits = 12;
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
			PRINTF(AMAP_INFO_TAG "*HW* ");
#else
			PRINTF(AMAP_INFO_TAG "*SW*\n");
#endif
			PRINTF("EXP2, ");
			PRINTF("part: %d, ", conf->numPartitions);
			PRINTF("subp: %d, ", conf->numSubps);
			PRINTF("sls: %d, ", conf->numXbarL2Slices);
			PRINTF("slsfs: %d, ", conf->numSlicesFS);
			PRINTF("sets: %d, ", conf->numL2Sets);
			PRINTF("banks: %d, ", conf->numDramBanks);
			PRINTF("ExtBanks: %d, ", conf->numExtDRAMBanks);
			PRINTF("PageSz: %d, ", conf->dramPageSize);
			PRINTF("PCs: %d, ", conf->numDRAMPseudoChannels);
			if (conf->isBalancedLTCFS) {
				PRINTF("BLTCFS: %d, ", conf->is2PAsPerFB);
			}
			else {
				PRINTF("2PAs: %d, ", conf->is2PAsPerFB);
			}
			PRINTF("ECC: %d, ", conf->isECCOn);
			PRINTF("Drank: %d, ", conf->HBMRankEnable);
			PRINTF("BInRank: %d, ", conf->numHBMBanks);
			PRINTF("swizid:");
			for (int i = 0; i < 8; i++) {
				PRINTF(" %d,", conf->SMCPartitionTable[i]);
			}
			PRINTF(", ");
#ifdef USE_LOCAL_AMAPLIB
			PRINTF("B= 0X%lx, (revB 0X%lx), ", conf->bottomAddr, conf->revBottomAddr);
			PRINTF("T= 0X%lx, (revT 0X%lx)\n", conf->topAddr, conf->revTopAddr);
#endif
		}

		void configAmap(const ConfParamsV1 *conf_ptr, AmapConf *conf) {

			conf->numPartitions = conf_ptr->numPartitions;
			conf->numPartitions_configured = conf_ptr->numPartitions;
			conf->numXbarL2Slices = conf_ptr->numSlices;
			conf->numSlicesFS = 0;
			conf->numDramBanks = conf_ptr->numBanks;
			conf->numExtDRAMBanks = conf_ptr->numExtBanks;
			if (conf->numExtDRAMBanks == 1) {
				conf->numExtDRAMBanks = 2;
			}
			conf->dramPageSize = conf_ptr->dramPageSize;
			conf->numDRAMPseudoChannels = conf_ptr->numPseudoChannels;
			conf->is2PAsPerFB = conf_ptr->b2PAsPerFb;

			conf->isECCOn = conf_ptr->isECCOn;

			// HBM rank configs. Only for ECC register encoding and decoding
			conf->HBMRankEnable = false;
			conf->numHBMBanks = 0;

			//// Set ext_bank when in dual rank 16 bank case
			//if (conf_ptr->HBMDualRankEnable && (conf_ptr->numHBMRankBanks == 16)) {
			//    conf->numExtDRAMBanks = 1;
			//}

			// Hardcoded config
			conf->numL2Sets = 256;
			conf->numL2SetsBits = 8;
			conf->fbDataBusWidth = 32;
			conf->numL2Sectors = 4;
			conf->numL2LineSizeBits = 7;
			conf->numL2Banks = 4;
			conf->l2BankSwizzleSetting = true;
			conf->numSubps = 2;

            conf->numL3Sets = 64;
            conf->numL3SetsBits = 6;
            conf->numL3Sectors = 4;
            conf->numL3LineSizeBits = 7;
            conf->numL3Banks = 4;
            conf->numL3Slices = 0;
			
			conf->numSysl2s = 0;
            conf->numSysl2Slices = 0;
			
            // perfsim knob
			conf->amapExperiment = 0;
			conf->amapExperiment2 = 0;
			conf->amapExperiment3 = 0;
			conf->amapExperiment4 = 0;

			computePartitionInterleave(conf);
			computeDramBankBits(conf);
			computeDramExtBankBits(conf);
			computeDramPseudoChannelBits(conf);
			computeDramColBits(conf);
			SetEccPageSize(conf);

			// Mark cbc and pf not configured
			conf->cbcConfigured = false;
			conf->isRawMode = false;
			conf->pfConfigured = false;

			conf->numFBHubPorts = 0;
			conf->numAccCounterBanks = 0;

			conf->newPitchSwizzle = false;
			conf->isBalancedLTCFS = false;

			// initial SMC swizzid table
			conf->bottomAddr = 0;
			conf->topAddr = 0;
			for (int i = 0; i < NUM_SMC_PARTITIONS; i++) {
				conf->SMCPartitionTable[i] = 0;
			}
			conf->revBottomAddr = 0;
			conf->revTopAddr = 0;

			conf->F = 0;
			conf->M = 0;
			conf->PBE = 0;
			conf->secT = 0;

			// row remapping
			conf->numRowBits = 0;
			for (int i = 0; i < MAX_NUM_PARTITIONS; i++) {
				for (int j = 0; j < MAX_NUM_CHANNELS; j++) {
					for (int k = 0; k < MAX_NUM_RANKS; k++) {
						for (int l = 0; l < MAX_NUM_BANKS; l++) {
							for (int m = 0; m < MAX_NUM_TABLE_ENTRIES; m++) {
								rowRemappingTable[i][j][k][l][m] = (uint32_t)~0;
							}
						}
					}
				}
			}

			//printAmapConf(conf);
		}


        // perfsim knob
        void configAmapExperiment(AmapConf *conf, int value) {
            conf->amapExperiment = value;
        }

        void configAmapExperiment2(AmapConf *conf, int value) {
            conf->amapExperiment2 = value;
        }

        void configAmapExperiment3(AmapConf *conf, int value) {
            conf->amapExperiment3 = value;
        }

        void configAmapExperiment4(AmapConf *conf, int value) {
            conf->amapExperiment4 = value;
        }

		void configCBC(uint32_t _CBCBase, uint32_t _CBCLineSize, AmapConf *conf) {
			conf->cbcBase = _CBCBase;
			conf->cbcLineSize = _CBCLineSize;
			configCBCParams(conf);
		}

		void configRawMode(bool is_raw, AmapConf *conf) {
			conf->isRawMode = is_raw;
		}

		void configCBCSwizzle(const CbcSwizzleParamsV1 *confParams, AmapConf *conf) {
			configCBC(confParams->cbcBaseAddress, confParams->compCacheLineSize, conf);
			conf->backingStoreStartPA = confParams->backingStoreStartPA;
			conf->backingStoreAllocPA = confParams->backingStoreAllocPA;
			conf->backingStoreVA = confParams->backingStoreVA;
			conf->backingStoreChunkOverfetch = confParams->backingStoreChunkOverfetch;
		}
		void configCBCParams(AmapConf *conf) {
			uint32_t GOBs_per_comptagline_per_slice = 0;
			uint32_t gobs_per_comptagline = 0;
			uint32_t comptaglines_per_cache_line = 0;
			// because we have partition interleave (div 2KB). Each partition is going to have num of GOBs in multiple of 4
			gobs_per_comptagline = (uint32_t)((CEILING_DIV((64 * 4 / 2), conf->numPartitions)) * 4);
			GOBs_per_comptagline_per_slice = (uint32_t)CEILING_DIV(gobs_per_comptagline, conf->numXbarL2Slices);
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

		uint64_t getSizeOfPartitionedMemory(const AmapConf *conf) {
			return ((conf->topAddr - conf->bottomAddr) << 16);
		}

		bool memoryPartitioningEnabled(const AmapConf *conf) {
			// Memory partitioning requires 4 slices and 4*N partitions
			// Memory partitioning is checked with programmed number of lts and not with 'legal' values of number of ltcs. 
			if ((conf->numXbarL2Slices != 4) || ((conf->numPartitions_configured % NV_MMU_SMC_NUM_LTC_MULTIPLE) != 0) || (conf->numPartitions_configured < NV_MMU_SMC_NUM_LTC_MULTIPLE)) {
				// we will support 22 LTC for SMC for gh100
				if (!(conf->numPartitions_configured == 22 && conf->numXbarL2Slices == 4)) {
					return false;
				}
			}
			// Memory partitioning is always disabled if the top is at or above secure top.
			if (conf->topAddr >= conf->secureTopAddr) {
				return false;
			}
			return true;
		}

		void getSwizidFromPhysicalAddress(const AmapConf *conf, AddressMapV1 *amap) {
			if (!memoryPartitioningEnabled(conf)) {
				amap->swizid = 0;
				return;
			}
			if (amap->aperture == APERTURE_LOCAL) {
				if (amap->pteKind == PTE_KIND_INVALID) {
					// sparse texture will use remote swizid
					return;
				}
				// force all address above secure top to use swizid 0
				if (amap->pa >= (conf->secureTopAddr << 16)) {
					amap->swizid = 0;
					return;
				}
				if ((amap->pa < (conf->bottomAddr << 16)) || (amap->pa >= (conf->topAddr << 16))) {
					amap->swizid = 0;
					return;
				}
				uint32_t partition_id = (uint32_t)((amap->pa - (conf->bottomAddr << 16)) / (getSizeOfPartitionedMemory(conf) / 8));
				AMAP_ASSERT(partition_id < NUM_SMC_PARTITIONS);
				amap->swizid = conf->SMCPartitionTable[partition_id];
				return;
			}
			else {
				// swizid is set to remote swizid in amaplib_v1.cpp
				return;
			}
		}

		void getSwizidFromL2Location(const AmapConf *conf, AddressMapV1 *amap) {
			if (!memoryPartitioningEnabled(conf)) {
				amap->swizid = 0;
				return;
			}
			if (amap->aperture == APERTURE_LOCAL) {
				if ((amap->padr < conf->revBottomAddr) || (amap->padr >= conf->revTopAddr)) {
					amap->swizid = 0;
					return;
				}
				else {
                    uint32_t tmp_partition = amap->partition;
                    // we modified the partition for 22 LTC case so we need to recover the original one for SMC to recognize correct swizid.
                    if (conf->numPartitions == 22 && amap->partition == 21) {
                        tmp_partition = 22;
                    }
					int partition_id =
						(uint32_t)(bits(1, 0, tmp_partition) << 1) |
						(amap->slice >> 1);
					//            int partition_id = (amap->slice / 2) + (((amap->partition / 2) / (MAX_NUM_PARTITIONS / 4)) + ((amap->partition % 2) * 4));
					AMAP_ASSERT(partition_id < NUM_SMC_PARTITIONS);
					amap->swizid = conf->SMCPartitionTable[partition_id];
				}
			}
			else {
				// padr contains the fraction of LTCs used to map the address
				uint64_t frac = (amap->padr >> REMOTE_SWIZID_BIT_IN_PADR_OFFSET) & ((0x1ll<<REMOTE_SWIZID_BIT_IN_PADR)-0x1ll);
#if (REMOTE_SWIZID_BIT_IN_PADR > 1)
				// The exact swizid does not matter. Pick any swizid that has the same fraction of LTCs.
				amap->swizid = (frac == 0) ? 0 : //full
							   (frac == 1) ? 1 : //half
							   (frac == 2) ? 3 : 7;  //quarer or eighth
#else
				// On previous chips, the swizid bit in the padr selected between swizid=0 and swizid calculated from L2 partition and slice
				if (frac == 0) {
					amap->swizid = 0;
				}
				else {
                    uint32_t tmp_partition = amap->partition;
                    // we modified the partition for 22 LTC case so we need to recover the original one for SMC to recognize correct swizid.
                    if (conf->numPartitions == 22 && amap->partition == 21) {
                        tmp_partition = 22;
                    }
					int partition_id =
						(uint32_t)(bits(1, 0, tmp_partition) << 1) |
						(amap->slice >> 1);
					//            int partition_id = (amap->slice / 2) + (((amap->partition / 2) / (MAX_NUM_PARTITIONS / 4)) + ((amap->partition % 2) * 4));
					AMAP_ASSERT(partition_id < NUM_SMC_PARTITIONS);
					amap->swizid = conf->SMCPartitionTable[partition_id];
				}
#endif
				// remove the flag bit
				amap->padr &= ~(((0x1ll<<REMOTE_SWIZID_BIT_IN_PADR)-0x1ll) << REMOTE_SWIZID_BIT_IN_PADR_OFFSET);
			}
		}

		void getLtcMaskFromSwizid(AmapConf * conf, uint32_t swizid, uint64_t * ltcMask) {
			*ltcMask = 0;
			uint64_t ltcBaseMask = 0;
			if (!memoryPartitioningEnabled(conf)) {
				for (uint32_t i = 0; i < conf->numPartitions; i++) {
					*ltcMask |= (uint64_t)1 << i;
					return;
				}
			}

			for (uint32_t i = 0; i < NUM_SMC_PARTITIONS; i++) {
				if (swizid == conf->SMCPartitionTable[i]) {
					ltcBaseMask |= (uint64_t)1 << (i >> 1);
				}
			}
			// recovers the higher partitions within the swizid
			for (uint32_t i = 0; i < (conf->numPartitions / 4); i++) {
				*ltcMask |= ltcBaseMask << (4 * i);
			}
		}

		void getSliceMaskFromSwizid(AmapConf * conf, uint32_t swizid, uint64_t * sliceMask) {
			*sliceMask = 0;
			for (uint32_t i = 0; i < NUM_SMC_PARTITIONS; i++) {
				if (swizid == conf->SMCPartitionTable[i]) {
					*sliceMask |= 3 << (uint32_t)(bit(0, i) * 2);
				}
			}
		}

        void getSliceMaskFromSwizidPerLTC(AmapConf * conf, uint32_t swizid, uint32_t ltc, uint64_t * sliceMask) {
            *sliceMask = 0;
            getSliceMaskFromSwizid(conf, swizid, sliceMask);

            if (conf->numSlicesFS == 2) {
                switch (swizid) {
		case 0:
                case 1:
                case 2:
                    if (ltc == 21 || ltc == 23) {
                        *sliceMask ^= 8;
                    }
                    break;
                case 3:
                case 4:
                case 5:
                case 6:
                    if (ltc > 19) {
                        *sliceMask ^= 8;
                    }
                    break;
                case 7:
                case 9:
                case 11:
                case 13:
                    if (ltc > 19) {
                        *sliceMask ^= 2;
                    }
                    break;
                case 8:
                case 10:
                case 12:
                case 14:
                    if (ltc > 19) {
                        *sliceMask ^= 8;
                    }
                    break;
                default:
                    break;
                }
            }
            else if (conf->numSlicesFS == 4) {
                switch (swizid) {
		case 0:
                case 1:
                case 2:
                    if (ltc == 17 || ltc == 19 || ltc == 21 || ltc == 23) {
                        *sliceMask ^= 8;
                    }
                    break;
                case 3:
                case 4:
                case 5:
                case 6:
                    if (ltc > 15) {
                        *sliceMask ^= 8;
                    }
                    break;
                case 7:
                case 9:
                case 11:
                case 13:
                    if (ltc > 15) {
                        *sliceMask ^= 2;
                    }
                    break;
                case 8:
                case 10:
                case 12:
                case 14:
                    if (ltc > 15) {
                        *sliceMask ^= 8;
                    }
                    break;
                default:
                    break;
                }
            }      
        }

        void getvMMUPageIDVectorForSMC(AmapConf * conf, const uint64_t vMMUPageSizeKB, uint32_t * vMMUPageIDVector, uint32_t swizid, uint32_t * swizidBoundary) {
            uint64_t vMMUPageSize = vMMUPageSizeKB << 10;
            //Vector format : [B start][B end][swizid 7 start][swizid 7 end][swizid 8 start][swizid 8 end][swizid 9 start][swizid 9 end][swizid 10 start][swizid 10 end][swizid 11 start][swizid 11 end][swizid 12 start][swizid 12 end][swizid 13 start][swizid 13 end][swizid 14 start][swizid 14 end][T start]
            for (int i = 0; i < 19; i++) {
                vMMUPageIDVector[i] = 0;
            }

            // We also need the boundaries for all 8/1, 1/4 and 1/2 partition for per swizid boundaries
            uint32_t halfPageVector[4];
            uint32_t quarterPageVector[8];
            uint32_t eighthPageVector[16];
            for (int i = 0; i < 16; i++) {
                eighthPageVector[i] = 0;
                quarterPageVector[i / 2] = 0;
                halfPageVector[i / 4] = 0;
            }

            if (memoryPartitioningEnabled(conf)) {
                // In gh100, We swizzle up to bit 16. So the swizzle will shuffle addresses in 64KB region. Also we have none power of 2 config so the divide will sometimes borrow 1 from upper address.
                // For simplicity, we consider the maximun swizzle effect will be upto 128KB.
                // For SMC to not aliasing at the boundaries, we need:
                // 1. have no swizzle effect. The buffer between partitions needs to be larger than 128KB.
                // 2. address needs to be evenly distributed to all slices. We need the size of the chunk to be divisible by number of LTCs at 64KB granularity because we always try to balance things within some number of 64KB.
                uint32_t bufferIn64KB = 1;
                switch (conf->numPartitions) {
                case 1:
                case 2:
                case 4:
                case 8:
                case 16:
                    bufferIn64KB = 2;
                    break;
                case 12:
                case 24:
                    bufferIn64KB = 3;
                    break;
                case 20:
                    bufferIn64KB = 5;
                    break;
                case 22:
                    bufferIn64KB = 11;
                    break;
                default:
                    AMAP_ASSERT(0 && "getvMMUPageIDVectorForSMC hit an unsupported config");
                }

                // Find the safe address for B.
                uint64_t BEnd = 0;
                if (conf->bottomAddr % bufferIn64KB) {
                    BEnd = ((conf->bottomAddr - bufferIn64KB) / bufferIn64KB * bufferIn64KB) << 16;
                }
                else {
                    BEnd = conf->bottomAddr << 16;
                }
                // align down to the closes vMMU boundary
                vMMUPageIDVector[1] = (BEnd / vMMUPageSize) > 0 ? (BEnd / vMMUPageSize) - 1 : 0;

                // Find the safe adddress for each 1/8 partition
                for (int partition = 0; partition < 8; partition++) {
                    // Deal with partition start
                    uint64_t ParStart = (conf->bottomAddr << 16) + ((getSizeOfPartitionedMemory(conf) / 8) * partition);
                    // align up to the closes vMMU boundary
                    vMMUPageIDVector[2 + (partition * 2)] = (ParStart + (ParStart % vMMUPageSize ? vMMUPageSize : 0)) / vMMUPageSize;

                    if (partition % 4 == 0) {
                        halfPageVector[partition / 4 * 2] = (ParStart + (ParStart % vMMUPageSize ? vMMUPageSize : 0)) / vMMUPageSize;
                    }
                    if (partition % 2 == 0) {
                        quarterPageVector[partition / 2 * 2] = (ParStart + (ParStart % vMMUPageSize ? vMMUPageSize : 0)) / vMMUPageSize;
                    }
                    eighthPageVector[partition * 2] = (ParStart + (ParStart % vMMUPageSize ? vMMUPageSize : 0)) / vMMUPageSize;

                    // Deal with partition end
                    uint64_t ParEnd = (conf->bottomAddr << 16) + ((getSizeOfPartitionedMemory(conf) / 8) * (partition + 1));
                    uint64_t ParEnd2 = 0;
                    uint64_t ParEnd8 = 0; // special handeling for 1/8 and 1/2 partition for 88 slices. As the general calculation is for 1/4 because it will loose multiple of GB capacity and is the worst case.

                                          // Adjust for slice FS
                    if (conf->numPartitions == 24 && conf->numSlicesFS != 0) {
                        uint32_t phsActNumSlices = conf->numPartitions * conf->numXbarL2Slices - conf->numSlicesFS;
                        uint32_t softActSlicesInSMC = conf->numSlicesFS == 2 ? 88 : 80;
                        //uint32_t softActSlicesInSMC4 = conf->numSlicesFS == 2 ? 92 : 88;
                        ParEnd2 = ParEnd;
                        ParEnd8 = ParEnd - ((getSizeOfPartitionedMemory(conf) - (getSizeOfPartitionedMemory(conf) * softActSlicesInSMC / phsActNumSlices)) / NUM_SMC_PARTITIONS);
                        ParEnd = ParEnd - ((getSizeOfPartitionedMemory(conf) - (getSizeOfPartitionedMemory(conf) * softActSlicesInSMC / phsActNumSlices)) / 4);
                    }
                    else {
                        // Deal with 88 slice (22 LTC) case for 1/2
                        ParEnd2 = ParEnd;

                        uint32_t phsActNumSlices = conf->numPartitions;
                        uint32_t softActSlicesInSMC = conf->numPartitions / 4 * 4;
                        // Deal with 88 slice (22 LTC) case for 1/8
                        ParEnd8 = ParEnd - ((getSizeOfPartitionedMemory(conf) - (getSizeOfPartitionedMemory(conf) / phsActNumSlices * softActSlicesInSMC)) / NUM_SMC_PARTITIONS);

                        // Deal with 88 slice (22 LTC) case for 1/4
                        ParEnd = ParEnd - ((getSizeOfPartitionedMemory(conf) - (getSizeOfPartitionedMemory(conf) / phsActNumSlices * softActSlicesInSMC)) / 4);
                    }

                    // Find the safe address for end.
                    if (ParEnd % (bufferIn64KB << 16)) {
                        ParEnd = (ParEnd - (bufferIn64KB << 16)) / (bufferIn64KB << 16) * (bufferIn64KB << 16);
                    }
                    if (ParEnd8 % (bufferIn64KB << 16)) {
                        ParEnd8 = (ParEnd8 - (bufferIn64KB << 16)) / (bufferIn64KB << 16) * (bufferIn64KB << 16);
                    }
                    if (ParEnd2 % (bufferIn64KB << 16)) {
                        ParEnd2 = (ParEnd2 - (bufferIn64KB << 16)) / (bufferIn64KB << 16) * (bufferIn64KB << 16);
                    }
                    // align down to the closes vMMU boundary
                    vMMUPageIDVector[3 + (partition * 2)] = (ParEnd / vMMUPageSize) - 1;

                    if (partition % 4 == 3) {
                        halfPageVector[partition / 4 * 2 + 1] = (ParEnd2 / vMMUPageSize) - 1;
                    }
                    if (partition % 2 == 1) {
                        quarterPageVector[partition / 2 * 2 + 1] = (ParEnd / vMMUPageSize) - 1;
                    }
                    eighthPageVector[partition * 2 + 1] = (ParEnd8 / vMMUPageSize) - 1;
                }

                // deal with Top. Just algn up to the closest vMMU boundary
                vMMUPageIDVector[18] = ((conf->topAddr << 16) + ((conf->topAddr << 16) % vMMUPageSize ? vMMUPageSize : 0)) / vMMUPageSize;
            }

            // Each partition needs to be equal size
            uint32_t minSize = ~0;
            for (int partition = 0; partition < 8; partition++) {
                if ((vMMUPageIDVector[3 + (partition * 2)] - vMMUPageIDVector[2 + (partition * 2)]) < minSize) {
                    minSize = vMMUPageIDVector[3 + (partition * 2)] - vMMUPageIDVector[2 + (partition * 2)];
                }
            }
            for (int partition = 0; partition < 8; partition++) {
                if ((vMMUPageIDVector[3 + (partition * 2)] - vMMUPageIDVector[2 + (partition * 2)]) > minSize) {
                    vMMUPageIDVector[3 + (partition * 2)] -= ((vMMUPageIDVector[3 + (partition * 2)] - vMMUPageIDVector[2 + (partition * 2)]) - minSize);
                }
            }

            // Each 1/2 partition needs to be equal size
            uint32_t minSize2 = ~0;
            for (int partition = 0; partition < 2; partition++) {
                if ((halfPageVector[partition * 2 + 1] - halfPageVector[partition * 2]) < minSize2) {
                    minSize2 = halfPageVector[partition * 2 + 1] - halfPageVector[partition * 2];
                }
            }
            for (int partition = 0; partition < 2; partition++) {
                if ((halfPageVector[partition * 2 + 1] - halfPageVector[partition * 2]) > minSize2) {
                    halfPageVector[partition * 2 + 1] -= ((halfPageVector[partition * 2 + 1] - halfPageVector[partition * 2]) - minSize2);
                }
            }
            // Each 1/4 partition needs to be equal size
            uint32_t minSize4 = ~0;
            for (int partition = 0; partition < 4; partition++) {
                if ((quarterPageVector[partition * 2 + 1] - quarterPageVector[partition * 2]) < minSize4) {
                    minSize4 = quarterPageVector[partition * 2 + 1] - quarterPageVector[partition * 2];
                }
            }
            for (int partition = 0; partition < 4; partition++) {
                if ((quarterPageVector[partition * 2 + 1] - quarterPageVector[partition * 2]) > minSize4) {
                    quarterPageVector[partition * 2 + 1] -= ((quarterPageVector[partition * 2 + 1] - quarterPageVector[partition * 2]) - minSize4);
                }
            }
            // Each 1/8 partition needs to be equal size
            uint32_t minSize8 = ~0;
            for (int partition = 0; partition < 8; partition++) {
                if ((eighthPageVector[partition * 2 + 1] - eighthPageVector[partition * 2]) < minSize8) {
                    minSize8 = eighthPageVector[partition * 2 + 1] - eighthPageVector[partition * 2];
                }
            }
            for (int partition = 0; partition < 8; partition++) {
                if ((eighthPageVector[partition * 2 + 1] - eighthPageVector[partition * 2]) > minSize8) {
                    eighthPageVector[partition * 2 + 1] -= ((eighthPageVector[partition * 2 + 1] - eighthPageVector[partition * 2]) - minSize8);
                }
            }

            // now handles the per swizid inquery
            if (swizidBoundary != 0) {
                switch (swizid) {
                case 0:
                    // return the whole partitional region
                    swizidBoundary[0] = halfPageVector[0];
                    swizidBoundary[1] = vMMUPageIDVector[18] - 1;
                    break;
                case AMAPLIB_SWIZZ_ID_BOTTOM:
                    swizidBoundary[0] = vMMUPageIDVector[0];
                    swizidBoundary[1] = vMMUPageIDVector[1];
                    break;
                case 1:
                case 2:
                    swizidBoundary[0] = halfPageVector[(swizid - 1) * 2];
                    swizidBoundary[1] = halfPageVector[(swizid - 1) * 2 + 1];
                    break;
                case 3:
                case 4:
                case 5:
                case 6:
                    swizidBoundary[0] = quarterPageVector[(swizid - 3) * 2];
                    swizidBoundary[1] = quarterPageVector[(swizid - 3) * 2 + 1];
                    break;
                case 7:
                case 8:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                    swizidBoundary[0] = eighthPageVector[(swizid - 7) * 2];
                    swizidBoundary[1] = eighthPageVector[(swizid - 7) * 2 + 1];
                    break;
                case AMAPLIB_SWIZZ_ID_TOP:
                    swizidBoundary[0] = vMMUPageIDVector[18];
                    break;
                default:
                    AMAP_ASSERT(0 && "wrong getvMMUPageIDVectorForSMC hit an unsupported swizid");
                }
            }

        }

		void getLTCPartSlice(const AmapConf *conf, uint32_t fbpa_id, uint32_t fbpa_port, uint32_t * ltc, uint32_t * slice) {
			if (conf->is2PAsPerFB) {
				*slice = fbpa_port;
				*ltc = fbpa_id;
			}
			else {
				*ltc = 2 * fbpa_id + ((fbpa_port >> 2) & 0x1);
				if (conf->numXbarL2Slices == 4) {
					*slice = fbpa_port & 0x3;
				}
				else {
					*slice = fbpa_port & 0x1;
				}
			}
		}

		uint32_t getLTCPartForDRAM(const AmapConf *conf, uint32_t fbpa_id, uint32_t subp) {
			if (conf->is2PAsPerFB) {
				return fbpa_id;
			}
			else {
				return ((fbpa_id << 1) | (subp & 0x1));
			}
		}

		void CalcPAKSSwizzle(uint64_t upper_address, uint32_t* galois, int num_swizzle_bits, AddressMapV1 *amap) {
			// Galois Swizzle       
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}
			amap->swizzle = swizzle;
			amap->swizzleCalc = 1;
		}
		void CommonCalcPAKSTrcParts1(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t temp = 0;

			temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(16, PA_value) << 16)       |
                (bit(15, PA_value) << 15)       |
                (bit(14, PA_value) << 14)       |
                (bit(13, PA_value) << 13)       |
                (bit(12, PA_value) << 12)       |
                (bit(11, PA_value) << 11)       |
                (bit(2, amap->swizzle)  << 10)  |    // bit<10>(PA_value)
                (bit(1, amap->swizzle)  << 9)   |    // bit<8>(PA_value)
                (bit(0, amap->swizzle)  << 8)   |    // bit<9>(PA_value)
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;

			amap->paks = temp;
			return;
		}

		void CommonCalcPAKSTrcParts2(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t temp = 0;

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(15, PA_value) << 15) |
				(bit(14, PA_value) << 14) |
				(bit(13, PA_value) << 13) |
				(bit(2, amap->swizzle) << 12) |    // bit<8>(PA_value)
				(bit(1, amap->swizzle) << 11) |    // bit<11>(PA_value)
				(bit(0, amap->swizzle) << 10) |    // bit<10>(PA_value)
				(bit(12, PA_value) << 9) |
				(bit(9, PA_value) << 8)         |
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
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(15, PA_value) << 15) |
				(bit(14, PA_value) << 14) |
				(bit(3, amap->swizzle)  << 13)  |    // bit<10>(PA_value)
				(bit(2, amap->swizzle)  << 12)  |    // bit<8>(PA_value)
				(bit(1, amap->swizzle)  << 11)  |    // bit<12>(PA_value)
				(bit(0, amap->swizzle)  << 10)  |    // bit<11>(PA_value)
				(bit(13, PA_value) << 9) |
				(bit(9, PA_value) << 8)         |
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
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(16, PA_value) << 16)       |
                (bit(15, PA_value) << 15)       |
                (bit(14, PA_value) << 14)       |
                (bit(13, PA_value) << 13)       |
                (bit(4, amap->swizzle)  << 12)  |    // bit<12>(PA_value)
                (bit(3, amap->swizzle)  << 11)  |    // bit<11>(PA_value)
                (bit(2, amap->swizzle)  << 10)  |    // bit<10>(PA_value)
                (bit(1, amap->swizzle)  << 9)   |    // bit<8>(PA_value)
                (bit(0, amap->swizzle)  << 8)   |    // bit<9>(PA_value)
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;

			amap->paks = temp;
			return;
		}

		//void CommonCalcPAKSTrcParts7(const AmapConf *conf, AddressMapV1 *amap);

		void CommonCalcPAKSTrcParts5(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(15, PA_value) << 15) |
				(bit(4, amap->swizzle)  << 14)  |    // bit<11>(PA_value)
				(bit(3, amap->swizzle)  << 13)  |    // bit<10>(PA_value)
				(bit(2, amap->swizzle)  << 12)  |    // bit<8>(PA_value)
				(bit(1, amap->swizzle)  << 11)  |    // bit<13>(PA_value)
				(bit(0, amap->swizzle)  << 10)  |    // bit<12>(PA_value)
				(bit(14, PA_value) << 9)        |
				(bit(9, PA_value) << 8)         |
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

		void CommonCalcPAKSTrcParts6(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(15, PA_value) << 15) |
				(bit(4, amap->swizzle)  << 14)  |    // bit<11>(PA_value)
				(bit(3, amap->swizzle)  << 13)  |    // bit<10>(PA_value)
				(bit(2, amap->swizzle)  << 12)  |    // bit<8>(PA_value)
				(bit(1, amap->swizzle)  << 11)  |    // bit<13>(PA_value)
				(bit(0, amap->swizzle)  << 10)  |    // bit<12>(PA_value)
				(bit(14, PA_value) << 9) |
				(bit(9, PA_value) << 8)         |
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

		void CommonCalcPAKSTrcParts6Slice2(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(15, PA_value) << 15)       |
				(bit(14, PA_value) << 14)       |
				(bit(3, amap->swizzle)  << 13)  |    // bit<11>(PA_value)
				(bit(2, amap->swizzle)  << 12)  |    // bit<10>(PA_value)
				(bit(1, amap->swizzle)  << 11)  |    // bit<8>(PA_value)
				(bit(0, amap->swizzle)  << 10)  |    // bit<12>(PA_value)
				(bit(13, PA_value) << 9)        |
				(bit(9, PA_value) << 8)         |
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
				0;
			amap->paks = temp;
			return;
		}

		void CommonCalcPAKSTrcParts7(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
            uint64_t temp = 0;

            temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(16, PA_value) << 16)       |
                (bit(15, PA_value) << 15)       |
                (bit(4, amap->swizzle)  << 14)  |    // bit<10>(PA_value)
                (bit(3, amap->swizzle)  << 13)  |    // bit<8>(PA_value)
                (bit(2, amap->swizzle)  << 12)  |    // bit<13>(PA_value)
                (bit(1, amap->swizzle)  << 11)  |    // bit<12>(PA_value)
                (bit(0, amap->swizzle)  << 10)  |    // bit<11>(PA_value)
                (bit(14, PA_value) << 9)        |
                (bit(9, PA_value) << 8)         |
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;
            amap->paks = temp;
            return;
        }

		void CommonCalcPAKSTrcParts8(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t temp = 0;

            switch(conf->amapExperiment) {
            case 0:
			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(15, PA_value) << 15) |
				(bit(4, amap->swizzle)  << 14)  |    // bit<10>(PA_value)
				(bit(3, amap->swizzle)  << 13)  |    // bit<8>(PA_value)
				(bit(2, amap->swizzle)  << 12)  |    // bit<13>(PA_value)
				(bit(1, amap->swizzle)  << 11)  |    // bit<12>(PA_value)
				(bit(0, amap->swizzle)  << 10)  |    // bit<11>(PA_value)
				(bit(14, PA_value) << 9)        |
				(bit(9, PA_value) << 8)         |
				(bit(7, PA_value) << 7) |
				(bit(6, PA_value) << 6) |
				(bit(5, PA_value) << 5) |
				(bit(4, PA_value) << 4) |
				(bit(3, PA_value) << 3) |
				(bit(2, PA_value) << 2) |
				(bit(1, PA_value) << 1) |
				(bit(0, PA_value) << 0) |
				0;
            break;
            case 1:
                temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(16, PA_value) << 16)       |
                (bit(15, PA_value) << 15)       |
                (bit(14, PA_value) << 14)       |
                (bit(5, amap->swizzle)  << 13)  |    // bit<13>(PA_value)
                (bit(4, amap->swizzle)  << 12)  |    // bit<12>(PA_value)
                (bit(3, amap->swizzle)  << 11)  |    // bit<11>(PA_value)
                (bit(2, amap->swizzle)  << 10)  |    // bit<10>(PA_value)
                (bit(1, amap->swizzle)  << 9)   |    // bit<8>(PA_value)
                (bit(0, amap->swizzle)  << 8)   |    // bit<9>(PA_value)
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;
                break;
            case 2:
                break;
            }
			amap->paks = temp;
			return;
		}

		void CommonCalcPAKSTrcParts11(const AmapConf *conf, AddressMapV1 *amap);
		void CommonCalcPAKSTrcParts16(const AmapConf *conf, AddressMapV1 *amap);

        void CommonCalcPAKSTrcParts9(const AmapConf *conf, AddressMapV1 *amap) {
            CommonCalcPAKSTrcParts11(conf, amap);
        }

		void CommonCalcPAKSTrcParts10(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t temp = 0;

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(5, amap->swizzle) << 15)   |    // bit<14>(PA_value)
				(bit(4, amap->swizzle) << 14)   |    // bit<13>(PA_value)
				(bit(3, amap->swizzle) << 13)   |    // bit<12>(PA_value)
				(bit(2, amap->swizzle) << 12)   |    // bit<11>(PA_value)
				(bit(1, amap->swizzle) << 11)   |    // bit<10>(PA_value)
				(bit(0, amap->swizzle) << 10)   |    // bit<8>(PA_value)
				(bit(15, PA_value) << 9)        |
				(bit(9, PA_value) << 8)         |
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
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(5, amap->swizzle)  << 15)  |    // bit<11>(PA_value)
				(bit(4, amap->swizzle)  << 14)  |    // bit<10>(PA_value)
				(bit(3, amap->swizzle)  << 13)  |    // bit<8>(PA_value)
				(bit(2, amap->swizzle)  << 12)  |    // bit<14>(PA_value)
				(bit(1, amap->swizzle)  << 11)  |    // bit<13>(PA_value)
				(bit(0, amap->swizzle)  << 10)  |    // bit<12>(PA_value)
				(bit(15, PA_value) << 9)        |
				(bit(9, PA_value) << 8)         |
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
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(5, amap->swizzle)  << 15)  |    // bit<11>(PA_value)
				(bit(4, amap->swizzle)  << 14)  |    // bit<10>(PA_value)
				(bit(3, amap->swizzle)  << 13)  |    // bit<8>(PA_value)
				(bit(2, amap->swizzle)  << 12)  |    // bit<14>(PA_value)
				(bit(1, amap->swizzle)  << 11)  |    // bit<13>(PA_value)
				(bit(0, amap->swizzle)  << 10)  |    // bit<12>(PA_value)
				(bit(15, PA_value) << 9)        |
				(bit(9, PA_value) << 8)         |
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

		//void CommonCalcPAKSTrcParts13(const AmapConf *conf, AddressMapV1 *amap) {
		//	CommonCalcPAKSTrcParts16(conf, amap);
		//}

        void CommonCalcPAKSTrcParts14(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;
            uint64_t temp = 0;

            temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(16, PA_value) << 16)       |
                (bit(5, amap->swizzle)  << 15)  |    // bit<14>(PA_value)
				(bit(4, amap->swizzle) << 14)   |    // bit<13>(PA_value)
				(bit(3, amap->swizzle) << 13)   |    // bit<11>(PA_value)
				(bit(2, amap->swizzle) << 12)   |    // bit<10>(PA_value)
				(bit(1, amap->swizzle) << 11)   |    // bit<8>(PA_value)
                (bit(0, amap->swizzle)  << 10)  |    // bit<12>(PA_value)
                (bit(15, PA_value) << 9)        |
                (bit(9, PA_value) << 8)         |
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;
            amap->paks = temp;
            return;
        }

		//void CommonCalcPAKSTrcParts15(const AmapConf *conf, AddressMapV1 *amap) {
		//	CommonCalcPAKSTrcParts16(conf, amap);
		//}



		void CommonCalcPAKSTrcParts16(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t temp = 0;

            switch(conf->amapExperiment) {
            case 1:
                temp =
                    (bits(PA_MSB, 17, PA_value) << 17) |
                    (bit(16, PA_value) << 16)       |
                    (bit(15, PA_value) << 15)       |
                    (bit(6, amap->swizzle)  << 14)  |    // bit<14>(PA_value)
                    (bit(5, amap->swizzle)  << 13)  |    // bit<13>(PA_value)
                    (bit(4, amap->swizzle)  << 12)  |    // bit<12>(PA_value)
                    (bit(3, amap->swizzle)  << 11)  |    // bit<11>(PA_value)
                    (bit(2, amap->swizzle)  << 10)  |    // bit<10>(PA_value)
                    (bit(1, amap->swizzle)  << 9)   |    // bit<8>(PA_value)
                    (bit(0, amap->swizzle)  << 8)   |    // bit<9>(PA_value)
                    (bit(7, PA_value) << 7)         |
                    (bit(6, PA_value) << 6)         |
                    (bit(5, PA_value) << 5)         |
                    (bit(4, PA_value) << 4)         |
                    (bit(3, PA_value) << 3)         |
                    (bit(2, PA_value) << 2)         |
                    (bit(1, PA_value) << 1)         |
                    (bit(0, PA_value) << 0)         |
                    0;
                    break;
            case 0:
            default:
                temp =
                    (bits(PA_MSB, 17, PA_value) << 17) |
                    (bit(16, PA_value) << 16)       |
                    (bit(5, amap->swizzle)  << 15)  |    // bit<10>(PA_value)
                    (bit(4, amap->swizzle)  << 14)  |    // bit<8>(PA_value)
                    (bit(3, amap->swizzle)  << 13)  |    // bit<14>(PA_value)
                    (bit(2, amap->swizzle)  << 12)  |    // bit<13>(PA_value)
                    (bit(1, amap->swizzle)  << 11)  |    // bit<11>(PA_value)
                    (bit(0, amap->swizzle)  << 10)  |    // bit<12>(PA_value)
                    (bit(15, PA_value) << 9)        |
                    (bit(9, PA_value) << 8)         |
                    (bit(7, PA_value) << 7)         |
                    (bit(6, PA_value) << 6)         |
                    (bit(5, PA_value) << 5)         |
                    (bit(4, PA_value) << 4)         |
                    (bit(3, PA_value) << 3)         |
                    (bit(2, PA_value) << 2)         |
                    (bit(1, PA_value) << 1)         |
                    (bit(0, PA_value) << 0)         |
                    0;
                break;
            }
                amap->paks = temp;
            return;
        }

        void CommonCalcPAKSTrcParts18(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;
            uint64_t temp = 0;

            temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
				(bit(6, amap->swizzle) << 16)   |    // bit<15>(PA_value)
				(bit(5, amap->swizzle) << 15)   |    // bit<14>(PA_value)
				(bit(4, amap->swizzle) << 14)   |    // bit<13>(PA_value)
				(bit(3, amap->swizzle) << 13)   |    // bit<11>(PA_value)
				(bit(2, amap->swizzle) << 12)   |    // bit<10>(PA_value)
				(bit(1, amap->swizzle) << 11)   |    // bit<8>(PA_value)
                (bit(0, amap->swizzle)  << 10)  |    // bit<12>(PA_value)
                (bit(16, PA_value) << 9)        |
                (bit(9, PA_value) << 8)         |
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;
            amap->paks = temp;
            return;
        }

		void CommonCalcPAKSTrcParts20(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t temp = 0;

            temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(6, amap->swizzle)  << 16)  |    // bit<11>(PA_value)
                (bit(5, amap->swizzle)  << 15)  |    // bit<10>(PA_value)
                (bit(4, amap->swizzle)  << 14)  |    // bit<8>(PA_value)
                (bit(3, amap->swizzle)  << 13)  |    // bit<15>(PA_value)
                (bit(2, amap->swizzle)  << 12)  |    // bit<13>(PA_value)
                (bit(1, amap->swizzle)  << 11)  |    // bit<14>(PA_value)
                (bit(0, amap->swizzle)  << 10)  |    // bit<12>(PA_value)
                (bit(16, PA_value) << 9)        |
                (bit(9, PA_value) << 8)         |
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;
            amap->paks = temp;
            return;
        }

		void CommonCalcPAKSTrcParts22(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t temp = 0;

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(6, amap->swizzle)  << 16)  |    // bit<11>(PA_value)
				(bit(5, amap->swizzle)  << 15)  |    // bit<10>(PA_value)
				(bit(4, amap->swizzle)  << 14)  |    // bit<8>(PA_value)
				(bit(3, amap->swizzle)  << 13)  |    // bit<13>(PA_value)
				(bit(2, amap->swizzle)  << 12)  |    // bit<15>(PA_value)
				(bit(1, amap->swizzle)  << 11)  |    // bit<14>(PA_value)
				(bit(0, amap->swizzle)  << 10)  |    // bit<12>(PA_value)
				(bit(16, PA_value) << 9)        |
				(bit(9, PA_value) << 8)         |
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
				0;
			amap->paks = temp;
			return;
		}

		void CommonCalcPAKSTrcParts24(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t temp = 0;

				temp =
					(bits(PA_MSB, 17, PA_value) << 17) |
					(bit(6, amap->swizzle)  << 16)  |    // bit<11>(PA_value)
					(bit(5, amap->swizzle)  << 15)  |    // bit<10>(PA_value)
					(bit(4, amap->swizzle)  << 14)  |    // bit<8>(PA_value)
					(bit(3, amap->swizzle)  << 13)  |    // bit<15>(PA_value)
					(bit(2, amap->swizzle)  << 12)  |    // bit<14>(PA_value)
					(bit(1, amap->swizzle)  << 11)  |    // bit<13>(PA_value)
					(bit(0, amap->swizzle)  << 10)  |    // bit<12>(PA_value)
					(bit(16, PA_value) << 9)        |
					(bit(9, PA_value) << 8)         |
					(bit(7, PA_value) << 7)         |
					(bit(6, PA_value) << 6)         |
					(bit(5, PA_value) << 5)         |
					(bit(4, PA_value) << 4)         |
					(bit(3, PA_value) << 3)         |
					(bit(2, PA_value) << 2)         |
					(bit(1, PA_value) << 1)         |
					(bit(0, PA_value) << 0)         |
					0;
					amap->paks = temp;
					return;
		}

        void CommonCalcPAKSTrcParts32(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;
            uint64_t temp = 0;

            if (conf->numXbarL2Slices == 6) {
                temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(7, amap->swizzle)  << 16)  |    // bit<15>(PA_value)
                (bit(6, amap->swizzle)  << 15)  |    // bit<14>(PA_value)
                (bit(5, amap->swizzle)  << 14)  |    // bit<13>(PA_value)
                (bit(4, amap->swizzle)  << 13)  |    // bit<11>(PA_value)
                (bit(3, amap->swizzle)  << 12)  |    // bit<10>(PA_value)
                (bit(2, amap->swizzle)  << 11)  |    // bit<8>(PA_value)
                (bit(1, amap->swizzle)  << 10)  |    // bit<12>(PA_value)
                (bit(0, amap->swizzle)  << 9)   |    // bit<16>(PA_value)
                (bit(9, PA_value) << 8)         |
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;
					amap->paks = temp;
                    return;
            } else

            switch(conf->amapExperiment) {
            case 0:
				temp =
					(bits(PA_MSB, 17, PA_value) << 17) |
					(bit(6, amap->swizzle)  << 16)  |    // bit<11>(PA_value)
					(bit(5, amap->swizzle)  << 15)  |    // bit<10>(PA_value)
					(bit(4, amap->swizzle)  << 14)  |    // bit<8>(PA_value)
					(bit(3, amap->swizzle)  << 13)  |    // bit<15>(PA_value)
					(bit(2, amap->swizzle)  << 12)  |    // bit<14>(PA_value)
					(bit(1, amap->swizzle)  << 11)  |    // bit<13>(PA_value)
					(bit(0, amap->swizzle)  << 10)  |    // bit<12>(PA_value)
					(bit(16, PA_value) << 9)        |
					(bit(9, PA_value) << 8)         |
					(bit(7, PA_value) << 7)         |
					(bit(6, PA_value) << 6)         |
					(bit(5, PA_value) << 5)         |
					(bit(4, PA_value) << 4)         |
					(bit(3, PA_value) << 3)         |
					(bit(2, PA_value) << 2)         |
					(bit(1, PA_value) << 1)         |
					(bit(0, PA_value) << 0)         |
					0;
                    amap->paks = temp;
                    return;
                    break;

            case 3:  // 16MB uGPU interleave
                // Here we swap PA[25] and PA[12] to get 16MB uGPU interleave.
                temp =
                    (bits(PA_MSB, 25, PA_value) << 25) |
                    (bit(0, amap->swizzle)  << 24)  |    // bit<12>(PA_value), some row bit
                    (bits(23, 17, PA_value) << 17)  |
                    (bit(6, amap->swizzle)  << 16)  |    // bit<11>(PA_value)
                    (bit(5, amap->swizzle)  << 15)  |    // bit<10>(PA_value)
                    (bit(4, amap->swizzle)  << 14)  |    // bit<8>(PA_value)
                    (bit(3, amap->swizzle)  << 13)  |    // bit<15>(PA_value)
                    (bit(2, amap->swizzle)  << 12)  |    // bit<14>(PA_value)
                    (bit(1, amap->swizzle)  << 11)  |    // bit<13>(PA_value)
                    (bit(24, PA_value)  << 10)      |    // uGPU
                    (bit(16, PA_value) << 9)        |
                    (bit(9, PA_value) << 8)         |
                    (bit(7, PA_value) << 7)         |
                    (bit(6, PA_value) << 6)         |
                    (bit(5, PA_value) << 5)         |
                    (bit(4, PA_value) << 4)         |
                    (bit(3, PA_value) << 3)         |
                    (bit(2, PA_value) << 2)         |
                    (bit(1, PA_value) << 1)         |
                    (bit(0, PA_value) << 0)         |
                    0;
                    amap->paks = temp;
                    return;
                    break;
            }
        }

        void computeuGpu(const AmapConf *conf, AddressMapV1 *amap)
        {
            switch(conf->amapExperiment) {
            case 0:
            case 2:
            case 3: // 16MB uGPU interleave
                amap->uGpu = (amap->partition & 2) >> 1;
                break;
            case 1:  // 1 uGPU option
                amap->uGpu = 0;
                break;
            }
            /*
                        int DRAM;
                        if (MemSysPhysicalAddress::m_2PartitionsPerFB)
                            DRAM = (f.partition() << 1) | bit(1, f.slice());
                        else
                            DRAM = f.partition();
                        */
        }
        
        void computeGnicPort(const AmapConf *conf, AddressMapV1 *amap) {
            switch (conf->numPartitions) {
            case 1:
                amap->gnicPort = 0; break;
            case 2:
                amap->gnicPort = bit(0, amap->partition); break; // SMC 1/8
                //case 4
                //amap->gnicPort = bit(1, amap->partition); break; // 1 site
            case 3:
            case 4:
                amap->gnicPort = bits(1,0, amap->partition); break; // SMC 1/8
                // case 6:  // 3 site SMC 1/2
            case 8:
                amap->gnicPort = bits(2,1, amap->partition); break; // SMC 1/4
                // case 12: // 3 site 
            case 16:
                amap->gnicPort = bits(3,2, amap->partition); break; // SMC full
            case 5:
            case 6:
            case 7: // unused
                amap->gnicPort = bits(2,0, amap->partition); break; // SMC 1/4
            case 9: // unused
            case 10:
            case 11:
            case 12:
            case 13: // unused
            case 14: // unused
            case 15: // unused
                amap->gnicPort = bits(3,1, amap->partition); break; // SMC 1/2
            case 20:
            case 22:
            case 24:
            case 32:
                amap->gnicPort = bits(4,2, amap->partition); break; // SMC full
            default:
                // cout << "GNIC port, partitions = " << conf->numPartitions << endl;
                amap->gnicPort = -1;
                break;
            }
                        /*
                        int DRAM;
                        if (MemSysPhysicalAddress::m_2PartitionsPerFB)
                            DRAM = (f.partition() << 1) | bit(1, f.slice());
                        else
                            DRAM = f.partition();
                        */

        }

        void computeGpc(const AmapConf *conf, AddressMapV1 *amap) {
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

		void CommonCalcPAKSParts6Slice2(const AmapConf *conf, AddressMapV1 *amap);

		void CommonCalcPAKSParts5Slice2(const AmapConf *conf, AddressMapV1 *amap) {
			CommonCalcPAKSParts6Slice2(conf, amap);
		}

		void CommonCalcPAKSParts6(const AmapConf *conf, AddressMapV1 *amap) {
			AmapConf tmpConf = *conf;
			computeSwizzle(&tmpConf, amap);
			CommonCalcPAKSTrcParts6(conf, amap);
			return;
		}

		void CommonCalcPAKSParts6Slice2(const AmapConf *conf, AddressMapV1 *amap) {
			AmapConf tmpConf = *conf;
			computeSwizzle(&tmpConf, amap);
			CommonCalcPAKSTrcParts6Slice2(conf, amap);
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

		//void CommonCalcPAKSParts13(const AmapConf *conf, AddressMapV1 *amap) {
		//	AmapConf tmpConf = *conf;
		//	computeSwizzle(&tmpConf, amap);
		//	CommonCalcPAKSTrcParts13(conf, amap);
		//	return;
		//}

        void CommonCalcPAKSParts14(const AmapConf *conf, AddressMapV1 *amap) {
            AmapConf tmpConf = *conf;
            computeSwizzle(&tmpConf, amap);
            CommonCalcPAKSTrcParts14(conf, amap);
            return;
        }

		//void CommonCalcPAKSParts15(const AmapConf *conf, AddressMapV1 *amap) {
		//	AmapConf tmpConf = *conf;
		//	computeSwizzle(&tmpConf, amap);
		//	CommonCalcPAKSTrcParts15(conf, amap);
		//	return;
		//}


        void CommonCalcPAKSParts16(const AmapConf *conf, AddressMapV1 *amap) {
            AmapConf tmpConf = *conf;
            computeSwizzle(&tmpConf, amap);
            CommonCalcPAKSTrcParts16(conf, amap);
            return;
        }

        void CommonCalcPAKSParts18(const AmapConf *conf, AddressMapV1 *amap) {
            AmapConf tmpConf = *conf;
            computeSwizzle(&tmpConf, amap);
            CommonCalcPAKSTrcParts18(conf, amap);
            return;
        }

		void CommonCalcPAKSParts20(const AmapConf *conf, AddressMapV1 *amap) {
			AmapConf tmpConf = *conf;
			computeSwizzle(&tmpConf, amap);
			CommonCalcPAKSTrcParts20(conf, amap);
			return;
		}

		void CommonCalcPAKSParts22(const AmapConf *conf, AddressMapV1 *amap) {
			AmapConf tmpConf = *conf;
			computeSwizzle(&tmpConf, amap);
			CommonCalcPAKSTrcParts22(conf, amap);
			return;
		}

		void CommonCalcPAKSParts24(const AmapConf *conf, AddressMapV1 *amap) {
			AmapConf tmpConf = *conf;
			computeSwizzle(&tmpConf, amap);
			CommonCalcPAKSTrcParts24(conf, amap);
			return;
		}

        void CommonCalcPAKSParts32(const AmapConf *conf, AddressMapV1 *amap) {
            AmapConf tmpConf = *conf;
            computeSwizzle(&tmpConf, amap);
            CommonCalcPAKSTrcParts32(conf, amap);
            return;
        }

		void paks_lower_pitchlinear(AddressMapV1 *amap) {
			amap->lower = (bits(PA_MSB, 10, amap->pa) << 10) |
				(bit(8, amap->pa) << 9) |
				(bit(9, amap->pa) << 8) |
				bits(7, 0, amap->pa);
		}

		void computePAKS(const AmapConf *conf, AddressMapV1 *amap) {
			// check slice FS configs here so we don't do invalid translation
			if (amap->swizid == 0 && conf->numSlicesFS && (!(conf->numPartitions == 24 && conf->numXbarL2Slices == 4 && (conf->numSlicesFS == 2 || conf->numSlicesFS == 4)))) {
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid config to enalbe slice FS: %d %d %d\n", conf->numPartitions, conf->numXbarL2Slices, conf->numSlicesFS);
				AMAP_ASSERT(0);
			}
			amap->paks = 0;
			// Only pitch will need to do a swizzle before PAKS
			// We will deal with it in the switch statment below
			amap->lower = amap->pa;
			//AMAP_INFO_TAG PRINTF(("numPartition=%d\n", conf->numPartitions ));

			if (amap->pteKind == PTE_KIND_BLOCKLINEAR_Z64) {
				paks_lower_pitchlinear(amap);
			}

			switch (amap->pteKind) {
			case PTE_KIND_PITCH:
			case PTE_KIND_BLOCKLINEAR_GENERIC:
			case PTE_KIND_BLOCKLINEAR_Z64:
			case PTE_KIND_PITCH_NO_SWIZZLE:
			case PTE_KIND_INVALID:
				switch (amap->pageSize) {
				case PAGESIZE_4K:
				case PAGESIZE_64K:
				case PAGESIZE_128K:
					if ((conf->numXbarL2Slices == 4) || (conf->numXbarL2Slices == 6)) {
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
                            CommonCalcPAKSParts11(conf, amap);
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
						//case 13:
						//	CommonCalcPAKSParts13(conf, amap);
						//	break;
                        case 14:
                            CommonCalcPAKSParts14(conf, amap);
                            break;
						//case 15:
						//	CommonCalcPAKSParts15(conf, amap);
						//	break;
						case 16:
							CommonCalcPAKSParts16(conf, amap);
							break;
                        //case 17:
                        case 18:
                        //case 19:
                           CommonCalcPAKSParts18(conf, amap);
                           break;
						case 20:
						//case 21:
							CommonCalcPAKSParts20(conf, amap);
							break;
						case 22:
						//case 23:
							CommonCalcPAKSParts22(conf, amap);
							break;
						case 24:
							CommonCalcPAKSParts32(conf, amap);
							break;
                        case 32:
                            CommonCalcPAKSParts32(conf, amap);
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
							CommonCalcPAKSParts2(conf, amap);
							break;
						case 4:
							CommonCalcPAKSParts2(conf, amap);
							break;
						case 5:
							CommonCalcPAKSParts5Slice2(conf, amap);
							break;
						case 6:
							CommonCalcPAKSParts6Slice2(conf, amap);
							break;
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
						//case 13:
						//	CommonCalcPAKSParts6(conf, amap);
						//	break;
                        case 14:
						//case 15:
                            CommonCalcPAKSParts7(conf, amap);
                            break;
						case 16:
						//case 17:
                        case 18:
						//case 19:
						case 20:
						//case 21:
						case 22:
						//case 23:
							CommonCalcPAKSParts8(conf, amap);
							break;
						case 24:
							CommonCalcPAKSParts16(conf, amap);
							break;
                        case 32:
                            CommonCalcPAKSParts16(conf, amap);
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

		void commonCalcSwizzlePart1(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			const uint32_t num_swizzle_bits = 50;
			upper_address = PA_value >> 8;
			/*
# 256B Partition stride
gen_galois --title "Blackwell_1LTC"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7  9  8 10 11 12 13 14 15 16"   \
--primary-swizzle-mask   "- - - - - - - -  1  1  1  -  -  -  -  - -"   \
--secondary-swizzle-mask "- - - - - - - -  -  -  -  -  -  -  -  - -"   \
--flip                   "- - - - - - - -  -  -  -  -  -  -  -  - -"   \
--flip                   "- - - - - - - -  -  -  -  -  -  -  -  - -"   \
--no-flip                "- - - - - - - -  -  -  -  -  -  -  -  - -"   \
--num-bits-address 50                                       \
--seed  0
		 */
			uint32_t galois[num_swizzle_bits] =
                {2, 1, 4, 3, 5, 7, 6, 5, 7, 3, 2, 4, 1, 6, 4, 7, 6, 3, 1, 5, 2, 4, 7, 2, 3, 5, 1, 6, 5, 1, 3, 4, 2, 7, 6, 2, 7, 4, 5, 3, 1, 6};

				//                {1, 0, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3};
			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart2(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
gen_galois --title "Hopper_2LTC"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 12 10 11  8 13 14 15 16"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  -  -  -  -"   \
--secondary-swizzle-mask "- - - - - - - - -  -  -  -  1  -  -  -  -"   \
--flip                   "- - - - - - - - -  -  -  - 10  -  -  -  -"   \
--flip                   "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
				{4, 0, 5, 2, 4, 7, 6, 4, 7, 6, 4, 7, 6, 4, 7, 6, 4, 7, 6, 4, 7, 6, 4, 7, 6, 4, 7, 6, 4, 7, 6, 4};

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart3(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
gen_galois --title "Hopper_3LTC"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 13 11 12  8 10 14 15 16"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  -  -  -"   \
--secondary-swizzle-mask "- - - - - - - - -  -  -  -  1  1  -  -  -"   \
--flip                   "- - - - - - - - -  -  -  - 11  -  -  -  -"   \
--flip                   "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
#--folding
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
				{4, 0, 8, 5, 2, 9, 13, 7, 11, 14, 6, 12, 5, 8, 6, 12, 11, 14, 10, 7, 15, 4, 13, 8, 15, 4, 10, 7, 11, 14, 6, 9};

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart4(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			const uint32_t num_swizzle_bits = 32;
			upper_address = PA_value >> 8;
			
			/*
gen_galois --title "Blackwell_4LTC"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7  9  8 10 11 12 13 14 15 16"   \
--primary-swizzle-mask   "- - - - - - - -  1  1  1  1  1  -  -  - -"   \
--secondary-swizzle-mask "- - - - - - - -  -  -  -  -  -  -  -  - -"   \
--flip                   "- - - - - - - -  - 11  - 10 14  -  -  - -"   \
--flip                   "- - - - - - - -  -  -  -  -  -  -  -  - -"   \
--no-flip                "- - - - - - - -  -  -  -  -  -  -  -  - -"   \
--num-bits-address 50                                       \
--seed  3
		  */

			uint32_t galois[50] =
{2, 1, 12, 10, 16, 14, 27, 28, 15, 30, 6, 5, 21, 18, 8, 17, 13, 7, 26, 25, 22, 19, 4, 31, 29, 9, 23, 25, 1, 19, 6, 4, 24, 22, 13, 16, 28, 8, 23, 21, 12, 3};
			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart5(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
# generate_hopper_5LTC_SMC
gen_galois --title "Hopper_5LTC_SMC" \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 14 12 13  8 10 11 15 16"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  1  -  -"   \
--secondary-swizzle-mask "- - - - - - - - -  -  -  -  1  1  1  -  -"   \
--flip                   "- - - - - - - - -  - 11  -  - 13  -  -  -"   \
--flip                   "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
#--folding
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
 {4, 0, 8, 17, 1, 10, 21, 9, 26, 23, 12, 24, 5, 14, 6, 31, 16, 20, 7, 25, 15, 29, 27, 30, 22, 18, 11, 19, 12, 22, 13, 24};

			// {4, 0, 8, 17, 5, 10, 16, 7, 11, 24, 22, 15, 31, 18, 23, 6, 29, 14, 9, 12, 27, 19, 28, 13, 24, 20, 11, 16, 21, 12, 26, 7};
			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart5Slice2(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
# SMC 1/8

# partition interleave = 1024
# LTC[2:0] = Rem[3:1] = GNIC port
# slice[0] = Rem[0]
# PA[9] = PC[1]
# column bits = 1KB * 4 PC = 4KB
# 128B/PC

gen_galois --title "Hopper_5LTC_SMC_2Slice" \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 13 12  8 10 11 14 15 16"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  -  -  -"   \
--flip                   "- - - - - - - - -  - 10  - 13  -  -  -  -"   \
--flip                   "- - - - - - - - -  - 11  -  -  -  -  -  -"   \
--flip                   "- - - - - - - - -  -  - -  -  -  -  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
--folding
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
				{2, 0, 5, 9, 1, 6, 13, 4, 8, 10, 7, 11, 3, 14, 12, 4, 7, 6, 8, 5, 9, 3, 14, 12, 11, 13, 2, 1, 10, 15, 12, 2};

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart6(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
# generate_hopper_6LTC_SMC
gen_galois --title "Hopper_6LTC_SMC" \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 14 12 13  8 10 11 15 16"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  1  -  -"   \
--secondary-swizzle-mask "- - - - - - - - -  -  -  -  1  1  1  -  -"   \
--flip                   "- - - - - - - - -  - 11  - 12 13  -  -  -"   \
--flip                   "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
#--folding
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
				{4, 0, 8, 17, 5, 10, 16, 7, 11, 24, 22, 15, 31, 18, 23, 6, 29, 14, 9, 12, 27, 19, 28, 13, 24, 20, 11, 16, 21, 12, 26, 7};

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart6Slice2(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
# SMC 1/8

# partition interleave = 1024
# LTC[2:0] = Rem[3:1] = GNIC port
# slice[0] = Rem[0]
# PA[9] = PC[1]
# column bits = 1KB * 4 PC = 4KB
# 128B/PC

gen_galois --title "Hopper_6LTC_SMC_2Slice" \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 13 12  8 10 11 14 15 16"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  -  -  -"   \
--flip                   "- - - - - - - - -  - 10  -  - 13  -  -  -"   \
--flip                   "- - - - - - - - -  - 14  -  -  -  -  -  -"   \
--flip                   "- - - - - - - - -  -  - -  -  -  -  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
--folding
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
				{2, 0, 5, 8, 1, 10, 15, 13, 4, 14, 6, 9, 11, 3, 12, 6, 7, 2, 13, 1, 10, 3, 14, 11, 4, 9, 12, 15, 8, 5, 1, 10};

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart7(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
# ortho for 2nd set disabled to allow solution
gen_galois --title "Hopper_7LTC_SMC" \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 14 11 12 13  8 10 15 16"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  1  -  -"   \
--secondary-swizzle-mask "- - - - - - - - -  -  -  -  -  1  1  -  -"   \
--flip                   "- - - - - - - - -  -  -  -  - 11  -  -  -"   \
--flip                   "- - - - - - - - -  -  - 13  - 14 13  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
--folding
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
 {8, 0, 16, 9, 2, 22, 12, 27, 11, 24, 17, 14, 18, 15, 23, 26, 20, 29, 21, 13, 30, 10, 28, 18, 15, 27, 12, 16, 10, 30, 21, 13};

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart8(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			const int32_t num_swizzle_bits = 50;
            uint32_t hash[num_swizzle_bits];
			/*
# generate_hopper_8LTC_SMC
gen_galois --title "Hopper_8LTC_SMC" \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 14 11 12 13  8 10 15 16"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  1  -  -"   \
--secondary-swizzle-mask "- - - - - - - - -  -  -  -  -  1  1  -  -"   \
--flip                   "- - - - - - - - -  -  -  -  - 11  -  -  -"   \
--flip                   "- - - - - - - - -  -  -  -  -  - 13  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
#--folding
			*/
			upper_address = PA_value >> 8;
            switch(conf->amapExperiment) {
            case 0:
            case 3:
                {
                    uint32_t galois[num_swizzle_bits] =
                // {8, 0, 16, 9, 2, 20, 10, 18, 11, 26, 13, 19, 14, 24, 23, 27, 10, 25, 18, 14, 16, 29, 9, 28, 19, 12, 20, 26, 23, 11, 22, 8};
                    {8, 0, 16, 9, 2, 20, 17, 15, 31, 22, 26, 23, 28, 18, 12, 17, 27, 14, 18, 8, 22, 29, 20, 12, 21, 11, 28, 13, 25, 9, 31, 12};
                for (int i=0; i<num_swizzle_bits; ++i) hash[i] = galois[i];
                }
                break;
            case 1:
                {
                    uint32_t galois[num_swizzle_bits] =
                        {2, 9, 4, 8, 16, 32, 31, 38, 3, 34, 49, 52, 57, 28, 33, 23, 5, 12, 60, 47, 62, 21, 55, 46, 6, 37, 14, 61, 58, 27, 29, 36};
                for (int i=0; i<num_swizzle_bits; ++i) hash[i] = galois[i];
                }
                break;
            case 2:
                {
                uint32_t galois[num_swizzle_bits] =
                // {8, 0, 16, 9, 2, 20, 10, 18, 11, 26, 13, 19, 14, 24, 23, 27, 10, 25, 18, 14, 16, 29, 9, 28, 19, 12, 20, 26, 23, 11, 22, 8};
                    {8, 0, 16, 9, 2, 20, 17, 15, 31, 22, 26, 23, 28, 18, 12, 17, 27, 14, 18, 8, 22, 29, 20, 12, 21, 11, 28, 13, 25, 9, 31, 12};
                for (int i=0; i<num_swizzle_bits; ++i) hash[i] = galois[i];
                }
                break;
            }
            
			CalcPAKSSwizzle(upper_address, hash, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart11(AmapConf *conf, AddressMapV1 *amap);
		
        void commonCalcSwizzlePart9(AmapConf *conf, AddressMapV1 *amap) {
            commonCalcSwizzlePart11(conf, amap);
        }

		void commonCalcSwizzlePart10(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
#generate_hopper_10LTC_SMC
gen_galois --title "Hopper_10LTC_SMC"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 15  8 10 11 12 13 14 16"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  1  1  -"   \
--secondary-swizzle-mask "- - - - - - - - -  -  -  -  -  1  1  1  -"   \
--flip                   "- - - - - - - - -  -  - 13  8  8 11 10  -"   \
--flip                   "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 0 \
#--folding
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
			    { 13, 0, 34, 20, 8, 18, 32, 53, 22, 33, 58, 39, 26, 9, 49, 60, 29, 57, 54, 17, 35, 24, 43, 23, 28, 61, 52, 14, 41, 12, 27, 11 };

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart11(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
gen_galois --title "Hopper_11LTC_SMC"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 15 12 13 14  8 10 11 16"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  1  1  -"   \
--secondary-swizzle-mask "- - - - - - - - -  -  -  -  -  1  1  1  -"   \
--flip                   "- - - - - - - - -  - 13  -  - 12 13 14  -"   \
--flip                   "- - - - - - - - -  - 14  -  -  -  -  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
--folding
			 */
			
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
				{8, 0, 16, 32, 9, 19, 37, 40, 14, 18, 49, 34, 46, 11, 38, 47, 52, 31, 62, 15, 23, 45, 36, 54, 13, 57, 12, 22, 61, 50, 10, 58};

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart12(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
# generate_hopper_12LTC_SMC
gen_galois --title "Hopper_12LTC_SMC"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 15 12 13 14  8 10 11 16"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  1  1  -"   \
--secondary-swizzle-mask "- - - - - - - - -  -  -  -  -  1  1  1  -"   \
--flip                   "- - - - - - - - -  - 13 10  - 12 14 13  -"   \
--flip                   "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
--folding
			 */
			
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
				{8, 0, 18, 32, 9, 35, 20, 54, 15, 31, 42, 14, 49, 34, 28, 46, 11, 47, 24, 13, 26, 33, 16, 12, 52, 58, 37, 25, 36, 29, 51, 39};

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		//void commonCalcSwizzlePart13(AmapConf *conf, AddressMapV1 *amap) {
		//  uint64_t PA_value = amap->lower;
		//  uint64_t upper_address;
		//  uint32_t num_swizzle_bits = 32;
		//}

		void commonCalcSwizzlePart16(AmapConf *conf, AddressMapV1 *amap);

        void commonCalcSwizzlePart14(AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;
            uint64_t upper_address;
            uint32_t num_swizzle_bits = 32;
            /*
gen_galois --title "Hopper_14LTC" \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 15 12  8 10 11 13 14 16"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  1  1  -"   \
--secondary-swizzle-mask "- - - - - - - - -  -  1  -  -  -  1  1  -"   \
--flip                   "- - - - - - - - -  -  - 11 13  -  8 10  -"   \
--flip                   "- - - - - - - - -  - 13  -  -  - 11  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
#--folding
 */
            upper_address = PA_value >> 8;
            uint32_t galois[32] =
			    { 18, 0, 36, 26, 1, 21, 32, 54, 31, 57, 40, 28, 46, 15, 45, 24, 5, 16, 9, 47, 49, 34, 61, 50, 38, 29, 3, 25, 35, 23, 56, 39 };

            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
        }

		void commonCalcSwizzlePart15(AmapConf *conf, AddressMapV1 *amap) {
			commonCalcSwizzlePart16(conf, amap);
		}


		void commonCalcSwizzlePart16(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
# generate_hopper_16LTC
gen_galois --title "Hopper_16LTC" \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 15 12 11 13 14  8 10 16"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  1  1  -"   \
--secondary-swizzle-mask "- - - - - - - - -  -  1  -  -  -  1  1  -"   \
--flip                   "- - - - - - - - -  - 13  -  -  - 11 13  -"   \
--flip                   "- - - - - - - - -  -  -  -  -  -  - 15  -"   \
--no-flip                "- - - - - - - - -  -  -  - 15  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
#--folding
 */
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
{16, 0, 32, 18, 1, 37, 8, 35, 31, 57, 22, 11, 52, 24, 48, 33, 5, 54, 13, 29, 47, 49, 28, 25, 61, 50, 38, 9, 46, 43, 27, 20};

				//                {1, 0, 8, 16, 5, 18, 1, 44, 27, 38, 14, 63, 3, 4, 6, 28, 22, 33, 17, 47, 60, 21, 55, 46, 42, 32, 39, 37, 61, 49, 62, 19};
			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

        void commonCalcSwizzlePart18(AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;
            uint64_t upper_address;
            uint32_t num_swizzle_bits = 32;
            /*
gen_galois --title "Hopper_18LTC"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 16 12  8 10 11 13 14 15"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  1  1  1"   \
--secondary-swizzle-mask "- - - - - - - - -  -  1  -  -  -  1  1  1"   \
--flip                   "- - - - - - - - -  - 13  - 13  8  8 10  -"   \
--flip                   "- - - - - - - - -  -  -  -  -  - 11  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
#--folding
        */
            upper_address = PA_value >> 8;
            uint32_t galois[32] =
			    { 26, 0, 36, 24, 1, 21, 32, 64, 62, 80, 56, 90, 75, 96, 51, 31, 18, 95, 28, 103, 19, 33, 93, 42, 48, 65, 108, 50, 74, 117, 116, 9 };

            CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
        }
		void commonCalcSwizzlePart20(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
# generate_hopper_20LTC
gen_galois --title "Hopper_20LTC"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 16 12 13 14 15  8 10 11"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  1  1  1"   \
--secondary-swizzle-mask "- - - - - - - - -  -  1  -  -  -  1  1  1"   \
--flip                   "- - - - - - - - -  -  - 11  -  - 12 13 14"   \
--flip                   "- - - - - - - - -  - 13  -  - 13  -  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
#--folding
		*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
                {16, 0, 32, 66, 17, 43, 68, 8, 1, 115, 36, 93, 88, 26, 44, 103, 69, 33, 107, 76, 24, 65, 94, 59, 109, 121, 120, 98, 85, 126, 67, 15};

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart22(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
# No bank hit
# generate_hopper_22LTC
gen_galois --title "Hopper_22LTC_noBH"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 16 12 14 15 13  8 10 11"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  1  1  1"   \
--secondary-swizzle-mask "- - - - - - - - -  -  -  -  -  -  1  1  1"   \
--flip                   "- - - - - - - - -  - 13  - 10  - 12 13 14"   \
--flip                   "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17       \
#--folding
        */
            upper_address = PA_value >> 8;
            uint32_t galois[32] =
                {16, 0, 36, 64, 17, 41, 66, 4, 29, 115, 105, 61, 46, 98, 23, 51, 93, 116, 31, 57, 117, 59, 73, 55, 108, 86, 39, 106, 38, 53, 122, 33};


			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart24(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;

			upper_address = PA_value >> 8;

			const int size = 32;

					/*
# No bank hit, no BG

gen_galois --title "Hopper_24LTC_noBH"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 16 12 13 14 15  8 10 11"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  1  1  1"   \
--secondary-swizzle-mask "- - - - - - - - -  -  -  -  -  -  1  1  1"   \
--flip                   "- - - - - - - - -  - 15 11  - 10 12 13 14"   \
--flip                   "- - - - - - - - -  - 13  -  - 13  - 17  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17      \
#--folding
					*/

					uint32_t galois[size] =
						{16, 0, 40, 66, 17, 43, 68, 9, 62, 101, 124, 47, 26, 107, 55, 42, 57, 76, 59, 45, 105, 35, 54, 39, 108, 86, 41, 91, 79, 90, 75, 116};

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

        void commonCalcSwizzlePart32(AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->lower;
            uint64_t upper_address;
            uint32_t num_swizzle_bits = 32;
            // 24 DRAMs pa[16] in slice[1]
            upper_address = PA_value >> 8;

            const int size = 50;
            // copy so we can use init strings in switch statement
            uint32_t hash[size];

            if (conf->numXbarL2Slices == 6) {
                    /*
# 512B Partition stride
gen_galois --title "Blackwell_32LTC"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7  9 16 12  8 10 11 13 14 15"   \
--primary-swizzle-mask   "- - - - - - - -  -  1  1  1  1  1  1  1  1"   \
--secondary-swizzle-mask "- - - - - - - -  -  -  -  1  1  1  -  -  -"   \
--flip                   "- - - - - - - -  -  -  - 12 13  -  -  -  -"   \
--flip                   "- - - - - - - -  - 10  -  -  -  -  - 12 11"   \
--flip                   "- - - - - - - -  -  -  -  -  -  -  - 13  -"   \
--no-flip                "- - - - - - - -  -  - 16  -  -  -  -  -  -"   \
--num-bits-address 50                                       \
--seed  0
                    */

					uint32_t galois[size] =
                    {4, 0, 9, 144, 70, 104, 215, 229, 201, 86, 243, 234, 28, 76, 50, 170, 228, 61, 11, 112, 189, 164, 85, 90, 176, 244, 236, 102, 175, 233, 111, 71, 63, 187, 45, 247, 133, 42, 100, 136, 191, 213};

                    for (int i=0; i<size; ++i) hash[i] = galois[i];
            }
            else 
            switch(conf->amapExperiment) {
            case 0:
            case 3: // 16MB uGPU interleave
                {                
					/*
# No bank hit, no BG

gen_galois --title "Hopper_24LTC_noBH"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7 9 16 12 13 14 15  8 10 11"   \
--primary-swizzle-mask   "- - - - - - - - -  -  1  1  1  1  1  1  1"   \
--secondary-swizzle-mask "- - - - - - - - -  -  -  -  -  -  1  1  1"   \
--flip                   "- - - - - - - - -  - 15 11  - 10 12 13 14"   \
--flip                   "- - - - - - - - -  - 13  -  - 13  - 17  -"   \
--no-flip                "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17      \
#--folding
					*/


                    uint32_t galois[size] =
						{16, 0, 40, 66, 17, 43, 68, 9, 62, 101, 124, 47, 26, 107, 55, 42, 57, 76, 59, 45, 105, 35, 54, 39, 108, 86, 41, 91, 79, 90, 75, 116};
                    for (int i=0; i<size; ++i) hash[i] = galois[i];
                    break;
                }                        
            }
            CalcPAKSSwizzle(upper_address, hash, num_swizzle_bits, amap);
        }

		void computeSwizzle(AmapConf *conf, AddressMapV1 *amap) {
			amap->paks = 0;
			// Only pitch will need to do a swizzle before PAKS
			// We will deal with it in the switch statment below
			amap->lower = amap->pa;
			if (amap->pteKind == PTE_KIND_BLOCKLINEAR_Z64) {
				paks_lower_pitchlinear(amap);
			}
			switch (amap->pageSize) {
			case PAGESIZE_4K:
			case PAGESIZE_64K:
			case PAGESIZE_128K:
				if ((conf->numXbarL2Slices == 4) || (conf->numXbarL2Slices == 6)) {
					switch (conf->numPartitions) {
					case 1: {
						commonCalcSwizzlePart1(conf, amap);
						break; }
					case 2: {
						commonCalcSwizzlePart2(conf, amap);
						break; }
					case 3: {
						commonCalcSwizzlePart3(conf, amap);
						break; }
					case 4: {
						commonCalcSwizzlePart4(conf, amap);
						break; }
					case 5: {
						commonCalcSwizzlePart5(conf, amap);
						break; }
					case 6: {
						commonCalcSwizzlePart6(conf, amap);
						break; }
					case 7: {
						commonCalcSwizzlePart7(conf, amap);
						break; }
					case 8: {
						commonCalcSwizzlePart8(conf, amap);
						break; }
                    case 9: {
                        commonCalcSwizzlePart11(conf, amap);
                        break; }
					case 10: {
						commonCalcSwizzlePart10(conf, amap);
						break; }
					case 11: {
						commonCalcSwizzlePart11(conf, amap);
						break; }
					case 12: {
						commonCalcSwizzlePart12(conf, amap);
						break; }
                    case 14: {
                        commonCalcSwizzlePart14(conf, amap);
                        break; }
					//case 13:
					//case 15: {
					//	commonCalcSwizzlePart15(conf, amap);
					//	break; }
					case 16:
                    //case 17:
						commonCalcSwizzlePart16(conf, amap);
						break;
                    case 18:
                    //case 19:
                        commonCalcSwizzlePart18(conf, amap);
                        break;
					case 20:
					//case 21:
						{
						commonCalcSwizzlePart20(conf, amap);
						break; }
					case 22:
					/*case 23:*/{
						commonCalcSwizzlePart22(conf, amap);
						break; }
					case 24: {
						commonCalcSwizzlePart32(conf, amap);
						break; }
                    case 32: {
                        commonCalcSwizzlePart32(conf, amap);
                        break; }
					default:
						PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
						AMAP_ASSERT(0);
					}
				}
				else if (conf->numXbarL2Slices == 2) {
					switch (conf->numPartitions) {
					case 1:
					case 2: {
						commonCalcSwizzlePart1(conf, amap);
						break; }
					case 3: {
						commonCalcSwizzlePart2(conf, amap);
						//                        commonCalcSwizzlePart6(conf, amap);
						break; }
					case 4: {
						commonCalcSwizzlePart2(conf, amap);
						break; }
					case 5: {
						commonCalcSwizzlePart5Slice2(conf, amap);
						break;}
					case 6:
						commonCalcSwizzlePart6Slice2(conf, amap);
						break;
					case 7: {
						commonCalcSwizzlePart3(conf, amap);
						break; }
					case 8:
                    case 9: {
						commonCalcSwizzlePart4(conf, amap);
						break; }
					case 12: {
						commonCalcSwizzlePart12(conf, amap);
						break; }
					//case 13: {
					//	commonCalcSwizzlePart6(conf, amap);
					//	break; }
					case 10:
					case 11:
						commonCalcSwizzlePart5(conf, amap);
						break;
                    case 14:
                    //case 15: 
					    {
                        commonCalcSwizzlePart7(conf, amap);
                        break; }
					case 16:
					//case 17:
					case 18:
					//case 19:
					case 20:
					//case 21:
					case 22:
					/*case 23:*/ {
						commonCalcSwizzlePart8(conf, amap);
						break; }
					case 24: {
						commonCalcSwizzlePart16(conf, amap);
						break; }
                    case 32: {
                        commonCalcSwizzlePart16(conf, amap);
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

		void computeQRO(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t tmp = 0;
			//PRINTF(AMAP_INFO_TAG "conf partitionInterleave=0x%x, paks=0x%x, numPartition=%d\n", conf->partitionInterleave, amap->paks, conf->numPartitions) ;
			amap->offset = (uint32_t)(amap->paks % conf->partitionInterleave);
            tmp = amap->paks / conf->partitionInterleave;

            // 6 slices divides by number of PCs.  Everybody else by number of slices.
            if (conf->numXbarL2Slices == 6) {
                uint32_t tmpPC;
                tmpPC = conf->numXbarL2Slices;
                // Assumes 4 PC config, numPartitions = numLTCs, 2 DRAMs from slice[0]
                // Floorsweep 2 slices at a time to balance uGPU.
                // Floorsweep both pseudo channels per slice FS.
                // 256, 252, 248 PCs
                uint32_t numPCsA = conf->numPartitions * conf->numSubps * conf->numDRAMPseudoChannels - conf->numSlicesFS * 2; // sweep 2 PC per slice
                amap->quotient = tmp / numPCsA;
                amap->remainder = (uint32_t)(tmp % numPCsA);
            }
            else {
                // 4 slices
            // We will expand 4 slice to 6 slice mapping 
            uint32_t tmpSlice = conf->numXbarL2Slices == 6 ? 4 : conf->numXbarL2Slices;
			uint32_t numSlicesA = conf->numPartitions * tmpSlice - conf->numSlicesFS;

			// This maps 4 pages to a comptagline to allow 2MB pages not to cross CTLs

			// by partition, we mean LTC ID
			// call a table to map logical to arbitrary physical LTC mapping
			// divide by (96-FS) here
			amap->quotient = tmp / numSlicesA;
			amap->remainder = (uint32_t)(tmp % numSlicesA);
			//PRINTF(AMAP_INFO_TAG "q=%x, r=%x, o=%x\n", amap->quotient, amap->remainder, amap->offset);
            }
        }

		void computePart(const AmapConf *conf, AddressMapV1 *amap) {
			if ((conf->numXbarL2Slices == 4) || (conf->numXbarL2Slices == 6)) {
				switch (conf->numPartitions) {
					// if (conf->is2PAsPerFB && conf->numXbarL2Slices == 4)
				case 1:
					amap->partition = 0;
					break;
				case 2:
					amap->partition =
						(amap->remainder & 4) >> 2;
					break;
				case 3:
				case 4:
					amap->partition =
						bits(2,1, amap->remainder);
					break;
				case 6:
					if (conf->numSlicesFS == 2) {
						// SMC mapping for 92 slice
						amap->partition =
							(bits(4, 3, amap->remainder) << 1) |
							bit(0, amap->remainder);
					}
					else {
						amap->partition =
							bits(4, 2, amap->remainder);
					}
					break;
				case 5:
				case 7:
					amap->partition =
						bits(4, 2, amap->remainder);
					break;
				case 8:
                    switch(conf->amapExperiment) {
                    case 1:
                        amap->partition =
                            bits(3, 1, amap->remainder);
                        break;
                    case 0:
                    default:
                        amap->partition =
                            (bits(4, 3, amap->remainder) << 1) |
                            bit(0, amap->remainder);
                        break;
                    }

                    break;
                case 9:
				case 11:
					amap->partition =
						(bits(5, 3, amap->remainder) << 1) |
						bit(2, amap->remainder);
					break;
				case 10:
				//case 14:
				//case 15:
					amap->partition =
						(bits(5, 3, amap->remainder) << 1) |
						bit(0, amap->remainder);
					break;
				case 12:
					amap->partition =
						(bits(5, 3, amap->remainder) << 1) |
						bit(0, amap->remainder);
					if (conf->numSlicesFS == 2) {
						// 2 FS slice can not be in the same FBP for 1/2 SMC config on 24 LTC
						if (amap->partition == 10 || amap->partition == 9) {
							// swap them
							amap->partition ^= 3;
						}
					}
					break;
					
				case 14:
                    amap->partition =
						(bits(5, 4, amap->remainder) << 2) |
						(bit(0, amap->remainder) << 1) |
						bit(3, amap->remainder);
                    // fix hole in memory
                    if (amap->partition == 14) {
                        amap->partition = 13;
                    }
                    break;
				case 22:
					amap->partition =
						(bits(6, 4, amap->remainder) << 2) |
						(bit(0, amap->remainder) << 1) |
						bit(3, amap->remainder);
					// fix hole in memory
					if (amap->partition == 22)
						amap->partition = 21;
                    break;
                case 18:
                    amap->partition =
                        (bits(6, 4, amap->remainder) << 2) |
                        (bit(0, amap->remainder) << 1) |
                        bit(1, amap->remainder);
                    // fix hole in memory
                    if (amap->partition == 18) {
                        amap->partition = 16;
                        // fix slice
                        amap->remainder = amap->remainder +8;
                    }
                    if (amap->partition == 19) {
                        amap->partition = 17;                    
                        // fix slice
                        amap->remainder = amap->remainder +8;
                    }
					break;
				case 16:
                    if (conf->numXbarL2Slices == 6) { // gb100
                        amap->partition =
                            (bits(3, 1, amap->remainder) << 1) |
                            bit(4, amap->remainder);
                    }
                    else {
					amap->partition =
						(bits(6, 4, amap->remainder) << 2) |
						(bit(0, amap->remainder) << 1) |
						bit(1, amap->remainder);
                    }
                    break;
                case 20:
					amap->partition =
						(bits(6, 4, amap->remainder) << 2) |
						(bit(0, amap->remainder) << 1) |
						bit(1, amap->remainder);

					// we can not have 2 defects in the same FBP so for 92 slice case, LTC 17, 19, 21, 23 will have 3 slices.
					if (conf->numSlicesFS == 4) {
						switch (amap->partition) {
						case 20:
							amap->partition = 17;
							break;
						case 22:
							amap->partition = 19;
							break;
						case 17:
							amap->partition = 20;
							break;
						case 19:
							amap->partition = 22;
							break;
						default:
							// do nothing
							break;
						}
					}
					break;               
				case 24:
                case 32:
                    if (conf->numXbarL2Slices == 6) { // gb100
                        amap->partition =
                            (bits(4, 1, amap->remainder) << 1) |
                            bit(5, amap->remainder);
                    }
                    else {
                        amap->partition =
                            (bits(6, 4, amap->remainder) << 2) |
                            (bit(0, amap->remainder) << 1) |
                            bit(1, amap->remainder);
                    }
                    break;
                default:
					PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
					AMAP_ASSERT(0);
				}
			}
			else if (conf->numXbarL2Slices == 2) {
				// slice[0] = amap->remainder[0]
				switch (conf->numPartitions) {
				case 1:
					amap->partition = 0;
					break;
				case 2:
					amap->partition =
						bit(1, amap->remainder);
					break;
				case 3:
				case 4:
					amap->partition =
						bits(2,1, amap->remainder);
					break;
				case 6:
					if (conf->numSlicesFS == 2) {
						// SMC mapping for 92 slice
						amap->partition =
							(bits(3, 2, amap->remainder) << 1) |
							bit(0, amap->remainder);
					}
					else {
						amap->partition =
							bits(3, 1, amap->remainder);
					}
					break;
				case 5:
				case 7:
				case 8:
					amap->partition =
						(bits(3, 2, amap->remainder) << 1) |
						bit(1, amap->remainder);
					break;
                case 9:
				case 11:
					amap->partition =
						(bits(4, 2, amap->remainder) << 1) |
						bit(1, amap->remainder);
					break;
				case 10:
				case 12:
                case 14:
				//case 15:
					amap->partition =
						(bits(4, 2, amap->remainder) << 1) |
						bit(1, amap->remainder);
					break;
				case 22:
					amap->partition =
						(bits(5, 3, amap->remainder) << 2) |
						(bit(2, amap->remainder) << 1) |
						bit(1, amap->remainder);
					break;
				case 16:
				case 20:
				case 24:
                case 32:
					amap->partition =
						(bits(5, 2, amap->remainder) << 1) |
						bit(1, amap->remainder);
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
			
		}

		void commoncalcSlice2Local(const AmapConf *conf, AddressMapV1 *amap) {
			if (conf->numPartitions == 6 && conf->numSlicesFS == 2) {
				// SMC mapping for 92 slice
				amap->slice = (uint32_t)bit(1, amap->remainder);
			}
			else {
				amap->slice = (uint32_t)bit(0, amap->remainder);
			}
			amap->padr = bits(9, 7, amap->offset);
			amap->padr = amap->padr | (amap->quotient << 3);
			// embed remote swizid
#ifdef NV_LITTER_AMPSMC_MMU_SUPPORTS_REMOTE_SWIZID
			AMAP_ASSERT((!(amap->padr >> REMOTE_SWIZID_BIT_IN_PADR_OFFSET)) && "Calculated xbar raw address too large to overflow into remote swizid position");
#endif
			if (amap->aperture != APERTURE_LOCAL) {
#if (REMOTE_SWIZID_BIT_IN_PADR > 1)
				uint64_t frac = (amap->swizid >= 7) ? 3 : //eighth
								(amap->swizid >= 3) ? 2 : //quarter
								(amap->swizid >= 1) ? 1 : 0; //half or full
				amap->padr |= frac << REMOTE_SWIZID_BIT_IN_PADR_OFFSET;
#else
				amap->padr |= ((amap->swizid == 0 ? 0 : 0x1ll) << REMOTE_SWIZID_BIT_IN_PADR_OFFSET);
#endif
			}
			amap->l2addrin = (amap->padr << 7) | bits(6, 0, amap->offset);
		}

		void commoncalcSlice4Local(const AmapConf *conf, AddressMapV1 *amap) {
			switch (conf->numPartitions) {
			case 1:
			case 2:
			case 3:
			case 4:
			case 5:
			case 7:
			case 9:
			case 11:
				// 1KB partition interleave
				amap->padr = bits(9, 7, amap->offset);
				amap->padr = amap->padr | (amap->quotient << 3);
				amap->slice = (uint32_t)bits(1, 0, amap->remainder);
				break;
			case 6:
				if (conf->numSlicesFS == 2) {
					// SMC mapping for 92 slice
					// 1KB partition interleave
					amap->padr = bits(9, 7, amap->offset);
					amap->padr = amap->padr | (amap->quotient << 3);
					amap->slice = (uint32_t)bits(2, 1, amap->remainder);
				}
				else {
					// 1KB partition interleave
					amap->padr = bits(9, 7, amap->offset);
					amap->padr = amap->padr | (amap->quotient << 3);
					amap->slice = (uint32_t)bits(1, 0, amap->remainder);
				}
				break;
			case 8:
			case 10:
			case 12:
			case 14:
			case 22:
			case 23:
				// 1KB partition interleave
				amap->padr = bits(9, 7, amap->offset);
				amap->padr = amap->padr | (amap->quotient << 3);
				amap->slice = (uint32_t)bits(2,1, amap->remainder);
				break;
			//case 13:
			//case 15:
			case 16:
			//case 17:
			case 18:
			//case 19:
			case 20:
			//case 21:
			case 24:
            case 32:
				// 1KB partition interleave
				// 96 slices
				amap->padr = bits(9, 7, amap->offset);
				amap->padr = amap->padr | (amap->quotient << 3);
				amap->slice = (uint32_t)bits(3,2, amap->remainder);
				break;

				break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid Partition config: %d\n", conf->numPartitions);
				AMAP_ASSERT(0);
			}
			// embed remote swizid
			//pjaiswal: Disabling assert for now. Known issue. PADR_BITWIDTH will be 32 eventually. Need assertion when MEMORY partitioning
			//is turned on
#ifdef NV_LITTER_AMPSMC_MMU_SUPPORTS_REMOTE_SWIZID
			AMAP_ASSERT((!(amap->padr >> REMOTE_SWIZID_BIT_IN_PADR_OFFSET)) && "Calculated xbar raw address too large to overflow into remote swizid position");
#endif
			if (amap->aperture != APERTURE_LOCAL) {
#if (REMOTE_SWIZID_BIT_IN_PADR > 1)
				uint64_t frac = (amap->swizid >= 7) ? 3 : //eighth
								(amap->swizid >= 3) ? 2 : //quarter
								(amap->swizid >= 1) ? 1 : 0; //half or full
				amap->padr |= frac << REMOTE_SWIZID_BIT_IN_PADR_OFFSET;
#else
				amap->padr |= ((amap->swizid == 0 ? 0 : 0x1ll) << REMOTE_SWIZID_BIT_IN_PADR_OFFSET);
#endif
			}

			// Need to make a decision here how L2 is to handle this packed bit in perfsim.

			// strip out the extra bank[0] bit so it doesn't affect L2 set mapping
			amap->l2addrin =
				((amap->padr) << 7) |
				(bits(6, 0, amap->offset));
		}

        void convert4sliceTo6slice(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t partSlice = ((amap->padr >> 2) << 1) | bit(0, amap->slice);
            amap->slice = (partSlice % 3) + (bit(1, amap->slice) * 3);
            amap->padr = ((partSlice / 3) << 2) | (amap->padr & 0x3);
        }


        void reverse6slice(const AmapConf *conf, AddressMapV1 *amap, uint32_t &PC) {
            // convert {slice[2:0], padr} to {subp, PC[1:0], padr}
            // slice and padr[3:2] are computed from a table in MMU, so we reverse map them from a table.
            
            // Slices are mapped 0, 1, 3, 2.  This allows FS channel and slice.
            uint32_t padr32 = bits(3, 2, amap->padr);
            uint32_t Qmod3;
            uint32_t R;
            uint32_t slice=0;

            // reverse map {slice, padr[3:2]} using table
            switch (amap->slice) {
            case 0:
            case 3:
                switch (padr32) {
                case 0:
                case 1:
                case 2:
                    PC = 0;
                    Qmod3 = padr32;
                    break;
                case 3:
                    PC = 1;
                    Qmod3 = 0;
                    break;
                }
                break;
            case 1:
            case 4:
                switch (padr32) {
                case 0:
                case 1:
                    PC = 3;
                    Qmod3 = padr32;
                    break;
                case 2:
                    PC = 1;
                    Qmod3 = 1;
                    break;
                case 3:
                    PC = 1;
                    Qmod3 = 2;
                    break;
                }
                break;
            case 2:
            case 5:
                switch (padr32) {
                case 0:
                case 1:
                case 2:
                    PC = 2;
                    Qmod3 = padr32;
                    break;
                case 3:
                    PC = 3;
                    Qmod3 = 2;
                    break;
                }
                break;
            }

            amap->quotient = (amap->padr >> 4) *3 + Qmod3;
            // amap->padr = (Q << 4) | (PC << 2) | bits(1, 0, amap->padr);

            slice = amap->slice==5 || amap->slice==4 || amap->slice==3;
            switch (conf->numPartitions) {
            case 1:
                // PC[0] = R[0] = pseudo channel
                // slice_upper = R[1]
                // PC[1] = R[2] = channel
                R = ((PC >> 1)<< 2) |
                    (slice << 1) |
                    PC&1;
                break;
            case 2:
                // PC[0] = R[0] = pseudo channel
                // PC[1] = R[3] = channel
                // slice_upper = R[2]
                R = ((PC >> 1)<< 3) |
                    (slice << 2) |
                    (amap->partition << 1) |
                    PC&1;
                break;
            case 3:
            case 4:
                // PC[0] = R[0] = pseudo channel
                // PC[1] = R[4] = channel
                // slice_upper = R[3]
                R = ((PC >> 1)<< 4) |
                    (slice << 3) |
                    ((amap->partition & 1) << 2) |
                    ((amap->partition >>1) << 1) |
                    PC&1;
                break;
            case 5:
            case 6:
            case 7:
            case 8:
                // PC[0] = R[0] = pseudo channel
                // PC[1] = R[5] = channel
                // slice_upper = R[4]
                R = ((PC >> 1)<< 5) |
                    (slice << 4) |
                    ((amap->partition & 1) << 3) |
                    ((amap->partition >>1) << 1) |
                    PC&1;
                break;
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
            case 16:
                // PC[0] = R[0] = pseudo channel
                // PC[1] = R[6] = channel
                // slice_upper = R[5]
                R = ((PC >> 1)<< 6) |
                    (slice << 5) |
                    ((amap->partition & 1) << 4) |
                    ((amap->partition >>1) << 1) |
                    PC&1;
                break;
            case 17:
            case 18:
            case 19:
            case 20:
            case 21:
            case 22:
            case 23:
            case 24:
            case 25:
            case 26:
            case 27:
            case 28:
            case 29:
            case 30:
            case 31:
            case 32:
                // PC[0] = R[0] = pseudo channel
                // PC[1] = R[7] = channel
                // slice_upper = R[6]
                R = ((PC >> 1)<< 7) |
                    (slice << 6) |
                    ((amap->partition & 1) << 5) |
                    ((amap->partition >>1) << 1) |
                    PC&1;
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid Partition config: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
            }
            amap->remainder = R;
        }


        void slice6PCSubp(const AmapConf *conf, AddressMapV1 *amap) {
            // Only want to map slices using bits above 1KB tile
            uint32_t PC;
            uint32_t subp;
            
            // slice[2:0] are mapped from {padr[n-1:1], PC[1:0], R}
            // I can't call commoncalc_fb_padr_pseudo_channel() because that uses fbPadr,
            // and fbPadr has not been calculated yet.
            // subp=1 if (slice3 || slice4 || slice5)
            switch (conf->numPartitions) {
            case 1:
                // PC[0] = R[0] = pseudo channel
                // PC[1] = R[2] = channel
                PC = (bit(2, amap->remainder) << 1) | bit(0, amap->remainder);

                // subp = R[1]
                subp = (uint32_t)bit(1, amap->remainder);
                break;
            case 2:
                // PC[0] = R[0] = pseudo channel
                // PC[1] = R[3] = channel
                PC = (bit(3, amap->remainder) << 1) | bit(0, amap->remainder);

                // subp = R[2]
                subp = (uint32_t)bit(2, amap->remainder);
                break;
            case 3:
            case 4:
                // PC[0] = R[0] = pseudo channel
                // PC[1] = R[4] = channel
                PC = (bit(4, amap->remainder) << 1) | bit(0, amap->remainder);

                // subp = R[3]
                subp = (uint32_t)bit(3, amap->remainder);
                break;
            case 5:
            case 6:
            case 7:
            case 8:
                // PC[0] = R[0] = pseudo channel
                // PC[1] = R[5] = channel
                PC = (bit(5, amap->remainder) << 1) | bit(0, amap->remainder);

                // subp = R[4]
                subp = (uint32_t)bit(4, amap->remainder);
                break;
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
            case 16:
                // PC[0] = R[0] = pseudo channel
                // PC[1] = R[6] = channel
                PC = (bit(6, amap->remainder) << 1) | bit(0, amap->remainder);

                // subp = R[5]
                subp = (uint32_t)bit(5, amap->remainder);
                break;
            case 17:
            case 18:
            case 19:
            case 20:
            case 21:
            case 22:
            case 23:
            case 24:
            case 25:
            case 26:
            case 27:
            case 28:
            case 29:
            case 30:
            case 31:
            case 32:
                // PC[0] = R[0] = pseudo channel
                // PC[1] = R[7] = channel
                PC = (bit(7, amap->remainder) << 1) | bit(0, amap->remainder);

                // subp = R[6]
                subp = (uint32_t)bit(6, amap->remainder);
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid Partition config: %d\n", conf->numPartitions);
                AMAP_ASSERT(0);
            }
            amap->subPartition = subp;
            amap->pseudoChannel = PC;
            
            //            printf("slice6 subp=0x%x, slice=0x%x\n", amap->subPartition, amap->slice);
        }


        void slice6pack(const AmapConf *conf, AddressMapV1 *amap, int32_t use_fbPadr) {
            // This module can be called from MMU or FBPA
            uint32_t Qmod3;
            uint64_t Qdiv3;
            uint32_t padr32;
            uint64_t tempPadr;
            
            if (use_fbPadr) {                

                /*
                amap->fbPadr = ((amap->fbPadr >> 9) << 9) | (bits(6, 3, amap->fbPadr) << 5)
                        | (bits(8, 7, amap->fbPadr) << 3) | bits(2, 0, amap->fbPadr);
                */

                tempPadr =  ((amap->fbPadr >> 9) << 9) |
                    (bits(4, 3, amap->fbPadr) << 7) |
                    (bits(8, 5, amap->fbPadr) << 3) |
                    bits(2, 0, amap->fbPadr);

                // swap bank group bit into 1KB
                tempPadr =  ((tempPadr >> 4) << 4) |
                    (bits(2, 1, tempPadr) << 2) |
                    (bit(3, tempPadr) << 1) |
                    bit(0, tempPadr);

                Qmod3 = (tempPadr >> 4) % 3;
                Qdiv3 = (tempPadr >> 4) / 3;
            } else {
                Qmod3 = amap->quotient % 3;
                Qdiv3 = amap->quotient / 3;
            }

            // Slices are mapped 0, 1, 3, 2.  This allows FS channel and slice.
            uint32_t PC = amap->pseudoChannel; // use_fbPadr ? bits(3, 2, tempPadr) : amap->pseudoChannel;
            uint32_t subp = amap->subPartition; // use_fbPadr ? bit(
            
            switch (PC) {
            case 0:
                amap->slice = amap->subPartition ? 3:0;
                padr32 = Qmod3;
                break;
            case 1:
                if (Qmod3 == 0) {
                    amap->slice = amap->subPartition ? 3:0;
                    padr32 = 3;
                }
                else {
                    amap->slice = amap->subPartition ? 4:1;
                    padr32 = Qmod3+1;
                }
                break;
            case 2:
                amap->slice = amap->subPartition ? 5:2;
                padr32 = Qmod3;
                break;
            case 3:
                if (Qmod3 == 2) {
                    amap->slice = amap->subPartition ? 5:2;
                    padr32 = 3;
                }
                else {
                    amap->slice = amap->subPartition ? 4:1;
                    padr32 = Qmod3;
                }
                break;
            }
            // 512B partition interleave
            if (use_fbPadr)
                amap->padr = (Qdiv3 << 4) | (padr32 << 2) | bits(1, 0, tempPadr);
            else
                amap->padr = (Qdiv3 << 4) | (padr32 << 2) | bits(8, 7, amap->offset);

            //            printf("pack6 padr=0x%x, fbPadr=0x%x, use_fbPadr=%i\n", amap->padr, amap->fbPadr, use_fbPadr );

            // embed remote swizid
            //pjaiswal: Disabling assert for now. Known issue. PADR_BITWIDTH will be 32 eventually. Need assertion when MEMORY partitioning
            //is turned on
#ifdef NV_LITTER_AMPSMC_MMU_SUPPORTS_REMOTE_SWIZID
            AMAP_ASSERT((!(amap->padr >> REMOTE_SWIZID_BIT_IN_PADR_OFFSET)) && "Calculated xbar raw address too large to overflow into remote swizid position");
#endif
            if (amap->aperture != APERTURE_LOCAL) {
#if (REMOTE_SWIZID_BIT_IN_PADR > 1)
                uint64_t frac = (amap->swizid >= 7) ? 3 : //eighth
                    (amap->swizid >= 3) ? 2 : //quarter
                    (amap->swizid >= 1) ? 1 : 0; //half or full
                amap->padr |= frac << REMOTE_SWIZID_BIT_IN_PADR_OFFSET;
#else
                amap->padr |= ((amap->swizid == 0 ? 0 : 0x1ll) << REMOTE_SWIZID_BIT_IN_PADR_OFFSET);
#endif
            }
			amap->l2addrin =
				((amap->padr) << 7) |
				(bits(6, 0, amap->offset));
        }


        void commoncalcSlice6Local(const AmapConf *conf, AddressMapV1 *amap) {
            // find PC and subp
            slice6PCSubp(conf, amap);
            // use PC and subp to find slice6, padr6
            slice6pack(conf, amap, 0);
        }


        void computeL2Slice(const AmapConf *conf, AddressMapV1 *amap) {
			switch (conf->numXbarL2Slices) {
			case 2:
				commoncalcSlice2Local(conf, amap);
				break;
			case 4:
				commoncalcSlice4Local(conf, amap);
				break;
            case 6:
                commoncalcSlice6Local(conf, amap);
                break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid L2 slices: %d\n", conf->numXbarL2Slices);
				AMAP_ASSERT(0);
			}
		}

		void calc_L2SECTOR_local(const AmapConf *conf, AddressMapV1 *amap) {
			//sector mapping is just about address offset, not L2 bank.
			amap->l2Sector = (amap->offset / conf->fbDataBusWidth) % conf->numL2Sectors;

			if (conf->l2BankSwizzleSetting) {
				// old mapping
				// amap->l2Bank = (uint32_t)((bits(2, 1, amap->l2Set) + bit(3, amap->l2Set) + amap->l2Sector) % conf->numL2Banks);
				// I'm including l2Sector[0] in l2 bank mapping.  Maybe old mapping omitted set[0] for a reason.
				amap->l2Bank = (uint32_t)((bits(7,6, amap->l2Set) ^ bits(5,4, amap->l2Set) ^ bits(3,2, amap->l2Set)
										   ^ bits(1,0, amap->l2Set) ^ amap->l2Sector) % conf->numL2Banks);
			}
			else {
				amap->l2Bank = amap->l2Sector % conf->numL2Banks;  // without L2 bank swizzling
			}

			amap->l2Offset = amap->offset % (conf->fbDataBusWidth * conf->numL2Sectors);
			if (amap->pteKind == PTE_KIND_PITCH || amap->pteKind == PTE_KIND_PITCH_NO_SWIZZLE) {
				amap->l2SectorMask = (1 << ((amap->offset & 0x7F) / conf->fbDataBusWidth));
				if (amap->padr & 0x1) {
					amap->l2SectorMask <<= 4; //padr[0]==1 with pitch will have mask in upper paortion.
				}
			}
			else {
				amap->l2SectorMask = (1 << ((amap->offset & 0xFF) / conf->fbDataBusWidth));
			}
		}

		void commoncalc_l2address_local_set1024(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			// gen_galois --generate-cache --num-sets 1024 --num-bits-address 40 --seed 6
			const int num_swizzle_bits = 32;
			uint32_t galois[40] =  {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 139, 254, 228, 632, 436, 678, 175, 529, 870, 166, 642, 979, 884, 314, 714, 299, 703, 411, 134, 342, 170, 567, 362, 611, 247, 800, 145, 345, 401, 958};

			// generate swizzle
			uint32_t swizzle = 0;
			uint64_t upper_address = amap->l2addrin >> conf->numL2LineSizeBits;
			for(int i=0;i<num_swizzle_bits;++i){
				swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
			}
			amap->l2Set = swizzle;
			// shift down by l2sets + 128B L2 cacheline size
			amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);
			calc_L2SECTOR_local(conf, amap);
		}

		void commoncalc_l2address_local_set288(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			// gen_galois --generate-cache --num-bits-address 40 --num-sets 288 --seed 49
			const int num_swizzle_bits = 40;
			uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 11, 42, 76, 217, 124, 223, 157, 50, 240, 251, 254, 207, 121, 115, 208, 204, 250, 195, 145, 246, 101, 99, 122, 95, 14, 40, 48, 161, 52, 234, 108, 30};

			// shift down by l2sets + 128B L2 cacheline size (subtrat 1 for non-po2)
			amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits -1 + conf->numL2LineSizeBits);

			// generate swizzle
			uint64_t upperAddressBits = amap->l2addrin >> (conf->numL2LineSizeBits);
			uint32_t l2set_swizzle = 0;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
			}

			// non pow-2 sets will require a % of the whole address to avoid bias
			uint64_t l2set = (amap->l2Tag << (conf->numL2SetsBits-1)) | l2set_swizzle;
			amap->l2Set = l2set % conf->numL2Sets;
			calc_L2SECTOR_local(conf, amap);
		}
		
		uint32_t reverse_l2address_local_set288(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			const int num_swizzle_bits = 40;
			uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 11, 42, 76, 217, 124, 223, 157, 50, 240, 251, 254, 207, 121, 115, 208, 204, 250, 195, 145, 246, 101, 99, 122, 95, 14, 40, 48, 161, 52, 234, 108, 30};

			// generate swizzle
			uint32_t l2_set_bits = (amap->l2Set + conf->numL2Sets - ((amap->l2Tag << (conf->numL2SetsBits-1)) % conf->numL2Sets)) % conf->numL2Sets;
			if (l2_set_bits >= (uint32_t)(1 << (conf->numL2SetsBits-1))) {
				return 1;
			}

			uint64_t upperAddressBits = (amap->l2Tag << (conf->numL2SetsBits-1)) | l2_set_bits;
			uint32_t l2set_swizzle = 0;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
			}

			amap->padr = (amap->l2Tag << (conf->numL2SetsBits-1)) | l2set_swizzle;
			return 0;
		}

		void commoncalc_l2address_local_set320(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			// gen_galois --generate-cache --num-bits-address 40 --num-sets 320 --seed 3
			const int num_swizzle_bits = 40;
			uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 101, 114, 73, 221, 66, 15, 223, 156, 99, 121, 11, 220, 131, 86, 52, 195, 173, 184, 122, 134, 55, 171, 201, 148, 58, 25, 140, 233, 153, 212, 242, 204};

			// shift down by l2sets + 128B L2 cacheline size
			amap->l2Tag = amap->l2addrin >> ((conf->numL2SetsBits-1) + conf->numL2LineSizeBits);

			// generate swizzle
			uint64_t upperAddressBits = amap->l2addrin >> (conf->numL2LineSizeBits);
			uint32_t l2set_swizzle = 0;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
			}

			// non pow-2 sets will require a % of the whole address to avoid bias
			uint64_t l2set = (amap->l2Tag << (conf->numL2SetsBits-1)) | l2set_swizzle;
			amap->l2Set = l2set % conf->numL2Sets;
			calc_L2SECTOR_local(conf, amap);
		}
		
		uint32_t reverse_l2address_local_set320(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			const int num_swizzle_bits = 40;
			uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 101, 114, 73, 221, 66, 15, 223, 156, 99, 121, 11, 220, 131, 86, 52, 195, 173, 184, 122, 134, 55, 171, 201, 148, 58, 25, 140, 233, 153, 212, 242, 204};

			// generate swizzle
			uint32_t l2_set_bits = (amap->l2Set + conf->numL2Sets - ((amap->l2Tag << (conf->numL2SetsBits-1)) % conf->numL2Sets)) % conf->numL2Sets;
			if (l2_set_bits >= (uint32_t)(1 << (conf->numL2SetsBits-1))) {
				return 1;
			}

			uint64_t upperAddressBits = (amap->l2Tag << (conf->numL2SetsBits-1)) | l2_set_bits;
			uint32_t l2set_swizzle = 0;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
			}

			amap->padr = (amap->l2Tag << (conf->numL2SetsBits-1)) | l2set_swizzle;
			return 0;
		}


		void commoncalc_l2address_local_set512(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			// gen_galois --generate-cache --num-sets 512 --num-bits-address 40 --seed 50
			const int num_swizzle_bits = 32;
			uint32_t galois[40] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 111, 98, 20, 472, 267, 67, 30, 197, 443, 194, 206, 441, 142, 40, 31, 330, 261, 232, 215, 114, 408, 81, 95, 282, 187, 458, 262, 61, 396, 17, 72};

			// generate swizzle
			uint32_t swizzle = 0;
			uint64_t upper_address = amap->l2addrin >> conf->numL2LineSizeBits;
			for(int i=0;i<num_swizzle_bits;++i){
				swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
			}
			amap->l2Set = swizzle;
			// shift down by l2sets + 128B L2 cacheline size
			amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);
			calc_L2SECTOR_local(conf, amap);
		}

		void commoncalc_l2address_local_set384(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			const int num_swizzle_bits = 36;
			uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 101, 86, 196, 142, 131, 234, 183, 103, 34, 28, 56, 76, 163, 249, 75, 73, 228, 231, 217, 171, 189, 176, 151, 236, 233, 164, 158, 201};

			// shift down by l2sets + 128B L2 cacheline size
			amap->l2Tag = amap->l2addrin >> ((conf->numL2SetsBits-1) + conf->numL2LineSizeBits);

			// generate swizzle
			uint64_t upperAddressBits = amap->l2addrin >> (conf->numL2LineSizeBits);
			uint32_t l2set_swizzle = 0;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
			}

			// non pow-2 sets will require a % of the whole address to avoid bias
			uint64_t l2set = (amap->l2Tag << (conf->numL2SetsBits-1)) | l2set_swizzle;
			amap->l2Set = l2set % conf->numL2Sets;
			calc_L2SECTOR_local(conf, amap);
		}
		
		uint32_t reverse_l2address_local_set384(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			const int num_swizzle_bits = 36;
			uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 101, 86, 196, 142, 131, 234, 183, 103, 34, 28, 56, 76, 163, 249, 75, 73, 228, 231, 217, 171, 189, 176, 151, 236, 233, 164, 158, 201}; // , 107, 194, 252, 95, 190, 243, 20, 53, 118, 227, 19, 100, 26, 224};

			// generate swizzle
			uint32_t l2_set_bits = (amap->l2Set + conf->numL2Sets - ((amap->l2Tag << (conf->numL2SetsBits-1)) % conf->numL2Sets)) % conf->numL2Sets;
			if (l2_set_bits >= (uint32_t)(1 << (conf->numL2SetsBits-1))) {
				return 1;
			}

			uint64_t upperAddressBits = (amap->l2Tag << (conf->numL2SetsBits-1)) | l2_set_bits;
			uint32_t l2set_swizzle = 0;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
			}

			amap->padr = (amap->l2Tag << (conf->numL2SetsBits-1)) | l2set_swizzle;
			return 0;
		}

		void commoncalc_l2address_local_set256(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			// gen_galois --generate-cache --num-sets 256 --seed 21 --num-bits-address 40
			const int num_swizzle_bits = 40;
			uint32_t galois[40] = { 1, 2, 4, 8, 16, 32, 64, 128, 63, 42, 99, 72, 211, 41, 28, 169, 167, 157, 205, 238, 206, 48, 181, 137, 82, 229, 22, 91, 13, 85, 89, 155, 172, 114, 218, 18, 62, 243, 248, 122 };

			// generate swizzle
			uint32_t swizzle = 0;
			uint64_t upper_address = amap->l2addrin >> conf->numL2LineSizeBits;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}
			amap->l2Set = swizzle;
			// shift down by l2sets + 128B L2 cacheline size
			amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);
			calc_L2SECTOR_local(conf, amap);
		}

		void commoncalc_l2address_local_set128(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			//  gen_galois --generate-cache --num-sets 128 --num-bits-address 40 --seed 17
			const int num_swizzle_bits = 32;
			uint32_t galois[40] = {1, 2, 4, 8, 16, 32, 64, 29, 14, 28, 43, 98, 69, 93, 88, 22, 77, 61, 124, 30, 46, 11, 90, 47, 66, 23, 58, 33, 92, 44, 73, 31, 72, 9, 24, 102, 53, 78, 41, 51};

			// generate swizzle
			uint32_t swizzle = 0;
			uint64_t upper_address = amap->l2addrin >> conf->numL2LineSizeBits;
			for(int i=0;i<num_swizzle_bits;++i){
				swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
			}
			amap->l2Set = swizzle;
			// shift down by l2sets + 128B L2 cacheline size
			amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);
			calc_L2SECTOR_local(conf, amap);
		}

		void commoncalc_l2address_local_set64(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			// gen_galois --generate-cache --num-sets 64 --num-bits-address 40 --seed 11
			const int num_swizzle_bits = 32;
			uint32_t galois[40] = {1, 2, 4, 8, 16, 32, 29, 14, 25, 24, 45, 46, 5, 12, 31, 57, 28, 30, 22, 13, 11, 60, 23, 50, 54, 6, 61, 43, 42, 47, 39, 63, 53, 38, 48, 17, 40, 58, 20, 44};

			// generate swizzle
			uint32_t swizzle = 0;
			uint64_t upper_address = amap->l2addrin >> conf->numL2LineSizeBits;
			for(int i=0;i<num_swizzle_bits;++i){
				swizzle = swizzle ^ (((upper_address>>i)&1)*galois[i]);
			}
			amap->l2Set = swizzle;
			// shift down by l2sets + 128B L2 cacheline size
			amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);
			calc_L2SECTOR_local(conf, amap);
		}

		void commoncalc_l2address_local_set48(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			const int num_swizzle_bits = 36;
			uint32_t galois[num_swizzle_bits] = { 1, 2, 4, 8, 16, 3, 14, 20, 11, 9, 18, 7, 31, 25, 22, 13, 23, 29, 21, 12, 5, 10, 17, 26, 24, 15, 27, 19, 14, 12, 9, 4, 24, 6, 1, 19 };

			// shift down by l2sets + 128B L2 cacheline size
			amap->l2Tag = amap->l2addrin >> ((conf->numL2SetsBits-1) + conf->numL2LineSizeBits);

			// generate swizzle
			uint64_t upperAddressBits = amap->l2addrin >> (conf->numL2LineSizeBits);
			uint32_t l2set_swizzle = 0;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
			}

			// none pow-2 sets will require a % of the whole address to avoid bias
			uint64_t l2set = (amap->l2Tag << (conf->numL2SetsBits-1)) | l2set_swizzle;
			amap->l2Set = l2set % conf->numL2Sets;
			calc_L2SECTOR_local(conf, amap);
		}

		uint32_t reverse_l2address_local_set48(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			const int num_swizzle_bits = 36;
			uint32_t galois[num_swizzle_bits] = { 1, 2, 4, 8, 16, 3, 14, 20, 11, 9, 18, 7, 31, 25, 22, 13, 23, 29, 21, 12, 5, 10, 17, 26, 24, 15, 27, 19, 14, 12, 9, 4, 24, 6, 1, 19 };

			// generate swizzle
			uint32_t l2_set_bits = (amap->l2Set + conf->numL2Sets - ((amap->l2Tag << (conf->numL2SetsBits-1)) % conf->numL2Sets)) % conf->numL2Sets;
			if (l2_set_bits >= (uint32_t)(1 << (conf->numL2SetsBits-1))) {
				return 1;
			}
			uint64_t upperAddressBits = (amap->l2Tag << (conf->numL2SetsBits-1)) | l2_set_bits;
			uint32_t l2set_swizzle = 0;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
			}

			amap->padr = (amap->l2Tag << (conf->numL2SetsBits-1)) | l2set_swizzle;
			return 0;
		}

		void commoncalc_l2address_local_set32(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			// gen_galois --generate-cache --num-bits-address 40 --num-sets 32 --seed 46
			const int num_swizzle_bits = 40;
			uint32_t galois[40] = {1, 2, 4, 8, 16, 15, 22, 3, 17, 10, 30, 31, 6, 27, 12, 26, 25, 7, 13, 11, 29, 20, 28, 18, 23, 9, 31, 28, 18, 23, 27, 6, 14, 15, 12, 29, 4, 16, 7, 17};


			// generate swizzle
			uint32_t swizzle = 0;
			uint64_t upper_address = amap->l2addrin >> conf->numL2LineSizeBits;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}
			amap->l2Set = swizzle;
			// shift down by l2sets + 128B L2 cacheline size
			amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);
			calc_L2SECTOR_local(conf, amap);
		}

		void commoncalc_l2address_local_set16(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
			// gen_galois --generate-cache --num-bits-address 40 --num-sets 16 --seed 8
			const int num_swizzle_bits = 40;
			uint32_t galois[40] = {1, 2, 4, 8, 5, 6, 9, 14, 10, 15, 3, 11, 9, 15, 1, 13, 8, 2, 4, 5, 12, 6, 8, 5, 2, 11, 15, 12, 13, 7, 14, 1, 10, 9, 4, 8, 3, 5, 15, 14};

			// generate swizzle
			uint32_t swizzle = 0;
			uint64_t upper_address = amap->l2addrin >> conf->numL2LineSizeBits;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}
			amap->l2Set = swizzle;
			// shift down by l2sets + 128B L2 cacheline size
			amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);
			calc_L2SECTOR_local(conf, amap);
		}

        void commoncalc_l2address_local_set8(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
            // gen_galois --generate-cache --num-bits-address 40 --num-sets 8 --folding --seed 2
			const int num_swizzle_bits = 40;
			uint32_t galois[40] = {1, 2, 4, 5, 6, 2, 3, 5, 1, 6, 4, 7, 2, 6, 5, 7, 1, 4, 3, 2, 7, 1, 5, 6, 4, 3, 5, 1, 2, 4, 3, 6, 7, 4, 1, 6, 2, 7, 4, 5};

			// generate swizzle
			uint32_t swizzle = 0;
			uint64_t upper_address = amap->l2addrin >> conf->numL2LineSizeBits;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}
			amap->l2Set = swizzle;
			// shift down by l2sets + 128B L2 cacheline size
			amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);
			calc_L2SECTOR_local(conf, amap);
		}

        void commoncalc_l2address_local_set4(const AmapConf *conf, AddressMapV1 *amap) {
			// Galois Swizzle
            // gen_galois --generate-cache --seed 0 --num-bits-address 40 --num-sets 4 --folding
			const int num_swizzle_bits = 40;
			uint32_t galois[40] = {1, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3};

			// generate swizzle
			uint32_t swizzle = 0;
			uint64_t upper_address = amap->l2addrin >> conf->numL2LineSizeBits;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}
			amap->l2Set = swizzle;
			// shift down by l2sets + 128B L2 cacheline size
			amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);
			calc_L2SECTOR_local(conf, amap);
		}

		uint32_t reverseL2Set(const AmapConf *conf, AddressMapV1 *amap) {
			switch (conf->numL2Sets) {
			case 48:
				return reverse_l2address_local_set48(conf, amap);
				break;
			case 288:
				return reverse_l2address_local_set288(conf, amap);
				break;
			case 320:
				return reverse_l2address_local_set320(conf, amap);
				break;
			case 384:
				return reverse_l2address_local_set384(conf, amap);
				break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid L2 sets: %d\n", conf->numL2Sets);
				AMAP_ASSERT(0);
				return 1;
			}
		}

		void computeAmapL2Address(const AmapConf *conf, AddressMapV1 *amap) {
			// Need to recalculation l2addrin because we just recovered the bypass bits for 52b PA support
			amap->l2addrin = (amap->padr << 7) | bits(6, 0, amap->offset);
			switch (conf->numL2Sets) {
            case 4:
				commoncalc_l2address_local_set4(conf, amap);
                break;
            case 8:
				commoncalc_l2address_local_set8(conf, amap);
                break;
			case 16:
				commoncalc_l2address_local_set16(conf, amap);
				break;
			case 32:
				commoncalc_l2address_local_set32(conf, amap);
				break;
			case 48:
				commoncalc_l2address_local_set48(conf, amap);
				break;
			case 64:
				commoncalc_l2address_local_set64(conf, amap);
				break;
			case 128:
				commoncalc_l2address_local_set128(conf, amap);
				break;
			case 256:
				commoncalc_l2address_local_set256(conf, amap);
				break;
			case 288:
				commoncalc_l2address_local_set288(conf, amap);
				break;
			case 320:
				commoncalc_l2address_local_set320(conf, amap);
				break;
			case 384:
				commoncalc_l2address_local_set384(conf, amap);
				break;
			case 512:
				commoncalc_l2address_local_set512(conf, amap);
				break;
			case 1024:
				commoncalc_l2address_local_set1024(conf, amap);
				break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid L2 sets: %d\n", conf->numL2Sets);
				AMAP_ASSERT(0);
			}
		}

        void computeAmapL3Address(const AmapConf *conf, AddressMapV1 *amap) {
            // We need a temp struct to hold the converted values for L3
            AddressMapV1 tmpAmap = *amap;
            uint32_t PC;
            reverse6slice(conf, &tmpAmap, PC);
            amap->l3Partition = amap->partition;
            amap->l3Slice = tmpAmap.slice;
            amap->l3Padr = tmpAmap.padr;
            amap->l3Offset = amap->offset;

            // L3 internal structure mapping we can reuse the same function from L2
            // It is just that we now need to populate the tmpamap structure's L2 parameter using L3 values and using L3 config as L2 config
            AmapConf tmpConf = *conf;
            tmpConf.numXbarL2Slices = conf->numL3Slices;
            tmpConf.numL2Sets = conf->numL3Sets;
            tmpConf.numL2SetsBits = conf->numL3SetsBits;
            tmpConf.numL2Banks = conf->numL3Banks;
            tmpConf.numL2Sectors = conf->numL3Sectors;
            tmpConf.numL2LineSizeBits = conf->numL3LineSizeBits;

            computeAmapL2Address(&tmpConf, &tmpAmap);

            // So we take the calculated L3 internal parameters
            amap->l3addrin = tmpAmap.l2addrin;
            amap->l3Set = tmpAmap.l2Set;
            amap->l3Tag = tmpAmap.l2Tag;
            amap->l3Sector = tmpAmap.l2Sector;
            amap->l3SectorMask = tmpAmap.l2SectorMask;
            amap->l3Bank = tmpAmap.l2Bank;
        }

		uint64_t reverseEccAddr(const AmapConf *conf, uint64_t ecc_padr) {
			// For g5x only, strip out slice[0] before ECC recover, then stuff it back in
			// We do this because slice[0] = FT ID, and no xbar between FT inputs from slice wire.
			// The multiply would cause the FT ID to jump to other FT.
			// HBM already has slice[0] stripped out of m_fb_adr, since it maps to subpartition.
			if (!conf->is2PAsPerFB && (conf->numXbarL2Slices == 4) && (conf->numDRAMPseudoChannels == 2)) {
				uint32_t slice = 0;
				uint64_t comp_padr = 0;
				uint64_t fb_padr = 0;

				// strip out slice[0] before ECC recover, then stuff it back in
				comp_padr = ((ecc_padr >> 2) << 1) | (ecc_padr & 0x1);
				slice = ecc_padr & 0x2;

				uint64_t upper_padr = (comp_padr / conf->ltcLinesPerPage) * conf->eccLinesPerPage;
				uint64_t lower_padr = (comp_padr % conf->ltcLinesPerPage);
				uint64_t mult_padr = upper_padr + lower_padr;

				// Put slice[1] bit back in
				fb_padr = ((mult_padr >> 1) << 2) |
					slice |
					(mult_padr & 0x1);
				return fb_padr;
			}
			else {
				uint64_t upper_padr = (ecc_padr / conf->ltcLinesPerPage) * conf->eccLinesPerPage;
				uint64_t lower_padr = (ecc_padr % conf->ltcLinesPerPage);
				return (upper_padr + lower_padr);
			}
		}

		uint64_t computeEccAddr(const AmapConf *conf, uint64_t fb_padr) {
			// For g5x only, strip out slice[0] before ECC recover, then stuff it back in
			// We do this because slice[0] = FT ID, and no xbar between FT inputs from slice wire.
			// The multiply would cause the FT ID to jump to other FT.
			// HBM already has slice[0] stripped out of m_fb_adr, since it maps to subpartition.
			uint64_t comp_padr = 0, mult_padr, ecc_padr = 0;
			if (!conf->is2PAsPerFB && (conf->numXbarL2Slices == 4) && (conf->numDRAMPseudoChannels == 2)) {
				// We must group all 2KB of column bits together, do the 16/15 multiply, then put them back.
				// Some of the row bits are actually banks bits.  Done for convenience of coding.
				uint32_t slice = 0;

				// fb_padr is a byte address
				// strip out slice[0] before ECC mulitply, then stuff it back in
				comp_padr = ((fb_padr >> 2) << 1) | (fb_padr & 0x1);
				slice = fb_padr & 0x2;

				mult_padr = (comp_padr / conf->eccLinesPerPage) * conf->ltcLinesPerPage |
					(comp_padr % conf->eccLinesPerPage);

				// Put slice[0] bit back in
				ecc_padr = ((mult_padr >> 1) << 2) |
					slice |
					(mult_padr & 0x1);
			}
			else {
				comp_padr = fb_padr;
				mult_padr = (comp_padr / conf->eccLinesPerPage) * conf->ltcLinesPerPage |
					(comp_padr % conf->eccLinesPerPage);
				ecc_padr = mult_padr;
			}

			AMAP_ASSERT(fb_padr == reverseEccAddr(conf, ecc_padr));
			//std::cout << "=== ECC CONVERSION fb_addr: " << fb_padr << "  comp_padr: " << comp_padr << "  mult_padr: " << mult_padr << "  ecc_padr: " << ecc_padr << "\n";
			return ecc_padr;
		}

		void computeFbPadrSubpartition(const AmapConf *conf, AddressMapV1 *amap) {
            // revert 6 slice to recover Q, R, PC
            // PC must be explicitly passed
            if (conf->numXbarL2Slices == 6) {
                uint32_t PC;
                reverse6slice(conf, amap, PC);
                amap->fbPadr = (amap->quotient << 4) | (bit(1, amap->padr) << 3) | (PC << 1) | bit(0, amap->padr);
            }
            else
                amap->fbPadr = amap->padr;

			// calculate subp id.
			if (conf->numXbarL2Slices == 2) {
				if (!conf->is2PAsPerFB) {
					// 2 slices connects to subp.
					amap->subPartition = (uint32_t)bit(0, amap->partition);
				}
				else {
					// 2 PAs per FB will make slice directly connects to subp.
					//amap->subPartition = (uint32_t)bit(0, amap->slice);
					// Make a special case for ga100 trim config when they use half_ltc_enable but still want to have 1 subp alive.
					amap->subPartition = 0;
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
			else if (conf->numXbarL2Slices == 4) { // ga100
				if (!conf->is2PAsPerFB) {
                    if (conf->numPartitions == 12) {                // a special case for 1LTC/FBP emulation testing in perfsim. Silicon won't use this code path
                        amap->subPartition = (uint32_t)bit(1, amap->slice);
                    }
                    else {
                        amap->subPartition = (uint32_t)bit(0, amap->partition);
                    }
				}
				else {
					amap->subPartition = (uint32_t)bit(1, amap->slice);
				}
			}
			else if (conf->numXbarL2Slices == 6) { // gb100
				if (!conf->is2PAsPerFB) {
                    if (conf->numPartitions == 12) {                // a special case for 1LTC/FBP emulation testing in perfsim. Silicon won't use this code path
                        amap->subPartition = (uint32_t)bit(0, amap->slice);
                    }
                    else {
                        amap->subPartition = (uint32_t)bit(0, amap->partition);
                    }
				}
				else {
                    // Doing this to allow floorsweeping half an LTC
                    if (amap->slice == 0 || amap->slice == 1 || amap->slice == 2)
                        amap->subPartition = 0;
                    else 
                        amap->subPartition = 1;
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
					amap->fbPadr = ((amap->fbPadr >> 1) << 2) | (bit(0, amap->slice) << 1) | bit(0, amap->fbPadr);

					//AMAP_INFO_TAG PRINTF(("get fbpadr=%x", amap->fbPadr));
				}
				else {
					// 2 PAs per FB will not need the slice bit. fb_padr == padr
					// Make a special case for ga100 trim config when they use half_ltc_enable but still want to have 1 subp alive.
					// Place fbPadr[12] in PA[10] so upper address bit is column[10]
					// High bits change will break row remapping. I have to choose a lower row bits and it should not become a bank bit. use fbPadr[8]
					amap->fbPadr = ((amap->fbPadr >> 9) << 10) | (bits(7, 2, amap->fbPadr) << 4) | (bit(8, amap->fbPadr) << 3)
						| (bit(1, amap->fbPadr) << 2) | (bit(0, amap->slice) << 1) | bit(0, amap->fbPadr);
				}
			}
			else if (conf->numXbarL2Slices == 4) {
				// TU104
				// Does not matter if 2 pa is enabled. We always insert lower slice bit to form fbpadr
				// Because for Tu10x, we carry the unswizzled slice bit with padr
				if (!conf->is2PAsPerFB) {
                    // reorganize bits for a special perfsim half build
                    if (conf->numPartitions == 12) {
                        amap->fbPadr = ((amap->fbPadr >> 3) << 4) | (bits(2, 1, amap->fbPadr) << 2) | (bit(0, amap->slice) << 1) | bit(0, amap->fbPadr);
                    }
                    else {
                        amap->fbPadr = ((amap->fbPadr >> 3) << 5) | (bits(2, 1, amap->fbPadr) << 3) | (amap->slice << 1) | bit(0, amap->fbPadr);
                    }
				}
				else {
                        // Place bank bits below 2K and 4K column bits
                        // bank group
                        // 128B PC, bank group, bank hit 256B
                        // Now PC[0] is padr[7] = fbPadr[0]

					amap->fbPadr = ((amap->fbPadr >> 8) << 9) | (bits(5, 2, amap->fbPadr) << 5)
                            | (bit(7, amap->fbPadr) << 4)
                            | (bit(6,amap->fbPadr) << 3) | (bit(1,amap->fbPadr) << 2) | (bit(0, amap->slice) << 1) | bit(0, amap->fbPadr);
				}
			}
			else if (conf->numXbarL2Slices == 6) {
				// TU104
				// Does not matter if 2 pa is enabled. We always insert lower slice bit to form fbpadr
				// Because for Tu10x, we carry the unswizzled slice bit with padr
				if (!conf->is2PAsPerFB) {
                    // reorganize bits for a special perfsim half build
                    if (conf->numPartitions == 12) {
                        amap->fbPadr = ((amap->fbPadr >> 3) << 4) | (bits(2, 1, amap->fbPadr) << 2) | (bit(0, amap->slice) << 1) | bit(0, amap->fbPadr);
                    }
                    else {
                        amap->fbPadr = ((amap->fbPadr >> 3) << 5) | (bits(2, 1, amap->fbPadr) << 3) | (amap->slice << 1) | bit(0, amap->fbPadr);
                    }
				}
				else {
                    // Place bank bits below 2K and 4K column bits
                    // PC lives in padr[2:1]
                    // amap->padr = (Q << 3) | (PC << 1) | bit(0, amap->padr);
                    // Want bank group bit inside 1KB.
                    amap->fbPadr = ((amap->fbPadr >> 9) << 9) | (bits(6, 3, amap->fbPadr) << 5)
                        | (bits(8, 7, amap->fbPadr) << 3) | bits(2, 0, amap->fbPadr);
				}
			}
			else {
				PRINTF_ERROR(AMAP_ERROR_TAG "Only 2 slices and 1K partition interleave are supported in ghlit1\n");
				AMAP_ASSERT(0);
			}

			// ECC multiplies m_fb_padr * 16/15
			if (conf->isECCOn) {
				amap->fbPadr = computeEccAddr(conf, amap->fbPadr);
			}
		}

		uint32_t commoncalc_fb_padr_pseudo_channel(const AmapConf *conf, uint64_t fb_padr, uint32_t sector) {
			uint32_t pseudo_channel;

			// m_fb_padr is 128B aligned
			if (conf->pseudoChannelBits == 1) {
				pseudo_channel = (uint32_t)(bit(1, fb_padr)); // PC = slice[0] for ga100
			}
			else {
                if (conf->numXbarL2Slices == 6) {
                    if (!conf->is2PAsPerFB) {
                        // special mode for perfsim half build
                        pseudo_channel = (uint32_t)bits(2, 1, fb_padr);
                    }
                    else {
                        // mapping for HBM3 4 PCs
                        // PC = {R[7], R[0]}
                        pseudo_channel = bits(2, 1, fb_padr);
                    }
                } else {
                    
                    if (!conf->is2PAsPerFB) {
                        // special mode for perfsim half build
                        pseudo_channel = (uint32_t)bits(2, 1, fb_padr);
                    }
                    else {
                        // mapping for HBM3 4 PCs
                        // generate PC[1] swizzle here in PA
                        // strip off bits 7, 8
                        int num_swizzle_bits = 20;
                        uint32_t galois[20] = { 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 };
                        uint64_t upper_address = fb_padr >> 2;
                        uint64_t swizzle = 0;
                        int i = 0;
                        for (i = 0; i < num_swizzle_bits; ++i) {
                            swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
                        }
                        pseudo_channel = (uint32_t)((bit(1, fb_padr) << 1) | swizzle);
                        // ghlit1 is adding 1KB swizzle to fix Z64 tests.
                    }
                }
            }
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
			uint32_t galois[32] = { 3, 6, 2, 5, 3, 7, 5, 6, 2, 7, 4, 6, 3, 4, 6, 3, 7, 5, 3, 4, 6, 3, 4, 6, 5, 2, 4, 7, 2, 4, 7, 5 };
			uint32_t galois_4slice[38] = { 1, 2, 1, 2, 3, 2, 3, 1, 3, 2, 1, 2, 1, 3, 1, 2, 3, 2, 3, 1, 2, 3, 1, 2, 3, 1, 3, 1, 2, 3, 1, 2, 1, 3, 2, 1, 2, 3 };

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
			else if ((num_col_bits == 9) || (conf->numDRAMPseudoChannels != 2)) {
				amap->column = (uint32_t)((bits(3, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector) << 3) | bits(4, 2, amap->l2Offset));
				rb = bits(PA_MSB, 4, amap->fbPadr);
			}
			else {
				amap->column = (uint32_t)((bits(4, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector) << 3) | bits(4, 2, amap->l2Offset));
				rb = bits(PA_MSB, 5, amap->fbPadr);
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
				case 17:
				case 18:
				case 19:
				case 20:
				case 21:
				case 22:
				case 23:
					// part12 -- good to 512
					swizzle_manicured = (uint32_t)(((bit(1, tmp) ^ bit(0, amap->row) ^ bit(2, amap->row)) << 2) |
						((bit(2, tmp) ^ bit(2, amap->row)) << 1) |
						((0) << 0));
					break;
				case 24:
                case 32:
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

				for (i = 0; i < num_swizzle_bits; ++i) {
					swizzle = (uint32_t)(swizzle ^ (((upper_address >> i) & 1)*galois_4slice[i]));
				}

				// Must ^ only against banks to preserve bank group relationships in mapping
				amap->bank = (uint32_t)(bit(2, amap->bank) << 2) | swizzle;
			}
			//cout << "fwd bank (after swizzle)=  0x" << std::hex << amap->bank << endl;
			// extract column as row bits
			// amap->col[c-1:8] = amap->row[c-9:0], where c > 8
			if (num_col_bits == 8) {
				amap->column = (uint32_t)(((amap->row << 8) | amap->column) & ((1 << num_col_bits) - 1));
				amap->row = amap->row >> (num_col_bits - 8);
			}
			else if ((num_col_bits == 9) || ((conf->numDRAMPseudoChannels != 2) && (conf->numDRAMPseudoChannels != 4))) {
				amap->column = (uint32_t)(((amap->row << 9) | amap->column) & ((1 << num_col_bits) - 1));
				amap->row = amap->row >> (num_col_bits - 9);
			}
			else {
				amap->column = (uint32_t)(((amap->row << 10) | amap->column) & ((1 << num_col_bits) - 1));
				amap->row = amap->row >> (num_col_bits - 10);
			}
			//cout << "fwd row=0x" << std::hex << amap->row << " col=0x" << amap->col << " bank=0x" << amap->bank<< endl;

			// Friend tracker needs 2K column bits, but DRAM wants 1K + pseudo channel.
			// Need to generate a 5 bit column address for DRAM.
			// sector[0] is m_col[3]
			if (conf->numDRAMPseudoChannels > 1) {
				// col[7,6] is PC bit, strip out
				amap->pseudoChannel = commoncalc_fb_padr_pseudo_channel(conf, amap->fbPadr, aligned_sector);
				amap->column = (uint32_t)(((amap->column >> (6+conf->pseudoChannelBits)) << 6) | bits(5, 0, amap->column));
				//AMAP_INFO_TAG PRINTF(("RBC8b get PC: %d\n", amap->pseudoChannel));
			}
		}

		void computeRBC16b(const AmapConf *conf, AddressMapV1 *amap) {
			uint32_t aligned_sector = (amap->l2SectorMask & 0xF) | ((amap->l2SectorMask >> 4) & 0xF);

			uint32_t num_col_bits = conf->dramColBits;
			uint64_t rb = 0;
			uint64_t tmp = 0;
			// Swizzle
			// Galois Swizzle
			const int num_swizzle_bits = NUM_GALOIS_BANK_SWIZZLE_BITS;
			/*
			  # 2KB partition interleave
			  gen_galois --title "ampere_16_DRAM_banks" \
			  --generate-amap                                          \
			  --address-bit-pos        "0 1 2 3 4 5 6 7  8 9 10 11 12 13 14 15 16" \
			  --primary-swizzle-mask   "1 1 1 1 - - - -  - -  -  -  -  -  -  -  -" \
			  --secondary-swizzle-mask "1 1 - - - - - -  - -  -  -  -  -  -  -  -" \
			  --flip                   "- - - - - - - -  - -  -  -  -  -  -  -  -" \
			  --no-flip                "- 2 - - - - - -  - -  -  -  -  -  -  -  -" \
			  --no-flip                "- - - - - - - -  - -  -  -  -  -  -  -  -" \
			  --num-bits-address 32                                     \
			  --seed 8                                                  \
			  #--folding
			*/
			uint32_t galois[32] =
			// this swizzles bank groups
				{1, 2, 5, 15, 6, 13, 3, 9, 11, 14, 1, 2, 5, 14, 3, 9, 6, 7, 10, 15, 6, 7, 5, 15, 1, 2, 11, 13, 3, 9, 11, 14};

			//uint32_t galois[32] = {1, 2, 4, 8, 5, 6, 9, 14, 10, 15, 3, 11, 9, 15, 1, 13, 8, 2, 4, 5, 12, 6, 8, 5, 2, 11, 15, 12, 13, 7, 14, 1};
			uint64_t upper_address = 0;
			uint32_t swizzle = 0;
			int i = 0;

			aligned_sector = log2i(aligned_sector);
			// column address is 4B aligned, so always strip off l2Offset[1:0]
			// sector is 32B aligned
			// fbPadr 128B aligned
			if (num_col_bits == 8) {
				amap->column = (uint32_t)((bits(2, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector) << 3) | bits(4, 2, amap->l2Offset));
				rb = bits(PA_MSB, 3, amap->fbPadr);
			}
			else if ((num_col_bits == 9) || ((conf->numDRAMPseudoChannels != 2) && (conf->numDRAMPseudoChannels != 4))) {
				amap->column = (uint32_t)((bits(3, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector) << 3) | bits(4, 2, amap->l2Offset));
				rb = bits(PA_MSB, 4, amap->fbPadr);
			}
			else {
				amap->column = (uint32_t)((bits(4, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector) << 3) | bits(4, 2, amap->l2Offset));
				rb = bits(PA_MSB, 5, amap->fbPadr);
			}

			// Correct thing to do is swizzle first, then assign bank, extbank bits.
			// generate 4 bit swizzle
			upper_address = rb;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = (uint32_t)(swizzle ^ (((upper_address >> i) & 1)*galois[i]));
			}
			//cout << "fwd upper_address=  0x" << std::hex << upper_address << endl;

			tmp = rb % (conf->numDramBanks << conf->numDRAMExtBanksBits);
			amap->extBank = (uint32_t)bit(4, tmp);
			amap->row = rb / (conf->numDramBanks << conf->numDRAMExtBanksBits); // includes "column-as-row" bits
			//PRINTF("part: %d, ", conf->numPartitions);
			// Want to step through bank groups.
			// 4 bank groups: BG[1:0] = bank[3:2]
			amap->bank = (uint32_t)((bit(1, swizzle) << 3) | // LSBs in top bits for BG
									(bit(0, swizzle) << 2) |
									(bit(3, swizzle) << 1) |
									(bit(2, swizzle) << 0));

			// HBM 8H, 12H
			// make bank[0] = tmp[4] unswizzled
			if (conf->numDRAMExtBanksBits && (conf->numDRAMPseudoChannels >= 2)) {
				uint32_t bank = amap->bank;
				amap->bank = (uint32_t)(
					(bit(3, bank) << 3) |
					(bit(2, bank) << 2) |
					(bit(0, bank) << 1) |
					amap->extBank);
                /*if (conf->numExtDRAMBanks == 3) {
                    // Without swizzling, extbank[1:0] = {PA[n-1], ..., PA[25], PA[24], PA[23], PA[19]} %3
                    // So we need PA[22:20] involved in the swizzling
                    // PA[20] = Q[3] = fbPadr[3] = column[8]
                    // PA[21] = Q[4] = fbPadr[4] = column[9]
                    // PA[22] = Q[5] = fbPadr[9] = extBankin = tmp4 before reassignment
                    // We assign:
                    // extBank = extBank^Q[4]^Q[5]}
                    // row[0] = row[0]^Q[3]^Q[4]
                    // extBank[1:0] = {row[0]^Q[3]^Q[4], extBank^Q[4]^Q[5]}
                    amap->extBank = amap->extBank ^ bit(1, bank) ^ bit(9, amap->column);
                    amap->row = amap->row ^ bit(8, amap->column) ^ bit(9, amap->column);
                } else {
				    amap->extBank = (uint32_t)bit(1, bank);
				}*/
                // Suspending extbank swizzle because can't use column bits.
                // This turns out to be the best without column bits.  It's not bad.
                // Toggles between rank pairs at 384KB intervals.  When 20LTC, there is some fine rank interleave (2KB)
                // for 128KB chunks.  We may not like that.  This is the curse of using a bank bit for extbank.
                amap->extBank = (uint32_t)bit(1, bank);
			}

			// handle more than one rank
            // numExtDRAMBanks 4H=0, 8H=2, 12H=3
            // numDRAMExtBanksBits 4H=0, 8H=1, 12H=1
			if (conf->numDRAMExtBanksBits) {
				uint64_t rowRank = (amap->row << conf->numDRAMExtBanksBits) | amap->extBank;
				amap->extBank = rowRank % conf->numExtDRAMBanks;
				amap->row = rowRank / conf->numExtDRAMBanks;
			}
			//cout << "fwd bank (after swizzle)=  0x" << std::hex << amap->bank << endl;
			// extract column as row bits
			// cout << "Partition: " << fwd_fb.partition() << " :: " << partition << endl;
			// cout << "Slice: " << fwd_fb.slice() << " :: " << slice << endl;
			// cout << "Padr: " << fwd_fb.padr() << " :: " << padr << endl;
			// cout << "PA: " << rev_map.pa() << " :: " << pa << endl;
			//cout << "fwd row=0x" << std::hex << amap->row << " col=0x" << amap->col << " bank=0x" << amap->bank<< endl;            

			if (num_col_bits == 8) {
				amap->column = (uint32_t)(((amap->row << 8) | amap->column) & ((1 << num_col_bits) - 1));
				amap->row = amap->row >> (num_col_bits - 8);
			}
			else if ((num_col_bits == 9) || ((conf->numDRAMPseudoChannels != 2) && (conf->numDRAMPseudoChannels != 4))) {
				amap->column = (uint32_t)(((amap->row << 9) | amap->column) & ((1 << num_col_bits) - 1));
				amap->row = amap->row >> (num_col_bits - 9);
			}
			else {
				amap->column = (uint32_t)(((amap->row << 10) | amap->column) & ((1 << num_col_bits) - 1));
				amap->row = amap->row >> (num_col_bits - 10);
			}
			// cout << "Partition: " << fwd_fb.partition() << " :: " << partition << endl;
			// cout << "Slice: " << fwd_fb.slice() << " :: " << slice << endl;
			// cout << "Padr: " << fwd_fb.padr() << " :: " << padr << endl;
			// cout << "PA: " << rev_map.pa() << " :: " << pa << endl;

			// Friend tracker needs 2K column bits, but DRAM wants 1K + pseudo channel.
			// Need to generate a 5 bit column address for DRAM.
			// sector[0] is m_col[3]
			if (conf->numDRAMPseudoChannels > 1) {
				// col[7:6] (PA[9:8]) are PC bits, strip out
				amap->pseudoChannel = commoncalc_fb_padr_pseudo_channel(conf, amap->fbPadr, aligned_sector);
				amap->column = (uint32_t)(((amap->column >> (6+conf->pseudoChannelBits)) << 6) | bits(5, 0, amap->column));

				//AMAP_INFO_TAG PRINTF(("RBC16b get PC: %d\n", amap->pseudoChannel));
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
            // AMAP_INFO_TAG PRINTF(("computeRBSC to RAMIF subp=%d", amap->subPartition));
            uint64_t col_temp = 0;
            uint64_t rval = 0;
            col_temp = amap->column;

            //AMAP_INFO_TAG PRINTF(("col_temp=%x\n", col_temp));
			// To support none power of 2 ranks, we need to encode rank and row together.
			uint64_t rowRank = amap->row;
			if (conf->numDRAMExtBanksBits) {
				rowRank = amap->row * conf->numExtDRAMBanks + amap->extBank;
			}

            rval = ((uint64_t)rowRank << (10 + conf->dramColBitsAbove8 + conf->dramBankBits + conf->pseudoChannelBits)) |
                ((uint64_t)amap->bank << (10 + conf->dramColBitsAbove8 + conf->pseudoChannelBits)) |
                ((uint64_t)(conf->pseudoChannelBits > 0 ? amap->pseudoChannel : 0) << (10 + conf->dramColBitsAbove8)) |
                (((uint64_t)col_temp >> 8) << 10) |
                ((uint64_t)bits(7, 0, col_temp) << 2);

            rval |= ((uint64_t)amap->partition << RAMIF_ADDR_PART_BITS);
			if (conf->is2PAsPerFB && ((conf->numXbarL2Slices == 4) || (conf->numXbarL2Slices == 6))) {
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

			if (conf->is2PAsPerFB && ((conf->numXbarL2Slices == 4) || (conf->numXbarL2Slices == 6))) {
				amap->subPartition = (ramif >> (RAMIF_ADDR_PART_BITS - 1)) & 1;
				tmp_ramif = tmp_ramif - ((uint64_t)amap->subPartition << (RAMIF_ADDR_PART_BITS - 1));
			}
			else if (conf->is2PAsPerFB && conf->numXbarL2Slices == 2) {
				amap->subPartition = 0;
			}
			else {
				amap->subPartition = amap->partition & 1;
			}
           
            tmp_ramif = tmp_ramif >> 2; // >> 2 for word addressing 

            // Regular RAMIF
            // extract column
            amap->column = (uint32_t)(tmp_ramif & 255);
            tmp_ramif = tmp_ramif >> 8;

            amap->column = (uint32_t)(((tmp_ramif & ((1 << conf->dramColBitsAbove8) - 1)) << 8) | amap->column);
            tmp_ramif = (tmp_ramif >> (conf->dramColBitsAbove8));

            // extract pseudo channel
            amap->pseudoChannel = (uint32_t)(tmp_ramif & ((1 << conf->pseudoChannelBits) -1 ));
            tmp_ramif = tmp_ramif >> conf->pseudoChannelBits;

            // extract bank
            amap->bank = (uint32_t)(tmp_ramif & ((1 << conf->dramBankBits) - 1));
            tmp_ramif = tmp_ramif >> conf->dramBankBits; // >> m_fba_drambankbits for 4/8/16 dram banks

            // extract external bank
            if (conf->numDRAMExtBanksBits) {
                amap->extBank = (uint32_t)(tmp_ramif % conf->numExtDRAMBanks);
                tmp_ramif = tmp_ramif / conf->numExtDRAMBanks;
            }
            else {
                amap->extBank = 0;
            }
            // rest is row
            amap->row = (uint32_t)(tmp_ramif);
                    
            //AMAP_INFO_TAG PRINTF(("column: 0x%x, row: 0x%x, bank: 0x%x, par: 0x%x, subp: 0x%, psdo: 0x%x, extB: 0x%x\n",
            //            amap->column, amap->row, amap->bank, amap->partition, amap->subPartition, amap->pseudoChannel, amap->extBank));
        }


		void reversefbpadr2padr(const AmapConf *conf, AddressMapV1 *amap) {
			// Tu10x we carry the unswizzled upper slice bit in padr even 2 pa is not defined.
			if (!conf->is2PAsPerFB) {
				if ((conf->numXbarL2Slices == 4) || (conf->numXbarL2Slices == 6)) {
					//amap->padr = ((amap->fbPadr >> 5) << 3) | (bits(3, 2, amap->fbPadr) << 1) | (amap->fbPadr & 0x1);
					//amap->slice = (uint32_t)(bit(1, amap->fbPadr) | (bit(4, amap->fbPadr) << 1));
                    amap->padr = (amap->fbPadr >> 3 << 1) | (amap->fbPadr & 0x1);
                    amap->slice = (uint32_t)bits(2, 1, amap->fbPadr);
				}
				else {
					amap->padr = ((amap->fbPadr >> 2) << 1) | (amap->fbPadr & 0x1);
					amap->slice = (uint32_t)bit(1, amap->fbPadr);
				}
			}
			else {
				if (conf->numXbarL2Slices == 4) {
					// Reversing column[10] in high order bit fbPadr[8]
					/*amap->padr = ((amap->fbPadr >> 10) << 9) |
						(bit(3, amap->fbPadr) << 8) |
						(bits(9, 4, amap->fbPadr) << 2) |
						(((amap->fbPadr & 0x4) >> 2) << 1) | (amap->fbPadr & 0x1);
					amap->slice = (amap->subPartition << 1) | ((uint32_t)bit(1, amap->fbPadr));*/
                            amap->padr = ((amap->fbPadr >> 9) << 8) |
                                (bit(4, amap->fbPadr) << 7) |
                                (bit(3,amap->fbPadr) << 6) |
                                (bits(8, 5, amap->fbPadr) << 2) |
                                (bit(2, amap->fbPadr) << 1) | bit(0, amap->fbPadr);

							amap->slice = (amap->subPartition << 1) | ((uint32_t)bit(1, amap->fbPadr));
				}
			else {
				if (conf->numXbarL2Slices == 6) {
                    slice6pack(conf, amap, 1);
				}
				else {
					// Reversing column[10] in high order bit fbPadr[8]
					amap->padr = ((amap->fbPadr >> 10) << 9) |
						(bit(3, amap->fbPadr) << 8) |
						(bits(9, 4, amap->fbPadr) << 2) |
						(((amap->fbPadr & 0x4) >> 2) << 1) | (amap->fbPadr & 0x1);
					amap->slice = (uint32_t)bit(1, amap->fbPadr);
				}
			}
            }
        }

		// helper function to swap the pc bits for reverse mapping if there are 4 PCs
		uint32_t swapPCbits(const AmapConf *conf, uint32_t pc) {
			if (conf->numDRAMPseudoChannels > 2) {
				return (bit(0, pc) << 1) | bit(1, pc);
			}
			else {
				return pc;
			}
		}

		void reverseRBC2Xbar8b(const AmapConf *conf, AddressMapV1 *amap) {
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
			if (conf->numDRAMPseudoChannels > 1 && amap->pseudoChannel != (uint32_t)~0) {
				// Put zero back in column[7,6].
				// Will unswizzle pseudo channel into this bit below when we have enough of fb_padr
				tmp_col = (uint32_t)(((amap->column >> 6) << (6+conf->pseudoChannelBits)) |
					(0 << 6) |
					bits(5, 0, amap->column));
			}
			// inputs: row, bank, extbank, col
			// want to recover fb_padr
			// Assuming at least 9 column bits, 2KB pages
			// Put upper column bits back into row
			//cout << "rev row=0x" << std::hex << this->row << " col=0x" << this->col << " bank=0x" << this->bank<< endl;

			if (num_col_bits == 8) {
				row = amap->row << (num_col_bits - 8) | (tmp_col >> 8);
			}
			else if ((num_col_bits == 9) || (conf->numDRAMPseudoChannels != 2)) {
				row = amap->row << (num_col_bits - 9) | (tmp_col >> 9);
			}
			else {
				row = amap->row << (num_col_bits - 10) | (tmp_col >> 10);
			}

			if (conf->is2PAsPerFB || conf->numXbarL2Slices == 2) {

				// Galois Swizzle - make sure this is the same as forward swizzling

				upper_address = row >> 3;
				for (i = 0; i < num_swizzle_bits; ++i) {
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
				case 17:
				case 18:
				case 19:
				case 20:
				case 21:
				case 22:
				case 23:
				case 24:
                case 32:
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
				case 17:
				case 18:
				case 19:
				case 20:
				case 21:
				case 22:
				case 23:
				case 24:
                case 32:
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

				for (i = 0; i < num_swizzle_bits; ++i) {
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
			else if ((num_col_bits == 9) || (conf->numDRAMPseudoChannels != 2)) {
				amap->fbPadr = (rb << 4) | bits(8, 5, tmp_col);
			}
			else {
				amap->fbPadr = (rb << 5) | bits(9, 5, tmp_col);
			}

			//AMAP_INFO_TAG PRINTF(("numpseudochannels=0x%x\n", conf->numDRAMPseudoChannels));
			if (conf->numDRAMPseudoChannels > 1) {
				//AMAP_INFO_TAG PRINTF(("pc: 0x%x\n", amap->pseudoChannel));
				if (amap->pseudoChannel == (uint32_t)~0) {
					// KF: we will now get the pseudo channel here since column is in 2K format in ramif.
					amap->pseudoChannel = commoncalc_fb_padr_pseudo_channel(conf, amap->fbPadr, (uint32_t)bits(4, 3, tmp_col));
					fromRamif = true;
				}
				else {
					// reverse mapping from RBC where column is 1KB and has PC info
					// since we swap the channel and pc bit in the function, we need to do the same thing or input will be wrong
					uint32_t col_bit6 = commoncalc_fb_padr_pseudo_channel(conf, (((amap->fbPadr >> (1+conf->pseudoChannelBits) << conf->pseudoChannelBits) | swapPCbits(conf, amap->pseudoChannel)) << 1) | (uint32_t)bit(0, amap->fbPadr), 0);
					// the result will be swapped 2 col bits so we need to swap again
					col_bit6 = swapPCbits(conf, col_bit6);

                    if (!conf->is2PAsPerFB) {
                        col_bit6 = commoncalc_fb_padr_pseudo_channel(conf, (((amap->fbPadr >> (1 + conf->pseudoChannelBits) << conf->pseudoChannelBits) | amap->pseudoChannel) << 1) | (uint32_t)bit(0, amap->fbPadr), 0);
                    }

					tmp_col = tmp_col | (col_bit6 << 6);
					// fix fbPadr to the right value instead of PC
					amap->fbPadr |= col_bit6 << 1;

				}
			}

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

			amap->l2SectorMask = 1 << bits(4, 3, tmp_col);
			amap->l2Offset = (uint32_t)((bits(4, 3, tmp_col) << 5) | bits(2, 0, tmp_col) << 2);
			//this->l2offset = bits<2,0>(tmp_col)<<2;

			// KF: we need to return the column field to 1KB format to be correct with pseudo channel
			if (conf->numDRAMPseudoChannels == 2 && fromRamif) {
				amap->column = (uint32_t)(amap->column >> (6 + conf->pseudoChannelBits) << 6 | bits(5, 0, amap->column));
				//AMAP_INFO_TAG PRINTF(("recal column =0x%x\n", amap->column));
			}
			//AMAP_INFO_TAG PRINTF(("reverse_RBCToXbar_part16 8 bank fb_padr=0x%x, padr=0x%x, column=0x%x, Q=0x%x,R=0x%x, O=0x%x\n", amap->fbPadr, amap->padr, amap->column, amap->quotient, amap->remainder, amap->offset));
		}

		void reverseRBC2Xbar16b(const AmapConf *conf, AddressMapV1 *amap) {
			uint32_t tmp_col = amap->column;
			uint32_t num_col_bits = conf->dramColBits;
			uint64_t row = 0;

			const int num_swizzle_bits = NUM_GALOIS_BANK_SWIZZLE_BITS;
			uint32_t galois[32] =
				{1, 2, 5, 14, 7, 10, 3, 15, 13, 9, 1, 2, 4, 9, 3, 15, 7, 6, 12, 8, 7, 6, 4, 8, 1, 2, 13, 10, 3, 15, 13, 9};

			uint64_t upper_address = 0;
			//cout << "rev upper_address=  0x" << std::hex << upper_address << endl;
			// generate swizzle
			uint32_t swizzle = 0;
			int i = 0;
			uint32_t bank = 0;
			uint32_t extBank = 0;
			uint64_t tmp = 0;
			uint64_t rb = 0;
			bool fromRamif = false;

			// KF: ramif is made linear within 256B block, it will not contain the PC bit and the column bit is in 2KB format
			// If we are at this call path from ramif reverse mapping, the PC field shoud be ~0
			// Else, we are reverse mapping from RBC which will have 1KB format column and PC set
			if (conf->numDRAMPseudoChannels > 1 && amap->pseudoChannel != (uint32_t)~0) {
				// Put zero back in column[7,6].
				// Will unswizzle pseudo channel into this bit below when we have enough of fb_padr
				tmp_col = (uint32_t)(((amap->column >> 6) << (6+conf->pseudoChannelBits)) |
					(0 << 6) |
					bits(5, 0, amap->column));

			}
			// inputs: row, bank, extbank, col
			// want to recover fb_padr
			// Assuming at least 9 column bits, 2KB pages
			// Put upper column bits back into row
			//cout << "rev row=0x" << std::hex << this->row << " col=0x" << this->col << " bank=0x" << this->bank<< endl;

			if (num_col_bits == 8) {
				row = amap->row << (num_col_bits - 8) | (tmp_col >> 8);
			}
			else if ((num_col_bits == 9) || ((conf->numDRAMPseudoChannels != 2) && (conf->numDRAMPseudoChannels != 4))) {
				row = amap->row << (num_col_bits - 9) | (tmp_col >> 9);
			}
			else {
				row = amap->row << (num_col_bits - 10) | (tmp_col >> 10);
			}
			// To support non power of 2 ranks, we need to encode rank and row together.
			bank = amap->bank;
			extBank = amap->extBank;

			uint64_t rowRank = row;
			if (conf->numDRAMExtBanksBits > 0) {
				rowRank = row * conf->numExtDRAMBanks + amap->extBank;
				// recover extBank bit for swizzle only
				extBank = (uint32_t)bit(0, rowRank);
				rowRank = rowRank >> conf->numDRAMExtBanksBits;
			}

			if (conf->numDRAMExtBanksBits && (conf->numDRAMPseudoChannels >= 2)) {
				bank = (uint32_t)(
					(bit(3, amap->bank) << 3) |
					(bit(2, amap->bank) << 2) |
					(extBank << 1) |
					(bit(1, amap->bank) << 0));
				extBank = (uint32_t)bit(0, amap->bank);
			}
			// Want to step through bank groups.
			// 4 bank groups: BG[1:0] = bank[3:2]
			bank = (uint32_t)((bit(1, bank) << 3) | // LSBs in top bits for BG
				(bit(0, bank) << 2) |
				(bit(3, bank) << 1) |
				(bit(2, bank) << 0));

			// Galois Swizzle - make sure this is the same as forward swizzling
			upper_address = rowRank * (conf->numDramBanks << conf->numDRAMExtBanksBits) | extBank * conf->numDramBanks | bank;

			swizzle = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = (uint32_t)(swizzle ^ (((upper_address >> i) & 1)*galois[i]));
			}
			//cout << "rev swizzle=  0x" << std::hex << swizzle << endl;

			// reverse swizzle the bank
			tmp = swizzle;

			// recover extbank
			tmp = tmp | (extBank * conf->numDramBanks);
			//cout << "rev tmp=  0x" << std::hex << tmp << endl;
			// recover rb
			rb = rowRank * (conf->numDramBanks << conf->numDRAMExtBanksBits) | tmp;
			//cout << "rev rb=  0x" << std::hex << rb << endl;
			// recover O[9:7] from column
			if (num_col_bits == 8) {
				amap->fbPadr = (rb << 3) | bits(7, 5, tmp_col);
			}
			else if ((num_col_bits == 9) || ((conf->numDRAMPseudoChannels != 2) && (conf->numDRAMPseudoChannels != 4))) {
				amap->fbPadr = (rb << 4) | bits(8, 5, tmp_col);
			}
			else {
				amap->fbPadr = (rb << 5) | bits(9, 5, tmp_col);
			}

			if (conf->numDRAMPseudoChannels > 1) {
				if (amap->pseudoChannel == (uint32_t)~0) {
					// KF: we will now get the pseudo channel here since column is in 2K format in ramif.
					amap->pseudoChannel = commoncalc_fb_padr_pseudo_channel(conf, amap->fbPadr, (uint32_t)bits(4, 3, tmp_col));
					fromRamif = true;
				}
				else {
					// reverse mapping from RBC where column is 1KB and has PC info
					// since we swap the channel and pc bit in the function, we need to do the same thing or input will be wrong
					uint32_t col_bit6 = commoncalc_fb_padr_pseudo_channel(conf, (((amap->fbPadr >> (1 + conf->pseudoChannelBits) << conf->pseudoChannelBits) | swapPCbits(conf, amap->pseudoChannel)) << 1) | (uint32_t)bit(0, amap->fbPadr), 0);
					// the result will be swapped 2 col bits so we need to swap again
					col_bit6 = swapPCbits(conf, col_bit6);

                    if (!conf->is2PAsPerFB) {
                        col_bit6 = commoncalc_fb_padr_pseudo_channel(conf, (((amap->fbPadr >> (1 + conf->pseudoChannelBits) << conf->pseudoChannelBits) | amap->pseudoChannel) << 1) | (uint32_t)bit(0, amap->fbPadr), 0);
                    }

					tmp_col = tmp_col | (col_bit6 << 6);
					// fix fbPadr to the right value instead of PC
					amap->fbPadr |= col_bit6 << 1;
				}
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

			amap->l2SectorMask = 1 << bits(4, 3, tmp_col);
			amap->l2Offset = (uint32_t)((bits(4, 3, tmp_col) << 5) | bits(2, 0, tmp_col) << 2);
			//this->l2offset = bits<2,0>(tmp_col)<<2;

			// KF: we need to return the column field to 1KB format to be correct with pseudo channel
			if (conf->numDRAMPseudoChannels > 1 && fromRamif) {
				amap->column = (uint32_t)(amap->column >> (6+conf->pseudoChannelBits) << 6 | bits(5, 0, amap->column));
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
				//          PRINTF(("Sector mask needs to be 1, 2, 4, 8\n"));
				//          exit(1);
			}

			// Generate q, r, o
			AMAP_ASSERT(amap->slice < conf->numXbarL2Slices);
			if (conf->numXbarL2Slices == 2) {
				if (conf->numPartitions == 6 && conf->numSlicesFS == 2) {
					amap->remainder = ((bits(2,1,amap->partition) << 1) | amap->slice) << 1 | bit(0, amap->partition);
				}
                else if (conf->numXbarL2Slices == 6) {
					amap->remainder = ((bits(2,1,amap->partition) << 1) | amap->slice) << 1 | bit(0, amap->partition);
                }
                else {
					// PartitionInterleave 1024
					amap->remainder = (amap->partition << 1) | amap->slice;
				}

				amap->quotient = amap->padr >> 3;
				amap->offset = (uint32_t)(
										  (bits(2,0, amap->padr) << 7) |
										  (hacksector << 5) |
										  (amap->l2Offset & 31));
			}
			else if (conf->numXbarL2Slices == 4) {
					// 2 PAs per FB and 4 slices
					switch (conf->numPartitions) {
					case 1:
					case 2:
					case 3:
					case 4:
						amap->offset = (bits(2,0,amap->padr) << 7) |
							(hacksector << 5) |
							(amap->l2Offset & 31);
						amap->quotient = amap->padr >> 3;
						amap->remainder = (amap->partition << 2) |
							bits(1,0, amap->slice);
						break;
					case 6:
						amap->offset = (bits(2,0,amap->padr) << 7) |
							(hacksector << 5) |
							(amap->l2Offset & 31);
						amap->quotient = amap->padr >> 3;
						if (conf->numSlicesFS == 2) {
							amap->remainder = ((amap->partition >> 1 << 2) | amap->slice) << 1 | (amap->partition & 1);
						}
						else {
							amap->remainder = (amap->partition << 2) |
								bits(1, 0, amap->slice);
						}
						break;
					case 5:
					case 7:
						amap->offset = (bits(2, 0, amap->padr) << 7) |
							(hacksector << 5) |
							(amap->l2Offset & 31);
						amap->quotient = amap->padr >> 3;
						amap->remainder = (amap->partition << 2) |
							bits(1, 0, amap->slice);
						break;
					case 8:
						amap->offset = (bits(2,0,amap->padr) << 7) |
							(hacksector << 5) |
							(amap->l2Offset & 31);
						amap->quotient = amap->padr >> 3;
						amap->remainder = ((amap->partition >> 1) << 3) |
							(bits(1,0, amap->slice) << 1) |
							(amap->partition & 1);
						break;
                    case 9:
					case 11:
						amap->offset = (bits(2,0,amap->padr) << 7) |
							(hacksector << 5) |
							(amap->l2Offset & 31);
						amap->quotient = amap->padr >> 3;
						amap->remainder = ((amap->partition >> 1) << 3) |
							((amap->partition & 1) << 2) |
							bits(1,0, amap->slice);
						break;
					case 10:
						amap->offset = (bits(2,0,amap->padr) << 7) |
							(hacksector << 5) |
							(amap->l2Offset & 31);
						amap->quotient = amap->padr >> 3;
						amap->remainder = ((amap->partition >> 1) << 3) |
							(bits(1,0, amap->slice) << 1) |
							(amap->partition & 1);
						break;
					case 12: {
						uint32_t tmpPart = amap->partition;
						if (conf->numSlicesFS == 2) {
							// 2 FS slice can not be in the same FBP for 1/2 SMC config on 24 LTC
							if (tmpPart == 10 || tmpPart == 9) {
								// swap them
								tmpPart ^= 3;
							}
						}
						amap->offset = (bits(2, 0, amap->padr) << 7) |
							(hacksector << 5) |
							(amap->l2Offset & 31);
						amap->quotient = amap->padr >> 3;
						amap->remainder = ((tmpPart >> 1) << 3) |
							(bits(1, 0, amap->slice) << 1) |
							(tmpPart & 1);
					    }
						break;
                    case 14: {
                      // fix hole in memory
						uint32_t tmpPart = amap->partition;
                        if (tmpPart == 13) {
                          tmpPart = 14;
                        }
                        amap->offset = (bits(2,0,amap->padr) << 7) |
                            (hacksector << 5) |
                          (amap->l2Offset & 31);
                        amap->quotient = amap->padr >> 3;
						amap->remainder = (bits(3, 2, tmpPart) << 4) |
							(bit(0, tmpPart) << 3) |
							(amap->slice << 1) |
                            bit(1, tmpPart);
                        }
                        break;
					case 22: {
                        amap->offset = (bits(2,0,amap->padr) << 7) |
                            (hacksector << 5) |
                            amap->l2Offset & 31;
                        amap->quotient = amap->padr >> 3;
                        // fix hole in memory
						uint32_t tmpPart = amap->partition;
                        if (tmpPart == 21)
                            tmpPart = 22;
                        amap->remainder =
                            ((tmpPart >> 2) << 4) |
                            (bit(0, tmpPart) << 3) |
                            (bits(1,0, amap->slice) << 1) |
                            (bit(1, tmpPart));
                    }
						break;
					//case 13:
					//case 15:
					case 16:
					//case 17:
                    case 18:
					//case 19:
					case 20:
					//case 21:
					//case 23:
					 {
						uint32_t tmpPart = amap->partition;
						uint32_t tmpSlice = amap->slice;

						if ((conf->numPartitions == 18) && (amap->slice >= 2)) {
    		                if (amap->partition == 16) {
            		            tmpPart = 18;
                    		    // fix slice
		                        tmpSlice &= 1;
        		            }
                		    if (amap->partition == 17) {
                        		tmpPart = 19;                    
		                        // fix slice
		                        tmpSlice &= 1;
        		            }
						}
						// we can not have 2 defects in the same FBP so for 92 slice case, LTC 17, 19, 21, 23 will have 3 slices.
						if (conf->numSlicesFS == 4) {
							switch (tmpPart) {
							case 20:
								tmpPart = 17;
								break;
							case 22:
								tmpPart = 19;
								break;
							case 17:
								tmpPart = 20;
								break;
							case 19:
								tmpPart = 22;
								break;
							default:
								// do nothinng
								break;
							}
						}
						// 96 slices
						amap->offset = (bits(2,0,amap->padr) << 7) |
							(hacksector << 5) |
							(amap->l2Offset & 31);
						amap->quotient = amap->padr >> 3;
						amap->remainder = ((tmpPart >> 2) << 4) |
							(bits(1,0, tmpSlice) << 2) |
							((tmpPart & 1) << 1) |
							bit(1, tmpPart);
                    }
						break;
                    case 24:
                    case 32:
                        switch(conf->amapExperiment) {
                    case 0:
                    case 1:
                    case 2:
                    case 3: // 16MB uGPU interleave
                    case 4:
                    case 5:
                        // 96 slices
                        amap->offset = (bits(2,0,amap->padr) << 7) |
                            (hacksector << 5) |
                            amap->l2Offset & 31;
                        amap->quotient = amap->padr >> 3;
                        amap->remainder = ((amap->partition >> 2) << 4) |
                            (bits(1,0, amap->slice) << 2) |
                            ((amap->partition & 1) << 1) |
                            bit(1, amap->partition);
                        // Generate PAKS from q, r, o
                        amap->paks = (amap->quotient * (conf->numPartitions * conf->numXbarL2Slices - conf->numSlicesFS) + amap->remainder) * conf->partitionInterleave | amap->offset;
                        break;
                    case 6:
                        // 96 slices
                        amap->offset = (bits(1,0,amap->padr) << 7) |
                            (hacksector << 5) |
                            amap->l2Offset & 31;
                        amap->quotient = amap->padr >> 2;
                        amap->remainder = ((amap->partition >> 2) << 4) |
                            (bits(1,0, amap->slice) << 2) |
                            ((amap->partition & 1) << 1) |
                            bit(1, amap->partition);
                        // Generate PAKS from q, r, o
                        amap->paks = (amap->quotient * (conf->numPartitions * conf->numXbarL2Slices - conf->numSlicesFS) + amap->remainder) * conf->partitionInterleave | amap->offset;

                        break;
                    }
                    break;

                    }
                // Generate PAKS from q, r, o
                uint32_t tmpSlice = conf->numXbarL2Slices == 6 ? 4 : conf->numXbarL2Slices;
                amap->paks = (amap->quotient * (conf->numPartitions * tmpSlice - conf->numSlicesFS) + amap->remainder) * conf->partitionInterleave | amap->offset;
			}
            else if (conf->numXbarL2Slices == 6) {
                //            if (conf->numXbarL2Slices == 6 && l2bypassMode == 0) {
                uint32_t PC;
                reverse6slice(conf, amap, PC);
                
                amap->offset = (bits(1, 0,amap->padr) << 7) |
                    (hacksector << 5) |
                    amap->l2Offset & 31;
                
                amap->paks = (amap->quotient * (conf->numPartitions * conf->numSubps * conf->numDRAMPseudoChannels - conf->numSlicesFS * 2) + amap->remainder) * conf->partitionInterleave | amap->offset;

            }
			else {
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of slices: %d\n", conf->numXbarL2Slices);
				AMAP_ASSERT(0);
			}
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
			const int num_swizzle_bits = 50;

			uint32_t galois[num_swizzle_bits] =
                {1, 2, 4, 3, 5, 7, 6, 5, 7, 3, 2, 4, 1, 6, 4, 7, 6, 3, 1, 5, 2, 4, 7, 2, 3, 5, 1, 6, 5, 1, 3, 4, 2, 7, 6, 2, 7, 4, 5, 3, 1, 6};
			uint64_t upper_address = PA_value >> 8;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(16, PA_value) << 16)       |
                (bit(15, PA_value) << 15)       |
                (bit(14, PA_value) << 14)       |
                (bit(13, PA_value) << 13)       |
                (bit(12, PA_value) << 12)       |
                (bit(11, PA_value) << 11)       |
                (bit(2, swizzle)  << 10)  |    // bit<10>(PA_value)
                (bit(0, swizzle)  << 9)   |    // bit<8>(PA_value)
                (bit(1, swizzle)  << 8)   |    // bit<9>(PA_value)
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;

			amap->lower = temp;
			return;
		}

		void ReverseCommonCalcPAKSParts2(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;

			const int num_swizzle_bits = 32;

			uint32_t galois[32] =
				{4, 5, 2, 4, 3, 6, 4, 3, 6, 4, 3, 6, 4, 3, 6, 4, 3, 6, 4, 3, 6, 4, 3, 6, 4, 3, 6, 4, 3, 6, 4, 0};

			uint64_t upper_address = PA_value >> 9;   // start at bit 17 because 128KB is the minimum block that steps across all drams horizontally
													  // generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(15, PA_value) << 15)       |
				(bit(14, PA_value) << 14)       |
				(bit(13, PA_value) << 13)       |
				(bit(9, PA_value) << 12)        |
				(bit(1, swizzle)  << 11)  |    // bit<11>(PA_value)
				(bit(0, swizzle)  << 10)  |    // bit<10>(PA_value)
				(bit(8, PA_value) << 9)         |
				(bit(2, swizzle)  << 8)   |    // bit<12>(PA_value)
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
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

			uint32_t galois[32] =
				{13, 5, 2, 4, 8, 9, 3, 15, 14, 6, 12, 1, 8, 6, 12, 15, 14, 10, 3, 11, 4, 9, 8, 11, 4, 10, 3, 15, 14, 6, 13, 0};

			uint64_t upper_address = PA_value >> 9;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(15, PA_value) << 15)       |
				(bit(14, PA_value) << 14)       |
				(bit(9, PA_value) << 13)        |
				(bit(1, swizzle)  << 12)  |    // bit<11>(PA_value)
				(bit(0, swizzle)  << 11)  |    // bit<10>(PA_value)
				(bit(3, swizzle)  << 10)  |    // bit<13>(PA_value)
				(bit(8, PA_value) << 9)         |
				(bit(2, swizzle)  << 8)   |    // bit<12>(PA_value)
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
				0;

			amap->lower = temp;
			return;
		}

		void ReverseCommonCalcPAKSParts4(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;

			const int num_swizzle_bits = 50;
			uint32_t galois[num_swizzle_bits] =
{1, 2, 14, 10, 16, 6, 25, 20, 7, 22, 12, 15, 31, 18, 10, 17, 5, 13, 24, 27, 28, 19, 14, 23, 21, 11, 29, 27, 1, 19, 12, 14, 26, 28, 5, 16, 20, 10, 29, 31, 4, 3};
            
			uint64_t upper_address = PA_value >> 8;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(16, PA_value) << 16)       |
                (bit(15, PA_value) << 15)       |
                (bit(14, PA_value) << 14)       |
                (bit(13, PA_value) << 13)       |
                (bit(4, swizzle)  << 12)  |    // bit<12>(PA_value)
                (bit(3, swizzle)  << 11)  |    // bit<11>(PA_value)
                (bit(2, swizzle)  << 10)  |    // bit<10>(PA_value)
                (bit(0, swizzle)  << 9)   |    // bit<8>(PA_value)
                (bit(1, swizzle)  << 8)   |    // bit<9>(PA_value)
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;

			amap->lower = temp;
			return;
		}

		void ReverseCommonCalcPAKSParts7(const AmapConf *conf, AddressMapV1 *amap);

		void ReverseCommonCalcPAKSParts5(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;

			// Galois Swizzle
			const int num_swizzle_bits = 32;
			uint32_t galois[32] =
				{20, 1, 10, 4, 8, 17, 9, 19, 30, 12, 25, 5, 6, 14, 22, 17, 21, 15, 24, 7, 28, 18, 23, 31, 27, 3, 26, 12, 31, 13, 25, 0};

			// start at bit 15 to rotate 32KB
			uint64_t upper_address = PA_value >> 9;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(15, PA_value) << 15)       |
				(bit(9, PA_value) << 14)        |
				(bit(1, swizzle)  << 13)  |    // bit<11>(PA_value)
				(bit(0, swizzle)  << 12)  |    // bit<10>(PA_value)
				(bit(4, swizzle)  << 11)  |    // bit<14>(PA_value)
				(bit(3, swizzle)  << 10)  |    // bit<13>(PA_value)
				(bit(8, PA_value) << 9)         |
				(bit(2, swizzle)  << 8)   |    // bit<12>(PA_value)
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
				0;
			amap->lower = temp;
			return;
		}

		void ReverseCommonCalcPAKSParts5slice2(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;

			// Galois Swizzle
			const int num_swizzle_bits = 32;
			uint32_t galois[32] =
				{7, 1, 2, 5, 9, 13, 5, 9, 11, 6, 10, 3, 14, 12, 5, 6, 7, 9, 4, 8, 3, 14, 12, 10, 13, 2, 1, 11, 15, 12, 2, 0};

			// start at bit 15 to rotate 32KB
			uint64_t upper_address = PA_value >> 9;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(15, PA_value) << 15)       |
				(bit(14, PA_value) << 14)       |
				(bit(9, PA_value) << 13)        |
				(bit(0, swizzle)  << 12)  |    // bit<10>(PA_value)
				(bit(3, swizzle)  << 11)  |    // bit<13>(PA_value)
				(bit(2, swizzle)  << 10)  |    // bit<12>(PA_value)
				(bit(8, PA_value) << 9)         |
				(bit(1, swizzle)  << 8)   |    // bit<11>(PA_value)
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
				0;
			amap->lower = temp;
			return;
		}

		void ReverseCommonCalcPAKSParts6(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;

			// Galois Swizzle
			const int num_swizzle_bits = 32;
			uint32_t galois[32] =
				{21, 5, 10, 4, 8, 21, 11, 7, 29, 27, 3, 22, 31, 30, 14, 28, 6, 13, 12, 18, 26, 25, 9, 29, 17, 7, 21, 20, 12, 23, 11, 0};

			// start at bit 15 to rotate 32KB
			uint64_t upper_address = PA_value >> 9;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(15, PA_value) << 15)       |
				(bit(9, PA_value) << 14)        |
				(bit(1, swizzle)  << 13)  |    // bit<11>(PA_value)
				(bit(0, swizzle)  << 12)  |    // bit<10>(PA_value)
				(bit(4, swizzle)  << 11)  |    // bit<14>(PA_value)
				(bit(3, swizzle)  << 10)  |    // bit<13>(PA_value)
				(bit(8, PA_value) << 9)         |
				(bit(2, swizzle)  << 8)   |    // bit<12>(PA_value)
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
				0;
			amap->lower = temp;
			return;
		}

		void ReverseCommonCalcPAKSParts6slice2(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;

			// Galois Swizzle
			const int num_swizzle_bits = 32;
			uint32_t galois[32] =
				{10, 1, 2, 5, 8, 14, 12, 5, 15, 7, 9, 11, 3, 13, 7, 6, 2, 12, 1, 10, 3, 15, 11, 5, 9, 13, 14, 8, 4, 1, 10, 0};

			// start at bit 15 to rotate 32KB
			uint64_t upper_address = PA_value >> 9;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(15, PA_value) << 15)       |
				(bit(14, PA_value) << 14)       |
				(bit(9, PA_value) << 13)        |
				(bit(0, swizzle)  << 12)  |    // bit<10>(PA_value)
				(bit(3, swizzle)  << 11)  |    // bit<13>(PA_value)
				(bit(2, swizzle)  << 10)  |    // bit<12>(PA_value)
				(bit(8, PA_value) << 9)         |
				(bit(1, swizzle)  << 8)   |    // bit<11>(PA_value)
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
				0;
			amap->lower = temp;
			return;
		}

		void ReverseCommonCalcPAKSParts7(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;

			// Galois Swizzle
			const int num_swizzle_bits = 32;
			uint32_t galois[32] =
                {30, 9, 2, 22, 8, 16, 19, 3, 24, 25, 28, 18, 21, 13, 26, 6, 7, 15, 23, 12, 10, 14, 18, 21, 19, 30, 16, 10, 12, 15, 23, 0};

			// start at bit 15 to rotate 32KB
            uint64_t upper_address = PA_value >> 9;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(15, PA_value) << 15)       |
                (bit(9, PA_value) << 14)        |
                (bit(2, swizzle)  << 13)  |    // bit<12>(PA_value)
                (bit(1, swizzle)  << 12)  |    // bit<11>(PA_value)
                (bit(0, swizzle)  << 11)  |    // bit<10>(PA_value)
                (bit(4, swizzle)  << 10)  |    // bit<14>(PA_value)
                (bit(8, PA_value) << 9)         |
                (bit(3, swizzle)  << 8)   |    // bit<13>(PA_value)
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
				0;

			amap->lower = temp;
			return;
		}

		void ReverseCommonCalcPAKSParts8(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;
			// Galois Swizzle
			const int num_swizzle_bits = 32;
			uint32_t galois[32] =
				{25, 9, 2, 20, 8, 16, 23, 7, 6, 26, 15, 12, 18, 28, 25, 19, 30, 18, 8, 6, 5, 4, 28, 13, 3, 12, 21, 17, 1, 7, 28, 0};
				
			uint64_t upper_address = PA_value >> 9;
			// generate swizzle
			uint32_t swizzle = 0;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(15, PA_value) << 15)       |
				(bit(9, PA_value) << 14)        |
				(bit(2, swizzle)  << 13)  |    // bit<12>(PA_value)
				(bit(1, swizzle)  << 12)  |    // bit<11>(PA_value)
				(bit(0, swizzle)  << 11)  |    // bit<10>(PA_value)
				(bit(4, swizzle)  << 10)  |    // bit<14>(PA_value)
				(bit(8, PA_value) << 9)         |
				(bit(3, swizzle)  << 8)   |    // bit<13>(PA_value)
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
				0;
			amap->lower = temp;
			return;
		}

        void ReverseCommonCalcPAKSParts11(const AmapConf *conf, AddressMapV1 *amap);
		//void ReverseCommonCalcPAKSParts15(const AmapConf *conf, AddressMapV1 *amap);

        void ReverseCommonCalcPAKSParts9(const AmapConf *conf, AddressMapV1 *amap) {
            ReverseCommonCalcPAKSParts11(conf, amap);
        }
		void ReverseCommonCalcPAKSParts10(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;
			// galois swizzle
			const int num_swizzle_bits = 32;
			uint32_t galois[32] =
			    { 27, 63, 34, 54, 8, 50, 32, 38, 31, 56, 11, 24, 55, 45, 44, 51, 37, 6, 13, 61, 58, 53, 25, 12, 19, 36, 28, 23, 62, 39, 21, 0 };

			uint64_t upper_address = PA_value >> 9;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(9, PA_value) << 15)        |
				(bit(5, swizzle) << 14)         |    // bit<15>(PA_value)
				(bit(4, swizzle) << 13)         |    // bit<14>(PA_value)
				(bit(3, swizzle) << 12)         |    // bit<13>(PA_value)
				(bit(2, swizzle) << 11)         |    // bit<12>(PA_value)
				(bit(1, swizzle) << 10)         |    // bit<11>(PA_value)
				(bit(8, PA_value) << 9)         |
				(bit(0, swizzle) << 8)          |    // bit<10>(PA_value)
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
				0;
			amap->lower = temp;
			return;
		}

		void ReverseCommonCalcPAKSParts11(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;
			// galois swizzle
			const int num_swizzle_bits = 32;
			uint32_t galois[32] =
				{40, 9, 27, 45, 8, 16, 32, 62, 11, 57, 59, 30, 26, 22, 23, 29, 39, 14, 55, 47, 12, 13, 6, 44, 49, 37, 38, 28, 43, 19, 35, 0};
			uint64_t upper_address = PA_value >> 9;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(9, PA_value) << 15)        |
				(bit(2, swizzle)  << 14)  |    // bit<12>(PA_value)
				(bit(1, swizzle)  << 13)  |    // bit<11>(PA_value)
				(bit(0, swizzle)  << 12)  |    // bit<10>(PA_value)
				(bit(5, swizzle)  << 11)  |    // bit<15>(PA_value)
				(bit(4, swizzle)  << 10)  |    // bit<14>(PA_value)
				(bit(8, PA_value) << 9)         |
				(bit(3, swizzle)  << 8)   |    // bit<13>(PA_value)
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
				0;
			amap->lower = temp;
			return;
		}

		void ReverseCommonCalcPAKSParts12(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;
			// galois swizzle
			const int num_swizzle_bits = 32;
			uint32_t galois[32] =
				{15, 9, 43, 63, 8, 59, 32, 21, 46, 3, 28, 18, 11, 12, 60, 42, 53, 51, 62, 24, 41, 59, 55, 36, 56, 22, 58, 31, 5, 57, 61, 0};

			uint64_t upper_address = PA_value >> 9;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(9, PA_value) << 15)        |
				(bit(2, swizzle)  << 14)  |    // bit<12>(PA_value)
				(bit(1, swizzle)  << 13)  |    // bit<11>(PA_value)
				(bit(0, swizzle)  << 12)  |    // bit<10>(PA_value)
				(bit(5, swizzle)  << 11)  |    // bit<15>(PA_value)
				(bit(4, swizzle)  << 10)  |    // bit<14>(PA_value)
				(bit(8, PA_value) << 9)         |
				(bit(3, swizzle)  << 8)   |    // bit<13>(PA_value)
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
				0;
			amap->lower = temp;
			return;
		}

		void ReverseCommonCalcPAKSParts16(const AmapConf *conf, AddressMapV1 *amap);

        void ReverseCommonCalcPAKSParts14(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // Galois Swizzle
            const int num_swizzle_bits = 32;

            uint32_t galois[32] =
			    { 6, 1, 55, 36, 10, 53, 32, 45, 30, 42, 27, 57, 24, 15, 63, 37, 53, 11, 56, 20, 23, 58, 34, 51, 26, 54, 62, 22, 39, 31, 50, 0 };

            uint64_t upper_address = PA_value >> 9;
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i) {
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
            }

            temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(16, PA_value) << 16)       |
                (bit(9, PA_value) << 15)        |
                (bit(5, swizzle)  << 14)        |    // bit<15>(PA_value)
				(bit(4, swizzle) << 13)         |    // bit<14>(PA_value)
				(bit(0, swizzle) << 12)         |    // bit<10>(PA_value)
				(bit(3, swizzle) << 11)         |    // bit<13>(PA_value)
				(bit(2, swizzle) << 10)         |    // bit<12>(PA_value)
				(bit(8, PA_value) << 9)         |
				(bit(1, swizzle) << 8)          |    // bit<11>(PA_value)
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;
            amap->lower = temp;
            return;
        }
		//void ReverseCommonCalcPAKSParts15(const AmapConf *conf, AddressMapV1 *amap) {
		//		ReverseCommonCalcPAKSParts16(conf, amap);
		//}

		void ReverseCommonCalcPAKSParts16(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;
			// Galois Swizzle
			const int num_swizzle_bits = 32;

			uint32_t galois[32] =
				{51, 1, 18, 37, 8, 16, 32, 46, 57, 39, 27, 21, 24, 48, 33, 36, 7, 44, 60, 30, 49, 61, 25, 28, 34, 23, 9, 31, 59, 11, 53, 0};

			uint64_t upper_address = PA_value >> 9;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16)       |
				(bit(9, PA_value) << 15)        |
				(bit(3, swizzle)  << 14)  |    // bit<13>(PA_value)
				(bit(2, swizzle)  << 13)  |    // bit<12>(PA_value)
				(bit(0, swizzle)  << 12)  |    // bit<10>(PA_value)
				(bit(1, swizzle)  << 11)  |    // bit<11>(PA_value)
				(bit(5, swizzle)  << 10)  |    // bit<15>(PA_value)
				(bit(8, PA_value) << 9)         |
				(bit(4, swizzle)  << 8)   |    // bit<14>(PA_value)
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
				0;
			amap->lower = temp;
			return;
		}

        void ReverseCommonCalcPAKSParts18(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // Galois Swizzle
            const int num_swizzle_bits = 32;

            uint32_t galois[32] =
			    { 6, 1, 10, 36, 61, 53, 32, 64, 117, 40, 66, 118, 96, 30, 39, 63, 103, 44, 79, 62, 33, 109, 23, 21, 65, 121, 31, 119, 112, 113, 60, 0 };

            uint64_t upper_address = PA_value >> 9;
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i) {
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
            }

            temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(9, PA_value) << 16)        |
				(bit(6, swizzle) << 15)         |    // bit<16>(PA_value)
				(bit(5, swizzle) << 14)         |    // bit<15>(PA_value)
				(bit(4, swizzle) << 13)         |    // bit<14>(PA_value)
				(bit(0, swizzle) << 12)         |    // bit<10>(PA_value)
				(bit(3, swizzle) << 11)         |    // bit<13>(PA_value)
				(bit(2, swizzle) << 10)         |    // bit<12>(PA_value)
				(bit(8, PA_value) << 9)         |
				(bit(1, swizzle) << 8)          |    // bit<11>(PA_value)
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;
            amap->lower = temp;
            return;
        }

        void ReverseCommonCalcPAKSParts20(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // Galois Swizzle
            const int num_swizzle_bits = 32;

            uint32_t galois[32] =
                {17, 17, 59, 127, 8, 16, 32, 123, 97, 95, 13, 99, 35, 87, 14, 21, 49, 121, 12, 24, 106, 39, 18, 61, 82, 67, 96, 5, 7, 81, 93, 0};

            uint64_t upper_address = PA_value >> 9;
            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i) {
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
            }

            temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(9, PA_value) << 16)        |
                (bit(3, swizzle)  << 15)  |    // bit<13>(PA_value)
                (bit(2, swizzle)  << 14)  |    // bit<12>(PA_value)
                (bit(1, swizzle)  << 13)  |    // bit<11>(PA_value)
                (bit(0, swizzle)  << 12)  |    // bit<10>(PA_value)
                (bit(6, swizzle)  << 11)  |    // bit<16>(PA_value)
                (bit(5, swizzle)  << 10)  |    // bit<15>(PA_value)
                (bit(8, PA_value) << 9)         |
                (bit(4, swizzle)  << 8)   |    // bit<14>(PA_value)
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;
            amap->lower = temp;
            return;
        }

		void ReverseCommonCalcPAKSParts22(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;
			// Galois Swizzle
			const int num_swizzle_bits = 32;

			uint32_t galois[32] =
                {56, 17, 66, 4, 61, 16, 36, 64, 39, 72, 28, 95, 38, 71, 103, 120, 112, 122, 24, 97, 90, 108, 99, 93, 22, 115, 27, 98, 33, 11, 53, 0};

				//{121, 17, 66, 4, 40, 16, 32, 64, 101, 69, 13, 85, 58, 96, 99, 34, 71, 109, 12, 55, 11, 65, 116, 33, 111, 108, 114, 74, 48, 62, 104, 0};

			uint64_t upper_address = PA_value >> 9;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(9, PA_value) << 16)        |
				(bit(2, swizzle)  << 15)  |    // bit<12>(PA_value)
				(bit(1, swizzle)  << 14)  |    // bit<11>(PA_value)
				(bit(3, swizzle)  << 13)  |    // bit<13>(PA_value)
				(bit(0, swizzle)  << 12)  |    // bit<10>(PA_value)
				(bit(6, swizzle)  << 11)  |    // bit<16>(PA_value)
				(bit(5, swizzle)  << 10)  |    // bit<15>(PA_value)
				(bit(8, PA_value) << 9)         |
				(bit(4, swizzle)  << 8)   |    // bit<14>(PA_value)
				(bit(7, PA_value) << 7)         |
				(bit(6, PA_value) << 6)         |
				(bit(5, PA_value) << 5)         |
				(bit(4, PA_value) << 4)         |
				(bit(3, PA_value) << 3)         |
				(bit(2, PA_value) << 2)         |
				(bit(1, PA_value) << 1)         |
				(bit(0, PA_value) << 0)         |
				0;
			amap->lower = temp;
			return;
		}

		void ReverseCommonCalcPAKSParts24(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;
			// Galois Swizzle
			const int num_swizzle_bits = 32;

				uint32_t galois[32] =
                    {116, 17, 51, 119, 25, 16, 57, 115, 44, 52, 117, 58, 113, 124, 19, 33, 29, 18, 70, 66, 27, 109, 108, 36, 39, 49, 88, 63, 73, 72, 45, 0};

			uint64_t upper_address = PA_value >> 9;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
                (bit(9, PA_value) << 16)        |
                (bit(3, swizzle)  << 15)  |    // bit<13>(PA_value)
                (bit(2, swizzle)  << 14)  |    // bit<12>(PA_value)
                (bit(1, swizzle)  << 13)  |    // bit<11>(PA_value)
                (bit(0, swizzle)  << 12)  |    // bit<10>(PA_value)
                (bit(6, swizzle)  << 11)  |    // bit<16>(PA_value)
                (bit(5, swizzle)  << 10)  |    // bit<15>(PA_value)
                (bit(8, PA_value) << 9)         |
                (bit(4, swizzle)  << 8)   |    // bit<14>(PA_value)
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

        void ReverseCommonCalcPAKSParts32(const AmapConf *conf, AddressMapV1 *amap) {
            uint64_t PA_value = amap->paks;
            uint64_t temp = 0;
            // Galois Swizzle
            const int num_swizzle_bits = 50;

            if (conf->numXbarL2Slices == 6) {
                uint32_t galois[num_swizzle_bits] =
                    {82, 163, 4, 90, 188, 223, 165, 172, 190, 155, 47, 226, 251, 192, 138, 210, 111, 171, 198, 195, 119, 79, 224, 207, 110, 136, 221, 220, 222, 213, 80, 204, 100, 211, 159, 250, 38, 126, 246, 96, 227, 0};

            uint64_t upper_address = PA_value >> 9;

            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i) {
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
            }
            temp = 
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(0, swizzle)  << 16)  |    // bit<9>(PA_value)
                (bit(7, swizzle)  << 15)  |    // bit<16>(PA_value)
                (bit(6, swizzle)  << 14)  |    // bit<15>(PA_value)
                (bit(5, swizzle)  << 13)  |    // bit<14>(PA_value)
                (bit(1, swizzle)  << 12)  |    // bit<10>(PA_value)
                (bit(4, swizzle)  << 11)  |    // bit<13>(PA_value)
                (bit(3, swizzle)  << 10)  |    // bit<12>(PA_value)
                (bit(8, PA_value) << 9)         |
                (bit(2, swizzle)  << 8)   |    // bit<11>(PA_value)
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;
        }
            else {

            switch(conf->amapExperiment) {
            case 0:
                {
				uint32_t galois[32] =
                    {116, 17, 51, 119, 25, 16, 57, 115, 44, 52, 117, 58, 113, 124, 19, 33, 29, 18, 70, 66, 27, 109, 108, 36, 39, 49, 88, 63, 73, 72, 45, 0};

			uint64_t upper_address = PA_value >> 9;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
                (bit(9, PA_value) << 16)        |
                (bit(3, swizzle)  << 15)  |    // bit<13>(PA_value)
                (bit(2, swizzle)  << 14)  |    // bit<12>(PA_value)
                (bit(1, swizzle)  << 13)  |    // bit<11>(PA_value)
                (bit(0, swizzle)  << 12)  |    // bit<10>(PA_value)
                (bit(6, swizzle)  << 11)  |    // bit<16>(PA_value)
                (bit(5, swizzle)  << 10)  |    // bit<15>(PA_value)
                (bit(8, PA_value) << 9)         |
                (bit(4, swizzle)  << 8)   |    // bit<14>(PA_value)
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
            break;
                }

            case 3: // 16MB uGPU interleave
                {
                uint32_t galois[32] =
                    {116, 17, 51, 119, 25, 16, 57, 115, 44, 52, 117, 58, 113, 124, 19, 33, 29, 18, 70, 66, 27, 109, 108, 36, 39, 49, 88, 63, 73, 72, 45, 0};
                //       {19, 127, 42, 110, 119, 16, 32, 106, 107, 78, 96, 118, 41, 77, 101, 83, 112, 91, 98, 108, 115, 70, 46, 43, 44, 82, 117, 116, 111, 86, 121, 0};

            // Swap 16MB uGPU bit back to its place
                uint64_t value =
                (bits(PA_MSB, 25, PA_value) << 25) |
                (bit(10, PA_value) << 24)          |
                (bits(23, 11, PA_value) << 11)     |
                (bit(24, PA_value) << 10)          |
                (bits(9, 0, PA_value) << 0)        |
                0;

            // Put bits back where they were before reverse swizzle
            uint64_t upper_address = value >> 9;

            // generate swizzle
            uint64_t swizzle = 0;
            int i = 0;
            for (i = 0; i < num_swizzle_bits; ++i) {
                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
            }
            temp = 
                (bits(PA_MSB, 17, value) << 17) |
                (bit(9, value) << 16)        |
                (bit(3, swizzle)  << 15)  |    // bit<13>(PA_value)
                (bit(2, swizzle)  << 14)  |    // bit<12>(PA_value)
                (bit(1, swizzle)  << 13)  |    // bit<11>(PA_value)
                (bit(0, swizzle)  << 12)  |    // bit<10>(PA_value)
                (bit(6, swizzle)  << 11)  |    // bit<16>(PA_value)
                (bit(5, swizzle)  << 10)  |    // bit<15>(PA_value)
                (bit(8, value) << 9)         |
                (bit(4, swizzle)  << 8)   |    // bit<14>(PA_value)
                (bit(7, value) << 7)         |
                (bit(6, value) << 6)         |
                (bit(5, value) << 5)         |
                (bit(4, value) << 4)         |
                (bit(3, value) << 3)         |
                (bit(2, value) << 2)         |
                (bit(1, value) << 1)         |
                (bit(0, value) << 0)         |
                0;
            break;
                }
            }
        
        }

            amap->lower = temp;
            return;
        }

		void getFBConfParamsLitter(const AmapConf *conf, AddressMapV1 *amap) {
			amap->dramBankBits = conf->dramBankBits;
			amap->pseudoChannelBits = conf->pseudoChannelBits;
			amap->colBitsAboveBit8 = conf->dramColBitsAbove8;
		}

		void reversepaks_lower_pitchlinear(AddressMapV1 *amap) {
			amap->pa = (bits(PA_MSB, 10, amap->lower) << 10) |
				(bit(8, amap->lower) << 9) |
				(bit(9, amap->lower) << 8) |
				bits(7, 0, amap->lower);
		}

        void transPA2Gpc(const AmapConf *conf, AddressMapV1 *amap) {
            transPA2Padr(conf, amap);
            computeGnicPort(conf, amap);
            computeGpc(conf, amap);
        }

		//void transPA2Paks(const AmapConf *conf, AddressMapV1 *amap) {
		//    computePAKS(conf, amap);
		//    computeQRO(conf, amap);
		//}

		void transXbar2Paks(const AmapConf *conf, AddressMapV1 *amap) {
            // Note transPAdr2PA will do 4 slice reverse mapping even for 6 slice!!!!!!
            // We will use this function to accept any reverse mapping requests from raw address so that we can do 6 slice to 4 slice reverse mapping here
			transPadr2PA(conf, amap);
		}

        void transL32Pa(const AmapConf *conf, AddressMapV1 *amap) {
            // Since L3 is 4 slice, we could directly use the 4 slice reverse function.
            transPadr2PA(conf, amap);
        }

		void reversePAKS2PA(const AmapConf *conf, AddressMapV1 *amap) {
			amap->pa = 0;
			//AMAP_INFO_TAG PRINTF(("--------numpartitions=%d\n", conf->numPartitions));

			switch (amap->pteKind) {
			case PTE_KIND_PITCH:
			case PTE_KIND_BLOCKLINEAR_GENERIC:
			case PTE_KIND_BLOCKLINEAR_Z64:
			case PTE_KIND_PITCH_NO_SWIZZLE:
			case PTE_KIND_INVALID:
				switch (amap->pageSize) {
				case PAGESIZE_4K:
				case PAGESIZE_64K:
				case PAGESIZE_128K:
					if ((conf->numXbarL2Slices == 4) || (conf->numXbarL2Slices == 6)) {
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
                            ReverseCommonCalcPAKSParts11(conf, amap);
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
						//case 13:
						//	ReverseCommonCalcPAKSParts13(conf, amap);
						//	break;
                        case 14:
                            ReverseCommonCalcPAKSParts14(conf, amap);
                            break;
						//case 15:
						//	ReverseCommonCalcPAKSParts15(conf, amap);
						//	break;
						case 16:
							ReverseCommonCalcPAKSParts16(conf, amap);
							break;
                        //case 17:
                        case 18:
                        //case 19:
                            ReverseCommonCalcPAKSParts18(conf, amap);
                            break;
						case 20:
						//case 21:
							ReverseCommonCalcPAKSParts20(conf, amap);
							break;
						case 22:
						//case 23:
							ReverseCommonCalcPAKSParts22(conf, amap);
							break;
						case 24:
							ReverseCommonCalcPAKSParts32(conf, amap);
							break;
                        case 32:
                            ReverseCommonCalcPAKSParts32(conf, amap);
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
							ReverseCommonCalcPAKSParts2(conf, amap);
							//                            ReverseCommonCalcPAKSParts6(conf, amap);
							break;
						case 4:
							ReverseCommonCalcPAKSParts2(conf, amap);
							break;
						case 5:
						   ReverseCommonCalcPAKSParts5slice2(conf, amap);
						   break;
						case 6:
						   ReverseCommonCalcPAKSParts6slice2(conf, amap);
						   break;
						case 7:
							ReverseCommonCalcPAKSParts3(conf, amap);
							break;
						case 8:
							ReverseCommonCalcPAKSParts4(conf, amap);
							break;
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
						//case 13:
						//	ReverseCommonCalcPAKSParts6(conf, amap);
						//	break;
                        case 14:
						//case 15:
                            ReverseCommonCalcPAKSParts7(conf, amap);
						//	break;
						case 16:
						//case 17:
                        case 18:
						//case 19:
						case 20:
						//case 21:
						case 22:
						//case 23:
							ReverseCommonCalcPAKSParts8(conf, amap);
							break;
						case 24:
							ReverseCommonCalcPAKSParts16(conf, amap);
							break;
                        case 32:
                            ReverseCommonCalcPAKSParts16(conf, amap);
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

			if (amap->pteKind == PTE_KIND_BLOCKLINEAR_Z64) {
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

        uint64_t getStartingPAForAliasing(const AmapConf * conf, AddressMapV1 *amap, uint64_t * endOfSwizid) {
            uint64_t pa = (uint64_t)(-1);
            *endOfSwizid = (uint64_t)(-1);
            AmapConf tmpConf = *conf;

            switch (amap->swizid) {
            case 0:
            case 1:
            case 2:
                break;
            case 3:
            case 4:
            case 5:
            case 6:
                // swizid 3/4/5/6 will use 6 LTC, 4 slice mapping
                tmpConf.numPartitions = conf->numPartitions / 4;
                tmpConf.numXbarL2Slices = 4;
                tmpConf.numSlicesFS /= 2;
                if ((amap->aperture == APERTURE_LOCAL) && (amap->pteKind != PTE_KIND_INVALID)) {
                    pa = (conf->bottomAddr << 16);
                    pa += (getSizeOfPartitionedMemory(conf) / 4) * (amap->swizid - 3);
                    // offsetting the pa down for aliasing regions for slice FS.
                    uint64_t baseOfAliasPerPartition = ((uint64_t(conf->M) * (tmpConf.numPartitions * tmpConf.numXbarL2Slices - tmpConf.numSlicesFS)) >> 1) << 13;
                    pa += baseOfAliasPerPartition;
                    *endOfSwizid = (conf->bottomAddr << 16);
                    *endOfSwizid += (getSizeOfPartitionedMemory(conf) / 4) * (amap->swizid - 2) - 1;
                }
                break;
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
                // rest swizid will use 6 LTC, 2 slice mapping
                tmpConf.numPartitions = conf->numPartitions / 4;
                tmpConf.numXbarL2Slices = 2;
                tmpConf.numSlicesFS /= 2;
                if ((amap->aperture == APERTURE_LOCAL) && (amap->pteKind != PTE_KIND_INVALID)) {
                    pa = (conf->bottomAddr << 16);
                    pa += (getSizeOfPartitionedMemory(conf) / 8) * (amap->swizid - 7);
                    // offsetting the pa down for aliasing regions for slice FS.
                    uint64_t baseOfAliasPerPartition = ((uint64_t(conf->M) * (tmpConf.numPartitions * tmpConf.numXbarL2Slices - tmpConf.numSlicesFS)) >> 1) << 13;
                    pa += baseOfAliasPerPartition;
                    *endOfSwizid = (conf->bottomAddr << 16);
                    *endOfSwizid += (getSizeOfPartitionedMemory(conf) / 8) * (amap->swizid - 6) - 1;
                }
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of swizids: %d\n", amap->swizid);
                AMAP_ASSERT(0);
                break;
            }
            return pa;
        }

		void transPA2Padr(const AmapConf *conf, AddressMapV1 *amap) {
#ifdef NV_LITTER_MMU_SUPPORTS_PAGE_TABLE_V3 
			uint64_t AddrBypass = amap->pa >> PA_BYPASS_ADDRESS_SHIFT; // take bits 51:40 of SPA and assign them to raw address 42:31
			amap->pa &= ~(~0ULL << PA_BYPASS_ADDRESS_SHIFT);
#endif
			getSwizidFromPhysicalAddress(conf, amap);
			AmapConf tmpConf = *conf;
			AddressMapV1 tmpAmap = *amap; // keep fields (PA) that we don't want to modify during calculation
			
			// Modify PA so it will be in the linear local view of SMC partition
            amap->alias_padr = -1;
			switch (amap->swizid) {
			case 0:
				// Full GPU nothing to change
				break;
			case 1:
			case 2:
				// swizid 1/2 will use 12 LTC, 4 slice mapping
				tmpConf.numPartitions = conf->numPartitions / 2;
				tmpConf.numXbarL2Slices = 4;
				tmpConf.numSlicesFS /= 2;
				if ((amap->aperture == APERTURE_LOCAL) && (amap->pteKind != PTE_KIND_INVALID)) {
					amap->pa -= (conf->bottomAddr << 16);
					amap->pa -= ((getSizeOfPartitionedMemory(conf) / 2) * (amap->swizid - 1));
				}
				break;
			case 3:
			case 4:
			case 5:
			case 6:
				// swizid 3/4/5/6 will use 6 LTC, 4 slice mapping
				tmpConf.numPartitions = conf->numPartitions / 4;
				tmpConf.numXbarL2Slices = 4;
				tmpConf.numSlicesFS /= 2;
				if ((amap->aperture == APERTURE_LOCAL) && (amap->pteKind != PTE_KIND_INVALID)) {
					amap->pa -= (conf->bottomAddr << 16);
					amap->pa -= (getSizeOfPartitionedMemory(conf) / 4) * (amap->swizid - 3);
                    // offsetting the pa down for aliasing regions for slice FS.
                    uint64_t baseOfAliasPerPartition = ((uint64_t(conf->M) * (tmpConf.numPartitions * tmpConf.numXbarL2Slices - tmpConf.numSlicesFS)) >> 1) << 13;
                    if (amap->pa >= baseOfAliasPerPartition) {
                        amap->alias_padr = amap->pa;
                        amap->pa -= baseOfAliasPerPartition;
                        // It should not be larger than 1/8 partition size.
                        AMAP_ASSERT(amap->pa < (getSizeOfPartitionedMemory(conf) / 4 / 8));
                    }
				}
				break;
			case 7:
			case 8:
			case 9:
			case 10:
			case 11:
			case 12:
			case 13:
			case 14:
				// rest swizid will use 6 LTC, 2 slice mapping
				tmpConf.numPartitions = conf->numPartitions / 4;
				tmpConf.numXbarL2Slices = 2;
				tmpConf.numSlicesFS /= 2;
				if ((amap->aperture == APERTURE_LOCAL) && (amap->pteKind != PTE_KIND_INVALID)) {
					amap->pa -= (conf->bottomAddr << 16);
					amap->pa -= (getSizeOfPartitionedMemory(conf) / 8) * (amap->swizid - 7);
                    // offsetting the pa down for aliasing regions for slice FS.
                    uint64_t baseOfAliasPerPartition = ((uint64_t(conf->M) * (tmpConf.numPartitions * tmpConf.numXbarL2Slices - tmpConf.numSlicesFS)) >> 1) << 13;
                    if (amap->pa >= baseOfAliasPerPartition) {
                        amap->alias_padr = amap->pa;
                        amap->pa -= baseOfAliasPerPartition;
                        // It should not be larger than 1/8 partition size.
                        AMAP_ASSERT(amap->pa < (getSizeOfPartitionedMemory(conf) / 4 / 8));
                    }
				}
				break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of swizids: %d\n", amap->swizid);
				AMAP_ASSERT(0);
				break;
			}

			computePartitionInterleave(&tmpConf);
			computePAKS(&tmpConf, amap);
			computeQRO(&tmpConf, amap);
			computePart(&tmpConf, amap);
            computeuGpu(&tmpConf, amap);
			computeL2Slice(&tmpConf, amap);
			// After getting the Per SMC padr and l2addrin, we need to add back the bottom so padr will inearly grow
			if ((amap->swizid != 0) && ((amap->aperture == APERTURE_LOCAL) && (amap->pteKind != PTE_KIND_INVALID))) {
				amap->padr += conf->revBottomAddr;
				amap->l2addrin += (conf->revBottomAddr << 7);
			}
			// move to the end of function when we recover the bypass bits for 52b PA support
			//computeAmapL2Address(&tmpConf, amap);

			// Fix the Parition and Slice id based on swizid
			switch (amap->swizid) {
			case 0:
				// Full GPU nothing to change
				break;

				// swizid 1/2 will use 12 LTC, 4 slice mapping
				// with uGPU, swizid 1 will get all the even FBPs and swizid 2 will get all odd FBPs
			case 1:
				amap->partition = ((amap->partition >> 1) << 2) | (amap->partition & 1);
				break;
			case 2:
				amap->partition = ((amap->partition >> 1) << 2) | 2 | (amap->partition & 1);
                // for 22 LTC config at 1/2 SMC, the above equation will give a LTC id 22 which is wrong and we need to fix it.
                if ((conf->numPartitions == 22) && (amap->partition == 22)) {
                    amap->partition = 21;
                }
				break;

				// with uGPU, swizid 3/4 will get all the even FBPs and swizid 5/6 will get all odd FBPs
				// 6 LTC mapping
			case 3:
				amap->partition = amap->partition << 2;
				break;
			case 4:
				amap->partition = (amap->partition << 2) | 1;
				break;
			case 5:
				amap->partition = (amap->partition << 2) | 2;
				break;
			case 6:
				amap->partition = (amap->partition << 2) | 3;
				break;

				// rest swizid will use 6 LTC, 2 slice mapping
				// with uGPU, swizid 7/8/9/10 will get all the even FBPs and swizid 11/12/13/14 will get all odd FBPs
				// 7/9 will have slice 0/1 and 8/10 will have slice 2/3
			case 7:
				amap->partition = amap->partition << 2;
				break;
			case 8:
				amap->partition = (amap->partition << 2);
				amap->slice = amap->slice | 2;
				break;
			case 9:
				amap->partition = (amap->partition << 2) | 1;
				break;
			case 10:
				amap->partition = (amap->partition << 2) | 1;
				amap->slice = amap->slice | 2;
				break;

			case 11:
				amap->partition = (amap->partition << 2) | 2;
				break;
			case 12:
				amap->partition = (amap->partition << 2) | 2;
				amap->slice = amap->slice | 2;
				break;
			case 13:
				amap->partition = (amap->partition << 2) | 3;
				break;
			case 14:
				amap->partition = (amap->partition << 2) | 3;
				amap->slice = amap->slice | 2;
				break;

			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of swizids: %d\n", amap->swizid);
				AMAP_ASSERT(0);
				break;
			}

			// recover changed PA
			amap->pa = tmpAmap.pa;

#ifdef NV_LITTER_MMU_SUPPORTS_PAGE_TABLE_V3 
			if (amap->aperture != APERTURE_LOCAL) {
				amap->pa |= AddrBypass << PA_BYPASS_ADDRESS_SHIFT; //Restore the bypass address bits
				amap->padr |= AddrBypass << PADR_BYPASS_ADDRESS_SHIFT; // take bits 51:40 of SPA and assign them to raw address 42:31
			}
#endif
			computeAmapL2Address(&tmpConf, amap);
		}

        void transPA2L3(const AmapConf *conf, AddressMapV1 *amap) {
            transPA2Padr(conf, amap);
            computeAmapL3Address(conf, amap);
        }

		void transPA2RBC(const AmapConf *conf, AddressMapV1 *amap) {
			transPA2Padr(conf, amap);
			//getSwizidFromPhysicalAddress(conf, amap);
			//AmapConf tmpConf = *conf;

			//switch (amap->swizid) {
			//case 0:
			//    // Full GPU nothing to change
			//    break;
			//case 1:
			//case 2:
			//    // swizid 1/2 will use 12 LTC, 4 slice mapping
			//    tmpConf.numPartitions = conf->numPartitions / 2;
			//    tmpConf.numXbarL2Slices = 4;
			//    break;
			//case 3:
			//case 4:
			//case 5:
			//case 6:
			//    // swizid 3/4/5/6 will use 6 LTC, 4 slice mapping
			//    tmpConf.numPartitions = conf->numPartitions / 4;
			//    tmpConf.numXbarL2Slices = 4;
			//    break;
			//case 7:
			//case 8:
			//case 9:
			//case 10:
			//case 11:
			//case 12:
			//case 13:
			//case 14:
			//    // rest swizid will use 6 LTC, 2 slice mapping
			//    tmpConf.numPartitions = conf->numPartitions / 4;
			//    tmpConf.numXbarL2Slices = 2;
			//    break;
			//default:
			//    PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of swizids: %d\n", amap->swizid);
			//    AMAP_ASSERT(0);
			//    break;
			//}
			transPadr2RBC(conf, amap);
			debugAmap(conf, amap);
		}

		void transPadr2PA(const AmapConf *conf, AddressMapV1 *amap) {
#ifdef NV_LITTER_MMU_SUPPORTS_PAGE_TABLE_V3 
			uint64_t bypassAddr = amap->padr >> PADR_BYPASS_ADDRESS_SHIFT;
			amap->padr &= ~(~0ULL << PADR_BYPASS_ADDRESS_SHIFT);
#endif
			getSwizidFromL2Location(conf, amap);
			AmapConf tmpConf = *conf;
			AddressMapV1 tmpAmap = *amap; // keep fields (raw address) that we don't want to modify during calculation

										  // We need to remove the bottom padr for none 0 swizid so that we can do reverse mapping within the SMC container
			if ((amap->swizid != 0) && ((amap->aperture == APERTURE_LOCAL) && (amap->pteKind != PTE_KIND_INVALID))) {
				amap->padr -= conf->revBottomAddr;
			}

			switch (amap->swizid) {
			case 0:
				// Full GPU nothing to change
				break;
			case 1:
			case 2: {
				// swizid 1/2 will use 12 LTC, 4 slice mapping
                // reverse the monidifaction in the forward mapping
                if ((conf->numPartitions == 22) && (amap->partition == 21)) {
                    amap->partition = 22;
                }
				tmpConf.numPartitions = conf->numPartitions / 2;
				tmpConf.numXbarL2Slices = 4;
				tmpConf.numSlicesFS /= 2;
				uint32_t tmpLTC = amap->partition / 2;
				tmpLTC /= 2;
				amap->partition = tmpLTC * 2 + (amap->partition % 2);
				//amap->partition = amap->partition >> 1;
				break;
			}
			case 3:
			case 4:
			case 5:
			case 6: {
				// swizid 3/4/5/6 will use 6 LTC, 4 slice mapping
				tmpConf.numPartitions = conf->numPartitions / 4;
				tmpConf.numXbarL2Slices = 4;
				tmpConf.numSlicesFS /= 2;
				/*
				uint32_t tmpLTC = (amap->partition / 2) % (conf->numPartitions / 4);
				tmpLTC /= 2;
				amap->partition = tmpLTC * 2 + (amap->partition % 2);
				*/
				amap->partition = amap->partition >> 2;
				break;
			}
			case 7:
			case 8:
			case 9:
			case 10:
			case 11:
			case 12:
			case 13:
			case 14: {
				// rest swizid will use 6 LTC, 2 slice mapping
				tmpConf.numPartitions = conf->numPartitions / 4;
				tmpConf.numXbarL2Slices = 2;
				tmpConf.numSlicesFS /= 2;
				/*
				uint32_t tmpLTC = (amap->partition / 2) % (conf->numPartitions / 4);
				tmpLTC /= 2;
				amap->partition = tmpLTC * 2 + (amap->partition % 2);
				*/

				amap->partition = amap->partition >> 2;
				amap->slice = amap->slice % 2;
				break;
			}
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of swizids: %d\n", amap->swizid);
				AMAP_ASSERT(0);
				break;
			}
			computePartitionInterleave(&tmpConf);
			reverseXbar2PAKS(&tmpConf, amap);
			// !!!Note for HSHUB p2n mapping for 3 HUBs: We can stop here to just recover PAKS, following code is not needed.
			reversePAKS2PA(&tmpConf, amap);

			// recover partition and slice
			amap->partition = tmpAmap.partition;
			amap->slice = tmpAmap.slice;

			// Add SMC partition PA offset to PA
			switch (amap->swizid) {
			case 0:
				// Full GPU nothing to change
				break;
			case 1:
			case 2:
				// swizid 1/2 will use 12 LTC, 4 slice mapping
				if ((amap->aperture == APERTURE_LOCAL) && (amap->pteKind != PTE_KIND_INVALID)) {
					amap->pa += (conf->bottomAddr << 16);
					amap->pa += ((getSizeOfPartitionedMemory(conf) / 2) * (amap->swizid - 1));
				}
				break;
			case 3:
			case 4:
			case 5:
			case 6:
				// swizid 3/4/5/6 will use 6 LTC, 4 slice mapping
				if ((amap->aperture == APERTURE_LOCAL) && (amap->pteKind != PTE_KIND_INVALID)) {
					amap->pa += (conf->bottomAddr << 16);
					amap->pa += (getSizeOfPartitionedMemory(conf) / 4) * (amap->swizid - 3);
				}
				break;
			case 7:
			case 8:
			case 9:
			case 10:
			case 11:
			case 12:
			case 13:
			case 14:
				// rest swizid will use 6 LTC, 2 slice mapping
				if ((amap->aperture == APERTURE_LOCAL) && (amap->pteKind != PTE_KIND_INVALID)) {
					amap->pa += (conf->bottomAddr << 16);
					amap->pa += (getSizeOfPartitionedMemory(conf) / 8) * (amap->swizid - 7);
				}
				break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of swizids: %d\n", amap->swizid);
				AMAP_ASSERT(0);
				break;
			}
#ifdef NV_LITTER_MMU_SUPPORTS_PAGE_TABLE_V3 
			if (amap->aperture != APERTURE_LOCAL) {
				amap->padr |= bypassAddr << PADR_BYPASS_ADDRESS_SHIFT; //Restore the bypass address bits
				amap->pa |= bypassAddr << PA_BYPASS_ADDRESS_SHIFT; // take bits 42:31 of raw address and assign them to SPA 51:40
			}
#endif
		}

		//void transSwizzleTrc(AmapConf *conf, AddressMapV1 *amap) {
		//    computeSwizzle(conf, amap);
		//}

		//void transPA2PadrTrc(const AmapConf *conf, AddressMapV1 *amap) {
		//    computePAKSTrc(conf, amap);
		//    computeQRO(conf, amap);
		//    computePart(conf, amap);
		//    computeL2Slice(conf, amap);
		//}

		void transRBC2PA(const AmapConf *conf, AddressMapV1 *amap) {
			//AMAP_INFO_TAG PRINTF(("----- transRBC2PA input param-----\n"));
			//debugAmap(conf, amap);
			transRBC2Padr(conf, amap);
			//AMAP_INFO_TAG PRINTF(("----- transRBC2PA 2 after rev RBC2Xbar-----\n"));
			//debugAmap(conf, amap);

			transPadr2PA(conf, amap);
			//AMAP_INFO_TAG PRINTF(("----- transRBC2PA 3 after transPadr2PA-----\n"));
			//debugAmap(conf, amap);
		}

		void transRamif2PA(const AmapConf *conf, AddressMapV1 *amap) {
			if (amap->aperture == APERTURE_LOCAL) {
				reverseRamif2RBSC(conf, amap);
				transRBC2PA(conf, amap);
			}
			else {
				amap->pa = amap->ramif;
			}
		}

		void transSlice2FBHubPort(const AmapConf *conf, AddressMapV1 *amap) {
			AMAP_ASSERT(conf->numFBHubPorts && "amaplib: FBHub ports not configured. Configure it first!\n");
			AMAP_ASSERT(conf->numFBHubPorts == 4 && "amaplib: FBHub ports should be 4!\n");
			//amap->fbHubPort = amap->slice % conf->numFBHubPorts;
			switch (conf->numPartitions) {
			case 18:
			case 14:
			case 10:
				amap->fbHubPort = amap->slice;
				break;
            case 32:
			case 24:
			case 23:
			case 22:
			case 21:
			case 20:
			case 19:
			case 17:
                switch(conf->amapExperiment) {
                case 0:
                case 3:
                    amap->fbHubPort = (uint32_t)(bit(2, amap->partition) ^ (amap->slice & 2));
                    break;
                case 6:
                    amap->fbHubPort = (uint32_t) amap->slice;
                    break;
                default:
                    amap->fbHubPort = (uint32_t)(bit(2, amap->partition) ^ (amap->slice & 2));
                }
				break;
			case 15:
			case 13:
			case 12:
				amap->fbHubPort = (uint32_t)(bit(3, amap->partition) ^ bits(2, 1, amap->partition) ^ (bit(0, amap->partition) << 1));
				break;
			case 16:
				amap->fbHubPort = (uint32_t)(bit(1, amap->partition) ^ bits(3, 2, amap->partition));
				break;
			case 11:
			case 9:
			case 8:
			case 4:
				amap->fbHubPort = (uint32_t)(bits(1, 0, amap->partition) ^ bits(3, 2, amap->partition));
				break;
			case 7:
				amap->fbHubPort = (uint32_t)(bits(2, 1, amap->partition) ^ amap->slice);
				break;
			case 6:
			case 5:
				amap->fbHubPort = (uint32_t)(bits(2, 1, amap->partition) ^ (bit(0, amap->partition) << 1) ^ amap->slice);
				break;
			case 3:
				amap->fbHubPort = amap->slice ^ amap->partition;
				break;
			case 2:
			case 1:
				amap->fbHubPort = (amap->partition << 1) ^ amap->slice;
				break;
			}
			amap->fbpId = amap->slice;
		}

		void transFBHubPort2Slice(const AmapConf *conf, AddressMapV1 *amap) {
			AMAP_ASSERT(conf->numFBHubPorts && "amaplib: FBHub ports not configured. Configure it first!\n");
			amap->slice = amap->fbpId;
		}

        // Calculate HS hub select.  There are 1 to 3 HS Hubs to NVlink, and 1 to 2 HS Hubs to C2C.
        // https://confluence.nvidia.com/display/DMAH/Hopper-534%3A+5x+HSHUB
		void CalcDestFromPAKS(const AmapConf *conf, AddressMapV1 *amap) {
			switch (amap->nDest) {
            case 0:
                amap->indices = 0;
                break;
			case 1:
				amap->indices = 0;
				break;
			case 2:
				//{
				// will just use slice[0]
				transSlice2FBHubPort(conf, amap);
				amap->indices = amap->fbHubPort >> 1;
				//// Galois Swizzle       
				//// generate swizzle
				//// I apologize, but there's not much to do with so few bits.  You might think it's a joke.
				//const int num_swizzle_bits = 32;
				//uint32_t galois[num_swizzle_bits] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
				//uint64_t upper_address = amap->pa >> 8;
				//uint64_t swizzle = 0;
				//int i = 0;
				//for (i = 0; i < num_swizzle_bits; ++i) {
				//    swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
				//}
				//amap->indices = swizzle;
				//}
				break;
			case 3:
			{
				// will use the paks
				//amap->indices = ((amap->paks ^ (bits(16, 14, amap->paks) << 14)) >> 8) % 3;
				amap->indices = (((amap->paks >> 17 << 14) | bits(13, 0, amap->paks)) >> 8) % 3;
				//amap->indices = (amap->paks >> 8) % 3;
				//amap->indices = (amap->pa >> 8) % 3;
				//amap->indices = ((amap->padr << 4) | (amap->slice) | bits(1, 0, amap->partition) << 2);
				//            // Galois Swizzle       
				//            // generate swizzle
				//            // I apologize, but there's not much to do with so few bits.  You might think it's a joke.
				//            const int num_swizzle_bits = 32;
				//            uint32_t galois[num_swizzle_bits] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
				//            uint64_t upper_address = amap->pa >> 8;
				//            uint64_t swizzle = 0;
				//            int i = 0;
				//            for (i = 0; i < num_swizzle_bits; ++i) {
				//                swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
				//            }
				//amap->indices = (((upper_address >> 1) << 1) | swizzle) % 3;
			}
			break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of destinations: %d\n", amap->nDest);
				AMAP_ASSERT(0);
			}
		}

		void transPA2RAW(const AmapConf *conf, AddressMapV1 *amap, uint32_t l2bypassMode) {
			AmapConf tmpConf = *conf;
			if (l2bypassMode == 1) {
				AMAP_ASSERT((amap->aperture != APERTURE_LOCAL) && "amaplib: we can not use l2bypass mode on vidmem");
				tmpConf.numPartitions = 1;
				tmpConf.numXbarL2Slices = 4;
				// now we have different partition interleave values
				computePartitionInterleave(&tmpConf);
				amap->swizid = 0; // L2 bypass, force remote swizid to always 0;
			}
			else if (l2bypassMode == 2) {
				// we do not support l2bypass mode for ga100
				// pjaiswal: Disabling assert as debug builds fail. using mapPaToRawMMUV1 for HUB mapping as well
				//AMAP_ASSERT(0 && "amaplib:  we do not support l2bypass = 2");
                // GH100 using this for sm2sm mapping
				tmpConf.numPartitions = 1;
				tmpConf.numXbarL2Slices = 4;
				tmpConf.numSlicesFS = 0;
				computePartitionInterleave(&tmpConf);
				amap->swizid = 0; // L2 bypass, force remote swizid to always 0;
                tmpConf.secureTopAddr = 0; // disalbe SMC
			}
            else if (l2bypassMode == 3) {
                // Unified sysL2 mapping and peer nvlink HSHUB node mapping.
                // We use N LTC, 8 slice mapping. N will be number of active HSHUB nodes.
                // For sysL2, N == 2 for 16 slices and N == 1 for 8 slices.
                tmpConf.numPartitions = conf->numSysl2s;
                tmpConf.numXbarL2Slices = conf->numSysl2Slices;
                tmpConf.numSlicesFS = 0;
                if (conf->numSysl2Slices == 8) {
                    tmpConf.numXbarL2Slices = 4;
                    tmpConf.numPartitions *= 2;
                }
                // We can support SMC here so don't force any remote swizid
                computePartitionInterleave(&tmpConf);
            }

			transPA2Padr(&tmpConf, amap);
			// add the 3 HSHUB calc function here so we can get it out from the same MMU function.
			CalcDestFromPAKS(&tmpConf, amap);

            if (l2bypassMode == 3 && conf->numSysl2Slices == 8) {
                amap->slice += (amap->partition & 1) * 4;
                amap->partition /= 2;
            }

			switch (amap->partition) {
				// we use MMU hook path for sm2sm mapping so the node id can not be hub in that case
            case 0: amap->nodeId = (l2bypassMode == 3) ? ENUM_node_id_t_NODE_FBP_SYS_0 : (l2bypassMode == 2) ? 0 : (l2bypassMode == 1) ? ENUM_node_id_t_NODE_HUB_0 : ENUM_node_id_t_NODE_FBP_0; break;
			case 1: amap->nodeId = (l2bypassMode == 3) ? ENUM_node_id_t_NODE_FBP_SYS_1 : (l2bypassMode > 0) ? ENUM_node_id_t_NODE_HUB_1 : ENUM_node_id_t_NODE_FBP_1; break;
			case 2: amap->nodeId = (l2bypassMode == 3) ? ENUM_node_id_t_NODE_FBP_2 : (l2bypassMode > 0) ? ENUM_node_id_t_NODE_HUB_2 : ENUM_node_id_t_NODE_FBP_2; break;
			case 3: amap->nodeId = (l2bypassMode == 3) ? ENUM_node_id_t_NODE_FBP_3 : (l2bypassMode > 0) ? ENUM_node_id_t_NODE_HUB_3 : ENUM_node_id_t_NODE_FBP_3; break;
			case 4: amap->nodeId = (l2bypassMode == 3) ? ENUM_node_id_t_NODE_FBP_4 : ENUM_node_id_t_NODE_FBP_4; break;
			case 5: amap->nodeId = (l2bypassMode == 3) ? ENUM_node_id_t_NODE_FBP_5 : ENUM_node_id_t_NODE_FBP_5; break;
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
			case 16: amap->nodeId = ENUM_node_id_t_NODE_FBP_16; break;
			case 17: amap->nodeId = ENUM_node_id_t_NODE_FBP_17; break;
			case 18: amap->nodeId = ENUM_node_id_t_NODE_FBP_18; break;
			case 19: amap->nodeId = ENUM_node_id_t_NODE_FBP_19; break;
			case 20: amap->nodeId = ENUM_node_id_t_NODE_FBP_20; break;
			case 21: amap->nodeId = ENUM_node_id_t_NODE_FBP_21; break;
			case 22: amap->nodeId = ENUM_node_id_t_NODE_FBP_22; break;
			case 23: amap->nodeId = ENUM_node_id_t_NODE_FBP_23; break;
            case 24: amap->nodeId = ENUM_node_id_t_NODE_FBP_24; break;
            case 25: amap->nodeId = ENUM_node_id_t_NODE_FBP_25; break;
            case 26: amap->nodeId = ENUM_node_id_t_NODE_FBP_26; break;
            case 27: amap->nodeId = ENUM_node_id_t_NODE_FBP_27; break;
            case 28: amap->nodeId = ENUM_node_id_t_NODE_FBP_28; break;
            case 29: amap->nodeId = ENUM_node_id_t_NODE_FBP_29; break;
            case 30: amap->nodeId = ENUM_node_id_t_NODE_FBP_30; break;
            case 31: amap->nodeId = ENUM_node_id_t_NODE_FBP_31; break;
			default:
				AMAP_ASSERT(0 && "amaplib:  unexpected partition ID");
				break;
			}
		}

		void transRAW2PA(const AmapConf *conf, AddressMapV1 *amap, uint32_t l2bypassMode) {
			AmapConf tmpConf = *conf;
			if (l2bypassMode == 1) {
				AMAP_ASSERT((amap->aperture != APERTURE_LOCAL) && "amaplib: we can not use l2bypass mode on vidmem");
				tmpConf.numPartitions = 1;
				tmpConf.numXbarL2Slices = 4;
				computePartitionInterleave(&tmpConf);
				amap->swizid = 0; // L2 bypass, force remote swizid to always 0;
                amap->partition = amap->nodeId >> 1;
			}
			else if (l2bypassMode == 2) {
				// we do not support l2bypass mode for ga100
				//AMAP_ASSERT(0 && "amaplib:  we do not support l2bypass = 2");
				tmpConf.numPartitions = 1;
				tmpConf.numXbarL2Slices = 4;
				tmpConf.numSlicesFS = 0;
				computePartitionInterleave(&tmpConf);
				amap->swizid = 0; // L2 bypass, force remote swizid to always 0;
                amap->partition = amap->nodeId >> 1;
			}
            else if (l2bypassMode == 3) {
                // Unified sysL2 mapping and peer nvlink HSHUB node mapping.
                // We use N LTC, 8 slice mapping. N will be number of active HSHUB nodes.
                // For sysL2, N == 2 for 16 slices and N == 1 for 8 slices.
                tmpConf.numPartitions = conf->numSysl2s;
                tmpConf.numXbarL2Slices = conf->numSysl2Slices;
                tmpConf.numSlicesFS = 0;
                // We can support SMC here so don't force any remote swizid
                computePartitionInterleave(&tmpConf);
                amap->partition = amap->nodeId >> 1;
                amap->partition = amap->partition >= 30 ? amap->partition - 30 : amap->partition;
                if (conf->numSysl2Slices == 8) {
                    tmpConf.numXbarL2Slices = 4;
                    tmpConf.numPartitions *= 2;
                    amap->partition = (amap->partition * 2) + (amap->slice / 4);
                    amap->slice = amap->slice % 4;
                }
            }
            else {
                amap->partition = amap->nodeId >> 1;
            }
			transPadr2PA(&tmpConf, amap);
		}


		// Access Counters ghlit1 specific defines (Changes to //hw/nvgpu/manuals/pri_fb.ref must be reflected here!)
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
			amap->ECC_ERR_INJECTION_ADDR_EXT = 0;
			if (conf->numDRAMPseudoChannels == 2 && conf->is2PAsPerFB) {
				PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_COL, ((amap->column / 8) << 1)); // Bug 1596224
			}
			else {
				PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_COL, (amap->column / 8));
			}

			PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_PC, bit(0, amap->pseudoChannel));
			//uint64_t tmpRow = amap->row;
			//uint32_t tmpBank = amap->bank;
			//uint32_t tmpRank = 0;
			//if (conf->HBMRankEnable) {
			//  if (conf->numHBMBanks == 16) {
			//      tmpRank = (uint32_t)bit(0, amap->extBank);
			//  }
			//  else {
			//      tmpRank = (uint32_t)bit(3, amap->bank);
			//      tmpBank = (uint32_t)bits(2, 0, amap->bank);
			//  }
			//}
			PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_ROW, amap->row);
			PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_BANK, amap->bank);
			PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR_EXT, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_EXT_SID, amap->extBank);
			amap->ECC_CONTROL_WRITE_KILL_PTR0 = ((uint32_t)bits(2, 0, amap->column) * 32) | amap->EccErrInjection4BOffset;
            // set up the channel field for GH100
            if (conf->numDRAMPseudoChannels == 4 && conf->is2PAsPerFB) {
                //HBM3
                amap->channel = (amap->subPartition << 1) | (uint32_t)bit(1, amap->pseudoChannel);
            }
            else {
                amap->channel = amap->subPartition;
            }
		}

		//Todo Fix this function
		void transPA2ECCAddr(const AmapConf *conf, AddressMapV1 *amap) {
			transPA2RBC(conf, amap);
			if (bits(31, 5, amap->EccErrInjection4BOffset)) {
				PRINTF_ERROR(AMAP_ERROR_TAG "Offset larger than 4B: %d\n", amap->EccErrInjection4BOffset);
				AMAP_ASSERT(0);
			}

			uint32_t col_in_bits = (amap->column << 5) | amap->EccErrInjection4BOffset;
			uint32_t remove_pc_bits = 0;
			if (conf->numDRAMPseudoChannels == 2 && conf->is2PAsPerFB) {
				//HBM2 mode, handle the COL[5] bit specially
				//Insert a new bit as COL[5] and make it 0
				col_in_bits = ((col_in_bits >> 8) << 9) | (uint32_t)bits(7, 0, col_in_bits);
			}
			else if (conf->numDRAMPseudoChannels == 2 || conf->numDRAMPseudoChannels == 4) {
				remove_pc_bits = 1;
			}

			uint32_t addr_col = (col_in_bits >> (conf->dramColBits + 5 - 11 - remove_pc_bits));
			uint32_t addr_ext_col = (uint32_t)bits(conf->dramColBits + 5 - 11 - 1 - remove_pc_bits, 0, col_in_bits);

			amap->ECC_ADDR = 0;
			PACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_COL, addr_col);
			//uint64_t tmpRow = amap->row;
			//uint32_t tmpBank = amap->bank;
			//uint32_t tmpRank = 0;
			//if (conf->HBMRankEnable) {
			//  if (conf->numHBMBanks == 8) {
			//      tmpRank = (uint32_t)bit(3, amap->bank);
			//      tmpBank = (uint32_t)bits(2, 0, amap->bank);
			//  }
			//  else {
			//      tmpRank = (uint32_t)bit(0, amap->extBank);
			//  }
			//}
			PACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_ROW, amap->row);
			PACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_BANK, amap->bank);
			amap->ECC_ADDR_EXT = 0;
			amap->ECC_ADDR_EXT2 = 0;
			PACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_COL, addr_ext_col);
			// pseudo channel is deprecated in the register
			PACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_PSEUDO_CHANNEL, bit(0, amap->pseudoChannel));
			PACK_FIELD(amap->ECC_ADDR_EXT2, NV_PFB_FBPA_ECC_ADDR_EXT2_SID, amap->extBank);
			PACK_FIELD(amap->ECC_ADDR_EXT2, NV_PFB_FBPA_ECC_ADDR_EXT2_CHANNEL, bit(1, amap->pseudoChannel));
		}

		void transECCAddr2PA(const AmapConf *conf, AddressMapV1 *amap) {
			uint32_t addr_col = UNPACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_COL);
			uint32_t addr_ext_col = UNPACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_COL);
			uint32_t remove_pc_bits = 0;
			if ((conf->numDRAMPseudoChannels == 2 && (!conf->is2PAsPerFB)) || conf->numDRAMPseudoChannels == 4) {
				remove_pc_bits = 1;
			}
			uint32_t col_in_bits = ((uint32_t)bits(10, 0, addr_col) << (conf->dramColBits + 5 - 11 - remove_pc_bits)) | (uint32_t)bits(conf->dramColBits + 5 - 11 - 1 - remove_pc_bits, 0, addr_ext_col);

			if (conf->numDRAMPseudoChannels == 2 && conf->is2PAsPerFB) {
				//HBM2 mode, handle the COL[5] bit specially
				if (bit(8, col_in_bits)) {
					PRINTF_ERROR(AMAP_ERROR_TAG "COL[5] should be 0 in HBM2 mode, ECC_ADDR_COL %d\n", addr_col);
					AMAP_ASSERT(0);
				}
				//Remove COL[5] bit
				col_in_bits = ((col_in_bits >> 9) << 8) | (uint32_t)bits(7, 0, col_in_bits);
			}

			amap->row = UNPACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_ROW);
			amap->bank = UNPACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_BANK);
			uint32_t channel = UNPACK_FIELD(amap->ECC_ADDR_EXT2, NV_PFB_FBPA_ECC_ADDR_EXT2_CHANNEL);
			amap->pseudoChannel = UNPACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_PSEUDO_CHANNEL);
			amap->pseudoChannel = (channel << 1) | amap->pseudoChannel;
			amap->extBank = UNPACK_FIELD(amap->ECC_ADDR_EXT2, NV_PFB_FBPA_ECC_ADDR_EXT2_SID);
			amap->column = (col_in_bits >> 5);//Convert bits to 4B aligned
			amap->EccErrInjection4BOffset = (uint32_t)bits(4, 0, col_in_bits);

			//if (conf->HBMRankEnable) {
			//  if (conf->numHBMBanks == 8) {
			//      amap->bank = (uint32_t)((bit(0, amap->extBank) << 3) | bits(2, 0, amap->bank));
			//      amap->extBank = 0;
			//  }
			//}

			transRBC2PA(conf, amap);
		}

		void transCBC(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t ByteOffset = 0;

			if (!conf->cbcConfigured) {
				PRINTF(AMAP_ERROR_TAG "CBC calculation without config CBC first.\n");
			}

			// Fake sysmem aperture so it will get the swizid without considering B and T.
			AddressMapV1 tmpamap = *amap;
			tmpamap.aperture = APERTURE_SYSTEM;
			tmpamap.swizid = 15; // give it a none 0 remote swizid so we can reverse calculate the remote swizid from L2 location
			getSwizidFromL2Location(conf, &tmpamap);
			amap->swizid = tmpamap.swizid;

			switch (amap->swizid) {
			case 0:
				amap->GOBs_per_comptagline_per_slice = conf->GOBsPerComptagLinePerSlice;
				break;
			case 1:
			case 2:
				amap->GOBs_per_comptagline_per_slice = conf->GOBsPerComptagLinePerSlice * 2;
				break;
			case 3:
			case 4:
			case 5:
			case 6:
				amap->GOBs_per_comptagline_per_slice = conf->GOBsPerComptagLinePerSlice * 4;
				break;
			case 7:
			case 8:
			case 9:
			case 10:
			case 11:
			case 12:
			case 13:
			case 14:
				amap->GOBs_per_comptagline_per_slice = conf->GOBsPerComptagLinePerSlice * 8;
				break;
			default:
				AMAP_ASSERT(0 && "Wrong swizid!");
				return;
			}
			amap->ComptaglinesPerCacheline = conf->comptagLinesPerCacheLine; // not used anymore


			if (conf->isRawMode) {
				// in Raw mode, we directly use the physical address to select bytes in backing store.
				ByteOffset = amap->padr >> 1;
			}
			else {
				ByteOffset = (amap->compTagLine * amap->GOBs_per_comptagline_per_slice * 2) + (((amap->padr >> 1) & 0x3ff) % (amap->GOBs_per_comptagline_per_slice * 2)); // right shift 2 because m_padr is 128B aligned
			}
			uint64_t PadrOffset = ByteOffset >> 7;
			amap->cbcPadr = ((conf->cbcBase << 4) / conf->numXbarL2Slices) + PadrOffset; // CBC base is 2KB aligned. In slice it is 512B aligned because 4 slices per partition
			amap->cbcSector = (uint32_t)((ByteOffset % 128) / 32);
			amap->cbcWord = (uint32_t)((ByteOffset % 32) / 4);
			amap->cbcByte = (uint32_t)(ByteOffset % 4);
			// calculate ramif for CBC
			transCBC2Ramif(conf, amap);
			// calculate PA for CBC
			transCBC2PA(conf, amap);
			return;
		}

		void calcBackingStore(const AmapConf *conf, AddressMapV1 *amap) {
			// Only need the GOBs_per_comptagline_per_slice for backing store calculation.
			//transCBC(conf, amap);
			uint32_t actualSize = ((uint32_t)CEILING_DIV(conf->GOBsPerComptagLinePerSlice * 2 * amap->maxNumCompTagLines, conf->cbcLineSize)) *
				conf->cbcLineSize * conf->numXbarL2Slices * conf->numPartitions;
			// Make it to cover whole 64KB page.
			amap->BackingStoreSize = ((actualSize >> 16) + 1) << 16;
		}

		void calcComptaglineLimitFromBS(const AmapConf *conf, AddressMapV1 *amap) {
			// Only need the GOBs_per_comptagline_per_slice for backing store calculation.
			//transCBC(conf, amap);
			//
			// This order of calculation is desired. A page is shared by all the 
			// slices. The actual used backing store must be multiple of 
			// (CBC_line_size * total_num_slices). Use partial CBC line at the end 
			// of backing store is not supported in HW. Hence, we perform the 
			// FLOOR_DIV() first and then multiply it by CBC_line_size to calculate 
			// the useful backing store size per slice.
			//
			amap->maxNumCompTagLines = (uint32_t)(FLOOR_DIV(amap->BackingStoreSize, conf->cbcLineSize * conf->numXbarL2Slices * conf->numPartitions) *
				conf->cbcLineSize / (conf->GOBsPerComptagLinePerSlice * 2));
		}

		void transCBC2Ramif(const AmapConf *conf, AddressMapV1 *amap) {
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

		void transCBC2PA(const AmapConf *conf, AddressMapV1 *amap) {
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
			//  gen_galois --generate-cache --num-bits-address 36 --folding false --num-sets 256 --seed 36
			const int num_swizzle_bits = 35;
			uint32_t galois[num_swizzle_bits+40] =  {1, 2, 4, 8, 16, 32, 64, 128, 223, 153, 236, 120, 119, 206, 202, 104, 210, 39, 255, 118, 68, 139, 201, 49, 44, 245, 114, 113, 156, 20, 212, 151, 158, 91, 215, 60};

			uint32_t pfset_swizzle = 0;
			int i = 0;

			// shift down by pfsets + pf cacheline size
			amap->PFTag = amap->padr >> (conf->pfNumSetsBits + conf->numL2LinesPerPFLineBits);
			uint64_t upperAddressBits = amap->padr >> (conf->numL2LinesPerPFLineBits);
			// generate swizzle
			for (i = 0; i < num_swizzle_bits; ++i) {
				pfset_swizzle = (uint32_t)(pfset_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]));
			}
			amap->PFSet = pfset_swizzle;
		}

		void transPFSet512(const AmapConf *conf, AddressMapV1 *amap) {
			if (!conf->pfConfigured) {
				PRINTF(AMAP_ERROR_TAG "Probe Filter calculation without config PF first.\n");
			}

			// Galois Swizzle
			// gen_galois --generate-cache --num-bits-address 36 --folding false --num-sets 512 --seed 15
			const int num_swizzle_bits = 35;
			uint32_t galois[num_swizzle_bits+40] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 503, 401, 53, 207, 264, 508, 24, 134, 70, 211, 470, 326, 494, 17, 6, 242, 347, 182, 73, 43, 96, 297, 280, 37, 244, 324, 205};

			uint32_t pfset_swizzle = 0;
			int i = 0;

			// shift down by pfsets + pf cacheline size
			amap->PFTag = amap->padr >> (conf->pfNumSetsBits + conf->numL2LinesPerPFLineBits);
			uint64_t upperAddressBits = amap->padr >> (conf->numL2LinesPerPFLineBits);
			// generate swizzle
			for (i = 0; i < num_swizzle_bits; ++i) {
				pfset_swizzle = (uint32_t)(pfset_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]));
			}
			amap->PFSet = pfset_swizzle;
		}

		void transPFSet1024(const AmapConf *conf, AddressMapV1 *amap) {
			if (!conf->pfConfigured) {
				PRINTF(AMAP_ERROR_TAG "Probe Filter calculation without config PF first.\n");
			}

			// Galois Swizzle
			// gen_galois --generate-cache --num-sets 1024 --seed 19
			const int num_swizzle_bits = 35;
			uint32_t galois[num_swizzle_bits+40] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 297, 234, 61, 280, 601, 965, 704, 991, 294, 538, 877, 395, 630, 432, 211, 367, 189, 835, 707, 509, 741, 40, 121, 750, 295, 305, 459, 156, 311, 157, 191, 702, 737, 358, 681, 745, 306, 472, 238, 661};

			uint32_t pfset_swizzle = 0;
			int i = 0;

			// shift down by pfsets + pf cacheline size
			amap->PFTag = amap->padr >> (conf->pfNumSetsBits + conf->numL2LinesPerPFLineBits);
			uint64_t upperAddressBits = amap->padr >> (conf->numL2LinesPerPFLineBits);
			// generate swizzle
			for (i = 0; i < num_swizzle_bits; ++i) {
				pfset_swizzle = (uint32_t)(pfset_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]));
			}
			amap->PFSet = pfset_swizzle;
		}

		void transPFSet4096(const AmapConf *conf, AddressMapV1 *amap) {
			if (!conf->pfConfigured) {
				PRINTF(AMAP_ERROR_TAG "Probe Filter calculation without config PF first.\n");
			}

			// Galois Swizzle
			// gen_galois --generate-cache --num-sets 4096 --seed 29
			const int num_swizzle_bits = 35;
			uint32_t galois[num_swizzle_bits+40] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 1823, 662, 924, 2270, 1328, 2856, 2415, 2463, 2088, 3979, 284, 1621, 943, 623, 1311, 1929, 3726, 2037, 1674, 3129, 2564, 4080, 3604, 2709, 3360, 50, 425, 2099, 750, 1632, 3103, 1660, 3433, 414, 3843, 1317, 3416, 419};

			uint32_t pfset_swizzle = 0;
			int i = 0;

			// shift down by pfsets + pf cacheline size
			amap->PFTag = amap->padr >> (conf->pfNumSetsBits + conf->numL2LinesPerPFLineBits);
			uint64_t upperAddressBits = amap->padr >> (conf->numL2LinesPerPFLineBits);
			// generate swizzle
			for (i = 0; i < num_swizzle_bits; ++i) {
				pfset_swizzle = (uint32_t)(pfset_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]));
			}
			amap->PFSet = pfset_swizzle;
		}

		void reversePFSet256(const AmapConf *conf, AddressMapV1 *amap) {
			if (!conf->pfConfigured) {
				PRINTF(AMAP_ERROR_TAG "Probe Filter calculation without config PF first.\n");
			}

			const int num_swizzle_bits = 35;
			uint32_t galois[num_swizzle_bits+40] ={1, 2, 4, 8, 16, 32, 64, 128, 223, 153, 236, 120, 119, 206, 202, 104, 210, 39, 255, 118, 68, 139, 201, 49, 44, 245, 114, 113, 156, 20, 212, 151, 158, 91, 215, 60};

			uint32_t pfset_swizzle = 0;
			uint64_t upperAddressBits = (amap->PFTag << conf->pfNumSetsBits) | amap->PFSet;
			int i = 0;

			// generate swizzle
			for (i = 0; i < num_swizzle_bits; ++i) {
				pfset_swizzle = (uint32_t)(pfset_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]));
			}

			amap->padr = (amap->PFTag << (conf->pfNumSetsBits + conf->numL2LinesPerPFLineBits))
				| (pfset_swizzle << conf->numL2LinesPerPFLineBits);
		}

		void reversePFSet512(const AmapConf *conf, AddressMapV1 *amap) {
			if (!conf->pfConfigured) {
				PRINTF(AMAP_ERROR_TAG "Probe Filter calculation without config PF first.\n");
			}

			const int num_swizzle_bits = 35;
			uint32_t galois[num_swizzle_bits+40] ={1, 2, 4, 8, 16, 32, 64, 128, 256, 503, 401, 53, 207, 264, 508, 24, 134, 70, 211, 470, 326, 494, 17, 6, 242, 347, 182, 73, 43, 96, 297, 280, 37, 244, 324, 205};

			uint32_t pfset_swizzle = 0;
			uint64_t upperAddressBits = (amap->PFTag << conf->pfNumSetsBits) | amap->PFSet;
			int i = 0;

			// generate swizzle
			for (i = 0; i < num_swizzle_bits; ++i) {
				pfset_swizzle = (uint32_t)(pfset_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]));
			}

			amap->padr = (amap->PFTag << (conf->pfNumSetsBits + conf->numL2LinesPerPFLineBits))
				| (pfset_swizzle << conf->numL2LinesPerPFLineBits);
		}

		void reversePFSet1024(const AmapConf *conf, AddressMapV1 *amap) {
			if (!conf->pfConfigured) {
				PRINTF(AMAP_ERROR_TAG "Probe Filter calculation without config PF first.\n");
			}

			const int num_swizzle_bits = 35;
			uint32_t galois[num_swizzle_bits+40] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 297, 234, 61, 280, 601, 965, 704, 991, 294, 538, 877, 395, 630, 432, 211, 367, 189, 835, 707, 509, 741, 40, 121, 750, 295, 305, 459, 156, 311, 157, 191, 702, 737, 358, 681, 745, 306, 472, 238, 661};

			uint32_t pfset_swizzle = 0;
			uint64_t upperAddressBits = (amap->PFTag << conf->pfNumSetsBits) | amap->PFSet;
			int i = 0;

			// generate swizzle
			for (i = 0; i < num_swizzle_bits; ++i) {
				pfset_swizzle = (uint32_t)(pfset_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]));
			}

			amap->padr = (amap->PFTag << (conf->pfNumSetsBits + conf->numL2LinesPerPFLineBits))
				| (pfset_swizzle << conf->numL2LinesPerPFLineBits);
		}

		void reversePFSet4096(const AmapConf *conf, AddressMapV1 *amap) {
			if (!conf->pfConfigured) {
				PRINTF(AMAP_ERROR_TAG "Probe Filter calculation without config PF first.\n");
			}

			const int num_swizzle_bits = 35;
			uint32_t galois[num_swizzle_bits+40] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 1823, 662, 924, 2270, 1328, 2856, 2415, 2463, 2088, 3979, 284, 1621, 943, 623, 1311, 1929, 3726, 2037, 1674, 3129, 2564, 4080, 3604, 2709, 3360, 50, 425, 2099, 750, 1632, 3103, 1660, 3433, 414, 3843, 1317, 3416, 419};

			uint32_t pfset_swizzle = 0;
			uint64_t upperAddressBits = (amap->PFTag << conf->pfNumSetsBits) | amap->PFSet;
			int i = 0;

			// generate swizzle
			for (i = 0; i < num_swizzle_bits; ++i) {
				pfset_swizzle = (uint32_t)(pfset_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]));
			}

			amap->padr = (amap->PFTag << (conf->pfNumSetsBits + conf->numL2LinesPerPFLineBits))
				| (pfset_swizzle << conf->numL2LinesPerPFLineBits);
		}

		void transPFSet(const AmapConf *conf, AddressMapV1 *amap) {
			switch (conf->pfNumSets) {
			case 256:
				transPFSet256(conf, amap);
				break;
			case 512:
				transPFSet512(conf, amap);
				break;
			case 1024:
				transPFSet1024(conf, amap);
				break;
			case 4096:
				transPFSet4096(conf, amap);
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
			case 512:
				reversePFSet512(conf, amap);
				break;
			case 1024:
				reversePFSet1024(conf, amap);
				break;
			case 4096:
				reversePFSet4096(conf, amap);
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

		void transPA2Dest(const AmapConf *conf, AddressMapV1 *amap) {
			//AmapConf tmpConf = *conf;
			transPA2RAW(conf, amap, 0);
		}

		int32_t nvlink_id_V1(const AmapConf *conf, AddressMapV1 *amap, uint32_t nvlink_cnt, uint32_t data) {
			uint64_t modifiedAddr = amap->pa;
			switch (amap->nDest) {
            case 1:
                amap->indices=0;
                break;
            case 2:
				transSlice2FBHubPort(conf, amap);
                amap->indices = amap->fbHubPort >> 1;
                break;
            case 3:
                {
                // Galois Swizzle       
                // generate swizzle
                // I apologize, but there's not much to do with so few bits.  You might think it's a joke.
                const int num_swizzle_bits = 32;
                uint32_t galois[num_swizzle_bits] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
                uint64_t upper_address = amap->pa >> 8;
                uint64_t swizzle = 0;
                int i = 0;
                for (i = 0; i < num_swizzle_bits; ++i) {
                    swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
                }
				amap->indices = (((upper_address >> 1) << 1) | swizzle) % 3;
                }
				break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of destinations: %d\n", amap->nDest);
				AMAP_ASSERT(0);
			}
			return nvlink_id(modifiedAddr, nvlink_cnt, data);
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
				for (int32_t i = 0; i<num_swizzle_bits; ++i) {
					swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
				}
				virtual_link_id = (int32_t)(bit(8, addr) ^ swizzle);
			}
			break;
			case 3:
			{
				const int32_t num_swizzle_bits = 24;

				uint32_t galois[num_swizzle_bits] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

				uint64_t upper_address = addr >> 8;
				// generate swizzle
				uint32_t swizzle = 0;
				for (int32_t i = 0; i<num_swizzle_bits; ++i) {
					swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
				}
				virtual_link_id = (int32_t)(((bits(32, 9, addr) << 1) | swizzle) % 3);
			}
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
				for (int32_t i = 0; i<num_swizzle_bits; ++i) {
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
				for (int32_t i = 0; i<num_swizzle_bits; ++i) {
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
				for (int32_t i = 0; i<num_swizzle_bits; ++i) {
					swizzle = swizzle ^ (((upper_address >> i) & 0x1)*galois[i]);
				}
				virtual_link_id = (int32_t)((((upper_address >> 3) << 3) | swizzle) % 6);
			}
					break;
			case 8:
			{
				// Number of swizzle bits are negotiable.
				// addr = physical address

				// Galois Swizzle
				const int32_t num_swizzle_bits = 36;
				uint32_t galois[num_swizzle_bits] = { 1, 7, 2, 6, 5, 3, 4,  1, 7, 2, 6, 5, 3, 4,  1, 7, 2, 6, 5, 3, 4,  1, 7, 2, 6, 5, 3, 4,  1, 7, 2, 6, 5, 3, 4,  1 };
				uint64_t upper_address = addr >> 12;
				//const int32_t num_swizzle_bits = 32;
				//uint32_t galois[num_swizzle_bits] = { 1, 7, 2, 6, 5, 3, 4,  1, 7, 2, 6, 5, 3, 4,  1, 7, 2, 6, 5, 3, 4,  1, 7, 2, 6, 5, 3, 4,  1, 7, 2, 6};
				//uint64_t upper_address = addr >> 8;

				// generate swizzle
				uint32_t swizzle = 0;
				for (int32_t i = 0; i<num_swizzle_bits; ++i) {
					swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
				}
				virtual_link_id = (int32_t)(bits(10, 8, addr) ^ swizzle);
				//virtual_link_id = (int32_t)( bits<10,8>(addr) ^ swizzle);
				//uint32 l2set = bits<6,0>(l2addrin>>FermiPhysicalAddress::m_l2_linesize_bits);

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
			case PTE_KIND_INVALID: return "INVALID"; break;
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
			PRINTF(("\n==========================================================================\n"));
			PRINTF(AMAP_INFO_TAG "Called function: %s\n", caller);
			PRINTF(AMAP_INFO_TAG "Aperture = %s\n", aperture_string(amap->aperture));
			PRINTF(AMAP_INFO_TAG "Kind = %s\n", kind_string(amap->pteKind));
			PRINTF(AMAP_INFO_TAG "PageSize = %s\n", pagesize_string(amap->pageSize));
			PRINTF(AMAP_INFO_TAG "PA = 0X%016lx\n", amap->pa);
			PRINTF(AMAP_INFO_TAG "PAKS = 0X%016lx\n", amap->paks);
			PRINTF(AMAP_INFO_TAG "partition interleave = %d\n", conf->partitionInterleave);
			PRINTF(AMAP_INFO_TAG "Q = 0X%016lx, R = 0X%016x, O = 0X%016x\n", amap->quotient, amap->remainder, amap->offset);
			PRINTF(AMAP_INFO_TAG "Partition = %d\n", amap->partition);
			PRINTF(AMAP_INFO_TAG "Slice = %d\n", amap->slice);
			PRINTF(AMAP_INFO_TAG "L2addrin = 0X%016lx\n", amap->l2addrin);
			PRINTF(AMAP_INFO_TAG "L2Sector = 0X%016x L2Sector_Msk = 0x%x\n", amap->l2Sector, amap->l2SectorMask);
			PRINTF(AMAP_INFO_TAG "Padr = 0X%016lx\n", amap->padr);
			PRINTF(AMAP_INFO_TAG "fb_padr = 0X%016lx\n", amap->fbPadr);
			PRINTF(AMAP_INFO_TAG "Subp = %d, Row = 0X%016lx, Bank = %d, Column = 0X%016x, PC = %d\n", amap->subPartition, amap->row, amap->bank, amap->column, amap->pseudoChannel);
			PRINTF(AMAP_INFO_TAG "ramif = 0X%016lx\n", amap->ramif);
			//PRINTF(AMAP_INFO_TAG "CBCTag = 0X%016llx, CBCPadr = 0X%016llx, CBCRamif = 0X%016llx, CBCPA= 0X%016llx\n", amap->cbcTag, amap->cbcPadr, amap->cbcRamif, amap->cbcPhysAddr);
#endif
		}


		void configAmapPartitions(AmapConf *conf, uint32_t numPartitions) {
			switch (numPartitions) {
			case 13:
				conf->numPartitions = 12;
				break;
			case 15:
				conf->numPartitions = 14;
				break;
			case 17:
				conf->numPartitions = 16;
				break;
			case 19:
				conf->numPartitions = 18;
				break;
			case 21:
				conf->numPartitions = 20;
				break;
			case 23:
				conf->numPartitions = 22;
				break;
			default:
				conf->numPartitions = numPartitions;
				break;
			}
			conf->numPartitions_configured = numPartitions;
			computePartitionInterleave(conf);
		}

		void configAmapL2Slices(AmapConf *conf, uint32_t numL2Slices) {
			conf->numXbarL2Slices = numL2Slices;
		}

		void configAmapSlicesFS(AmapConf *conf, uint32_t numSlicesFS) {
            conf->numSlicesFS = numSlicesFS;
		}
			
		void configAmapL2Sectors(AmapConf *conf, uint32_t numL2Sectors) {
			conf->numL2Sectors = numL2Sectors;
			switch (numL2Sectors) {
			case 4:
				conf->numL2LineSizeBits = 7;
				break;
			case 8:
				conf->numL2LineSizeBits = 8;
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
            case 4:
                conf->numL2SetsBits = 2;
                break;
            case 8:
                conf->numL2SetsBits = 3;
                break;
			case 16:
				conf->numL2SetsBits = 4;
				break;
			case 32:
				conf->numL2SetsBits = 5;
				break;
			case 48:
				conf->numL2SetsBits = 6;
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
			case 288:
				conf->numL2SetsBits = 9;
				break;
			case 320:
				conf->numL2SetsBits = 9;
				break;
			case 384:
				conf->numL2SetsBits = 9;
				break;
			case 512:
				conf->numL2SetsBits = 9;
				break;
			case 1024:
				conf->numL2SetsBits = 10;
				break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of l2 sets: %d\n", numL2Sets);
				AMAP_ASSERT(0);
				break;
			}
		}

        void configAmapL3s(AmapConf *conf, uint32_t numL3s) {
            conf->numL3s = numL3s;
        }

        void configAmapL3Slices(AmapConf *conf, uint32_t numL3Slices) {
            conf->numL3Slices = numL3Slices;
        }

        void configAmapL3Sets(AmapConf * conf, uint32_t numL3Sets) {
            conf->numL3Sets = numL3Sets;
            switch (numL3Sets) {
            case 4:
                conf->numL3SetsBits = 2;
                break;
            case 8:
                conf->numL3SetsBits = 3;
                break;
            case 16:
                conf->numL3SetsBits = 4;
                break;
            case 32:
                conf->numL3SetsBits = 5;
                break;
            case 48:
                conf->numL3SetsBits = 6;
                break;
            case 64:
                conf->numL3SetsBits = 6;
                break;
            case 128:
                conf->numL3SetsBits = 7;
                break;
            case 256:
                conf->numL3SetsBits = 8;
                break;
            case 288:
                conf->numL3SetsBits = 9;
                break;
            case 320:
                conf->numL3SetsBits = 9;
                break;
            case 384:
                conf->numL3SetsBits = 9;
                break;
            case 512:
                conf->numL3SetsBits = 9;
                break;
            case 1024:
                conf->numL3SetsBits = 10;
                break;
            default:
                PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of l3 sets: %d\n", numL3Sets);
                AMAP_ASSERT(0);
                break;
            }
        }

        void configAmapSysl2s(AmapConf *conf, uint32_t numSysl2s) {
            conf->numSysl2s = numSysl2s;
        }

        void configAmapSysl2Slices(AmapConf *conf, uint32_t numSysl2Slices) {
            conf->numSysl2Slices = numSysl2Slices;
        }

		void configAmapDramBanks(AmapConf *conf, uint32_t numDramBanks) {
			conf->numDramBanks = numDramBanks;
			computeDramBankBits(conf);
		}

		void configAmapExtDramBanks(AmapConf *conf, uint32_t numExtDramBanks) {
			conf->numExtDRAMBanks = numExtDramBanks;
			if (numExtDramBanks == 1) {
				conf->numExtDRAMBanks = 2;
			}
			computeDramExtBankBits(conf);
		}

		void configAmapDramPageSize(AmapConf *conf, uint32_t dramPageSize) {
			conf->dramPageSize = dramPageSize;
			computeDramColBits(conf);
		}

		void configAmapPseudoChannels(AmapConf *conf, uint32_t numPseudoChannels) {
			conf->numDRAMPseudoChannels = numPseudoChannels;
			computeDramPseudoChannelBits(conf);
		}

		void configAmap2PasPerFb(AmapConf *conf, bool b2PAsPerFb) {
			conf->is2PAsPerFB = b2PAsPerFb;
			AMAP_ASSERT(!((conf->isBalancedLTCFS == true) && (conf->is2PAsPerFB == true)));
		}

		void configBalancedLTCFS(AmapConf *conf, bool bBalanceLTCFS) {
			conf->isBalancedLTCFS = bBalanceLTCFS;
			conf->is2PAsPerFB = bBalanceLTCFS;
			AMAP_ASSERT(!((conf->isBalancedLTCFS == true) && (conf->is2PAsPerFB == true)));
		}

		void configAmapDramRanks(AmapConf *conf, bool bdualRank, uint32_t numBanksPerRank) {
			conf->HBMRankEnable = bdualRank;
			conf->numHBMBanks = numBanksPerRank;
			/*if (bdualRank && numBanksPerRank == 16) {
				conf->numExtDRAMBanks = 1;
			}
			else {
				conf->numExtDRAMBanks = 0;
			}
			computeDramExtBankBits(conf);*/
		}

		void configAmapEccOn(AmapConf *conf, bool bEccOn) {
			conf->isECCOn = bEccOn;
		}

		void configAmapEccPageSize(AmapConf *conf, uint32_t eccPageSize) {
			conf->eccPageSize = eccPageSize;
			conf->ltcLinesPerPage = conf->eccPageSize / (1 << conf->numL2LineSizeBits);  // 128 should be replaced with a proper line size

			uint32_t line_size_check_bits = (1 << conf->numL2LineSizeBits) + 8;
			conf->eccLinesPerPage = conf->eccPageSize / line_size_check_bits;
		}

		void configAmapFBHubPorts(AmapConf *conf, uint32_t numFBHubPorts, uint32_t numAccCounterBanks) {
			conf->numFBHubPorts = numFBHubPorts;
			conf->numAccCounterBanks = numAccCounterBanks;
		}

		void configAmapRowRemapping(AmapConf *conf, uint32_t numRowBits, RowRemappingInputParamsV1* rowRemapInput) {
			conf->numRowBits = numRowBits;
            // set up the channel field for GH100
            uint32_t channel = 0;
            if (conf->numDRAMPseudoChannels == 4 && conf->is2PAsPerFB) {
                //HBM3
                channel = (rowRemapInput->subp << 1) | (uint32_t)bit(1, rowRemapInput->pc);
            }
            else {
                channel = rowRemapInput->subp;
            }
			rowRemappingTable[rowRemapInput->FBPA][channel][rowRemapInput->rank][rowRemapInput->bank][rowRemapInput->index] = rowRemapInput->logicalRow;
		}

		void translateLogicalToPhysicalRow(const AmapConf *conf, RowRemappingInputParamsV1* rowRemapInput, uint32_t * physicalRow) {
			*physicalRow = rowRemapInput->logicalRow;

			if (conf->numRowBits == 0) {
				return;
			}

            // set up the channel field for GH100
            uint32_t channel = 0;
            if (conf->numDRAMPseudoChannels == 4 && conf->is2PAsPerFB) {
                //HBM3
                channel = (rowRemapInput->subp << 1) | (uint32_t)bit(1, rowRemapInput->pc);
            }
            else {
                channel = rowRemapInput->subp;
            }

			for (int i = 0; i < MAX_NUM_TABLE_ENTRIES; i++) {
				if (rowRemappingTable[rowRemapInput->FBPA][channel][rowRemapInput->rank][rowRemapInput->bank][i] == rowRemapInput->logicalRow) {
					*physicalRow = (1 << conf->numRowBits) - 1 - i;
				}
			}
		}

		/*
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_00_MASK                        0x603
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_01_MASK                        0x423
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_02_MASK                        0x621
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_03_MASK                        0x40B
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_04_MASK                        0x429
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_05_MASK                        0x4A1
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_06_MASK                        0x681
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_07_MASK                        0x407
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_08_MASK                        0x40D
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_09_MASK                        0x419
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_10_MASK                        0x431
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_11_MASK                        0x461
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_12_MASK                        0x4C1
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_13_MASK                        0x581
		#define NV_PFB_PRI_MMU_MEM_PARTITION_SWIZID_14_MASK                        0x701
		*/

		//uint32_t MEM_PARTITION_SWIZID_MASK[15] = { 0x603, 0x423, 0x621, 0x40B, 0x429, 0x4A1, 0x681, 0x407, 0x40D, 0x419, 0x431, 0x461, 0x4C1, 0x581, 0x701 };

		uint32_t counting0s(const uint32_t MEM_PARTITION_BOUNDARY_CFG0, const uint32_t start) {
			uint32_t num0s = 0;
			for (uint32_t i = start; i < 9; i++) {
				if ((1 << i) & MEM_PARTITION_BOUNDARY_CFG0) {
					return num0s;
				}
				else {
					num0s++;
				}
			}
			return num0s;
		}

		void configAmapSwizidTable(AmapConf * conf, const SMCSwizidTableParamsV1 * SMCSwizidParams) {
			// store programming values for read back
			conf->F = SMCSwizidParams->MEM_PARTITION_BOTTOM;
			conf->M = SMCSwizidParams->MEM_PARTITION_MIDDLE;
			conf->PBE = SMCSwizidParams->MEM_PARTITION_BOUNDARY_CFG0;
			conf->secT = SMCSwizidParams->MEM_PARTITION_SECURE_TOP_ADDR;

			conf->bottomAddr = (SMCSwizidParams->MEM_PARTITION_BOTTOM * (conf->numPartitions * conf->numXbarL2Slices - conf->numSlicesFS)) >> 4;       // topAddr is 64KB aligned
			conf->topAddr = conf->bottomAddr + (((SMCSwizidParams->MEM_PARTITION_MIDDLE) * (conf->numPartitions * conf->numXbarL2Slices - conf->numSlicesFS)) >> 4);          // topAddr is 64KB aligned
			conf->secureTopAddr = SMCSwizidParams->MEM_PARTITION_SECURE_TOP_ADDR; // securetop is 64KB aligned

																				  // legalize PBE
			uint32_t legalPBE = legalizeBoundaries(SMCSwizidParams->MEM_PARTITION_BOUNDARY_CFG0);
			if (legalPBE != SMCSwizidParams->MEM_PARTITION_BOUNDARY_CFG0) {
				if (PBE_change_count > 0) {
					PRINTF(AMAP_ERROR_TAG "amaplib: legalize PBE. You should already know what this means and is intentional or treat this as amap assert!!! Programmed = 0x%x, legalized = 0x%x\n", SMCSwizidParams->MEM_PARTITION_BOTTOM, legalPBE);
					PBE_change_count--;
					if (PBE_change_count == 0) {
						PRINTF("amaplib: Suppressing this print for it has been over 100 times.\n");
						PBE_change_count--;
					}
				}
			}

			// figure out the swizid by counting the "gap" between the 1s.
			// if gap = 0, we are in 1/8 partition
			// if gap = 1, we are in 1/4 partition
			// if gap = 3, we are in 1/2 partition
			// if gap = 7, we are not partitioned

			// start at MEM_PARTITION_BOUNDARY_CFG0[2]
			for (int i = 0; i < 8;) {
				uint32_t numZeros = counting0s(legalPBE, i + 2);
				if (numZeros == 0) {
					conf->SMCPartitionTable[i] = i + 7;
					i += 1;
					continue;
				}
				else if (numZeros == 1) {
					for (int j = 0; j < 2; j++) {
						conf->SMCPartitionTable[i + j] = i / 2 + 3;
					}
					i += 2;
					continue;
				}
				else if (numZeros == 3) {
					for (int j = 0; j < 4; j++) {
						conf->SMCPartitionTable[i + j] = i / 4 + 1;
					}
					i += 4;
					continue;
				}
				else if (numZeros == 7) {
					for (int j = 0; j < 8; j++) {
						conf->SMCPartitionTable[i + j] = 0;
					}
					break;
				}
				else {
					AMAP_ASSERT(0 && "wrong MEM_PARTITION_BOUNDARY_CFG0 programming");
				}
			}
			conf->revTopAddr = (SMCSwizidParams->MEM_PARTITION_MIDDLE + SMCSwizidParams->MEM_PARTITION_BOTTOM) << 5;                 // padr is 128B aligned
			conf->revBottomAddr = SMCSwizidParams->MEM_PARTITION_BOTTOM << 5;              // padr is 128B aligned
		}

		void getAmapSwizidTable(AmapConf * conf, SMCSwizidTableParamsV1 * SMCSwizidParams) {
			SMCSwizidParams->MEM_PARTITION_BOTTOM = conf->F;
			SMCSwizidParams->MEM_PARTITION_MIDDLE = conf->M;
			SMCSwizidParams->MEM_PARTITION_BOUNDARY_CFG0 = conf->PBE;
			SMCSwizidParams->MEM_PARTITION_SECURE_TOP_ADDR = conf->secT;
		}

	} //namespace exp2
#ifdef USE_LOCAL_AMAPLIB
}
#endif

