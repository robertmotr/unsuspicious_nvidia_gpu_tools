/**
* @file tulit3.h
* @brief TULIT3 AMAP litter for Perfsim experiments
* @details
* @date Apr. 16, 2018
* @version 1.0
*/

#ifndef TULIT3_H
#define TULIT3_H

#include "amaplib_v1.h"
#ifdef ENABLE_AMAP_LIB
#include "amap_v1f.h"
#else
#include "amap_v1.h"
#endif

#ifdef USE_LOCAL_AMAPLIB
namespace AMAPLIB_HW {
#endif

    namespace tulit3 {

        /**
        * @brief amap configurations
        * @details
        */
        typedef struct {
            // Hardcoded chip configuration
            uint32_t numL2Sets;
            uint32_t numL2SetsBits;
            uint32_t fbDataBusWidth;
            uint32_t numL2Sectors;
            uint32_t numL2LineSizeBits;
            uint32_t numL2Banks;
            bool     l2BankSwizzleSetting;
            uint32_t numSubps;
            uint32_t eccPageSize;
            uint32_t ltcLinesPerPage;
            uint32_t eccLinesPerPage;

            // Dynamic chip configuration
            uint32_t numPartitions;
            uint32_t numPartitions_configured;
            uint32_t numXbarL2Slices;
            uint32_t numSlicesFS;
            uint32_t numDramBanks;
            uint32_t numExtDRAMBanks;
            uint32_t dramPageSize;
            uint32_t numDRAMPseudoChannels;
            bool     isBalancedLTCFS;
            bool     is2PAsPerFB;
            bool     isECCOn;
            uint32_t partitionInterleave;
            uint32_t dramBankBits;
            uint32_t numDRAMExtBanksBits;
            uint32_t pseudoChannelBits;
            uint32_t dramColBits;
            uint32_t dramColBitsAbove8;

            // HBM rank configs. Only for ECC register encoding and decoding
            uint32_t numHBMBanks;
            bool   HBMRankEnable;

            // CBC configuration
            bool     cbcConfigured;
            bool     isRawMode;
            uint32_t cbcBase;
            uint32_t cbcLineSize;
            uint32_t comptagLinesPerCacheLine;
            uint32_t GOBsPerComptagLinePerSlice;
            uint64_t swizzle;
            bool swizzleCalc;

            // Probe Filter configuration
            bool     pfConfigured;
            uint32_t pfNumSets;
            uint32_t pfNumSetsBits;
            uint32_t numL2LinesPerPFLine;
            uint32_t numL2LinesPerPFLineBits;

            // FBHub configuration
            uint32_t numFBHubPorts;
            uint32_t numAccCounterBanks;

            uint64_t backingStoreStartPA;
            uint64_t backingStoreAllocPA;
            uint8_t *backingStoreVA;
            uint32_t backingStoreChunkOverfetch;

            // Flag to support pitch as blocklinear
            bool newPitchSwizzle;

            // perfsim knob
            int amapExperiment;
            int amapExperiment2;
            int amapExperiment3;
            int amapExperiment4;

            // store SMC config input so MMU standsim can query them
            uint32_t F;
            uint32_t M;
            uint32_t PBE;
            uint32_t secT;

            // for SMC we need a swizzid table in P2R and R2P so we can divide GPU into multiple GPU partitions(slices)
            uint64_t bottomAddr;    // The address boundary between bottom and SMC region (64KB aligned)
            uint64_t topAddr;       // The address boundary between SMC region and top (64KB aligned)
            uint64_t secureTopAddr;           // stores the secure top address. Rule is we will force swizid 0 above secureTop
            uint32_t SMCPartitionTable[8];    // Stores for each SMC partition, what swizzid it gets mapped to
            uint64_t revBottomAddr;          // The address boundary between bottom and SMC region in raw address for reverse mapping
            uint64_t revTopAddr;             // The address boundary between SMC region and top in raw address for reverse mapping
        } AmapConf;

#define NUM_IDX_3SLICE 12
        /*
        ** How to map the tables **
        Substitute the following line and run amapcl to see how the table maps to slices:
        const uint32_t SingleSliceFSSliceTable[NUM_IDX_3SLICE] = { 0,1,2,3,4,5,6,7,8,9,10,11 };
        amapcl --cfg-file config/galit2.cfg --chip-name perfsim -n 12 -3 8 -6 8 -1 128 -4 128 -f 5 -c 3 -y 0

        In ga10x, 2KB DRAM page maps to two 1KB 16KB apart horizontally.  With 4 slices, each 1KB uses 2 slices,
        with the 2nd 1KB using the remaining 2 slices.  Left, right swapping of slice[0] inside each 1KB pair
        is from the swizzle in MMU.  It should toggle slice[0] in the 2nd 1KB block, so the second slice pair
        in the table are always swapped.  So slice ordering in the 12 location 3 slice table looks like this:
        { [0, 1, 3, 2], [0, 1, 3, 2], [0, 1, 3, 2] } with each group of 4 in brackets going to 2KB.
        
        The Padr table is not critical.  It simply needs to step for every set of {0, 1, 2} slices.
        It maps to L2 set.  Scrambling the padr order will upset CBC mapping and create waste.
        The fbpadr mapping in HW reverse maps 3 slice addressing back to original 4 slice
        mapping into FBPA.  So for FB, it's as if 3 slice never happened.  3 slice DRAM banks and friend trackers
        map the same as 4 slice.

        */
        const uint32_t SingleSliceFSSliceTable[NUM_IDX_3SLICE] = { 0,1,0,2,1,2,2,0,2,1,1,0 };
        const uint32_t SingleSliceFSPadrTable[NUM_IDX_3SLICE] =  { 0,0,1,0,1,1,2,2,3,2,3,3 };
        //const uint32_t SingleSliceFSPCTable[NUM_IDX_3SLICE] = { 0,1,0,1,0,1,1,0,1,0,1,0 };
        const uint32_t SingleSliceRevTable[NUM_IDX_3SLICE] = { 0,1,3,2,4,5,7,9,6,11,10,8 };
        //const uint32_t SingleSliceFSFBPadrInsertTable[NUM_IDX_3SLICE] = { 0,0,1,1,2,2,3,3,4,4,5,5 };

