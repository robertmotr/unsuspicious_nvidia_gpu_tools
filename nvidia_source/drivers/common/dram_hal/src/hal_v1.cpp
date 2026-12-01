/**
 * @file hal_v1.cpp
 * @brief Main source file for the DRAM HAL library. Implements the functions exposed by hal_v1.h
 * @details The DRAM HAL library maps the _logical_ DRAM parameters provided by the AMAP library to 
 * _physical_ parameters at the DRAM hardware (beat in a burst, dq pin, etc), based on a DRAM configuration.
 * This file contains code common to all the supported DRAM types.
 * Type specific functions are invoked from the respective namespace based on the conf
 * For function and parameter descriptions, see hal_v1.h
 * 
 * @author Himaja Valavala (hvalavala@nvidia.com)
 * @date 18 May, 2016
 * @version 1.0
 */

#include "hal_v1.h"
#include "halconf_v1.h"
#include "hbm2.h"
#include "hbm3.h"
#include "gddr5x.h"

// Use NvPort if available
#if defined(PORT_IS_KERNEL_BUILD)
#include "nvport/nvport.h"
#else
#include <stdlib.h>
#define NV_OK                               0x00000000
#define NV_ERR_GENERIC                      0x0000FFFF
#define portMemAllocNonPaged malloc
#define portMemFree          free
#endif

uint32_t nv_dram_malloc(void **ppAddress, unsigned int size)
{
    *ppAddress = portMemAllocNonPaged(size);
    return (*ppAddress == NULL) ? NV_ERR_GENERIC : NV_OK;
}

void nv_dram_free(void *pAddress)
{
    portMemFree(pAddress);
}

const char* getTypeString(const DramType type) {
    switch(type) {
        case DRAM_TYPE_HBM1:
            return "HBM1";
        case DRAM_TYPE_HBM2:
            return "HBM2";
        case DRAM_TYPE_GDDR5:
            return "GDDR5";
        case DRAM_TYPE_GDDR5X:
            return "GDDR5X";
        case DRAM_TYPE_GDDR6:
            return "GDDR6";
	case DRAM_TYPE_GDDR6X:
	    return "GDDR6X";
        case DRAM_TYPE_HBM3:
            return "HBM3";
        default:
            return "Unknown";
    }
}

const char *getLitterString(const AmapLitter litter) {
    switch(litter) {
        case LITTER_GMLIT4:
            return "GMLIT4";
        case LITTER_GPLIT3:
            return "GPLIT3";
        case LITTER_GPLIT4:
            return "GPLIT4";
        case LITTER_GVLIT1:
            return "GVLIT1";
        case LITTER_GVLIT3:
            return "GVLIT3";
        case LITTER_GVLIT5:
            return "GVLIT5";
        case LITTER_TULIT2:
            return "TULIT2";
        case LITTER_GALIT1:
            return "GALIT1";
        case LITTER_GALIT2:
            return "GALIT2";
        case LITTER_GALIT5:
            return "GALIT5";
        case LITTER_GHLIT1:
            return "GHLIT1";
        default:
            return "Unknown";
    }
}
void dramTypeConfig(DramConfV1 *dramConf) {

    switch(dramConf->dramType) {
        case DRAM_TYPE_HBM1:
            AMAP_ASSERT((dramConf->numPseudoChannels == 1) && "[DRAM HAL] HBM1 cannot have more than 1 pseudo channel");
            hbm2::configHal(dramConf);
            break;

        case DRAM_TYPE_HBM2:
            hbm2::configHal(dramConf);
            break;

        case DRAM_TYPE_GDDR5X:
            AMAP_ASSERT((dramConf->numRanks == 1) && "[DRAM HAL] Dual-rank configuration not supported for GDDR5X");
            gddr5x::configHal(dramConf);
            break;

        case DRAM_TYPE_GDDR6:
            AMAP_ASSERT((dramConf->numRanks == 1) && "[DRAM HAL] Dual-rank configuration not supported for GDDR6");
            gddr5x::configHal(dramConf);
            break;

		case DRAM_TYPE_GDDR6X:
			AMAP_ASSERT((dramConf->numRanks == 1) && "[DRAM HAL] Dual-rank configuration not supported for GDDR6X");
			gddr5x::configHal(dramConf);
			break;

        case DRAM_TYPE_HBM3:
            AMAP_ASSERT((dramConf->numPseudoChannels == 4) && "[DRAM HAL] HBM3 needs 4 pseudo channel");
            hbm3::configHal(dramConf);
            break;

        default:
            PRINTF("Unsupported type\n");
    }
}

