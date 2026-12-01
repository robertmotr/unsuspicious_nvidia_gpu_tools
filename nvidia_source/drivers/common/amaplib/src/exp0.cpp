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

#define DEBUG_MODE 0

#include "exp0.h"

#define PA_MSB 39
#define NUM_GALOIS_BANK_SWIZZLE_BITS 17
#define NUM_GALOIS_PSEUDO_CHANNEL_SWIZZLE_BITS 25
#define RAMIF_ADDR_PART_BITS 36
#define GOB_SIZE 512

#ifndef REMOTE_SWIZID_BIT_IN_PADR
#define REMOTE_SWIZID_BIT_IN_PADR 1
#endif
#ifndef REMOTE_SWIZID_BIT_IN_PADR_OFFSET
#define REMOTE_SWIZID_BIT_IN_PADR_OFFSET 40
#endif

#ifndef PADR_BITWIDTH
#define PADR_BITWIDTH (43 + REMOTE_SWIZID_BIT_IN_PADR) // 52 (max_memory) - 7 (padr alignment) - 2 (4 slice gpu) + n (extra bit for remote swizid)
#endif

#ifdef NV_LITTER_EXTRA_ADDRESS_BITS_OFFSET
#define PA_BYPASS_ADDRESS_SHIFT NV_LITTER_EXTRA_ADDRESS_BITS_OFFSET
#else
#define PA_BYPASS_ADDRESS_SHIFT 40
#endif
#ifdef PADDR_EXTRA_ADDRESS_BITS_OFFSET
#define PADR_BYPASS_ADDRESS_SHIFT PADDR_EXTRA_ADDRESS_BITS_OFFSET
#else
#define PADR_BYPASS_ADDRESS_SHIFT (40 + REMOTE_SWIZID_BIT_IN_PADR)
#endif

#ifndef NV_MMU_SMC_NUM_LTC_MULTIPLE
#define NV_MMU_SMC_NUM_LTC_MULTIPLE 4
#endif

#ifdef USE_LOCAL_AMAPLIB
namespace AMAPLIB_HW {
#endif
	namespace exp0 {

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

		//defines for SMC to use
#define  NUM_SMC_PARTITIONS 8
#define  MAX_NUM_PARTITIONS 24
#define  MAX_NUM_SLICES 4
#define  MAX_SMC_SHAPES 15

		// For row remapping
#define MAX_NUM_BANKS 16
#define MAX_NUM_RANKS 3
#define MAX_NUM_SUBPS 2
#define MAX_NUM_TABLE_ENTRIES 8