        const AmapVersion amapVersion = AMAP_V1;

        // perfsim knob
        void configAmapExperiment(AmapConf *conf, int value);
        void configAmapExperiment2(AmapConf *conf, int value);
        void configAmapExperiment3(AmapConf *conf, int value);
        void configAmapExperiment4(AmapConf *conf, int value);

        /**
        * @brief configure amap
        */
        void configAmap(const ConfParamsV1 *confParams, AmapConf *conf);

        /**
        * @brief print amap configuration
        */
        void printAmapConf(const AmapConf *conf);

        /**
        * @brief translate PA->RBC
        */
        void transPA2RBC(const AmapConf *conf, AddressMapV1 *amap);

        /**
        * @brief translate RBC->PA
        */
        void transRBC2PA(const AmapConf *conf, AddressMapV1 *amap);

        /**
        * @brief translate PA->(GPC, GnicPort)
        */
        void transPA2Gpc(const AmapConf *conf, AddressMapV1 *amap);

        /**
        * @brief translate PA->(Padr, slice, partition)
        */
        void transPA2Padr(const AmapConf *conf, AddressMapV1 *amap);

        //void transPA2PadrTrc(const AmapConf *conf, AddressMapV1 *amap);
        //void transSwizzleTrc(AmapConf *conf, AddressMapV1 *amap);

        /**
        * @brief translate (Padr, slice, partition)->PA
        */
        void transPadr2PA(const AmapConf *conf, AddressMapV1 *amap);

        /**
        * @brief translate Ramif->PA
        *
        */
        void transRamif2PA(const AmapConf *conf, AddressMapV1 *amap);

        // Padr, etc -> RBC
        void transPadr2RBC(const AmapConf *conf, AddressMapV1 *amap);

        // RBC -> Padr
        void transRBC2Padr(const AmapConf *conf, AddressMapV1 *amap);

        // PA -> PAKS, QRO
        //void transPA2Paks(const AmapConf *conf, AddressMapV1 *amap);

        // Padr, etc -> PAKS, QRO
        void transXbar2Paks(const AmapConf *conf, AddressMapV1 *amap);

        // for HAL FB stand_sim
        void transFBin2PA(const AmapConf *conf, AddressMapV1 *amap);

        // reformat dram parameter considering fb_raw
        void addFBRawInToDRAM(const AmapConf *conf, AddressMapV1 *amap);

        // reformat dram parameter considering remove fb_raw
        void removeFBRawFromDRAM(const AmapConf *conf, AddressMapV1 *amap);

        void computeRBSC2Ramif(const AmapConf *conf, AddressMapV1 *amap);

        // API for ECC register manipulation
        void transPA2ECCInj(const AmapConf *conf, AddressMapV1 *amap);
        void transPA2ECCAddr(const AmapConf *conf, AddressMapV1 *amap);
        void transECCAddr2PA(const AmapConf *conf, AddressMapV1 *amap);

        // API for CBC calculation
        void configCBC(uint32_t _CBCBase, uint32_t _CBCLineSize, AmapConf *conf);
        void configRawMode(bool is_raw, AmapConf *conf);
        void transCBC(const AmapConf *conf, AddressMapV1 *amap);
        //void transCBCTrc(const AmapConf *conf, AddressMapV1 *amap);
        void transCBC2Ramif(const AmapConf *conf, AddressMapV1 *amap);
        void transCBC2PA(const AmapConf *conf, AddressMapV1 *amap);
        void calcBackingStore(const AmapConf *conf, AddressMapV1 *amap);
        void calcComptaglineLimitFromBS(const AmapConf *conf, AddressMapV1 *amap);
        void configCBCSwizzle(const CbcSwizzleParamsV1 *confParams, AmapConf *conf);
        void configCBCParams(AmapConf *conf);