void* configNewDramHalV1(const DramConfParamsV1 *params) {

    DramConfV1 *dramConf;
    uint32_t rc;

    rc = nv_dram_malloc((void **)&dramConf, sizeof(DramConfV1));
    if (rc != NV_OK)
    {
        return NULL;
    }

    dramConf->litter = params->litter;
    dramConf->dramType = params->type;
    dramConf->numPseudoChannels = params->numPseudoChannels;
    dramConf->burstLength = params->burstLength;
    dramConf->numRanks = params->numRanks;
    dramConf->numBanksPerRank = params->numBanksPerRank;
    dramConf->fsLtcMask = params->fsLtcMask;
    dramConf->fsFbioMask = params->fsFbioMask;
    dramConf->fsHalfFbpaEnMask = params->fsHalfFbpaEnMask;

    PRINTF("[DRAM HAL] Configuring the HAL library\n");
    PRINTF("[DRAM HAL] DRAM Type: %s\n", getTypeString(dramConf->dramType));
    PRINTF("[DRAM HAL] Litter: %s\n", getLitterString(dramConf->litter));
    PRINTF("[DRAM HAL] # of pseudo channels: %d\n", dramConf->numPseudoChannels);
    PRINTF("[DRAM HAL] Burst length: %d\n", dramConf->burstLength);
    PRINTF("[DRAM HAL] # of ranks: %d\n", dramConf->numRanks);
    PRINTF("[DRAM HAL] # of banks per rank: %d\n", dramConf->numBanksPerRank);
    PRINTF("[DRAM HAL] LTC Floorsweeping Mask: 0x%llx\n", (unsigned long long)dramConf->fsLtcMask);
    PRINTF("[DRAM HAL] FBIO Floorsweeping Mask: 0x%llx\n", (unsigned long long)dramConf->fsFbioMask);
    PRINTF("[DRAM HAL] Half FBPA Enable Floorsweeping Mask: 0x%llx\n", (unsigned long long)dramConf->fsHalfFbpaEnMask);
    
    AMAP_ASSERT((params->numPseudoChannels != 0) && "[DRAM HAL] numPseudoChannels should not be less than 1");
    //AMAP_ASSERT(((params->numRanks == 1) || (params->numRanks == 2)) && "[DRAM HAL] numRanks should be set to either 1 or 2");  
    //if(params->numRanks == 2)
    //    AMAP_ASSERT(((params->numBanksPerRank == 8) || (params->numBanksPerRank == 16)) && "[DRAM HAL] numBanksPerRank should be either 8 or 16");  

    dramTypeConfig(dramConf);

    return (void*) dramConf;
}

void configDramHalTypeV1(const void *dramConf, enum DramType type) {
    DramConfV1 *conf = (DramConfV1 *)dramConf;
    conf->dramType = type;
    // Re-configure since we've now changed the DRAM type
    dramTypeConfig(conf);
    PRINTF("[DRAM HAL] DRAM Type: %s\n", getTypeString(conf->dramType));
}

void configDramHalLitterV1(const void *dramConf, enum AmapLitter litter) {
    DramConfV1 *conf = (DramConfV1 *)dramConf;
    conf->litter = litter;
    PRINTF("[DRAM HAL] Litter: %s\n", getLitterString(conf->litter));
}

void configDramHalNumPseudoChannelsV1(const void *dramConf, uint32_t numPseudoChannels) {
    DramConfV1 *conf = (DramConfV1 *)dramConf;
    conf->numPseudoChannels = numPseudoChannels;
    PRINTF("[DRAM HAL] # of pseudo channels: %d\n", conf->numPseudoChannels);
}

void configDramHalBurstLengthV1(const void *dramConf, uint32_t burstLength) {
    DramConfV1 *conf = (DramConfV1 *)dramConf;
    conf->burstLength = burstLength;
    PRINTF("[DRAM HAL] Burst length: %d\n", conf->burstLength);
}

void configDramHalNumRanksV1(const void *dramConf, uint32_t numRanks) {
    DramConfV1 *conf = (DramConfV1 *)dramConf;
    conf->numRanks = numRanks;
    PRINTF("[DRAM HAL] # of ranks: %d\n", conf->numRanks);
}

