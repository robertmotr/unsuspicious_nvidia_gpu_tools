#ifndef GVLIT3_H

#define GVLIT3_H

#include "amaplib_v1.h"
#ifdef ENABLE_AMAP_LIB
#include "amap_v1f.h"
#else
#include "amap_v1.h"
#endif

#ifdef USE_LOCAL_AMAPLIB
namespace AMAPLIB_HW {
#endif

namespace gvlit3 {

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
        bool   is2PAsPerFB;
        bool   isECCOn;
        uint32_t partitionInterleave;
        uint32_t dramBankBits;
        uint32_t numDRAMExtBanksBits;
        uint32_t pseudoChannelBits;
        uint32_t dramColBits;
        uint32_t dramColBitsAbove8;

        // CBC configuration
        bool   cbcConfigured;
        uint32_t cbcBase;
        uint32_t cbcLineSize;
        uint32_t comptagLinesPerCacheLine;
        uint32_t GOBsPerComptagLinePerSlice;
        uint64_t swizzle;
        bool swizzleCalc;

        // Probe Filter configuration
        bool   pfConfigured;
        uint32_t pfNumSets;
        uint32_t pfNumSetsBits;
        uint32_t numL2LinesPerPFLine;
        uint32_t numL2LinesPerPFLineBits;

        //CBC Swizzle Params        
        uint64_t backingStoreStartPA;  
        uint64_t backingStoreAllocPA;
        uint8_t *backingStoreVA;
        uint32_t backingStoreChunkOverfetch;
        // FBHub configuration
        uint32_t numFBHubPorts;
        uint32_t numAccCounterBanks;
    } AmapConf;

    const AmapVersion amapVersion = AMAP_V1;

    void getFBConfParamsLitter (const AmapConf *conf, AddressMapV1 *gvlit3Map);
    // configure amap
    void configAmap(const ConfParamsV1 *confParams, AmapConf *conf);

    // print amap configuration
    void printAmapConf(const AmapConf *conf);

    // translate PA->RBC
    void transPA2RBC(const AmapConf *conf, AddressMapV1 *gvlit3Map);

    // translate RBC->PA
    void transRBC2PA(const AmapConf *conf, AddressMapV1 *gvlit3Map);

    // translate PA->(Padr, slice, partition)
    void transPA2Padr(const AmapConf *conf, AddressMapV1 *gvlit3Map);

    void transPA2PadrTrc(const AmapConf *conf, AddressMapV1 *gvlit3Map);
    void transSwizzleTrc(AmapConf *conf, AddressMapV1 *gvlit3Map);

    // translate (Padr, slice, partition)->PA
    void transPadr2PA(const AmapConf *conf, AddressMapV1 *gvlit3Map);

    // translate Ramif->PA
    void transRamif2PA(const AmapConf *conf, AddressMapV1 *gvlit3Map);

    // Padr, etc -> RBC
    void transPadr2RBC(const AmapConf *conf, AddressMapV1 *gvlit3Map);

    // RBC -> Padr
    void transRBC2Padr(const AmapConf *conf, AddressMapV1 *gvlit3Map);

    // PA -> PAKS, QRO
    void transPA2Paks(const AmapConf *conf, AddressMapV1 *gvlit3Map);

    // Padr, etc -> PAKS, QRO
    void transXbar2Paks(const AmapConf *conf, AddressMapV1 *gvlit3Map);

    // for HAL FB stand_sim
    void transFBin2PA(const AmapConf *conf, AddressMapV1 *gvlit3Map);

    // reformat dram parameter considering fb_raw
    void addFBRawInToDRAM(const AmapConf *conf, AddressMapV1 *amap);

    // reformat dram parameter considering remove fb_raw
    void removeFBRawFromDRAM(const AmapConf *conf, AddressMapV1 *amap);

    void computeRBSC2Ramif(const AmapConf *conf, AddressMapV1 *gvlit3Map);

    // API for ECC register manipulation
    void transPA2ECCInj(const AmapConf *conf, AddressMapV1 *gvlit3Map);
    void transPA2ECCAddr(const AmapConf *conf, AddressMapV1 *gvlit3Map);
    void transECCAddr2PA(const AmapConf *conf, AddressMapV1 *gvlit3Map);

    // API for CBC calculation
    void configCBC(uint32_t _CBCBase, uint32_t _CBCLineSize, AmapConf *conf);
    void transCBC(const AmapConf *conf, AddressMapV1 *gvlit3Map);
    void transCBCTrc(const AmapConf *conf, AddressMapV1 *gvlit3Map);
    void transCBC2Ramif(const AmapConf *conf, AddressMapV1 *gvlit3Map);
    void transCBC2PA(const AmapConf *conf, AddressMapV1 *gvlit3Map);
    void calcBackingStore(const AmapConf *conf, AddressMapV1 *gvlit3Map);
    void calcComptaglineLimitFromBS(const AmapConf *conf, AddressMapV1 *gvlit3Map);
    void configCBCSwizzle(const CbcSwizzleParamsV1 *confParams, AmapConf *conf);               
    void configCBCParams(AmapConf *conf);

    // API for Probe Filter calculation
    void configPF(uint32_t _numPFSets, uint32_t _numL2LinesPerPFLine, AmapConf *conf);
    void transPFSet(const AmapConf *conf, AddressMapV1 *gvlit3Map);
    void reversePFSet(const AmapConf *conf, AddressMapV1 *gvlit3Map);

    void transPA2RAW(const AmapConf *conf, AddressMapV1 *gvli3map, bool throughNVlink);
    void transRAW2PA(const AmapConf *conf, AddressMapV1 *gvli3map, bool throughNVlink);
    void calcMimcBank(const AmapConf *conf, const uint64_t page_addr, bool ut, uint32_t granularity, uint32_t *bank);
    void calcMomcBank(const AmapConf *conf, const uint64_t page_addr, uint32_t granularity, uint32_t *bank);

    // API for FBHUB port mapping
    void transSlice2FBHubPort(const AmapConf *conf, AddressMapV1 *gvlit3Map);
    void transFBHubPort2Slice(const AmapConf *conf, AddressMapV1 *gvlit3Map);

    void debugAmap(const AmapConf *conf, AddressMapV1 *gvlit3Map, const char *caller="");

    void configAmapPartitions(AmapConf *gvlit3Conf, uint32_t numPartitions);
    void configAmapL2Slices(AmapConf *gvlit3Conf, uint32_t numL2Slices);
    void configAmapDramBanks(AmapConf *gvlit3Conf, uint32_t numDramBanks);
    void configAmapExtDramBanks(AmapConf *gvlit3Conf, uint32_t numDramBanks);
    void configAmapDramPageSize(AmapConf *gvlit3Conf, uint32_t dramPageSize);
    void configAmapPseudoChannels(AmapConf *gvlit3Conf, uint32_t numPseudoChannels);
    void configAmap2PasPerFb(AmapConf *gvlit3Conf, bool b2PAsPerFb);
    void configAmapEccOn(AmapConf *gvlit3Conf, bool bEccOn);
    void configAmapEccPageSize(AmapConf *gvlit3Conf, uint32_t eccPageSize);
    void configAmapFBHubPorts(AmapConf *gvlit3Conf, uint32_t numFBHubPorts, uint32_t numAccCounterBanks);
    uint32_t commoncalc_fb_padr_pseudo_channel (uint64_t fb_padr, uint32_t sector); 
} //end of name space
#ifdef USE_LOCAL_AMAPLIB
}
#endif

#endif