        // API for Probe Filter calculation
        void configPF(uint32_t _numPFSets, uint32_t _numL2LinesPerPFLine, AmapConf *conf);
        void transPFSet(const AmapConf *conf, AddressMapV1 *amap);
        void reversePFSet(const AmapConf *conf, AddressMapV1 *amap);

        // API for l2 set reverse mapping
        uint32_t reverseL2Set(const AmapConf *conf, AddressMapV1 *amap);

        void transAnchor(const AmapConf *conf, AddressMapV1 *amap);

        void transPA2RAW(const AmapConf *conf, AddressMapV1 *amap, uint32_t l2bypassMode);
        void transRAW2PA(const AmapConf *conf, AddressMapV1 *amap, uint32_t l2bypassMode);
        void calcMimcBank(const AmapConf *conf, const uint64_t page_addr, bool ut, uint32_t granularity, uint32_t * bank);
        void calcMomcBank(const AmapConf *conf, const uint64_t page_addr, uint32_t granularity, uint32_t * bank);

        // API for FBHUB port mapping
        void transSlice2FBHubPort(const AmapConf *conf, AddressMapV1 *amap);
        void transFBHubPort2Slice(const AmapConf *conf, AddressMapV1 *amap);

        // API for mapping raw address to swizid
        void getSwizidFromL2Location(const AmapConf *conf, AddressMapV1 *amap);

        void debugAmap(const AmapConf *conf, AddressMapV1 *amap, const char *caller = "");

        void configAmapPartitions(AmapConf *conf, uint32_t numPartitions);
        //void configAmapPitchAsBlocklinear(AmapConf *conf, bool pitchAsBlock);
        void configAmapSlicesFS(AmapConf *conf, uint32_t numSlicesFS);
        void configAmapL2Slices(AmapConf *conf, uint32_t numL2Slices);
        void configAmapL2Sectors(AmapConf * conf, uint32_t numL2Sectors);
        void configAmapL2Sets(AmapConf * conf, uint32_t numL2Sets);
        void configAmapL2Banks(AmapConf * conf, uint32_t numL2Banks);
        void configAmapDramBanks(AmapConf *conf, uint32_t numDramBanks);
        void configAmapExtDramBanks(AmapConf *conf, uint32_t numDramBanks);
        void configAmapDramPageSize(AmapConf *conf, uint32_t dramPageSize);
        void configAmapPseudoChannels(AmapConf *conf, uint32_t numPseudoChannels);
        void configAmap2PasPerFb(AmapConf *conf, bool b2PAsPerFb);
        void configBalancedLTCFS(AmapConf *conf, bool bBalanceLTCFS);
        void configAmapDramRanks(AmapConf *conf, bool bdualRank, uint32_t numBanksPerRank);
        void configAmapEccOn(AmapConf *conf, bool bEccOn);
        void configAmapEccPageSize(AmapConf *conf, uint32_t eccPageSize);
        void configAmapFBHubPorts(AmapConf *conf, uint32_t numFBHubPorts, uint32_t numAccCounterBanks);
        uint32_t commoncalc_fb_padr_pseudo_channel(const AmapConf *conf, uint64_t fb_padr, uint32_t sector, uint32_t num_pc_bits = 1);
        uint32_t swap_pseudo_channel(uint64_t pc);
        
        void configAmapSwizidTable(AmapConf * litterConf, const SMCSwizidTableParamsV1 * SMCSwizidParams);
        void getAmapSwizidTable(AmapConf * litterConf, SMCSwizidTableParamsV1 * SMCSwizidParams);
        void getLtcMaskFromSizid(AmapConf * litterConf, uint32_t swizid, uint64_t * ltcMask);
        void getSliceMaskFromSizid(AmapConf * litterConf, uint32_t swizid, uint64_t * sliceMask);
        void forceSwizid(AddressMapV1 *amap, uint32_t swizid);
        
        void getFBConfParamsLitter(const AmapConf *conf, AddressMapV1 *amap);
        void getLTCPartSlice(const AmapConf *conf, uint32_t fbpa_id, uint32_t fbpa_port, uint32_t * ltc, uint32_t * slice);
        uint32_t getLTCPartForDRAM(const AmapConf *conf, uint32_t fbpa_id, uint32_t subp);

        //HSHUB nvlink mapping
        int32_t nvlink_id(uint64_t addr, uint32_t nvlink_cnt, uint32_t data);
    } //end of name space
#ifdef USE_LOCAL_AMAPLIB
}
#endif

#endif