void configDramHalNumBanksPerRankV1(const void *dramConf, uint32_t numBanksPerRank) {
    DramConfV1 *conf = (DramConfV1 *)dramConf;
    conf->numBanksPerRank = numBanksPerRank;
    PRINTF("[DRAM HAL] # of banks per rank: %d\n", conf->numBanksPerRank);
}

void configDramHalFsLtcMaskV1(const void *dramConf, uint64_t fsLtcMask) {
    DramConfV1 *conf = (DramConfV1 *)dramConf;
    conf->fsLtcMask = fsLtcMask;
    PRINTF("[DRAM HAL] LTC Floorsweeping Mask: 0x%llx\n", (unsigned long long)conf->fsLtcMask);
}

void configDramHalFsFbioMaskV1(const void *dramConf, uint64_t fsFbioMask) {
    DramConfV1 *conf = (DramConfV1 *)dramConf;
    conf->fsFbioMask = fsFbioMask;
    PRINTF("[DRAM HAL] FBIO Floorsweeping Mask: 0x%llx\n", (unsigned long long)conf->fsFbioMask);
}

void configDramHalFsHalfFbpaMaskV1(const void *dramConf, uint64_t fsHalfFbpaEnMask) {
    DramConfV1 *conf = (DramConfV1 *)dramConf;
    conf->fsHalfFbpaEnMask = fsHalfFbpaEnMask;
    PRINTF("[DRAM HAL] Half FBPA Enable Floorsweeping Mask: 0x%llx\n", (unsigned long long)conf->fsHalfFbpaEnMask);
}

void configLogicalLTC2Physical(const void *dramConf, uint32_t numActiveLTCs, uint32_t *physicalLTC) {
    DramConfV1 *conf = (DramConfV1 *)dramConf;
    switch (conf->dramType) {

    case DRAM_TYPE_HBM3:
        hbm3::configLogicalLTC2Physical(conf, numActiveLTCs, physicalLTC);
        break;
    case DRAM_TYPE_HBM2:
        hbm2::configLogicalLTC2Physical(conf, numActiveLTCs, physicalLTC);
        break;
        //case DRAM_TYPE_GDDR5X:
        //    gddr5x::mapDramHal(conf, bitOffset, dramParams, hwParams);
        //    break;
        //case DRAM_TYPE_GDDR6:
        //    gddr5x::mapDramHal(conf, bitOffset, dramParams, hwParams);
        //    break;
    default:
        AMAP_ASSERT(0 && "[DRAM HAL] DRAM Type not supported");
    }
}

void printDramHalConfigV1(const void *dramConf) {
    PRINTF("[DRAM HAL] DRAM HAL Configuration:\n");
    PRINTF("[DRAM HAL] DRAM Type: %s\n", getTypeString(((DramConfV1 *)dramConf)->dramType));
    PRINTF("[DRAM HAL] Litter: %s\n", getLitterString(((DramConfV1 *)dramConf)->litter));
    PRINTF("[DRAM HAL] # of pseudo channels: %d\n", ((DramConfV1 *)dramConf)->numPseudoChannels);
    PRINTF("[DRAM HAL] Burst length: %d\n", ((DramConfV1 *)dramConf)->burstLength);
    PRINTF("[DRAM HAL] # of ranks: %d\n", ((DramConfV1 *)dramConf)->numRanks);
    PRINTF("[DRAM HAL] # of banks per rank: %d\n", ((DramConfV1 *)dramConf)->numBanksPerRank);
    PRINTF("[DRAM HAL] LTC Floorsweeping Mask: 0x%llx\n", (unsigned long long)((DramConfV1 *)dramConf)->fsLtcMask);
    PRINTF("[DRAM HAL] FBIO Floorsweeping Mask: 0x%llx\n", (unsigned long long)((DramConfV1 *)dramConf)->fsFbioMask);
    PRINTF("[DRAM HAL] Half FBPA Enable Floorsweeping Mask: 0x%llx\n", (unsigned long long)((DramConfV1 *)dramConf)->fsHalfFbpaEnMask);
}

