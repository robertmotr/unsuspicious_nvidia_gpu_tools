/**
 * @file gvlit1.h
 * @brief GVLIT1 AMAP litter
 * @details
 * @author Long Chen (longc@nvidia.com)
 * @date Mar. 22, 2016
 * @version 1.0
 */

#ifndef GVLIT1_H
#define GVLIT1_H

#include "amaplib_v1.h"
#ifdef ENABLE_AMAP_LIB
#include "amap_v1f.h"
#else
#include "amap_v1.h"
#endif

#ifdef USE_LOCAL_AMAPLIB
namespace AMAPLIB_HW {
#endif

namespace gvlit1 {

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
        uint32_t numXbarL2Slices;
        uint32_t numDramBanks;
        uint32_t numExtDRAMBanks;
        uint32_t dramPageSize;
        uint32_t numDRAMPseudoChannels;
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
    } AmapConf;

    const AmapVersion amapVersion = AMAP_V1;

    void getFBConfParamsLitter (const AmapConf *conf, AddressMapV1 *gvlit1Map);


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
    void transPA2RBC(const AmapConf *conf, AddressMapV1 *gvlit1Map);

    /**
     * @brief translate RBC->PA
     */
    void transRBC2PA(const AmapConf *conf, AddressMapV1 *gvlit1Map);

    /**
     * @brief translate PA->(Padr, slice, partition)
     */
    void transPA2Padr(const AmapConf *conf, AddressMapV1 *gvlit1Map);

    void transPA2PadrTrc(const AmapConf *conf, AddressMapV1 *gvlit1Map);
    void transSwizzleTrc(AmapConf *conf, AddressMapV1 *gvlit1Map);

    /**
     * @brief translate (Padr, slice, partition)->PA
     */
    void transPadr2PA(const AmapConf *conf, AddressMapV1 *gvlit1Map);

    /**
     * @brief translate Ramif->PA
     *
     */
    void transRamif2PA(const AmapConf *conf, AddressMapV1 *gvlit1Map);

    // Padr, etc -> RBC
    void transPadr2RBC(const AmapConf *conf, AddressMapV1 *gvlit1Map);

    // RBC -> Padr
    void transRBC2Padr(const AmapConf *conf, AddressMapV1 *gvlit1Map);

    // PA -> PAKS, QRO
    void transPA2Paks(const AmapConf *conf, AddressMapV1 *gvlit1Map);

    // Padr, etc -> PAKS, QRO
    void transXbar2Paks(const AmapConf *conf, AddressMapV1 *gvlit1Map);

    // for HAL FB stand_sim
    void transFBin2PA(const AmapConf *conf, AddressMapV1 *gvlit1Map);

    // reformat dram parameter considering fb_raw
    void addFBRawInToDRAM(const AmapConf *conf, AddressMapV1 *amap);

    // reformat dram parameter considering remove fb_raw
    void removeFBRawFromDRAM(const AmapConf *conf, AddressMapV1 *amap);

    void computeRBSC2Ramif(const AmapConf *conf, AddressMapV1 *gvlit1Map);

    // API for ECC register manipulation
    void transPA2ECCInj(const AmapConf *conf, AddressMapV1 *gvlit1Map);
    void transPA2ECCAddr(const AmapConf *conf, AddressMapV1 *gvlit1Map);
    void transECCAddr2PA(const AmapConf *conf, AddressMapV1 *gvlit1Map);

    // API for CBC calculation
    void configCBC(uint32_t _CBCBase, uint32_t _CBCLineSize, AmapConf *conf);
    void transCBC(const AmapConf *conf, AddressMapV1 *gvlit1Map);
    void transCBCTrc(const AmapConf *conf, AddressMapV1 *gvlit1Map);
    void transCBC2Ramif(const AmapConf *conf, AddressMapV1 *gvlit1Map);
    void transCBC2PA(const AmapConf *conf, AddressMapV1 *gvlit1Map);
    void calcBackingStore(const AmapConf *conf, AddressMapV1 *gvlit1Map);
    void calcComptaglineLimitFromBS(const AmapConf *conf, AddressMapV1 *gvlit1Map);
    void configCBCSwizzle(const CbcSwizzleParamsV1 *confParams, AmapConf *conf);               
    void configCBCParams(AmapConf *conf);

	// API for Probe Filter calculation
	void configPF(uint32_t _numPFSets, uint32_t _numL2LinesPerPFLine, AmapConf *conf);
	void transPFSet(const AmapConf *conf, AddressMapV1 *gvlit1Map);
    void reversePFSet(const AmapConf *conf, AddressMapV1 *gvlit1Map);

    // API for l2 set reverse mapping
    uint32_t reverseL2Set(const AmapConf *conf, AddressMapV1 *amap);

    void transPA2RAW(const AmapConf *conf, AddressMapV1 *gvlit1Map, bool throughNVLink);
    void transRAW2PA(const AmapConf *conf, AddressMapV1 *gvlit1Map, bool throughNVLink);
    void calcMimcBank(const AmapConf *conf, const uint64_t page_addr, bool ut, uint32_t granularity, uint32_t * bank);
    void calcMomcBank(const AmapConf *conf, const uint64_t page_addr, uint32_t granularity, uint32_t * bank);

    // API for FBHUB port mapping
    void transSlice2FBHubPort(const AmapConf *conf, AddressMapV1 *gvlit1Map);
    void transFBHubPort2Slice(const AmapConf *conf, AddressMapV1 *gvlit1Map);

    void debugAmap(const AmapConf *conf, AddressMapV1 *gvlit1Map, const char *caller="");

    void configAmapPartitions(AmapConf *gvlit1Conf, uint32_t numPartitions);
    void configAmapPitchAsBlocklinear(AmapConf *gvlit1Conf, bool pitchAsBlock);
    void configAmapL2Slices(AmapConf *gvlit1Conf, uint32_t numL2Slices);
    void configAmapL2Sectors(AmapConf * gvlit1Conf, uint32_t numL2Sectors);
    void configAmapDramBanks(AmapConf *gvlit1Conf, uint32_t numDramBanks);
    void configAmapExtDramBanks(AmapConf *gvlit1Conf, uint32_t numDramBanks);
    void configAmapDramPageSize(AmapConf *gvlit1Conf, uint32_t dramPageSize);
    void configAmapPseudoChannels(AmapConf *gvlit1Conf, uint32_t numPseudoChannels);
    void configAmap2PasPerFb(AmapConf *gvlit1Conf, bool b2PAsPerFb);
    void configAmapDramRanks(AmapConf *gvlit1Conf, bool bdualRank, uint32_t numBanksPerRank);
    void configAmapEccOn(AmapConf *gvlit1Conf, bool bEccOn);
    void configAmapEccPageSize(AmapConf *gvlit1Conf, uint32_t eccPageSize);
    void configAmapFBHubPorts(AmapConf *gvlit1Conf, uint32_t numFBHubPorts, uint32_t numAccCounterBanks);
    uint32_t commoncalc_fb_padr_pseudo_channel (uint64_t fb_padr, uint32_t sector); 
} //end of name space
#ifdef USE_LOCAL_AMAPLIB
}
#endif

#endif
