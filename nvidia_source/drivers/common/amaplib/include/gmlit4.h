#ifndef GMLIT4_H
#define GMLIT4_H

#include "amaplib_v1.h"
#ifdef ENABLE_AMAP_LIB
#include "amap_v1f.h"
#else
#include "amap_v1.h"
#endif

#ifdef USE_LOCAL_AMAPLIB
namespace AMAPLIB_HW {
#endif

namespace gmlit4 {

    typedef struct {
        // Hardcoded chip configuration
        uint32_t numL2Sets;
        uint32_t numL2SetsBits;
        uint32_t fbDataBusWidth;
        uint32_t numL2Sectors;
        uint32_t numL2LineSizeBits;
        uint32_t numL2Banks;
        bool   l2BankSwizzleSetting;
        uint32_t numSubps;

        // Dynamic chip configuration
        uint32_t numPartitions;
        uint32_t numXbarL2Slices;
        uint32_t numDramBanks;
        uint32_t numExtDRAMBanks;
        uint32_t dramPageSize;
        uint32_t numDRAMPseudoChannels;
        bool   is2PAsPerFB;
        bool   isECCOn;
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
        bool   cbcConfigured;
        uint32_t cbcBase;
        uint32_t cbcLineSize;
        uint32_t comptagLinesPerCacheLine;
        uint32_t GOBsPerComptagLinePerSlice;
        uint64_t swizzle;
        bool swizzleCalc;

        //CBC Swizzle Params        
        uint64_t backingStoreStartPA;  
        uint64_t backingStoreAllocPA;       
        uint8_t *backingStoreVA;
        uint32_t backingStoreChunkOverfetch;
    } AmapConf;

    const AmapVersion amapVersion = AMAP_V1;

    // configure amap
    void configAmap(const ConfParamsV1 *confParams, AmapConf *conf);

    // print amap configuration
    void printAmapConf(const AmapConf *conf);

    // translate PA->RBC
    void transPA2RBC(const AmapConf *conf, AddressMapV1 *gmlit4Map);

    // translate RBC->PA
    void transRBC2PA(const AmapConf *conf, AddressMapV1 *gmlit4Map);

    // translate PA->(Padr, slice, partition)
    void transPA2Padr(const AmapConf *conf, AddressMapV1 *gmlit4Map);

    void transPA2PadrTrc(const AmapConf *conf, AddressMapV1 *gmlit4Map);
    void transSwizzleTrc(AmapConf *conf, AddressMapV1 *gplit3Map);

    // translate (Padr, slice, partition)->PA
    void transPadr2PA(const AmapConf *conf, AddressMapV1 *gmlit4Map);

    // translate Ramif->PA
    void transRamif2PA(const AmapConf *conf, AddressMapV1 *gmlit4Map);

    // Padr, etc -> RBC
    void transPadr2RBC(const AmapConf *conf, AddressMapV1 *gmlit4Map);

    // RBC -> Padr
    void transRBC2Padr(const AmapConf *conf, AddressMapV1 *gmlit4Map);

    // PA -> PAKS, QRO
    void transPA2Paks(const AmapConf *conf, AddressMapV1 *gmlit4Map);

    // Padr, etc -> PAKS, QRO
    void transXbar2Paks(const AmapConf *conf, AddressMapV1 *gmlit4Map);

    // for HAL FB stand_sim
    void transFBin2PA(const AmapConf *conf, AddressMapV1 *gmlit4Map);

    // reformat dram parameter considering fb_raw
    void addFBRawInToDRAM(const AmapConf *conf, AddressMapV1 *amap);

    // reformat dram parameter considering remove fb_raw
    void removeFBRawFromDRAM(const AmapConf *conf, AddressMapV1 *amap);

    void computeRBSC2Ramif(const AmapConf *conf, AddressMapV1 *gmlit4Map);

    // API for ECC register manipulation
    void transPA2ECCInj(const AmapConf *conf, AddressMapV1 *gmlit4Map);
    void transPA2ECCAddr(const AmapConf *conf, AddressMapV1 *gmlit4Map);
    void transECCAddr2PA(const AmapConf *conf, AddressMapV1 *gmlit4Map);

    // API for CBC calculation
    void configCBC(uint32_t _CBCBase, uint32_t _CBCLineSize, AmapConf *conf);
    void transCBC(const AmapConf *conf, AddressMapV1 *gmlit4Map);
    void transCBCTrc(const AmapConf *conf, AddressMapV1 *gmlit4Map);
    void transCBC2Ramif(const AmapConf *conf, AddressMapV1 *gmlit4Map);
    void transCBC2PA(const AmapConf *conf, AddressMapV1 *gmlit4Map);
    void configCBCSwizzle(const CbcSwizzleParamsV1 *confParams, AmapConf *conf);   
    void configCBCParams(AmapConf *conf);

    void debugAmap(const AmapConf *conf, AddressMapV1 *gmlit4Map, const char *caller="");

    void configAmapPartitions(AmapConf *gmlit4Conf, uint32_t numPartitions);
    void configAmapL2Slices(AmapConf *gmlit4Conf, uint32_t numL2Slices);
    void configAmapDramBanks(AmapConf *gmlit4Conf, uint32_t numDramBanks);
    void configAmapExtDramBanks(AmapConf *gmlit4Conf, uint32_t numDramBanks);
    void configAmapDramPageSize(AmapConf *gmlit4Conf, uint32_t dramPageSize);
    void configAmapPseudoChannels(AmapConf *gmlit4Conf, uint32_t numPseudoChannels);
    void configAmap2PasPerFb(AmapConf *gmlit4Conf, bool b2PAsPerFb);
    void configAmapDramRanks(AmapConf *gmlit4Conf, bool bdualRank, uint32_t numBanksPerRank);
    uint32_t commoncalc_fb_padr_pseudo_channel (uint64_t fb_padr, uint32_t sector); 
} //end of name space
#ifdef USE_LOCAL_AMAPLIB
}
#endif


#endif