void getDramHalMappingV1(const void *dramConf, uint32_t bitOffset, \
                                  const DramParamsV1 *dramParams, HwParamsV1 *hwParams) {

    DramConfV1 *conf = (DramConfV1 *)dramConf;
    switch(conf->dramType) {

        case DRAM_TYPE_HBM1:
        case DRAM_TYPE_HBM2:
            hbm2::mapDramHal(conf, bitOffset, dramParams, hwParams);
            break;
        case DRAM_TYPE_GDDR5X:
            gddr5x::mapDramHal(conf, bitOffset, dramParams, hwParams);
            break;      
        case DRAM_TYPE_GDDR6:
	case DRAM_TYPE_GDDR6X:
            gddr5x::mapDramHal(conf, bitOffset, dramParams, hwParams);
            break;     
        case DRAM_TYPE_HBM3:
            hbm3::mapDramHal(conf, bitOffset, dramParams, hwParams);
            break;
        default:
            AMAP_ASSERT(0 && "[DRAM HAL] DRAM Type not supported");
    }
}

void mapHwFbioSubpToFbioBrickIfV1(const DramHalChipConfV1 *chipConf, uint32_t hwFbio, uint32_t subp, uint32_t *site, uint32_t *channel) {
    
    switch(chipConf->dramType) {

        case DRAM_TYPE_HBM1:
        case DRAM_TYPE_HBM2:
            hbm2::mapHwFbioSubpToBrickIf(chipConf, hwFbio, subp, site, channel);
            break;
        
        default:
            AMAP_ASSERT(0 && "[DRAM HAL] mapHwFbioSubpToFbioBrickIfV1 not supported for DRAM type");
    }
}

void mapFbioBrickIfToHwFbioSubpV1(const DramHalChipConfV1 *chipConf, uint32_t site, uint32_t channel, uint32_t *hwFbio, uint32_t *subp) {
    
    switch(chipConf->dramType) {

        case DRAM_TYPE_HBM1:
        case DRAM_TYPE_HBM2:
            hbm2::mapBrickIfToHwFbioSubp(chipConf, site, channel, hwFbio, subp);
            break;
        default:
            AMAP_ASSERT(0 && "[DRAM HAL] mapFbioBrickIfToHwFbioSubpV1 not supported for DRAM type");
    }
}


void mapHwFbioSubpToFbioBrickIfV2(const DramHalChipConfV1 *chipConf, uint32_t hwFbio, uint32_t subp, uint32_t pc, uint32_t *site, uint32_t *channel) {

    switch (chipConf->dramType) {

    case DRAM_TYPE_HBM3:
        hbm3::mapHwFbioSubpToBrickIf(chipConf, hwFbio, subp, pc, site, channel);
        break;

    default:
        AMAP_ASSERT(0 && "[DRAM HAL] mapHwFbioSubpToFbioBrickIfV1 not supported for DRAM type");
    }
}

void mapFbioBrickIfToHwFbioSubpV2(const DramHalChipConfV1 *chipConf, uint32_t site, uint32_t channel, uint32_t *hwFbio, uint32_t *subp, uint32_t *pcg) {

    switch (chipConf->dramType) {

    case DRAM_TYPE_HBM3:
        hbm3::mapBrickIfToHwFbioSubp(chipConf, site, channel, hwFbio, subp, pcg);
        break;
    default:
        AMAP_ASSERT(0 && "[DRAM HAL] mapFbioBrickIfToHwFbioSubpV1 not supported for DRAM type");
    }
}

void mapDramHwToAmapV1(const void *dramConf, const HwToAmapInputV1 *hwToAmapInput, DramParamsV1 *dramParams) {
    //DramConfV1 *conf = (DramConfV1 *)dramConf;
    AMAP_ASSERT(0 && "[DRAM HAL] Reverse mapping not supported");
}

void mapLogicalLTCToPhysical(const void *dramConf, const uint32_t logicalLTCID, uint32_t * physicalLTCID) {
    DramConfV1 *conf = (DramConfV1 *)dramConf;
    switch (conf->dramType) {

    case DRAM_TYPE_HBM1:
    case DRAM_TYPE_HBM2:
        hbm2::mapLogicalLTCToPhysical(conf, logicalLTCID, physicalLTCID);
        break;
    case DRAM_TYPE_HBM3:
        hbm3::mapLogicalLTCToPhysical(conf, logicalLTCID, physicalLTCID);
        break;
    //case DRAM_TYPE_GDDR5X:
    //    gddr5x::mapDramHal(conf, bitOffset, dramParams, hwParams);
    //    break;
    //case DRAM_TYPE_GDDR6:
    //    gddr5x::mapDramHal(conf, bitOffset, dramParams, hwParams);
    //    break;
    default:
        AMAP_ASSERT(0 && "[DRAM HAL] DRAM Type not supported");
    }
}