		// The row remapping table
		uint32_t rowRemappingTable[MAX_NUM_PARTITIONS][MAX_NUM_SUBPS][MAX_NUM_RANKS][MAX_NUM_BANKS][MAX_NUM_TABLE_ENTRIES];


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
			switch (conf->numPartitions) {
			case 20:
			case 24:
				if (conf->is2PAsPerFB && conf->numXbarL2Slices == 4)
					conf->partitionInterleave = 2048;
				else
					conf->partitionInterleave = 2048;
				break;
			default:
				conf->partitionInterleave = 2048;
				break;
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
			PRINTF("EXP0, ");
			PRINTF("part: %d, ", conf->numPartitions);
			PRINTF("subp: %d, ", conf->numSubps);
			PRINTF("sls: %d, ", conf->numXbarL2Slices);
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
            conf->numSlicesFS = conf_ptr->numSlicesFS;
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
				for (int j = 0; j < MAX_NUM_SUBPS; j++) {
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
			if (conf->numXbarL2Slices == 4) {
				switch (conf->numPartitions) {
				case 1:
				case 2:
				case 4:
				case 8:
				case 9:
				case 12:
				case 16:
				case 17:
				case 18:
				case 19:
				case 20:
				case 21:
				case 24:
					break;  // use default
				case 3:
					GOBs_per_comptagline_per_slice = 48;
					break;
				case 5:
					GOBs_per_comptagline_per_slice = 32;
					break;
				case 6:
				case 7:
					GOBs_per_comptagline_per_slice = 24;
					break;
				case 10:
				case 11:
					GOBs_per_comptagline_per_slice = 16;
					break;
				case 13:
				case 14:
				case 15:
					GOBs_per_comptagline_per_slice = 12;
					break;
				case 22:
				case 23:
					GOBs_per_comptagline_per_slice = 8;
					break;
				default:
					PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
					AMAP_ASSERT(0);
				}
			}
			else {
				switch (conf->numPartitions) {
				case 1:
				case 2:
				case 3:
				case 4:
				case 5:
				case 6:
				case 7:
				case 8:
				case 10:
				case 12:
				case 14:
				case 16:
				case 17:
				case 18:
				case 20:
				case 21:
				case 24:
					break;  // use default
				case 9:
					GOBs_per_comptagline_per_slice = 32;
					break;
				case 11:
					GOBs_per_comptagline_per_slice = 26;
					break;
				case 13:
					GOBs_per_comptagline_per_slice = 22;
					break;
				case 15:
					GOBs_per_comptagline_per_slice = 20;
					break;
				case 19:
					GOBs_per_comptagline_per_slice = 16;
					break;
				case 22:
				case 23:
					GOBs_per_comptagline_per_slice = 14;
					break;
				default:
					PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
					AMAP_ASSERT(0);
				}
			}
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

		bool memoryPartitioiningEnabled(const AmapConf *conf) {
			// Memory partitioning requires 4 slices and 4*N partitions
			// Memory partitioning is checked with programmed number of lts and not with 'legal' values of number of ltcs. 
			if ((conf->numXbarL2Slices != 4) || ((conf->numPartitions_configured % NV_MMU_SMC_NUM_LTC_MULTIPLE) != 0) || (conf->numPartitions_configured < NV_MMU_SMC_NUM_LTC_MULTIPLE)) {
				return false;
			}
			// Memory partitioning is always disabled if the top is at or above secure top.
			if (conf->topAddr >= conf->secureTopAddr) {
				return false;
			}
			return true;
		}

		void getSwizidFromPhysicalAddress(const AmapConf *conf, AddressMapV1 *amap) {
			if (!memoryPartitioiningEnabled(conf)) {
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
			if (!memoryPartitioiningEnabled(conf)) {
				amap->swizid = 0;
				return;
			}
			if (amap->aperture == APERTURE_LOCAL) {
				if ((amap->padr < conf->revBottomAddr) || (amap->padr >= conf->revTopAddr)) {
					amap->swizid = 0;
					return;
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
                    int partition_id =
                        (uint32_t)(bits(1, 0, amap->partition) << 1) |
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
			if (!memoryPartitioiningEnabled(conf)) {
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
				(bit(16, PA_value) << 16) |
				(bit(15, PA_value) << 15) |
				(bit(13, PA_value) << 14) |
				(bit(12, PA_value) << 13) |
				(bit(11, PA_value) << 12) |
				(bit(1, amap->swizzle) << 11) |    // bit<10>(PA_value)
				(bit(14, PA_value) << 10) |
				(bit(9, PA_value) << 9) |
				(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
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
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(15, PA_value) << 15) |
				(bit(13, PA_value) << 14) |
				(bit(12, PA_value) << 13) |
				(bit(2, amap->swizzle) << 12) |    // bit<11>(PA_value)
				(bit(1, amap->swizzle) << 11) |    // bit<10>(PA_value)
				(bit(14, PA_value) << 10) |
				(bit(9, PA_value) << 9) |
				(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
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
				(bit(9, PA_value) << 9) |
				(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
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

			switch (conf->numXbarL2Slices) {
			case 4:
			case 6:
			case 8:
				temp =
					(bits(PA_MSB, 17, PA_value) << 17) |
					(bit(16, PA_value) << 16) |
					(bit(15, PA_value) << 15) |
					(bit(13, PA_value) << 14) |
					(bit(3, amap->swizzle) << 13) |    // bit<12>(PA_value)
					(bit(2, amap->swizzle) << 12) |    // bit<11>(PA_value)
					(bit(1, amap->swizzle) << 11) |    // bit<10>(PA_value)
					(bit(14, PA_value) << 10) |
					(bit(9, PA_value) << 9) |
					(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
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
			case 2:
				// swizzle bit that becomes bank[3] up here to get good bank mapping.
				temp =
					(bits(PA_MSB, 17, PA_value) << 17) |
					(bit(16, PA_value) << 16) |
					(bit(15, PA_value) << 15) |
					(bit(13, PA_value) << 14) |
					(bit(3, amap->swizzle) << 13) |    // bit<12>(PA_value)
					(bit(2, amap->swizzle) << 12) |    // bit<11>(PA_value)
					(bit(1, amap->swizzle) << 11) |    // bit<10>(PA_value)
					(bit(14, PA_value) << 10) |
					(bit(9, PA_value) << 9) |
					(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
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
			}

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
				(bit(4, amap->swizzle) << 14) |    // bit<13>(PA_value)
				(bit(3, amap->swizzle) << 13) |    // bit<12>(PA_value)
				(bit(2, amap->swizzle) << 12) |    // bit<11>(PA_value)
				(bit(1, amap->swizzle) << 11) |    // bit<10>(PA_value)
				(bit(14, PA_value) << 10) |
				(bit(9, PA_value) << 9) |
				(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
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
			uint64_t temp = 0;


			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(15, PA_value) << 15) |
				(bit(4, amap->swizzle) << 14) |    // bit<13>(PA_value)
				(bit(3, amap->swizzle) << 13) |    // bit<12>(PA_value)
				(bit(2, amap->swizzle) << 12) |    // bit<11>(PA_value)
				(bit(1, amap->swizzle) << 11) |    // bit<10>(PA_value)
				(bit(14, PA_value) << 10) |
				(bit(9, PA_value) << 9) |
				(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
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

		void CommonCalcPAKSTrcParts8(const AmapConf *conf, AddressMapV1 *amap);

		void CommonCalcPAKSTrcParts7(const AmapConf *conf, AddressMapV1 *amap) {
			CommonCalcPAKSTrcParts8(conf, amap);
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
				(bit(4, amap->swizzle) << 14) |    // bit<13>(PA_value)
				(bit(3, amap->swizzle) << 13) |    // bit<11>(PA_value)
				(bit(2, amap->swizzle) << 12) |    // bit<10>(PA_value)
				(bit(1, amap->swizzle) << 11) |    // bit<12>(PA_value)
				(bit(14, PA_value) << 10) |
				(bit(9, PA_value) << 9) |
				(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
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
            case 3:
                temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(16, PA_value) << 16)       |
                (bit(15, PA_value) << 15)       |
                (bit(3, amap->swizzle)  << 14)  |    // bit<13>(PA_value)
                    //                (bit(12, PA_value) << 13)       |
                ((bit(12, PA_value) ^ bit(11, PA_value)) << 13)       |  // Hack for uGPU = PA[12]^PA[11]
                (bit(2, amap->swizzle)  << 12)  |    // bit<11>(PA_value)
                (bit(1, amap->swizzle)  << 11)  |    // bit<10>(PA_value)
                (bit(14, PA_value) << 10)       |
                (bit(9, PA_value) << 9)         |
                (bit(0, amap->swizzle)  << 8)   |    // bit<8>(PA_value)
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
            default:
                break;
            }
                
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
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(5, amap->swizzle) << 15) |    // bit<15>(PA_value)
				(bit(4, amap->swizzle) << 14) |    // bit<12>(PA_value)
				(bit(3, amap->swizzle) << 13) |    // bit<11>(PA_value)
				(bit(2, amap->swizzle) << 12) |    // bit<10>(PA_value)
				(bit(1, amap->swizzle) << 11) |    // bit<13>(PA_value)
				(bit(14, PA_value) << 10) |
				(bit(9, PA_value) << 9) |
				(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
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
				(bit(9, PA_value) << 9) |
				(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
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
            switch(conf->amapExperiment) {
            case 0:
                // bank hit 16KB
                temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(16, PA_value) << 16)       |
                (bit(5, amap->swizzle)  << 15)  |    // bit<15>(PA_value)
                (bit(4, amap->swizzle)  << 14)  |    // bit<13>(PA_value)
                (bit(3, amap->swizzle)  << 13)  |    // bit<12>(PA_value)
                (bit(2, amap->swizzle)  << 12)  |    // bit<11>(PA_value)
                (bit(1, amap->swizzle)  << 11)  |    // bit<10>(PA_value)
                (bit(14, PA_value) << 10)       |
                (bit(9, PA_value) << 9)         |
                (bit(0, amap->swizzle)  << 8)   |    // bit<8>(PA_value)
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
            case 1:
                // no bank hit, no BG 16KB.  Balance parts, slices.
                temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(16, PA_value) << 16)       |
                (bit(5, amap->swizzle)  << 15)  |    // bit<14>(PA_value)
                (bit(4, amap->swizzle)  << 14)  |    // bit<13>(PA_value)
                (bit(3, amap->swizzle)  << 13)  |    // bit<12>(PA_value)
                (bit(2, amap->swizzle)  << 12)  |    // bit<11>(PA_value)
                (bit(1, amap->swizzle)  << 11)  |    // bit<10>(PA_value)
                (bit(15, PA_value) << 10)       |
                (bit(9, PA_value) << 9)         |
                (bit(0, amap->swizzle)  << 8)   |    // bit<8>(PA_value)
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
                // bank group 16KB
                temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(16, PA_value) << 16)       |
                (bit(5, amap->swizzle)  << 15)  |    // bit<15>(PA_value)
                (bit(4, amap->swizzle)  << 14)  |    // bit<13>(PA_value)
                (bit(3, amap->swizzle)  << 13)  |    // bit<12>(PA_value)
                (bit(2, amap->swizzle)  << 12)  |    // bit<11>(PA_value)
                (bit(1, amap->swizzle)  << 11)  |    // bit<10>(PA_value)
                (bit(14, PA_value) << 10)       |
                (bit(9, PA_value) << 9)         |
                (bit(0, amap->swizzle)  << 8)   |    // bit<8>(PA_value)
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
            case 3:
                // uGPU = PA[11]^PA[12]
                temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(16, PA_value) << 16)       |
                (bit(4, amap->swizzle)  << 15)  |    // bit<15>(PA_value)
                (bit(3, amap->swizzle)  << 14)  |    // bit<13>(PA_value)
                (bit(12, PA_value) << 13)       |
                (bit(2, amap->swizzle)  << 12)  |    // bit<11>(PA_value)
                (bit(1, amap->swizzle)  << 11)  |    // bit<10>(PA_value)
                (bit(14, PA_value) << 10)       |
                (bit(9, PA_value) << 9)         |
                (bit(0, amap->swizzle)  << 8)   |    // bit<8>(PA_value)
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

		void CommonCalcPAKSTrcParts13(const AmapConf *conf, AddressMapV1 *amap) {
			CommonCalcPAKSTrcParts15(conf, amap);
		}

		void CommonCalcPAKSTrcParts16(const AmapConf *conf, AddressMapV1 *amap);

		void CommonCalcPAKSTrcParts14(const AmapConf *conf, AddressMapV1 *amap) {
			CommonCalcPAKSTrcParts16(conf, amap);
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
				(bit(9, PA_value) << 9) |
				(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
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
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(5, amap->swizzle) << 15) |    // bit<15>(PA_value)
				(bit(4, amap->swizzle) << 14) |    // bit<11>(PA_value)
				(bit(3, amap->swizzle) << 13) |    // bit<10>(PA_value)
				(bit(2, amap->swizzle) << 12) |    // bit<12>(PA_value)
				(bit(1, amap->swizzle) << 11) |    // bit<13>(PA_value)
				(bit(14, PA_value) << 10) |
				(bit(9, PA_value) << 9) |
				(bit(0, amap->swizzle) << 8) |    // bit<8>(PA_value)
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

		void CommonCalcPAKSTrcParts20(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t temp = 0;

			temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(6, amap->swizzle)  << 16)  |    // bit<15>(PA_value)
                (bit(5, amap->swizzle)  << 15)  |    // bit<14>(PA_value)
                (bit(4, amap->swizzle)  << 14)  |    // bit<13>(PA_value)
                (bit(3, amap->swizzle)  << 13)  |    // bit<12>(PA_value)
                (bit(2, amap->swizzle)  << 12)  |    // bit<11>(PA_value)
                (bit(1, amap->swizzle)  << 11)  |    // bit<10>(PA_value)
                (bit(16, PA_value) << 10)       |
                (bit(9, PA_value) << 9)         |
                (bit(0, amap->swizzle)  << 8)   |    // bit<8>(PA_value)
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
                (bit(6, amap->swizzle)  << 16)  |    // bit<15>(PA_value)
                (bit(5, amap->swizzle)  << 15)  |    // bit<14>(PA_value)
                (bit(4, amap->swizzle)  << 14)  |    // bit<13>(PA_value)
                (bit(3, amap->swizzle)  << 13)  |    // bit<12>(PA_value)
                (bit(2, amap->swizzle)  << 12)  |    // bit<11>(PA_value)
                (bit(1, amap->swizzle)  << 11)  |    // bit<10>(PA_value)
                (bit(16, PA_value) << 10)       |
                (bit(9, PA_value) << 9)         |
                (bit(0, amap->swizzle)  << 8)   |    // bit<8>(PA_value)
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

        void computeuGpu(const AmapConf *conf, AddressMapV1 *amap)
        {
			uint64_t PA_value = amap->lower;
            switch (conf->amapExperiment) {
            case 0:
            case 1:
            case 2:
                amap->uGpu = (amap->partition & 2) >> 1;
            break;
            case 3:
                amap->uGpu = bit(11, PA_value) ^ bit(12, PA_value);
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
                amap->gnicPort = (bit(0, amap->partition) <<2) | amap->slice; break;
                //case 4
                //amap->gnicPort = bit(1, amap->partition); break; // 1 site
            case 3:
            case 4:
                amap->gnicPort = (bit(0, amap->partition) <<2) | amap->slice; break;
                // case 6:  // 3 site SMC 1/2
            case 8:
                amap->gnicPort = (bit(0, amap->partition) <<2) | amap->slice; break;
                // case 12: // 3 site 
            case 16:
                amap->gnicPort = (bit(0, amap->partition) <<2) | amap->slice; break;
            case 5:
            case 6:
            case 7: // unused
                amap->gnicPort = (bit(0, amap->partition) <<2) | amap->slice; break;
            case 9: // unused
            case 10:
            case 11:
            case 12:
            case 13: // unused
            case 14: // unused
            case 15: // unused
                amap->gnicPort = (bit(0, amap->partition) <<2) | amap->slice; break;
            case 20:
            case 22:
            case 24:
                amap->gnicPort = (bit(0, amap->partition) <<2) | amap->slice; break;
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

		void CommonCalcPAKSParts20(const AmapConf *conf, AddressMapV1 *amap) {
			AmapConf tmpConf = *conf;
			computeSwizzle(&tmpConf, amap);
			CommonCalcPAKSTrcParts20(conf, amap);
			return;
		}

		void CommonCalcPAKSParts24(const AmapConf *conf, AddressMapV1 *amap) {
			AmapConf tmpConf = *conf;
			computeSwizzle(&tmpConf, amap);
			CommonCalcPAKSTrcParts24(conf, amap);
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
					if (conf->numXbarL2Slices == 4 || conf->numXbarL2Slices == 6) {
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
						case 17:
						case 18:
						case 19:
							CommonCalcPAKSParts16(conf, amap);
							break;
						case 20:
						case 21:
						case 22:
						case 23:
							CommonCalcPAKSParts20(conf, amap);
							break;
						case 24:
							CommonCalcPAKSParts24(conf, amap);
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
							CommonCalcPAKSParts4(conf, amap);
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
						case 17:
						case 18:
						case 19:
						case 20:
						case 21:
						case 22:
						case 23:
							CommonCalcPAKSParts8(conf, amap);
							break;
						case 24:
							CommonCalcPAKSParts12(conf, amap);
							break;
						default:
							PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
							AMAP_ASSERT(0);
						}
					}
					else if (conf->numXbarL2Slices == 8) {
						switch (conf->numPartitions) {
						case 1:
							CommonCalcPAKSParts2(conf, amap);
							break;
						case 2:
							CommonCalcPAKSParts4(conf, amap);
							break;
						case 3:
							CommonCalcPAKSParts6(conf, amap);
							break;
						case 4:
							CommonCalcPAKSParts8(conf, amap);
							break;
						case 5:
							CommonCalcPAKSParts10(conf, amap);
							break;
						case 6:
							CommonCalcPAKSParts12(conf, amap);
							break;
						case 7:
							CommonCalcPAKSParts14(conf, amap);
							break;
						case 8:
							CommonCalcPAKSParts16(conf, amap);
							break;
						case 9:
						case 10:
							CommonCalcPAKSParts20(conf, amap);
							break;
						case 11:
						case 12:
						case 13:
						case 14:
						case 15:
						case 16:
						case 17:
						case 18:
						case 19:
						case 20:
						case 21:
						case 22:
						case 23:
						case 24:
							CommonCalcPAKSParts24(conf, amap);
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

		/*void computePAKSTrc(const AmapConf *conf, AddressMapV1 *amap) {
			amap->paks = 0;
			// Only pitch will need to do a swizzle before PAKS
			// We will deal with it in the switch statment below
			amap->lower = amap->pa;
			if (conf->swizzleCalc) {
				amap->swizzle = conf->swizzle;
				amap->swizzleCalc = conf->swizzleCalc;
			}
			else {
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
				case 17:
				case 18:
				case 19:
					CommonCalcPAKSTrcParts16(conf, amap);
					break;
				case 20:
				case 21:
				case 22:
				case 23:
					CommonCalcPAKSTrcParts20(conf, amap);
					break;
				case 24:
					CommonCalcPAKSTrcParts24(conf, amap);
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
					CommonCalcPAKSTrcParts4(conf, amap);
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
				case 17:
				case 18:
				case 19:
				case 20:
				case 21:
				case 22:
				case 23:
					CommonCalcPAKSTrcParts8(conf, amap);
					break;
				case 24:
					CommonCalcPAKSTrcParts12(conf, amap);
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
		}*/

		void commonCalcSwizzlePart1(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			upper_address = PA_value >> 8;
			/*
			# 2KB partition interleave
			gen_galois --title "ampere 1LTC 4slice"       \
			--generate-amap                               \
			--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 10 11 12 13 15 16"   \
			--primary-swizzle-mask "- - - - - - - -  1 -  -  1  -  -  -  -  -"   \
			--flip                 "- - - - - - - - 14 -  -  -  -  -  -  -  -"   \
			--flip                 "- - - - - - - - 11 -  -  -  -  -  -  -  -"   \
			--no-flip              "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
			--no-flip              "- - - - - - - -  - -  - 14  -  -  -  -  -" \
			--num-bits-address 40                                       \
			--seed 2          \
			--folding
			*/
			uint32_t galois[32] =
			{ 1, 0, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3 };
			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart2(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
			# 2KB partition interleave
			gen_galois --title "ampere 2LTC 4slice"       \
			--generate - amap                               \
			--address - bit - pos      "0 1 2 3 4 5 6 7  8 9 14 10 11 12 13 15 16"   \
			--primary - swizzle - mask "- - - - - - - -  1 -  -  1  1  -  -  -  -"   \
			--flip                 "- - - - - - - - 14 -  -  -  -  -  -  -  -"   \
			--flip                 "- - - - - - - - 12 -  -  -  -  -  -  -  -"   \
			--no - flip              "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
			--no - flip              "- - - - - - - -  - -  - 14 14  -  -  -  -" \
			--num - bits - address 40                                       \
			--seed 2          \
			--folding
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
			{ 1, 0, 2, 4, 5, 6, 1, 3, 5, 2, 6, 7, 4, 1, 3, 5, 4, 6, 3, 2, 4, 7, 5, 1, 6, 4, 7, 2, 6, 1, 3, 5 };
			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart3(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
			gen_galois --title "3LTC 4slice"       \
			--generate-amap                               \
			--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 10 11 12 13 15 16"   \
			--primary-swizzle-mask "- - - - - - - -  1 -  -  1  1  -  -  -  -"    \
			--flip                 "- - - - - - - - 14 -  -  -  -  -  -  -  -"  \
			--flip                 "- - - - - - - -  - -  - 15  -  -  -  -  -"   \
			--flip                 "- - - - - - - - 16 -  - 16  -  -  -  -  -"  \
			--flip                 "- - - - - - - - 12 -  -  -  -  -  -  -  -"   \
			--no-flip              "- - - - - - - -  - -  - 14 14  -  -  -  -"  \
			--num-bits-address 40  \
			--seed 0 \
			--folding \
			--swizzle-start-offset 9 \
			--primary-start-offset 11
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
			{ 1, 0, 2, 4, 1, 0, 1, 2, 3, 0, 6, 7, 5, 1, 6, 3, 7, 5, 4, 2, 7, 3, 1, 6, 5, 4, 2, 1, 5, 3, 2, 6 };
			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart4(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			const uint32_t num_swizzle_bits = 32;
			upper_address = PA_value >> 8;
			uint32_t hash[32];
			uint32_t i;

			switch (conf->numXbarL2Slices) {
			case 4:
			case 6:
			case 8:
			{
				/*
				# 2KB partition interleave
				# GNIC port = part[1:0]
				gen_galois --title "ampere 4LTC 4slice"       \
				--generate-amap                               \
				--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 10 11 12 13 15 16"   \
				--primary-swizzle-mask "- - - - - - - -  1 -  -  1  1  1  -  -  -"   \
				--flip                 "- - - - - - - - 14 -  -  -  -  -  -  -  -"   \
				--flip                 "- - - - - - - - 12 -  -  - 13  -  -  -  -"   \
				--no-flip              "- - - - - - - -  - -  - 15  -  -  -  -  -"   \
				--no-flip              "- - - - - - - -  - -  - 14 14 14  -  -  -" \
				--num-bits-address 40                                       \
				--seed 4          \
				--folding
				*/

				uint32_t galois[32] =
				{ 1, 0, 2, 4, 9, 7, 1, 13, 3, 10, 6, 7, 14, 11, 15, 8, 9, 4, 2, 12, 5, 10, 4, 8, 9, 11, 5, 3, 15, 13, 7, 12 };

				for (i = 0; i < num_swizzle_bits; ++i) {
					hash[i] = galois[i];
				}
				break;
			}
			case 2:
			{
				/*
				# 2KB partition interleave
				gen_galois --title "ampere 4LTC 2slice"       \
				--generate-amap                               \
				--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 10 11 12 13 15 16"   \
				--primary-swizzle-mask "- - - - - - - -  1 -  -  1  1  1  -  -  -"   \
				--flip                 "- - - - - - - - 14 -  -  -  -  -  -  -  -"   \
				--flip                 "- - - - - - - - 12 -  -  -  - 15  -  -  -"   \
				--no-flip              "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
				--no-flip              "- - - - - - - -  - -  - 14 14 14  -  -  -" \
				--num-bits-address 40                                       \
				--seed 3  \
				--folding
				*/
				uint32_t galois[32] =
				{ 1, 0, 2, 4, 9, 7, 1, 10, 3, 4, 11, 13, 8, 9, 6, 12, 2, 5, 15, 14, 7, 10, 1, 5, 3, 9, 13, 11, 8, 15, 14, 4 };
				for (i = 0; i < num_swizzle_bits; ++i) {
					hash[i] = galois[i];
				}
				break;
			}
			}

			CalcPAKSSwizzle(upper_address, hash, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart5(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
			#Note: SMC partitions 3,4,5,6 do not use uGPU = LTC[1:0] bits.
			# GNIC port = part[2:0]
			# LTC[4:2] = part[2:0]
			# LTC[1:0] = swizid
			# subp = slice[1]

			gen_galois --title "ampere 5LTC 4slice"       \
			--generate-amap                               \
			--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 10 11 12 13 15 16"   \
			--primary-swizzle-mask "- - - - - - - -  1 -  -  1  1  1  1  -  -"   \
			--flip                 "- - - - - - - - 14 -  -  -  -  -  -  -  -"   \
			--flip                 "- - - - - - - - 12 -  -  -  -  -  -  -  -"   \
			--no-flip              "- - - - - - - -  - -  -  -  - 15  -  -  -"   \
			--no-flip              "- - - - - - - -  - -  - 14 14 14 14  -  -" \
			--num-bits-address 40                                       \
			--seed 7          \
			--folding
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
			{ 1, 0, 2, 4, 9, 16, 1, 23, 19, 26, 24, 3, 30, 11, 31, 14, 9, 15, 29, 22, 12, 10, 25, 4, 5, 27, 20, 8, 18, 17, 7, 16 };

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart6(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
			gen_galois --title "ampere 6LTC 4slice"       \
			--generate-amap                               \
			--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 10 11 12 13 15 16"   \
			--primary-swizzle-mask "- - - - - - - -  1 -  -  1  1  1  1  -  -"   \
			--flip                 "- - - - - - - - 14 -  -  -  -  -  -  -  -"   \
			--flip                 "- - - - - - - - 12 -  -  -  -  -  -  -  -"   \
			--no-flip              "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
			--no-flip              "- - - - - - - -  - -  - 14 14 14 14  -  -" \
			--num-bits-address 40                                       \
			--seed 0          \
			--folding
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
			{ 1, 0, 2, 4, 9, 16, 1, 15, 3, 24, 7, 26, 10, 4, 5, 29, 2, 19, 30, 8, 31, 21, 6, 9, 23, 20, 28, 25, 16, 27, 22, 12 };

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart7(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
			# 2KB partition interleave
			#GNIC ports = part[2:1]
			gen_galois --title "ampere 7LTC 4slice"       \
			--generate-amap                               \
			--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 12 10 11 13 15 16"   \
			--primary-swizzle-mask "- - - - - - - -  1 -  -  1  1  1  1  -  -"   \
			--flip                 "- - - - - - - - 14 -  -  -  -  -  -  -  -"   \
			--flip                 "- - - - - - - - 12 -  - 13  - 13  -  -  -"   \
			--flip                 "- - - - - - - -  - -  -  - 16  -  -  -  -"   \
			--no-flip              "- - - - - - - - -  -  -  -  -  -  -  -  -"   \
			--no-flip              "- - - - - - - -  - -  - 14 14 14 14  -  -" \
			--num-bits-address 40                                       \
			--seed 7          \
			--folding
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
			{ 1, 0, 4, 8, 3, 26, 1, 23, 28, 14, 3, 24, 19, 31, 9, 15, 29, 12, 25, 5, 18, 20, 4, 8, 17, 10, 26, 7, 30, 22, 6, 13 };

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart8(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
            uint32_t hash[32];
			uint32_t i;
			upper_address = PA_value >> 8;

            switch(conf->amapExperiment) {
            case 0:
                {
			/*
			# 2KB partition interleave
			#GNIC ports = part[2:1]
			gen_galois --title "ampere 8LTC 4slice"       \
			--generate-amap                               \
			--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 12 10 11 13 15 16"   \
			--primary-swizzle-mask "- - - - - - - -  1 -  -  1  1  1  1  -  -"   \
			--flip                 "- - - - - - - - 14 -  -  -  - 17  -  -  -"   \
			--flip                 "- - - - - - - - 12 -  -  - 15 13  -  -  -"   \
			--flip                 "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
			--no-flip              "- - - - - - - - -  -  - 16  -  -  -  -  -"   \
			--no-flip              "- - - - - - - -  - -  - 14 14 14 14  -  -" \
			--num-bits-address 40                                       \
			--seed 7          \
			--folding
			*/
                    uint32_t galois[32] =
                        { 1, 0, 4, 8, 3, 24, 1, 23, 17, 11, 19, 3, 30, 31, 7, 20, 9, 15, 22, 12, 4, 5, 24, 18, 8, 14, 13, 27, 26, 6, 25, 21 };

                    for (i = 0; i < num_swizzle_bits; ++i) {
                        hash[i] = galois[i];
                    }
                }
            break;
            case 3:
                // uGPU = PA[11]^PA[12]
                {
                    /*
                      # 2KB partition interleave
                      #GNIC ports = part[2:1]
                      gen_galois --title "ampere 8LTC 4slice"   \
                      --generate-amap                                   \
                      --address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 12 10 11 13 15 16" \
                      --primary-swizzle-mask "- - - - - - - -  1 -  -  -  1  1  1  -  -" \
                      --flip                 "- - - - - - - - 14 -  -  -  - 17  -  -  -" \
                      --flip                 "- - - - - - - - 12 -  -  - 15 13  -  -  -" \
                      --flip                 "- - - - - - - -  - -  -  -  -  -  -  -  -" \
                      --no-flip              "- - - - - - - - -  -  -  -  -  -  -  -  -" \
                      --no-flip              "- - - - - - - -  - -  -  - 14 14 14  -  -" \
                      --num-bits-address 40                             \
                      --seed 7                                          \
                      --folding
                    */

                    uint32_t galois[32] =
                    // swizzle PC
                        {1, 0, 2, 5, 0, 10, 1, 7, 2, 12, 13, 9, 15, 3, 4, 10, 5, 6, 11, 15, 1, 9, 13, 3, 2, 10, 7, 6, 8, 11, 4, 5};

                    for (i = 0; i < num_swizzle_bits; ++i) {
                        hash[i] = galois[i];
                    }
            
                }
                break;
            }
            CalcPAKSSwizzle(upper_address, hash, num_swizzle_bits, amap);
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
			#Optimized for SMC
			#GNIC port = lTC[3:1]

			gen_galois --title "ampere 10LTC 4slice"       \
			--generate-amap                               \
			--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 13 10 11 12 15 16"   \
			--primary-swizzle-mask "- - - - - - - -  1 -  -  1  1  1  1  1  -"   \
			--flip                 "- - - - - - - - 14 -  -  -  - 13  -  -  -"   \
			--flip                 "- - - - - - - - 12 -  -  -  -  -  -  -  -"   \
			--flip                 "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
			--no-flip              "- - - - - - - -  - -  - 14 14 14 14 14  -" \
			--num-bits-address 40                                       \
			--seed 7          \
			--folding
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
			{ 1, 0, 4, 8, 17, 10, 1, 32, 33, 63, 3, 6, 52, 28, 22, 2, 23, 48, 5, 12, 49, 62, 35, 46, 42, 38, 37, 61, 59, 16, 58, 27 };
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
gen_galois --title "Hopper_12LTC_bankhit"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7  8 9 14 10 11 12 13 15 16"   \
--primary-swizzle-mask   "- - - - - - - -  1 -  -  1  1  1  1  1  -"   \
--secondary-swizzle-mask "- - - - - - - -  1 -  -  1  1  -  -  -  -"   \
--flip                   "- - - - - - - - 14 -  -  -  -  - 10  -  -"   \
--flip                   "- - - - - - - -  - -  -  -  -  - 16  -  -"   \
--no-flip                "- - - - - - - -  - -  - 14 14 14 14 14  -"   \
--no-flip                "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17      \
#--folding
			*/
            uint32_t hash[32];
			uint32_t i;
			upper_address = PA_value >> 8;
            switch(conf->amapExperiment) {
            case 0:
                {
            uint32_t galois[32] =
				// swizzle PC
                {1, 0, 18, 4, 45, 54, 1, 47, 58, 57, 31, 13, 12, 22, 41, 53, 30, 52, 51, 21, 2, 43, 28, 29, 19, 23, 38, 37, 39, 14, 5, 20};

            for (i = 0; i < num_swizzle_bits; ++i) {
					hash[i] = galois[i];
                }
                }
            break;
            case 1:
                /*
gen_galois --title "Hopper_12LTC" \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7  8 9 15 10 11 12 13 14 16"   \
--primary-swizzle-mask   "- - - - - - - -  1 -  -  1  1  1  1  1  -"   \
--secondary-swizzle-mask "- - - - - - - -  1 -  -  1  1  -  -  -  -"   \
--flip                   "- - - - - - - -  - -  -  - 13  - 11 10  -"   \
--flip                   "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
--no-flip                "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17      \
--folding
                */
                {
            uint32_t galois[32] =
				// swizzle PC
{1, 0, 34, 20, 45, 28, 58, 14, 44, 47, 35, 31, 6, 36, 26, 53, 9, 29, 46, 43, 49, 50, 37, 4, 17, 10, 5, 18, 38, 13, 25, 54};

            for (i = 0; i < num_swizzle_bits; ++i) {
					hash[i] = galois[i];
                }
                }
            break;
            case 2:
                {
                    /*
gen_galois --title "GH202_12LTC_bank_group"   \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7  8 9 14 10 11 12 13 15 16"   \
--primary-swizzle-mask   "- - - - - - - -  1 -  -  1  1  1  1  1  -"   \
--secondary-swizzle-mask "- - - - - - - -  1 -  -  1  1  -  -  -  -"   \
--flip                   "- - - - - - - - 14 -  - 13 15 10 11  -  -"   \
--flip                   "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
--no-flip                "- - - - - - - -  - -  - 14 14 14 14 14  -"   \
--no-flip                "- - - - - - - -  - -  -  - 16  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17      \
*/
    uint32_t galois[32] =
				// swizzle PC
{1, 0, 10, 20, 45, 19, 1, 54, 11, 22, 49, 38, 52, 6, 29, 34, 5, 31, 41, 4, 9, 21, 12, 3, 36, 13, 46, 50, 47, 14, 27, 44};
                
            for (i = 0; i < num_swizzle_bits; ++i) {
					hash[i] = galois[i];
                }
                }
            break;
            case 3:
                // uGPU = PA[11]^PA[12]
                {
/*
gen_galois --title "Hopper_12LTC_bankhit"   \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7  8 9 14 10 11 12 13 15 16"   \
--primary-swizzle-mask   "- - - - - - - -  1 -  -  1  1  -  1  1  -"   \
--secondary-swizzle-mask "- - - - - - - -  1 -  -  1  1  -  -  -  -"   \
--flip                   "- - - - - - - - 14 -  -  -  -  - 10  -  -"   \
--flip                   "- - - - - - - -  - -  -  -  -  - 16  -  -"   \
--no-flip                "- - - - - - - -  - -  - 14 14  - 14 14  -"   \
--no-flip                "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17      \
#--folding
*/

            uint32_t galois[32] =
				// swizzle PC
                {1, 0, 10, 4, 0, 9, 1, 27, 12, 21, 26, 28, 23, 22, 2, 13, 11, 26, 29, 30, 1, 12, 27, 14, 18, 15, 11, 6, 28, 31, 9, 13};

            //                {1, 0, 10, 4, 0, 26, 1, 29, 27, 20, 2, 7, 6, 13, 23, 5, 12, 14, 19, 18, 9, 3, 15, 25, 30, 28, 21, 22, 5, 2, 12, 18};

            for (i = 0; i < num_swizzle_bits; ++i) {
					hash[i] = galois[i];
                }

                }
                break;
            }
                CalcPAKSSwizzle(upper_address, hash, num_swizzle_bits, amap);
		}

        
		//void commonCalcSwizzlePart13(AmapConf *conf, AddressMapV1 *amap) {
		//	uint64_t PA_value = amap->lower;
		//	uint64_t upper_address;
		//	uint32_t num_swizzle_bits = 32;
		//}

		void commonCalcSwizzlePart14(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
			# 2KB partition interleave
			gen_galois --title "ampere 14LTC 4slice"       \
			--generate-amap                               \
			--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 13 12 10 11 15 16"   \
			--primary-swizzle-mask "- - - - - - - -  1 -  -  1  1  1  1  1  -"   \
			--flip                 "- - - - - - - - 14 -  -  -  -  -  -  -  -"   \
			--flip                 "- - - - - - - - 12 -  -  -  -  - 13  -  -"   \
			--flip                 "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
			--no-flip              "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
			--no-flip              "- - - - - - - -  - -  - 14 14 14 14 14  -" \
			--num-bits-address 40                                       \
			--seed 7          \
			--folding
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
			{ 1, 0, 8, 16, 5, 18, 1, 32, 38, 14, 33, 63, 3, 6, 28, 22, 2, 48, 49, 60, 19, 57, 50, 62, 21, 55, 35, 36, 61, 27, 29, 47 };

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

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
			# 2KB partition interleave
			gen_galois --title "ampere 16LTC 4slice"       \
			--generate-amap                               \
			--address-bit-pos      "0 1 2 3 4 5 6 7  8 9 14 13 12 10 11 15 16"   \
			--primary-swizzle-mask "- - - - - - - -  1 -  -  1  1  1  1  1  -"   \
			--flip                 "- - - - - - - - 14 -  -  -  -  - 13  -  -"   \
			--flip                 "- - - - - - - - 12 -  -  - 15 15  -  -  -"   \
			--flip                 "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
			--no-flip              "- - - - - - - -  - -  -  - 16  -  -  -  -"   \
			--no-flip              "- - - - - - - -  - -  - 14 14 14 14 14  -" \
			--num-bits-address 40                                       \
			--seed 7          \
			--folding
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
			{ 1, 0, 8, 16, 5, 18, 1, 44, 27, 38, 14, 63, 3, 4, 6, 28, 22, 33, 17, 47, 60, 21, 55, 46, 42, 32, 39, 37, 61, 49, 62, 19 };
			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart20(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
gen_galois --title "GH202_20LTC_partition_balance"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7  8 9 16 10 11 12 13 14 15"   \
--primary-swizzle-mask   "- - - - - - - -  1 -  -  1  1  1  1  1  1"   \
--secondary-swizzle-mask "- - - - - - - -  1 -  -  1  1  -  -  -  -"   \
--flip                   "- - - - - - - - 11 -  -  - 13 10  - 11  -"   \
--flip                   "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
--no-flip                "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17      
			*/
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
                {1, 0, 10, 37, 73, 21, 62, 85, 36, 22, 29, 46, 61, 26, 108, 18, 93, 98, 123, 81, 31, 9, 50, 41, 94, 7, 113, 116, 99, 68, 74, 121};

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
		}

		void commonCalcSwizzlePart24(AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->lower;
			uint64_t upper_address;
			uint32_t num_swizzle_bits = 32;
			/*
gen_galois --title "GH202_24LTC_partition_balance"       \
--generate-amap                               \
--address-bit-pos        "0 1 2 3 4 5 6 7  8 9 16 10 11 12 13 14 15"   \
--primary-swizzle-mask   "- - - - - - - -  1 -  -  1  1  1  1  1  1"   \
--secondary-swizzle-mask "- - - - - - - -  1 -  -  1  1  -  -  -  -"   \
--flip                   "- - - - - - - - 11 -  -  -  - 10  - 11 16"   \
--flip                   "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
--no-flip                "- - - - - - - -  - -  -  -  -  -  -  -  -"   \
--num-bits-address 40                                       \
--seed 17      
			*/
			// 24 DRAMs pa[16] in slice[1]
			upper_address = PA_value >> 8;
			uint32_t galois[32] =
                {1, 0, 10, 37, 73, 117, 62, 85, 124, 90, 69, 51, 98, 23, 94, 76, 59, 53, 70, 105, 5, 55, 121, 79, 61, 67, 38, 65, 115, 7, 21, 25};

			CalcPAKSSwizzle(upper_address, galois, num_swizzle_bits, amap);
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
				if (conf->numXbarL2Slices == 4 || conf->numXbarL2Slices == 6) {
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
					case 9:
					case 13:
					case 15: {
						commonCalcSwizzlePart15(conf, amap);
						break; }
					case 16:
					case 17:
					case 18:
					case 19:
						commonCalcSwizzlePart16(conf, amap);
						break;
					case 20:
					case 21:
					case 22:
					case 23: {
						commonCalcSwizzlePart20(conf, amap);
						break; }
					case 24: {
						commonCalcSwizzlePart24(conf, amap);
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
						commonCalcSwizzlePart6(conf, amap);
						break; }
					case 4: {
						commonCalcSwizzlePart4(conf, amap);
						break; }
					case 5:
					case 6:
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
					case 13: {
						commonCalcSwizzlePart6(conf, amap);
						break; }
					case 10:
					case 11:
						commonCalcSwizzlePart5(conf, amap);
						break;
					case 14:
					case 15: {
						commonCalcSwizzlePart7(conf, amap);
						break; }
					case 16:
					case 17:
					case 18:
					case 19:
					case 20:
					case 21:
					case 22:
					case 23: {
						commonCalcSwizzlePart8(conf, amap);
						break; }
					case 24: {
						commonCalcSwizzlePart12(conf, amap);
						break; }
					default:
						PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of partitions: %d\n", conf->numPartitions);
						AMAP_ASSERT(0);
					}
				}
				else if (conf->numXbarL2Slices == 8) {
					switch (conf->numPartitions) {
					case 1: {
						commonCalcSwizzlePart2(conf, amap);
						break; }
					case 2: {
						commonCalcSwizzlePart4(conf, amap);
						break; }
					case 3: {
						commonCalcSwizzlePart6(conf, amap);
						break; }
					case 4: {
						commonCalcSwizzlePart8(conf, amap);
						break; }
					case 5: {
						commonCalcSwizzlePart10(conf, amap);
						break; }
					case 6: {
						commonCalcSwizzlePart12(conf, amap);
						break; }
					case 7: {
						commonCalcSwizzlePart14(conf, amap);
						break; }
					case 8:
						commonCalcSwizzlePart16(conf, amap);
						break;
					case 9:
					case 10: {
						commonCalcSwizzlePart20(conf, amap);
						break; }
					case 11:
					case 12:
					case 13:
					case 14:
					case 15:
					case 16:
					case 17:
					case 18:
					case 19:
					case 20:
					case 21:
					case 22:
					case 23:
					case 24: {
						commonCalcSwizzlePart24(conf, amap);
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
			// We will expand 4 slice to 6 slice mapping 
			uint32_t tmpSlice = conf->numXbarL2Slices == 6 ? 4 : conf->numXbarL2Slices;
            // There is only 1 slice above divide for 4 slice config, so we must divide by 2.
            uint32_t numSlicesA = (conf->numPartitions * tmpSlice - conf->numSlicesFS)/2;

            // This maps 4 pages to a comptagline to allow 2MB pages not to cross CTLs

            // by partition, we mean LTC ID
            // call a table to map logical to arbitrary physical LTC mapping
            if (conf->is2PAsPerFB && conf->numXbarL2Slices == 4) {
                // divide by (96-FS) here
                amap->quotient = tmp / numSlicesA;
                amap->remainder = (uint32_t)(tmp % numSlicesA);
            }
            else {
                amap->quotient = tmp / numSlicesA;
                amap->remainder = (uint32_t)(tmp % numSlicesA);
            }
            //PRINTF(AMAP_INFO_TAG "q=%x, r=%x, o=%x\n", amap->quotient, amap->remainder, amap->offset);
        }

		void computePart(const AmapConf *conf, AddressMapV1 *amap) {
            // rem[0] = slice[1]
			amap->partition = amap->remainder >> 1;
			if (conf->numXbarL2Slices == 8) {
				// we will use highest bit of remainder as slice[2]
				amap->partition = (amap->remainder >> 1) % conf->numPartitions;
			}
		}

		void commoncalcSlice2Local(const AmapConf *conf, AddressMapV1 *amap) {
			amap->slice = (uint32_t)bit(8, amap->offset);
			amap->padr = (bits(10, 9, amap->offset) << 1) | bit(7, amap->offset);
			// l2addrin is byte aligned
			amap->padr = (amap->quotient << 3) | amap->padr;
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
			amap->slice = (uint32_t)bit(8, amap->offset);
			amap->padr = (bits(10, 9, amap->offset) << 1) | bit(7, amap->offset);
			switch (conf->numPartitions) {
			case 1:
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
			case 9:
			case 10:
			case 11:
			case 12:
			case 13:
			case 14:
			case 15:
			case 16:
			case 17:
			case 18:
			case 19:
            case 20:
			case 21:
			case 22:
			case 23:
            case 24:
				amap->padr = amap->padr | (amap->quotient << 3);
				amap->slice = (1 & amap->slice) | ((uint32_t)bit(0, amap->remainder) << 1);
				break;
            default:
				amap->padr = amap->padr | (amap->quotient << 3);
				amap->slice = (1 & amap->slice) | ((uint32_t)bit(0, amap->remainder) << 1);
                break;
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
			amap->slice = ((partSlice % 3) << 1) | bit(1, amap->slice);
			amap->padr = ((partSlice / 3) << 2) | (amap->padr & 0x3);
			//uint64_t partSlice = ((amap->padr >> 2) << 2) | amap->slice;
			//amap->slice = partSlice % 6;
			//amap->padr = ((partSlice / 6) << 2) | (amap->padr & 0x3);
		}

		void reverse6sliceTo4slice(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t partSlice = ((amap->padr >> 2) * 3) + (amap->slice >> 1);
			amap->slice = (bit(0, amap->slice) << 1) | bit(0, partSlice);
			amap->padr = ((partSlice >> 1) << 2) | (amap->padr & 0x3);
			//uint64_t partSlice = ((amap->padr >> 2) * 6) + amap->slice;
			//amap->slice = bits(1, 0, partSlice);
			//amap->padr = ((partSlice >> 2) << 2) | (amap->padr & 0x3);
		}

		void commoncalcSlice6Local(const AmapConf *conf, AddressMapV1 *amap) {
			amap->slice = (uint32_t)bit(8, amap->offset);
			amap->padr = (bits(10, 9, amap->offset) << 1) | bit(7, amap->offset);
			switch (conf->numPartitions) {
			case 1:
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
			case 9:
			case 10:
			case 11:
			case 12:
			case 13:
			case 14:
			case 15:
			case 16:
			case 17:
			case 18:
			case 19:
			case 21:
			case 22:
			case 23:
				amap->padr = amap->padr | (amap->quotient << 3);
				amap->slice = (1 & amap->slice) | ((uint32_t)bit(0, amap->remainder) << 1);
				break;
			case 20:
			case 24:
				switch (conf->partitionInterleave) {
				case 4096:
					amap->padr = amap->padr | (amap->quotient << 3);
					amap->slice = (1 & amap->slice) | ((uint32_t)bit(11, amap->offset) << 1);
					break;
				default:
					amap->padr = amap->padr | ((amap->quotient >> 1) << 3);
					amap->slice = (1 & amap->slice) | ((uint32_t)bit(0, amap->quotient) << 1);
					break;
				}
				break;
			}

			// do the 4 slice to 6 slice modification here.
			convert4sliceTo6slice(conf, amap);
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

		void commoncalcSlice8Local(const AmapConf *conf, AddressMapV1 *amap) {
			amap->slice = (uint32_t)bit(8, amap->offset);
			amap->padr = (bits(10, 9, amap->offset) << 1) | bit(7, amap->offset);
			switch (conf->numPartitions) {
			case 1:
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
			case 9:
			case 10:
			case 11:
			case 12:
			case 13:
			case 14:
			case 15:
			case 16:
			case 17:
			case 18:
			case 19:
			case 20:
			case 21:
			case 22:
			case 23:
			case 24:
				amap->padr = amap->padr | (amap->quotient << 3);
				amap->slice = (1 & amap->slice) | ((uint32_t)bit(0, amap->remainder) << 1);
				amap->slice = (((amap->remainder >> 1) / conf->numPartitions) << 2) | amap->slice;
				break;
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
			case 8:
				commoncalcSlice8Local(conf, amap);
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
				amap->l2Bank = (uint32_t)((bits(2, 1, amap->l2Set) + bit(3, amap->l2Set) + amap->l2Sector) % conf->numL2Banks);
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

        void commoncalc_l2address_local_set32768(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            // get_galois_strict --generate-cache --run-bits-address 50 --run-sets 32768 --seed 17
            const int num_swizzle_bits = 50;
            uint32_t galois[50] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 61, 7050, 17601, 22655, 12332, 23190, 24650, 16923, 21879, 6673, 24370, 23825, 4823, 2202, 12271, 15132, 16610, 18333, 8067, 27809, 18941, 29878, 5401, 16834, 27418, 12390, 5866, 7702, 19847, 31157, 11542, 13728, 18816, 27864, 30891};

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

        void commoncalc_l2address_local_set8192(const AmapConf *conf, AddressMapV1 *amap) {
             // Galois Swizzle
             // get_galois_strict --generate-cache --run-bits-address 50 --run-sets 8192 --seed 5
             const int num_swizzle_bits = 50;
             uint32_t galois[50] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 2251, 1210, 3412, 2099, 2977, 2338, 3851, 394, 2643, 7163, 1743, 91, 4909, 3898, 5851, 4106, 2675, 3351, 770, 389, 4682, 5375, 4250, 7324, 5757, 3864, 552, 7840, 252, 2970, 4177, 4154, 5885, 2286, 3623, 4326, 2136};
 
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
 
        void commoncalc_l2address_local_set6144(const AmapConf *conf, AddressMapV1 *amap) {
             // gen_galois_strict --generate-cache --num-bits-address 50 --num-sets 6144 --seed 15
             // Galois Swizzle
            const int num_swizzle_bits = 50;
            uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 1609, 962, 4004, 2744, 1659, 3537, 557, 554, 1690, 1002, 2448, 2378, 3488, 4044, 407, 994, 2449, 2823, 2455, 526, 4094, 3479, 111, 1263, 169, 3104, 685, 3980, 642, 2501, 2214, 227, 2639, 217, 744, 3946, 283, 2890};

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

        void commoncalc_l2address_local_set4096(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            // gen_galois --generate-cache --seed 11 --num-bits-address 40 --num-sets 4096
            const int num_swizzle_bits = 40;
            uint32_t galois[40] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 1269, 1478, 988, 3240, 1881, 742, 1584, 3545, 3673, 1788, 4005, 1932, 3954, 163, 2848, 2859, 3858, 338, 3469, 2611, 1134, 342, 1297, 3249, 2594, 2348, 2019, 168};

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

        void commoncalc_l2address_local_set2048(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            // gen_galois --generate-cache --num-bits-address 40 --num-sets 2048 --seed 117
            const int num_swizzle_bits = 32;
            uint32_t galois[40] =   {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 877, 998, 1868, 968, 1494, 1358, 1630, 1504, 230, 1774, 140, 1285, 670, 1930, 744, 1382, 1304, 1974, 618, 1379, 501, 242, 1470, 1615, 1257, 811, 1090, 1173, 981};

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

        void commoncalc_l2address_local_set1368(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            // gen_galois --generate-cache --num-bits-address 44 --num-sets 1368 --seed 8
            const int num_swizzle_bits = 44;
            uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 361, 254, 669, 591, 7, 908, 937, 288, 629, 171, 741, 577, 442, 598, 985, 756, 78, 416, 927, 490, 82, 329, 611, 421, 842, 303, 902, 728, 563, 108, 143, 340, 979, 24};

            // shift down by l2sets + 128B L2 cacheline size
            amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);

            // generate swizzle
            uint64_t upperAddressBits = amap->l2addrin >> (conf->numL2LineSizeBits);
            uint32_t l2set_swizzle = 0;
            for (int i = 0; i<num_swizzle_bits; ++i) {
                l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
            }

            // non pow-2 sets will require a % of the whole address to avoid bias
            uint64_t l2set = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
            amap->l2Set = l2set % conf->numL2Sets;
            calc_L2SECTOR_local(conf, amap);
        }
        
        uint32_t reverse_l2address_local_set1368(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            const int num_swizzle_bits = 44;
            uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 361, 254, 669, 591, 7, 908, 937, 288, 629, 171, 741, 577, 442, 598, 985, 756, 78, 416, 927, 490, 82, 329, 611, 421, 842, 303, 902, 728, 563, 108, 143, 340, 979, 24};

            // generate swizzle
            uint32_t l2_set_bits = (amap->l2Set + conf->numL2Sets - ((amap->l2Tag << conf->numL2SetsBits) % conf->numL2Sets)) % conf->numL2Sets;
            if (l2_set_bits >= (uint32_t)(1 << conf->numL2SetsBits)) {
                return 1;
            }

            uint64_t upperAddressBits = (amap->l2Tag << conf->numL2SetsBits) | l2_set_bits;
            uint32_t l2set_swizzle = 0;
            for (int i = 0; i<num_swizzle_bits; ++i) {
                l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
            }

            amap->padr = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
            return 0;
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

        void commoncalc_l2address_local_set684(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            // gen_galois --generate-cache --num-bits-address 44 --num-sets 684 --seed 17
            const int num_swizzle_bits = 44;
            uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 63, 110, 275, 86, 193, 116, 278, 119, 44, 274, 433, 113, 129, 349, 174, 111, 405, 76, 372, 466, 326, 131, 306, 25, 62, 145, 391, 284, 96, 236, 260, 126, 434, 202, 39};

            // shift down by l2sets + 128B L2 cacheline size
            amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);

            // generate swizzle
            uint64_t upperAddressBits = amap->l2addrin >> (conf->numL2LineSizeBits);
            uint32_t l2set_swizzle = 0;
            for (int i = 0; i<num_swizzle_bits; ++i) {
                l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
            }

            // non pow-2 sets will require a % of the whole address to avoid bias
            uint64_t l2set = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
            amap->l2Set = l2set % conf->numL2Sets;
            calc_L2SECTOR_local(conf, amap);
        }
        
        uint32_t reverse_l2address_local_set684(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            const int num_swizzle_bits = 44;
            uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 63, 110, 275, 86, 193, 116, 278, 119, 44, 274, 433, 113, 129, 349, 174, 111, 405, 76, 372, 466, 326, 131, 306, 25, 62, 145, 391, 284, 96, 236, 260, 126, 434, 202, 39};

            // generate swizzle
            uint32_t l2_set_bits = (amap->l2Set + conf->numL2Sets - ((amap->l2Tag << conf->numL2SetsBits) % conf->numL2Sets)) % conf->numL2Sets;
            if (l2_set_bits >= (uint32_t)(1 << conf->numL2SetsBits)) {
                return 1;
            }

            uint64_t upperAddressBits = (amap->l2Tag << conf->numL2SetsBits) | l2_set_bits;
            uint32_t l2set_swizzle = 0;
            for (int i = 0; i<num_swizzle_bits; ++i) {
                l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
            }

            amap->padr = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
            return 0;
        }

        void commoncalc_l2address_local_set672(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            // gen_galois --generate-cache --num-bits-address 44 --num-sets 672 --seed 30
            const int num_swizzle_bits = 44;
            uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 121, 150, 308, 135, 233, 79, 13, 476, 190, 455, 330, 335, 246, 166, 384, 227, 58, 38, 509, 86, 57, 303, 114, 125, 65, 28, 213, 421, 11, 496, 342, 167, 291, 356, 100};

            // shift down by l2sets + 128B L2 cacheline size
            amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);

            // generate swizzle
            uint64_t upperAddressBits = amap->l2addrin >> (conf->numL2LineSizeBits);
            uint32_t l2set_swizzle = 0;
            for (int i = 0; i<num_swizzle_bits; ++i) {
                l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
            }

            // non pow-2 sets will require a % of the whole address to avoid bias
            uint64_t l2set = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
            amap->l2Set = l2set % conf->numL2Sets;
            calc_L2SECTOR_local(conf, amap);
        }
        
        uint32_t reverse_l2address_local_set672(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            const int num_swizzle_bits = 44;
            uint32_t galois[num_swizzle_bits] =  {1, 2, 4, 8, 16, 32, 64, 128, 256, 121, 150, 308, 135, 233, 79, 13, 476, 190, 455, 330, 335, 246, 166, 384, 227, 58, 38, 509, 86, 57, 303, 114, 125, 65, 28, 213, 421, 11, 496, 342, 167, 291, 356, 100};

            // generate swizzle
            uint32_t l2_set_bits = (amap->l2Set + conf->numL2Sets - ((amap->l2Tag << conf->numL2SetsBits) % conf->numL2Sets)) % conf->numL2Sets;
            if (l2_set_bits >= (uint32_t)(1 << conf->numL2SetsBits)) {
                return 1;
            }

            uint64_t upperAddressBits = (amap->l2Tag << conf->numL2SetsBits) | l2_set_bits;
            uint32_t l2set_swizzle = 0;
            for (int i = 0; i<num_swizzle_bits; ++i) {
                l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
            }

            amap->padr = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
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

        void commoncalc_l2address_local_set342(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            // gen_galois --generate-cache --num-bits-address 44 --num-sets 342 --seed 60
            const int num_swizzle_bits = 44;
            uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 5, 58, 12, 168, 28, 55, 222, 3, 176, 211, 249, 66, 232, 117, 93, 25, 227, 70, 125, 144, 149, 242, 43, 255, 210, 253, 170, 155, 27, 163, 96, 130, 166, 92, 200, 7};

            // shift down by l2sets + 128B L2 cacheline size
            amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);

            // generate swizzle
            uint64_t upperAddressBits = amap->l2addrin >> (conf->numL2LineSizeBits);
            uint32_t l2set_swizzle = 0;
            for (int i = 0; i<num_swizzle_bits; ++i) {
                l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
            }

            // non pow-2 sets will require a % of the whole address to avoid bias
            uint64_t l2set = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
            amap->l2Set = l2set % conf->numL2Sets;
            calc_L2SECTOR_local(conf, amap);
        }
        
        uint32_t reverse_l2address_local_set342(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            const int num_swizzle_bits = 44;
            uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 5, 58, 12, 168, 28, 55, 222, 3, 176, 211, 249, 66, 232, 117, 93, 25, 227, 70, 125, 144, 149, 242, 43, 255, 210, 253, 170, 155, 27, 163, 96, 130, 166, 92, 200, 7};

            // generate swizzle
            uint32_t l2_set_bits = (amap->l2Set + conf->numL2Sets - ((amap->l2Tag << conf->numL2SetsBits) % conf->numL2Sets)) % conf->numL2Sets;
            if (l2_set_bits >= (uint32_t)(1 << conf->numL2SetsBits)) {
                return 1;
            }

            uint64_t upperAddressBits = (amap->l2Tag << conf->numL2SetsBits) | l2_set_bits;
            uint32_t l2set_swizzle = 0;
            for (int i = 0; i<num_swizzle_bits; ++i) {
                l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
            }

            amap->padr = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
            return 0;
        }

        void commoncalc_l2address_local_set320(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            // gen_galois --generate-cache --num-bits-address 40 --num-sets 320 --seed 3
            const int num_swizzle_bits = 40;
            uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 101, 114, 73, 221, 66, 15, 223, 156, 99, 121, 11, 220, 131, 86, 52, 195, 173, 184, 122, 134, 55, 171, 201, 148, 58, 25, 140, 233, 153, 212, 242, 204};

            // shift down by l2sets + 128B L2 cacheline size
            amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);

            // generate swizzle
            uint64_t upperAddressBits = amap->l2addrin >> (conf->numL2LineSizeBits);
            uint32_t l2set_swizzle = 0;
            for (int i = 0; i<num_swizzle_bits; ++i) {
                l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
            }

            // non pow-2 sets will require a % of the whole address to avoid bias
            uint64_t l2set = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
            amap->l2Set = l2set % conf->numL2Sets;
            calc_L2SECTOR_local(conf, amap);
        }
        
        uint32_t reverse_l2address_local_set320(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            const int num_swizzle_bits = 40;
            uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 101, 114, 73, 221, 66, 15, 223, 156, 99, 121, 11, 220, 131, 86, 52, 195, 173, 184, 122, 134, 55, 171, 201, 148, 58, 25, 140, 233, 153, 212, 242, 204};

            // generate swizzle
            uint32_t l2_set_bits = (amap->l2Set + conf->numL2Sets - ((amap->l2Tag << conf->numL2SetsBits) % conf->numL2Sets)) % conf->numL2Sets;
            if (l2_set_bits >= (uint32_t)(1 << conf->numL2SetsBits)) {
                return 1;
            }

            uint64_t upperAddressBits = (amap->l2Tag << conf->numL2SetsBits) | l2_set_bits;
            uint32_t l2set_swizzle = 0;
            for (int i = 0; i<num_swizzle_bits; ++i) {
                l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
            }

            amap->padr = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
            return 0;
        }

        void commoncalc_l2address_local_set288(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            // gen_galois --generate-cache --num-bits-address 40 --num-sets 288 --seed 49
            const int num_swizzle_bits = 40;
            uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 11, 42, 76, 217, 124, 223, 157, 50, 240, 251, 254, 207, 121, 115, 208, 204, 250, 195, 145, 246, 101, 99, 122, 95, 14, 40, 48, 161, 52, 234, 108, 30};

            // shift down by l2sets + 128B L2 cacheline size
            amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);

            // generate swizzle
            uint64_t upperAddressBits = amap->l2addrin >> (conf->numL2LineSizeBits);
            uint32_t l2set_swizzle = 0;
            for (int i = 0; i<num_swizzle_bits; ++i) {
                l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
            }

            // non pow-2 sets will require a % of the whole address to avoid bias
            uint64_t l2set = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
            amap->l2Set = l2set % conf->numL2Sets;
            calc_L2SECTOR_local(conf, amap);
        }
        
        uint32_t reverse_l2address_local_set288(const AmapConf *conf, AddressMapV1 *amap) {
            // Galois Swizzle
            const int num_swizzle_bits = 40;
            uint32_t galois[num_swizzle_bits] = {1, 2, 4, 8, 16, 32, 64, 128, 11, 42, 76, 217, 124, 223, 157, 50, 240, 251, 254, 207, 121, 115, 208, 204, 250, 195, 145, 246, 101, 99, 122, 95, 14, 40, 48, 161, 52, 234, 108, 30};

            // generate swizzle
            uint32_t l2_set_bits = (amap->l2Set + conf->numL2Sets - ((amap->l2Tag << conf->numL2SetsBits) % conf->numL2Sets)) % conf->numL2Sets;
            if (l2_set_bits >= (uint32_t)(1 << conf->numL2SetsBits)) {
                return 1;
            }

            uint64_t upperAddressBits = (amap->l2Tag << conf->numL2SetsBits) | l2_set_bits;
            uint32_t l2set_swizzle = 0;
            for (int i = 0; i<num_swizzle_bits; ++i) {
                l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
            }

            amap->padr = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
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
			amap->l2Tag = amap->l2addrin >> (conf->numL2SetsBits + conf->numL2LineSizeBits);

			// generate swizzle
			uint64_t upperAddressBits = amap->l2addrin >> (conf->numL2LineSizeBits);
			uint32_t l2set_swizzle = 0;
			for (int i = 0; i<num_swizzle_bits; ++i) {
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
			for (int i = 0; i<num_swizzle_bits; ++i) {
				l2set_swizzle = l2set_swizzle ^ (((upperAddressBits >> i) & 1)*galois[i]);
			}

			amap->padr = (amap->l2Tag << conf->numL2SetsBits) | l2set_swizzle;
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
            case 342:
                return reverse_l2address_local_set342(conf, amap);
                break;
            case 672:
                return reverse_l2address_local_set672(conf, amap);
                break;
            case 684:
                return reverse_l2address_local_set684(conf, amap);
                break;
            case 1368:
                return reverse_l2address_local_set1368(conf, amap);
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
            case 342:
                commoncalc_l2address_local_set342(conf, amap);
                break;
            case 512:
                commoncalc_l2address_local_set512(conf, amap);
                break;
            case 672:
                commoncalc_l2address_local_set672(conf, amap);
                break;
            case 684:
                commoncalc_l2address_local_set684(conf, amap);
                break;
            case 1024:
                commoncalc_l2address_local_set1024(conf, amap);
                break;
            case 1368:
                commoncalc_l2address_local_set1368(conf, amap);
                break;
            case 2048:
                commoncalc_l2address_local_set2048(conf, amap);
                break;
             case 4096:
                commoncalc_l2address_local_set4096(conf, amap);
                break;
             case 6144:
                commoncalc_l2address_local_set6144(conf, amap);
                break;
             case 8192:
                commoncalc_l2address_local_set8192(conf, amap);
                break;
            case 32768:
                commoncalc_l2address_local_set32768(conf, amap);
                break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid L2 sets: %d\n", conf->numL2Sets);
				AMAP_ASSERT(0);
			}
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
			// revert 6 slice to 4 slice so that we can use the same 4 slice mapping
			if (conf->numXbarL2Slices == 6) {
				reverse6sliceTo4slice(conf, amap);
			}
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
			else if (conf->numXbarL2Slices == 8) {
				if (!conf->is2PAsPerFB) {
					// 2 slices connects to subp.
					amap->subPartition = (uint32_t)bit(0, amap->partition);
				}
				else {
					amap->subPartition = (uint32_t)bit(2, amap->slice);
				}
			}
			else if (conf->numXbarL2Slices == 4 || conf->numXbarL2Slices == 6) { // gv100
				if (!conf->is2PAsPerFB) {
					amap->subPartition = (uint32_t)bit(0, amap->partition);
				}
				else {
					amap->subPartition = (uint32_t)bit(1, amap->slice);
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
			else if (conf->numXbarL2Slices == 4 || conf->numXbarL2Slices == 6) {
				if (!conf->is2PAsPerFB) {
                    switch(conf->amapExperiment) {
                    case 0:
                    case 1:
                    case 3:
                        amap->fbPadr = ((amap->fbPadr >> 3) << 5) |
                            (bit(1, amap->slice) << 4) |
                            (bits(2, 1, amap->fbPadr) << 2) |
                            (bit(0, amap->slice) << 1) |
                            bit(0, amap->fbPadr);
                    break;
                    case 2:
                        amap->fbPadr = ((amap->fbPadr >> 7) << 9) |
                            (bits(5,2, amap->fbPadr) << 5) |
                            (bit(1, amap->slice) << 4) |
                            (bit(6, amap->fbPadr) << 3) |
                            (bit(1, amap->fbPadr) << 2) |
                            (bit(0, amap->slice) << 1) |
                            bit(0, amap->fbPadr);
                    break;
                    }
                }
				else {
					// Place fbPadr[12] in PA[10] so upper address bit is column[10]
					// High bits change will break row remapping. I have to choose a lower row bits and it should not become a bank bit. use fbPadr[8]
					/*amap->fbPadr = ((amap->fbPadr >> 9) << 10) | (bits(7, 2, amap->fbPadr) << 4) | (bit(8, amap->fbPadr) << 3)
						| (bit(1, amap->fbPadr) << 2) | (bit(0, amap->slice) << 1) | bit(0, amap->fbPadr);*/
					// We will do 128B PC stride for HBM3 and independent channel will be connected to slice directly
                    amap->fbPadr = ((amap->fbPadr >> 8) << 9) | (bits(6, 3, amap->fbPadr) << 5)
                        | (bit(7, amap->fbPadr) << 4)
                        | (bit(2,amap->fbPadr) << 3) | (bit(0,amap->fbPadr) << 2) | (bit(0, amap->slice) << 1) | bit(1, amap->fbPadr);
				}
			}
			else if (conf->numXbarL2Slices == 8) {
				if (!conf->is2PAsPerFB) {
					amap->fbPadr = ((amap->fbPadr >> 3) << 6) |
						(bits(2, 1, amap->slice) << 4) |
						(bits(2, 1, amap->fbPadr) << 2) |
						(bit(0, amap->slice) << 1) |
						bit(0, amap->fbPadr);
				}
				else {
					amap->fbPadr = ((amap->fbPadr >> 3) << 5) |
						(bit(1, amap->slice) << 4) |
						(bits(2, 1, amap->fbPadr) << 2) |
						(bit(0, amap->slice) << 1) |
						bit(0, amap->fbPadr);
				}
			}
			else {
				PRINTF_ERROR(AMAP_ERROR_TAG "Only 2 slices and 1K partition interleave are supported in exp0\n");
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
                pseudo_channel = (uint32_t)(bit(1, fb_padr) | (bit(4, fb_padr) << 1));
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
            // We include PC in column bits because there are an xtra 2 bits slipped in here.  These page sizes
            // include all channels.  So 4KB = 4PC x 1KB each = 12 bits
            // This keeps us from refactoring perfsim every time PC changes.
            
            // 1KB page
			if (num_col_bits == 8) {
				amap->column = (uint32_t)((bits(2, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector) << 3) | bits(4, 2, amap->l2Offset));
				rb = bits(PA_MSB, 3, amap->fbPadr);
			}
            // 2KB page
            else if ((num_col_bits == 9) || ((conf->numDRAMPseudoChannels != 2) && (conf->numDRAMPseudoChannels != 4))) {
				amap->column = (uint32_t)((bits(3, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector) << 3) | bits(4, 2, amap->l2Offset));
				rb = bits(PA_MSB, 4, amap->fbPadr);
			}
            // 4KB page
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
				amap->extBank = (uint32_t)bit(1, bank);
			}

            // handle more than one rank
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
            // We get away with this because max 10 column bits.  Otherwise we would have to make a hole
            // for PC[] above col[9]
            // amap->column = (uint32_t)((bits(4, 0, amap->fbPadr) << 5) | (bits(1, 0, aligned_sector) << 3) | bits(4, 2, amap->l2Offset));
			if (conf->numDRAMPseudoChannels > 1) {
				amap->pseudoChannel = commoncalc_fb_padr_pseudo_channel(conf, amap->fbPadr, aligned_sector);
				// strip out PC bits
				// fbPadr starts at column[5]
				if (conf->pseudoChannelBits == 1) {
					amap->column = (uint32_t)(((amap->column >> 7) << 6) | bits(5, 0, amap->column));
				}
				else {
					amap->column = (uint32_t)(((amap->column >> 10) << 8) | (bits(8, 7, amap->column) << 6) | bits(5, 0, amap->column));
				}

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
            if (conf->is2PAsPerFB /*&& conf->numXbarL2Slices == 4*/) {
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

            if (conf->is2PAsPerFB /*&& conf->numXbarL2Slices == 4*/) {
                amap->subPartition = (ramif >> (RAMIF_ADDR_PART_BITS - 1)) & 1;
                tmp_ramif = tmp_ramif - ((uint64_t)amap->subPartition << (RAMIF_ADDR_PART_BITS - 1));
            }
            //else if (conf->is2PAsPerFB && conf->numXbarL2Slices == 2) {
            //    amap->subPartition = 0;
            //}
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
				if (conf->numXbarL2Slices == 4 || conf->numXbarL2Slices == 6) {
                    switch(conf->amapExperiment) {
                    case 0:
                    case 1:
                    case 3:
                        amap->padr = ((amap->fbPadr >> 5) << 3) | (bits(3, 2, amap->fbPadr) << 1) | (amap->fbPadr & 0x1);
                        amap->slice = (bit(4, amap->fbPadr) << 1) | (uint32_t)(bit(1, amap->fbPadr));
                        break;
                    case 2:
                        amap->padr = ((amap->fbPadr >> 9) << 7) | (bit(3, amap->fbPadr) << 6) |
                            (bits(8,5,amap->fbPadr) << 2) | (bit(2, amap->fbPadr) << 1) | bit(0, amap->fbPadr);
                        amap->slice = (bit(4, amap->fbPadr) << 1) | (uint32_t)(bit(1, amap->fbPadr));
                        break;
                    }
                }
				else {
					amap->padr = ((amap->fbPadr >> 2) << 1) | (amap->fbPadr & 0x1);
					amap->slice = (uint32_t)bit(1, amap->fbPadr);
				}
			}
			else {
				if (conf->numXbarL2Slices == 4 || conf->numXbarL2Slices == 6) {
					// Reversing column[10] in high order bit fbPadr[8]
					/*amap->padr = ((amap->fbPadr >> 10) << 9) |
						(bit(3, amap->fbPadr) << 8) |
						(bits(9, 4, amap->fbPadr) << 2) |
						(((amap->fbPadr & 0x4) >> 2) << 1) | (amap->fbPadr & 0x1);
					amap->slice = (amap->subPartition << 1) | ((uint32_t)bit(1, amap->fbPadr));*/
                            amap->padr = ((amap->fbPadr >> 9) << 8) |
                                (bit(4, amap->fbPadr) << 7) |
                                (bits(8, 5, amap->fbPadr) << 3) |
                                (bit(3,amap->fbPadr) << 2) |
                                (bit(0, amap->fbPadr) << 1) | bit(2, amap->fbPadr);
                            amap->slice = (amap->subPartition << 1) | ((uint32_t)bit(1, amap->fbPadr));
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
            // printf("column: 0x%x, row: 0x%x, bank: 0x%x, par: 0x%x, subp: 0x%x, psdo: 0x%x, extB: 0x%x\n",
                   //     amap->column, amap->row, amap->bank, amap->partition, amap->subPartition, amap->pseudoChannel, amap->extBank);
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

            // Space out holes in PC positions
			if (conf->numDRAMPseudoChannels > 1) {
                    tmp_col = (uint32_t)(((amap->column >> 8) << 10) |
                                     (0 << 9) |
                                     (bits(7, 6, amap->column) << 7) |
                                     (0 << 6) |
                                     bits(5, 0, amap->column));
            }

            // inputs: row, bank, extbank, col
			// want to recover fb_padr to reverse swizzle PC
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

            if (conf->numDRAMPseudoChannels == 2) {
                // reverse mapping from RBC where column is 1KB and has PC info
                uint32_t col_bit6 = commoncalc_fb_padr_pseudo_channel(conf, (((amap->fbPadr >> 2 << 1) | amap->pseudoChannel) << 1) | (uint32_t)bit(0, amap->fbPadr), 0);
                tmp_col = tmp_col | (col_bit6 << 6);
                // fix fbPadr to the right value instead of PC
                amap->fbPadr |= col_bit6 << 1;
            }

			// For ECC calculation, we need fb_padr without the 16/15 multiplication
			uint64_t tmp_fb_padr = amap->fbPadr;
			if (conf->isECCOn) {
				amap->fbPadr = reverseEccAddr(conf, amap->fbPadr);
			}

			reversefbpadr2padr(conf, amap);
			//cout << "rev fb_padr=0x" << std::hex << this->fb_padr << " m_padr=0x" << this->padr << " Q=0x" << this->q << " R=0x" << this->r << " O=0x" << this->o << endl;

			// since the forward map winds up with the ecc fb_padr and without the upper bit fiddling, make the reverse map match
			// must be before the pc calc.
			amap->fbPadr = tmp_fb_padr;

			amap->l2SectorMask = 1 << bits(4, 3, tmp_col);
			amap->l2Offset = (uint32_t)((bits(4, 3, tmp_col) << 5) | bits(2, 0, tmp_col) << 2);
			//this->l2offset = bits<2,0>(tmp_col)<<2;

			//cout << "reverse_RBCToXbar_part16 8 bank fb_padr=0x" << std::hex << this->fb_padr << " m_padr=0x" << this->padr << " Q=0x" << this->q << " R=0x" << this->r << " O=0x" << this->o << " slice=0x" << this->slice << " l2offset=0x" << this->l2offset << " sector_mask=0x" << this->sector_msk << endl;        

            // must reverse map PC
            amap->fbPadr = ((amap->fbPadr >> 5) <<5) |
                (bit(1,amap->pseudoChannel) << 4) |
                (bits(3,2, amap->fbPadr) << 2) |
                ((amap->pseudoChannel&1) << 1) |
                amap->fbPadr &1;

            uint32_t PC = commoncalc_fb_padr_pseudo_channel(conf, amap->fbPadr, 0);
            //printf("1 column: 0x%x, row: 0x%x, bank: 0x%x, par: 0x%x, subp: 0x%x, psdo: 0x%x, extB: 0x%x\n",
            //     amap->column, amap->row, amap->bank, amap->partition, amap->subPartition, amap->pseudoChannel, amap->extBank);

            // Put back unswizzled PC bits into fbPadr
            amap->fbPadr = ((amap->fbPadr >> 5) <<5) |
                (bit(1,PC) << 4) |
                (bits(3,2, amap->fbPadr) << 2) |
                ((PC&1) << 1) |
                amap->fbPadr &1;

			reversefbpadr2padr(conf, amap);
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
				// PartitionInterleave 2048
				amap->remainder = amap->partition;
				amap->quotient = amap->padr >> 3;
				amap->offset = (uint32_t)(((bits(2, 1, amap->padr)) << 9) |
					(amap->slice << 8) |
					(bit(0, amap->padr) << 7) |
					(hacksector << 5) |
					(amap->l2Offset & 31));
			}
			else if (conf->numXbarL2Slices == 4 || conf->numXbarL2Slices == 6) {
				amap->remainder = amap->partition;
				// quotient[0] is slice[1]

				if (conf->partitionInterleave == 4096) {
					amap->quotient = amap->padr >> 3;
					amap->offset =
						(uint32_t)(
						(bit(1, amap->slice) << 11) |
							(bits(2, 1, amap->padr) << 9) |
							((amap->slice & 1) << 8) |
							(bit(0, amap->padr) << 7) |
							(hacksector << 5) |
							(amap->l2Offset & 31));
				}
				else {
					amap->quotient = (amap->padr >> 3);
                    amap->remainder = (amap->partition << 1) | bit(1, amap->slice);
					amap->offset =
						(uint32_t)((bits(2, 1, amap->padr) << 9) |
						((amap->slice & 1) << 8) |
							(bit(0, amap->padr) << 7) |
							(hacksector << 5) |
							(amap->l2Offset & 31));
				}

			}
			else {
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of slices: %d\n", conf->numXbarL2Slices);
				AMAP_ASSERT(0);
			}

			// Generate PAKS from q, r, o
			uint32_t tmpSlice = conf->numXbarL2Slices == 6 ? 4 : conf->numXbarL2Slices;
            amap->paks = (amap->quotient * (conf->numPartitions * tmpSlice - conf->numSlicesFS)/2
                          + amap->remainder) * conf->partitionInterleave | amap->offset;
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
			int num_swizzle_bits = 32;

			uint32_t galois[32] = { 1, 0, 1, 2, 1, 3, 2, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3, 2, 1, 3 };
			uint64_t upper_address = PA_value >> 8;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(15, PA_value) << 15) |
				(bit(10, PA_value) << 14) |
				(bit(14, PA_value) << 13) |
				(bit(13, PA_value) << 12) |
				(bit(12, PA_value) << 11) |
				(bit(1, swizzle) << 10) |    // bit<11>(PA_value)
				(bit(9, PA_value) << 9) |
				(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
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

			uint32_t galois[32] = { 1, 0, 1, 2, 4, 5, 6, 3, 5, 2, 6, 7, 4, 1, 3, 5, 4, 6, 3, 2, 4, 7, 5, 1, 6, 4, 7, 2, 6, 1, 3, 5 };

			uint64_t upper_address = PA_value >> 8;   // start at bit 17 because 128KB is the minimum block that steps across all drams horizontally
													  // generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(15, PA_value) << 15) |
				(bit(10, PA_value) << 14) |
				(bit(14, PA_value) << 13) |
				(bit(13, PA_value) << 12) |
				(bit(2, swizzle) << 11) |    // bit<12>(PA_value)
				(bit(1, swizzle) << 10) |    // bit<11>(PA_value)
				(bit(9, PA_value) << 9) |
				(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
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

			uint32_t galois[32] = { 1, 0, 1, 2, 4, 1, 0, 2, 3, 0, 6, 7, 5, 1, 6, 3, 7, 5, 4, 2, 7, 3, 1, 6, 5, 4, 2, 1, 5, 3, 2, 6 };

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
				(bit(13, PA_value) << 12) |
				(bit(2, swizzle) << 11) |    // bit<12>(PA_value)
				(bit(1, swizzle) << 10) |    // bit<11>(PA_value)
				(bit(9, PA_value) << 9) |
				(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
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

			switch (conf->numXbarL2Slices) {
			case 4:
			case 6:
			{
				uint32_t galois[32] = { 1, 0, 1, 2, 4, 9, 7, 12, 3, 11, 6, 7, 15, 10, 14, 9, 8, 4, 2, 13, 5, 11, 4, 9, 8, 10, 5, 3, 14, 12, 7, 13 };
				uint64_t upper_address = PA_value >> 8;

				// generate swizzle
				uint64_t swizzle = 0;
				int i = 0;
				for (i = 0; i < num_swizzle_bits; ++i) {
					swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
				}

				temp =
					(bits(PA_MSB, 17, PA_value) << 17) |
					(bit(16, PA_value) << 16) |
					(bit(15, PA_value) << 15) |
					(bit(10, PA_value) << 14) |
					(bit(14, PA_value) << 13) |
					(bit(3, swizzle) << 12) |    // bit<13>(PA_value)
					(bit(2, swizzle) << 11) |    // bit<12>(PA_value)
					(bit(1, swizzle) << 10) |    // bit<11>(PA_value)
					(bit(9, PA_value) << 9) |
					(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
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
			}
			case 2:
			{
				// Galois Swizzle
				uint32_t galois[32] = { 1, 0, 1, 2, 4, 9, 7, 11, 3, 4, 10, 12, 9, 8, 6, 13, 2, 5, 14, 15, 7, 11, 1, 5, 3, 8, 12, 10, 9, 14, 15, 4 };
				uint64_t upper_address = PA_value >> 8;

				// generate swizzle
				uint64_t swizzle = 0;
				int i = 0;
				for (i = 0; i<num_swizzle_bits; ++i) {
					swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
				}

				temp =
					(bits(PA_MSB, 17, PA_value) << 17) |
					(bit(16, PA_value) << 16) |
					(bit(15, PA_value) << 15) |
					(bit(10, PA_value) << 14) |
					(bit(14, PA_value) << 13) |
					(bit(3, swizzle) << 12) |    // bit<13>(PA_value)
					(bit(2, swizzle) << 11) |    // bit<12>(PA_value)
					(bit(1, swizzle) << 10) |    // bit<11>(PA_value)
					(bit(9, PA_value) << 9) |
					(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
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
			}
			}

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
			{ 1, 0, 1, 2, 4, 9, 16, 23, 19, 27, 25, 3, 31, 10, 30, 15, 8, 14, 28, 22, 13, 11, 24, 4, 5, 26, 20, 9, 18, 17, 7, 16 };

			// start at bit 15 to rotate 32KB
			uint64_t upper_address = PA_value >> 8;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(15, PA_value) << 15) |
				(bit(10, PA_value) << 14) |
				(bit(4, swizzle) << 13) |    // bit<14>(PA_value)
				(bit(3, swizzle) << 12) |    // bit<13>(PA_value)
				(bit(2, swizzle) << 11) |    // bit<12>(PA_value)
				(bit(1, swizzle) << 10) |    // bit<11>(PA_value)
				(bit(9, PA_value) << 9) |
				(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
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

		void ReverseCommonCalcPAKSParts6(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;

			// Galois Swizzle
			const int num_swizzle_bits = 32;
			uint32_t galois[32] = { 1, 0, 1, 2, 4, 9, 16, 14, 3, 25, 7, 27, 11, 4, 5, 28, 2, 19, 31, 9, 30, 21, 6, 8, 23, 20, 29, 24, 16, 26, 22, 13 };
			// start at bit 15 to rotate 32KB
			uint64_t upper_address = PA_value >> 8;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(15, PA_value) << 15) |
				(bit(10, PA_value) << 14) |
				(bit(4, swizzle) << 13) |    // bit<14>(PA_value)
				(bit(3, swizzle) << 12) |    // bit<13>(PA_value)
				(bit(2, swizzle) << 11) |    // bit<12>(PA_value)
				(bit(1, swizzle) << 10) |    // bit<11>(PA_value)
				(bit(9, PA_value) << 9) |
				(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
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
			uint32_t galois[32] = { 1, 0, 1, 3, 4, 8, 27, 29, 23, 15, 2, 19, 25, 21, 9, 14, 22, 12, 18, 5, 24, 31, 4, 8, 26, 11, 16, 6, 20, 28, 7, 13 };
			// start at bit 15 to rotate 32KB
			uint64_t upper_address = PA_value >> 8;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(15, PA_value) << 15) |
				(bit(10, PA_value) << 14) |
				(bit(4, swizzle) << 13) |    // bit<14>(PA_value)
				(bit(1, swizzle) << 12) |    // bit<11>(PA_value)
				(bit(3, swizzle) << 11) |    // bit<13>(PA_value)
				(bit(2, swizzle) << 10) |    // bit<12>(PA_value)
				(bit(9, PA_value) << 9) |
				(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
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

            switch(conf->amapExperiment) {
            case 0:
                {
            uint32_t galois[32] = { 1, 0, 1, 3, 4, 8, 24, 30, 25, 10, 26, 2, 23, 22, 6, 28, 9, 14, 31, 12, 4, 5, 16, 27, 8, 15, 13, 18, 19, 7, 17, 29 };
			uint64_t upper_address = PA_value >> 8;
			// generate swizzle
			uint32_t swizzle = 0;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(15, PA_value) << 15) |
				(bit(10, PA_value) << 14) |
				(bit(4, swizzle) << 13) |    // bit<14>(PA_value)
				(bit(1, swizzle) << 12) |    // bit<11>(PA_value)
				(bit(3, swizzle) << 11) |    // bit<13>(PA_value)
				(bit(2, swizzle) << 10) |    // bit<12>(PA_value)
				(bit(9, PA_value) << 9) |
				(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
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
                }
            case 3:
                {
            uint32_t galois[32] =
                {1, 0, 1, 2, 5, 0, 10, 6, 2, 15, 14, 11, 12, 3, 5, 8, 4, 7, 9, 12, 1, 11, 14, 3, 2, 8, 6, 7, 10, 9, 5, 4};
			uint64_t upper_address = PA_value >> 8;
			// generate swizzle
			uint32_t swizzle = 0;
			for (int i = 0; i<num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(16, PA_value) << 16)       |
                (bit(15, PA_value) << 15)       |
                (bit(10, PA_value) << 14)       |
                (bit(3, swizzle)  << 13)  |    // bit<14>(PA_value)
                (bit(13, PA_value) << 12)       |
                (bit(2, swizzle)  << 11)  |    // bit<12>(PA_value)
                (bit(1, swizzle)  << 10)  |    // bit<11>(PA_value)
                (bit(9, PA_value) << 9)         |
                (bit(0, swizzle)  << 8)   |    // bit<8>(PA_value)
                (bit(7, PA_value) << 7)         |
                (bit(6, PA_value) << 6)         |
                (bit(5, PA_value) << 5)         |
                (bit(4, PA_value) << 4)         |
                (bit(3, PA_value) << 3)         |
                (bit(2, PA_value) << 2)         |
                (bit(1, PA_value) << 1)         |
                (bit(0, PA_value) << 0)         |
                0;
            // Reverse map uGPU PA[11]^PA[12]
            temp = temp ^ (bit(11,temp) << 12);

            break;
                }
            default:
                break;
            }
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
			uint32_t galois[32] = { 1, 0, 1, 10, 4, 8, 17, 32, 33, 54, 11, 14, 53, 29, 31, 10, 30, 49, 5, 12, 48, 55, 43, 38, 34, 46, 37, 60, 50, 17, 51, 18 };

			uint64_t upper_address = PA_value >> 8;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(5, swizzle) << 15) |    // bit<15>(PA_value)
				(bit(10, PA_value) << 14) |
				(bit(1, swizzle) << 13) |    // bit<11>(PA_value)
				(bit(4, swizzle) << 12) |    // bit<14>(PA_value)
				(bit(3, swizzle) << 11) |    // bit<13>(PA_value)
				(bit(2, swizzle) << 10) |    // bit<12>(PA_value)
				(bit(9, PA_value) << 9) |
				(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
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
				(bit(9, PA_value) << 9) |
				(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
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
            switch(conf->amapExperiment) {
            case 0:
                {
            uint32_t galois[32] =
                {1, 0, 1, 40, 4, 27, 42, 22, 15, 38, 28, 30, 31, 6, 12, 57, 29, 56, 21, 47, 40, 36, 53, 52, 3, 7, 58, 19, 59, 55, 5, 46};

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
                (bit(5, swizzle)  << 15)  |    // bit<15>(PA_value)
                (bit(10, PA_value) << 14)       |
                (bit(4, swizzle)  << 13)  |    // bit<14>(PA_value)
                (bit(3, swizzle)  << 12)  |    // bit<13>(PA_value)
                (bit(2, swizzle)  << 11)  |    // bit<12>(PA_value)
                (bit(1, swizzle)  << 10)  |    // bit<11>(PA_value)
                (bit(9, PA_value) << 9)         |
                (bit(0, swizzle)  << 8)   |    // bit<8>(PA_value)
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
                break;
            case 1:
                {
            uint32_t galois[32] =
                {1, 0, 11, 45, 50, 20, 54, 47, 9, 37, 3, 60, 31, 29, 15, 42, 21, 17, 36, 23, 24, 52, 28, 50, 55, 57, 51, 27, 48, 39, 35, 6};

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
                (bit(10, PA_value) << 15)       |
                (bit(5, swizzle)  << 14)  |    // bit<15>(PA_value)
                (bit(4, swizzle)  << 13)  |    // bit<14>(PA_value)
                (bit(3, swizzle)  << 12)  |    // bit<13>(PA_value)
                (bit(2, swizzle)  << 11)  |    // bit<12>(PA_value)
                (bit(1, swizzle)  << 10)  |    // bit<11>(PA_value)
                (bit(9, PA_value) << 9)         |
                (bit(0, swizzle)  << 8)   |    // bit<8>(PA_value)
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
                break;
            case 2:
                {
            uint32_t galois[32] =
                {1, 0, 1, 58, 47, 56, 43, 30, 3, 62, 52, 11, 26, 21, 61, 36, 46, 7, 39, 47, 57, 5, 23, 59, 49, 22, 51, 15, 50, 45, 40, 9};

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
                (bit(5, swizzle)  << 15)  |    // bit<15>(PA_value)
                (bit(10, PA_value) << 14)       |
                (bit(4, swizzle)  << 13)  |    // bit<14>(PA_value)
                (bit(3, swizzle)  << 12)  |    // bit<13>(PA_value)
                (bit(2, swizzle)  << 11)  |    // bit<12>(PA_value)
                (bit(1, swizzle)  << 10)  |    // bit<11>(PA_value)
                (bit(9, PA_value) << 9)         |
                (bit(0, swizzle)  << 8)   |    // bit<8>(PA_value)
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
                break;
            case 3:
                {
            uint32_t galois[32] =
                {1, 0, 1, 11, 4, 0, 9, 19, 13, 22, 17, 30, 29, 28, 11, 12, 3, 17, 31, 21, 1, 13, 16, 6, 24, 7, 3, 15, 30, 20, 8, 12};

            // {1, 0, 1, 29, 4, 0, 31, 10, 9, 14, 29, 24, 25, 26, 18, 5, 27, 6, 22, 23, 30, 28, 7, 20, 12, 17, 15, 19, 5, 29, 27, 23};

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
                (bit(4, swizzle)  << 15)  |    // bit<15>(PA_value)
                (bit(10, PA_value) << 14)       |
                (bit(3, swizzle)  << 13)  |    // bit<14>(PA_value)
                (bit(13, PA_value) << 12)       |
                (bit(2, swizzle)  << 11)  |    // bit<12>(PA_value)
                (bit(1, swizzle)  << 10)  |    // bit<11>(PA_value)
                (bit(9, PA_value) << 9)         |
                (bit(0, swizzle)  << 8)   |    // bit<8>(PA_value)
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
                break;
            }                    
            amap->lower = temp;
			return;
		}

		void ReverseCommonCalcPAKSParts13(const AmapConf *conf, AddressMapV1 *amap) {
			ReverseCommonCalcPAKSParts15(conf, amap);
		}

		void ReverseCommonCalcPAKSParts14(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;
			// Galois Swizzle
			const int num_swizzle_bits = 32;

			uint32_t galois[32] =
			{ 1, 0, 1, 18, 5, 8, 16, 32, 55, 31, 33, 46, 19, 23, 29, 7, 18, 48, 49, 61, 3, 57, 34, 47, 20, 38, 51, 37, 60, 11, 28, 62 };

			uint64_t upper_address = PA_value >> 8;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(5, swizzle) << 15) |    // bit<15>(PA_value)
				(bit(10, PA_value) << 14) |
				(bit(1, swizzle) << 13) |    // bit<11>(PA_value)
				(bit(2, swizzle) << 12) |    // bit<12>(PA_value)
				(bit(4, swizzle) << 11) |    // bit<14>(PA_value)
				(bit(3, swizzle) << 10) |    // bit<13>(PA_value)
				(bit(9, PA_value) << 9) |
				(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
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

		void ReverseCommonCalcPAKSParts15(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;
			// galois swizzle
			const int num_swizzle_bits = 32;
			uint32_t galois[32] = { 1, 0, 1, 26, 4, 8, 24, 28, 19, 21, 30, 29, 2, 6, 23, 7, 8, 4, 14, 16, 13, 18, 26, 3, 24, 20, 9, 25, 27, 12, 31, 5 };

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
				(bit(3, swizzle) << 12) |    // bit<13>(PA_value)
				(bit(1, swizzle) << 11) |    // bit<11>(PA_value)
				(bit(2, swizzle) << 10) |    // bit<12>(PA_value)
				(bit(9, PA_value) << 9) |
				(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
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

			uint32_t galois[32] = { 1, 0, 1, 18, 5, 8, 16, 45, 11, 58, 31, 35, 19, 5, 23, 29, 7, 44, 17, 51, 48, 20, 43, 50, 55, 45, 59, 41, 49, 60, 34, 3 };
			uint64_t upper_address = PA_value >> 8;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
				(bits(PA_MSB, 17, PA_value) << 17) |
				(bit(16, PA_value) << 16) |
				(bit(5, swizzle) << 15) |    // bit<15>(PA_value)
				(bit(10, PA_value) << 14) |
				(bit(1, swizzle) << 13) |    // bit<11>(PA_value)
				(bit(2, swizzle) << 12) |    // bit<12>(PA_value)
				(bit(4, swizzle) << 11) |    // bit<14>(PA_value)
				(bit(3, swizzle) << 10) |    // bit<13>(PA_value)
				(bit(9, PA_value) << 9) |
				(bit(0, swizzle) << 8) |    // bit<8>(PA_value)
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

		void ReverseCommonCalcPAKSParts20(const AmapConf *conf, AddressMapV1 *amap) {
			uint64_t PA_value = amap->paks;
			uint64_t temp = 0;
			// Galois Swizzle
			const int num_swizzle_bits = 32;

			uint32_t galois[32] =
                {1, 0, 5, 91, 54, 89, 39, 51, 80, 74, 73, 7, 122, 37, 12, 124, 25, 56, 71, 118, 18, 88, 79, 107, 67, 108, 69, 114, 57, 102, 82, 28};

			uint64_t upper_address = PA_value >> 8;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(10, PA_value) << 16)       |
                (bit(6, swizzle)  << 15)  |    // bit<16>(PA_value)
                (bit(5, swizzle)  << 14)  |    // bit<15>(PA_value)
                (bit(4, swizzle)  << 13)  |    // bit<14>(PA_value)
                (bit(3, swizzle)  << 12)  |    // bit<13>(PA_value)
                (bit(2, swizzle)  << 11)  |    // bit<12>(PA_value)
                (bit(1, swizzle)  << 10)  |    // bit<11>(PA_value)
                (bit(9, PA_value) << 9)         |
                (bit(0, swizzle)  << 8)   |    // bit<8>(PA_value)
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
                {1, 0, 43, 56, 85, 58, 39, 80, 51, 22, 103, 78, 91, 75, 67, 92, 116, 35, 94, 88, 84, 27, 127, 101, 25, 10, 61, 50, 125, 108, 115, 28};
                
			uint64_t upper_address = PA_value >> 8;
			// generate swizzle
			uint64_t swizzle = 0;
			int i = 0;
			for (i = 0; i < num_swizzle_bits; ++i) {
				swizzle = swizzle ^ (((upper_address >> i) & 1)*galois[i]);
			}

			temp =
                (bits(PA_MSB, 17, PA_value) << 17) |
                (bit(10, PA_value) << 16)       |
                (bit(6, swizzle)  << 15)  |    // bit<16>(PA_value)
                (bit(5, swizzle)  << 14)  |    // bit<15>(PA_value)
                (bit(4, swizzle)  << 13)  |    // bit<14>(PA_value)
                (bit(3, swizzle)  << 12)  |    // bit<13>(PA_value)
                (bit(2, swizzle)  << 11)  |    // bit<12>(PA_value)
                (bit(1, swizzle)  << 10)  |    // bit<11>(PA_value)
                (bit(9, PA_value) << 9)         |
                (bit(0, swizzle)  << 8)   |    // bit<8>(PA_value)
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
			if (conf->numXbarL2Slices == 6) {
				reverse6sliceTo4slice(conf, amap);
			}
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
					if (conf->numXbarL2Slices == 4 || conf->numXbarL2Slices == 6) {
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
						case 17:
						case 18:
						case 19:
							ReverseCommonCalcPAKSParts16(conf, amap);
							break;
						case 20:
						case 21:
						case 22:
						case 23:
							ReverseCommonCalcPAKSParts20(conf, amap);
							break;
						case 24:
							ReverseCommonCalcPAKSParts24(conf, amap);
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
							ReverseCommonCalcPAKSParts4(conf, amap);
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
						case 17:
						case 18:
						case 19:
						case 20:
						case 21:
						case 22:
						case 23:
							ReverseCommonCalcPAKSParts8(conf, amap);
							break;
						case 24:
							ReverseCommonCalcPAKSParts12(conf, amap);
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
			reversefbpadr2padr(conf, amap);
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
			switch (amap->swizid) {
			case 0:
				// Full GPU nothing to change
				break;
			case 1:
			case 2:
				// swizid 1/2 will use 12 LTC, 4 slice mapping
				tmpConf.numPartitions = conf->numPartitions / 2;
				tmpConf.numXbarL2Slices = 4;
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
				if ((amap->aperture == APERTURE_LOCAL) && (amap->pteKind != PTE_KIND_INVALID)) {
					amap->pa -= (conf->bottomAddr << 16);
					amap->pa -= (getSizeOfPartitionedMemory(conf) / 4) * (amap->swizid - 3);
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
				if ((amap->aperture == APERTURE_LOCAL) && (amap->pteKind != PTE_KIND_INVALID)) {
					amap->pa -= (conf->bottomAddr << 16);
					amap->pa -= (getSizeOfPartitionedMemory(conf) / 8) * (amap->swizid - 7);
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
				tmpConf.numPartitions = conf->numPartitions / 2;
				tmpConf.numXbarL2Slices = 4;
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
#ifndef NV_FBHUB_DEPRECATES_AMAP_HUBPORT
			amap->fbHubPort = amap->slice % conf->numFBHubPorts;
#endif
			amap->fbpId = amap->slice;
		}

		void transFBHubPort2Slice(const AmapConf *conf, AddressMapV1 *amap) {
			AMAP_ASSERT(conf->numFBHubPorts && "amaplib: FBHub ports not configured. Configure it first!\n");
			amap->slice = amap->fbpId;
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
				tmpConf.numPartitions = 1;
				tmpConf.numXbarL2Slices = 4;
				computePartitionInterleave(&tmpConf);
				amap->swizid = 0; // L2 bypass, force remote swizid to always 0;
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
			case 16: amap->nodeId = ENUM_node_id_t_NODE_FBP_16; break;
			case 17: amap->nodeId = ENUM_node_id_t_NODE_FBP_17; break;
			case 18: amap->nodeId = ENUM_node_id_t_NODE_FBP_18; break;
			case 19: amap->nodeId = ENUM_node_id_t_NODE_FBP_19; break;
			case 20: amap->nodeId = ENUM_node_id_t_NODE_FBP_20; break;
			case 21: amap->nodeId = ENUM_node_id_t_NODE_FBP_21; break;
			case 22: amap->nodeId = ENUM_node_id_t_NODE_FBP_22; break;
			case 23: amap->nodeId = ENUM_node_id_t_NODE_FBP_23; break;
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
			}
			else if (l2bypassMode == 2) {
				// we do not support l2bypass mode for ga100
				AMAP_ASSERT(0 && "amaplib:  we do not support l2bypass = 2");
				tmpConf.numPartitions = 2;
				tmpConf.numXbarL2Slices = 4;
				computePartitionInterleave(&tmpConf);
				amap->swizid = 0; // L2 bypass, force remote swizid to always 0;
			}

			amap->partition = amap->nodeId >> 1;
			if (conf->numXbarL2Slices == 6 && l2bypassMode == 0) {
				reverse6sliceTo4slice(conf, amap);
			}
			transPadr2PA(&tmpConf, amap);
		}


		// Access Counters exp0 specific defines (Changes to //hw/nvgpu/manuals/pri_fb.ref must be reflected here!)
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
			if (conf->numDRAMPseudoChannels >= 2 && conf->is2PAsPerFB) {
				PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_COL, ((amap->column / 8) << 1)); // Bug 1596224
			}
			else {
				PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_COL, (amap->column / 8));
			}
			// pseudo channel is deprecated in the register
			//PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_PC, amap->pseudoChannel);
			//uint64_t tmpRow = amap->row;
			//uint32_t tmpBank = amap->bank;
			//uint32_t tmpRank = 0;
			//if (conf->HBMRankEnable) {
			//	if (conf->numHBMBanks == 16) {
			//		tmpRank = (uint32_t)bit(0, amap->extBank);
			//	}
			//	else {
			//		tmpRank = (uint32_t)bit(3, amap->bank);
			//		tmpBank = (uint32_t)bits(2, 0, amap->bank);
			//	}
			//}
			PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_ROW, amap->row);
			PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_BANK, amap->bank);
			PACK_FIELD(amap->ECC_ERR_INJECTION_ADDR_EXT, NV_PFB_FBPA_ECC_ERR_INJECTION_ADDR_EXT_SID, amap->extBank);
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
			uint32_t remove_pc_bits = 0;
			if (conf->numDRAMPseudoChannels >= 2 && conf->is2PAsPerFB) {
				//HBM2 mode, handle the COL[5] bit specially
				//Insert a new bit as COL[5] and make it 0
				col_in_bits = ((col_in_bits >> 8) << 9) | (uint32_t)bits(7, 0, col_in_bits);
			}
			else if (conf->numDRAMPseudoChannels == 2) {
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
			//	if (conf->numHBMBanks == 8) {
			//		tmpRank = (uint32_t)bit(3, amap->bank);
			//		tmpBank = (uint32_t)bits(2, 0, amap->bank);
			//	}
			//	else {
			//		tmpRank = (uint32_t)bit(0, amap->extBank);
			//	}
			//}
			PACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_ROW, amap->row);
			PACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_BANK, amap->bank);
			amap->ECC_ADDR_EXT = 0;
			amap->ECC_ADDR_EXT2 = 0;
			PACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_COL, addr_ext_col);
			// pseudo channel is deprecated in the register
			//PACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_PSEUDO_CHANNEL, amap->pseudoChannel);
			PACK_FIELD(amap->ECC_ADDR_EXT2, NV_PFB_FBPA_ECC_ADDR_EXT2_SID, amap->extBank);
		}

		void transECCAddr2PA(const AmapConf *conf, AddressMapV1 *amap) {
			uint32_t addr_col = UNPACK_FIELD(amap->ECC_ADDR, NV_PFB_FBPA_ECC_ADDR_COL);
			uint32_t addr_ext_col = UNPACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_COL);
			uint32_t remove_pc_bits = 0;
			if (conf->numDRAMPseudoChannels == 2 && (!conf->is2PAsPerFB)) {
				remove_pc_bits = 1;
			}
			uint32_t col_in_bits = ((uint32_t)bits(10, 0, addr_col) << (conf->dramColBits + 5 - 11 - remove_pc_bits)) | (uint32_t)bits(conf->dramColBits + 5 - 11 - 1 - remove_pc_bits, 0, addr_ext_col);

			if (conf->numDRAMPseudoChannels >= 2 && conf->is2PAsPerFB) {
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
			// pseudo channel is deprecated in the register
			//amap->pseudoChannel = UNPACK_FIELD(amap->ECC_ADDR_EXT, NV_PFB_FBPA_ECC_ADDR_EXT_PSEUDO_CHANNEL);
			amap->extBank = UNPACK_FIELD(amap->ECC_ADDR_EXT2, NV_PFB_FBPA_ECC_ADDR_EXT2_SID);
			amap->column = (col_in_bits >> 5);//Convert bits to 4B aligned
			amap->EccErrInjection4BOffset = (uint32_t)bits(4, 0, col_in_bits);

			//if (conf->HBMRankEnable) {
			//	if (conf->numHBMBanks == 8) {
			//		amap->bank = (uint32_t)((bit(0, amap->extBank) << 3) | bits(2, 0, amap->bank));
			//		amap->extBank = 0;
			//	}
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
		    AMAP_ASSERT((amap->aperture != APERTURE_LOCAL) && "amaplib: The transPA2nDest function does not support local aperture");
			// 0 out SMC related config so the translation function will not get confused.
			//tmpConf.bottomAddr = 0;
			//tmpConf.topAddr = 0;
			//for (int i = 0; i < NUM_SMC_PARTITIONS; i++) {
			//	tmpConf.SMCPartitionTable[i] = 0;
			//}
			//tmpConf.revBottomAddr = 0;
			//tmpConf.revTopAddr = 0;

			//tmpConf.F = 0;
			//tmpConf.M = 0;
			//tmpConf.PBE = 0;
			//tmpConf.secT = 0;

			//amap->swizid = 0; //Force remote swizid to always 0, again, to be sure;

			uint64_t swizzledPA = 0;

			switch (amap->nDest) {
				// POR changes to have a xbar in the CPU so GPU does not need to calculate east VS west side of CPU. We can use slice[0] in P2R to select 2 destinations
			//case 2:
			//	// Use 4 LTC mapping (CPU mapping) so that the same function can be used to select C2C connection.
			//	tmpConf.numPartitions = 4;
			//	tmpConf.numXbarL2Slices = 4;
			//	// now we have different partition interleave values
			//	computePartitionInterleave(&tmpConf);
			//	transPA2Padr(&tmpConf, amap);
			//	// get the result out
			//	amap->indices = (uint32_t) bit(1, amap->partition);
			//	break;
			case 3:
				// Use 3 LTC mapping for 3 destinations
				/*tmpConf.numPartitions = 3;
				tmpConf.numXbarL2Slices = 4;*/
				// now we have different partition interleave values
				//computePartitionInterleave(&tmpConf);
				//transPA2Padr(&tmpConf, amap);
				// get the result out
				swizzledPA = amap->pa >> 8;   // James, please add your swizzle here :)
				amap->indices = swizzledPA % 3;
				break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of destinations: %d\n", amap->nDest);
				AMAP_ASSERT(0);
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
			case 9:
				conf->numPartitions = 8;
				break;
			case 11:
				conf->numPartitions = 10;
				break;
			case 13:
				conf->numPartitions = 12;
				break;
			case 15:
				conf->numPartitions = 14;
				break;
			case 17:
			case 18:
			case 19:
				conf->numPartitions = 16;
				break;
			case 21:
			case 22:
			case 23:
				conf->numPartitions = 20;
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
			case 16:
				conf->numL2SetsBits = 4;
				break;
			case 32:
				conf->numL2SetsBits = 5;
				break;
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
            case 288:
                conf->numL2SetsBits = 8;
                break;
            case 320:
                conf->numL2SetsBits = 8;
                break;
            case 342:
                conf->numL2SetsBits = 8;
                break;
			case 512:
				conf->numL2SetsBits = 9;
				break;
            case 672:
                conf->numL2SetsBits = 9;
                break;
            case 684:
                conf->numL2SetsBits = 9;
                break;
			case 1024:
				conf->numL2SetsBits = 10;
				break;
            case 1368:
                conf->numL2SetsBits = 10;
                break;
			case 2048:
				conf->numL2SetsBits = 11;
				break;
            case 4096:
                conf->numL2SetsBits = 12;
                break;
            case 6144:
                conf->numL2SetsBits = 13;
                break;
            case 8192:
                conf->numL2SetsBits = 13;
                break;
            case 32768:
                conf->numL2SetsBits = 15;
                break;
			default:
				PRINTF_ERROR(AMAP_ERROR_TAG "Invalid number of l2 sectors: %d\n", numL2Sets);
				AMAP_ASSERT(0);
				break;
			}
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
			if (bdualRank && numBanksPerRank == 16) {
				conf->numExtDRAMBanks = 1;
			}
			else {
				conf->numExtDRAMBanks = 0;
			}
			computeDramExtBankBits(conf);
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
			rowRemappingTable[rowRemapInput->FBPA][rowRemapInput->subp][rowRemapInput->rank][rowRemapInput->bank][rowRemapInput->index] = rowRemapInput->logicalRow;
		}

		void translateLogicalToPhysicalRow(const AmapConf *conf, RowRemappingInputParamsV1* rowRemapInput, uint32_t * physicalRow) {
			*physicalRow = rowRemapInput->logicalRow;

			if (conf->numRowBits == 0) {
				return;
			}

			for (int i = 0; i < MAX_NUM_TABLE_ENTRIES; i++) {
				if (rowRemappingTable[rowRemapInput->FBPA][rowRemapInput->subp][rowRemapInput->rank][rowRemapInput->bank][i] == rowRemapInput->logicalRow) {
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

			conf->topAddr = ((SMCSwizidParams->MEM_PARTITION_MIDDLE + SMCSwizidParams->MEM_PARTITION_BOTTOM) * conf->numPartitions * conf->numXbarL2Slices) >> 4;          // topAddr is 64KB aligned
			conf->bottomAddr = (SMCSwizidParams->MEM_PARTITION_BOTTOM * conf->numPartitions * conf->numXbarL2Slices) >> 4;       // topAddr is 64KB aligned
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

	} //namespace exp0
#ifdef USE_LOCAL_AMAPLIB
}
#endif