void mapPhysicalLTCToLogical(const void *dramConf, const uint32_t physicalLTCID, uint32_t * logicalLTCID) {
    DramConfV1 *conf = (DramConfV1 *)dramConf;
    switch (conf->dramType) {

    case DRAM_TYPE_HBM1:
    case DRAM_TYPE_HBM2:
        hbm2::mapPhysicalLTCToLogical(conf, physicalLTCID, logicalLTCID);
        break;
    case DRAM_TYPE_HBM3:
        hbm3::mapPhysicalLTCToLogical(conf, physicalLTCID, logicalLTCID);
        break;
        //case DRAM_TYPE_GDDR5X:
        //    gddr5x::mapDramHal(conf, bitOffset, dramParams, hwParams);
        //    break;
        //case DRAM_TYPE_GDDR6:
        //    gddr5x::mapDramHal(conf, bitOffset, dramParams, hwParams);
        //    break;
    default:
        AMAP_ASSERT(0 && "[DRAM HAL] DRAM Type not supported");
    }
}

void mapAMAPLtcToHwFBPA(const void *dramConf, const uint32_t amapLTCID, uint32_t * hwFBPAID) {
	DramConfV1 *conf = (DramConfV1 *)dramConf;
	switch (conf->dramType) {

	case DRAM_TYPE_HBM1:
	case DRAM_TYPE_HBM2:
		hbm2::mapLogicalLTCToPhysical(conf, amapLTCID, hwFBPAID);
		break;
    case DRAM_TYPE_HBM3:
        hbm3::mapLogicalLTCToPhysical(conf, amapLTCID, hwFBPAID);
        break;
		//case DRAM_TYPE_GDDR5X:
		//    gddr5x::mapDramHal(conf, bitOffset, dramParams, hwParams);
		//    break;
		//case DRAM_TYPE_GDDR6:
		//    gddr5x::mapDramHal(conf, bitOffset, dramParams, hwParams);
		//    break;
	default:
		AMAP_ASSERT(0 && "[DRAM HAL] DRAM Type not supported");
	}
}

void mapHwFBPAToAMAPLtc(const void *dramConf, const uint32_t hwFBPAID, uint32_t * amapLTCID) {
	DramConfV1 *conf = (DramConfV1 *)dramConf;
	switch (conf->dramType) {

	case DRAM_TYPE_HBM1:
	case DRAM_TYPE_HBM2:
		hbm2::mapPhysicalLTCToLogical(conf, hwFBPAID, amapLTCID);
		break;
    case DRAM_TYPE_HBM3:
        hbm3::mapPhysicalLTCToLogical(conf, hwFBPAID, amapLTCID);
        break;
		//case DRAM_TYPE_GDDR5X:
		//    gddr5x::mapDramHal(conf, bitOffset, dramParams, hwParams);
		//    break;
		//case DRAM_TYPE_GDDR6:
		//    gddr5x::mapDramHal(conf, bitOffset, dramParams, hwParams);
		//    break;
	default:
		AMAP_ASSERT(0 && "[DRAM HAL] DRAM Type not supported");
	}
}

void mapPhysicalSubpPCTological(const void *dramConf, uint32_t physicalSliceMask, uint32_t physicalSubp, uint32_t physicalPC, uint32_t *logicalSubp, uint32_t *logicalPC) {
    DramConfV1 *conf = (DramConfV1 *)dramConf;
    switch (conf->dramType) {

    case DRAM_TYPE_HBM2:
        hbm2::mapPhysicalSubpPCTological(conf, physicalSliceMask, physicalSubp, physicalPC, logicalSubp, logicalPC);
        break;
    case DRAM_TYPE_HBM3:
        hbm3::mapPhysicalSubpPCTological(conf, physicalSliceMask, physicalSubp, physicalPC, logicalSubp, logicalPC);
        break;
        //case DRAM_TYPE_GDDR5X:
        //    gddr5x::mapDramHal(conf, bitOffset, dramParams, hwParams);
        //    break;
        //case DRAM_TYPE_GDDR6:
        //    gddr5x::mapDramHal(conf, bitOffset, dramParams, hwParams);
        //    break;
    default:
        AMAP_ASSERT(0 && "[DRAM HAL] DRAM Type not supported");
    }
}

void freeDramConfV1(void *dramConf) {
    if(dramConf)
        nv_dram_free(dramConf);
}
