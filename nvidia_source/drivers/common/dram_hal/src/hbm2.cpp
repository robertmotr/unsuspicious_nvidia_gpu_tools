/**
 * @file hbm2.cpp
 * @brief Contains functions defined in the hbm2 namespace. See include/hbm2.h
 * @details Some of this code may be duplicated for similar functions in other type namespaces (e.g. gddr5)
 * The differences could be handled by adding special conditions,
 * but the advantage of separating it out is that it's easier to read and debug.
 * (Can be refactored to be more compact if file size becomes a priority)
 * 
 * @author Himaja Valavala (hvalavala@nvidia.com)
 * @date 18 May, 2016
 * @version 1.0
 */

#include "hal_v1.h"
#include "halconf_v1.h"

namespace hbm2 {

    /* From bug: 2695775

    ? #36   Srikanth Devarapalli    09/30/2019 01:50 PM   	[Reply...] [Link]

    >>>#35
    Starting GA100 (as a result of uGPU POR), pri-ring enumeration (i.e., physical clusterID --> logical clusterID mapping) scheme changed from physical clusterID based to cluster ringstation TAG based. This means in GA100 and later the enumeration will be in ascending order of this TAG information. The GA100 FBP TAG information is as follows:
    Even FBP ringstation TAG = FBP physical ID#.
    Odd FBP ringstation TAG = UGPU_FBP${physicalFBP_ID#}_PAIR + 1
    Where UGPU_FBP1_PAIR = 4, UGPU_FBP3_PAIR = 0, UGPU_FBP5_PAIR = 2, UGPU_FBP7_PAIR = 8, UGPU_FBP9_PAIR = 10, UGPU_FBP11_PAIR = 6. Info is available @ //hw/nvgpu_ga100/defs/projects.spec
    So, the FBP order of enumeration followed by pri-ring in GA100 is: FBP0, FBP3, FBP2, FBP5, FBP4, FBP1, FBP6, FBP11, FBP8, FBP7, FBP10, FBP9

    Feel free to let me know if there are any followup questions.
    */
    // We need to build a table to acount for the change of priv ring
    uint32_t Ga100PhysicalLTCEnum[24] = { 0, 1, 6, 7, 4, 5, 10, 11, 8, 9, 2, 3, 12, 13, 22, 23, 16, 17, 14, 15, 20, 21, 18, 19 };
    uint32_t Ga100ReversePhysicalLTCEnum[24] = { 0, 1, 10, 11, 4, 5, 2, 3, 8, 9, 6, 7, 12, 13, 18, 19, 16, 17, 22, 23, 20, 21, 14, 15 };

    // WARN: This function should not depend on conf parameters other than DRAM type
    // That is because there are config functions to set individual parameters.
    // If there is a dependency on a conf param, its config function MUST call dramTypeConfig() again.
    void configHal(DramConfV1 *conf) {

        //AMAP_ASSERT(((conf->litter == LITTER_GVLIT1) || (conf->litter == LITTER_GMLIT4) || (conf->litter == LITTER_TULIT2)) 
        //                                       && "HBM2 not supported for given litter");
        
        switch(conf->litter) {

            case LITTER_GMLIT4:
            case LITTER_GVLIT1:
            case LITTER_TULIT2: // Hack: amaplib currently uses tulit2 instead of tulit1
            case LITTER_GALIT1:
            case LITTER_GHLIT1:
                conf->dataBusWidth = 128;  // In bits; 128 bit wide data bus for HBM
                conf->columnGran = 256;    // In bits; Each column is one burst for HBM
                // Floorsweeping for GP100 and GV100 is per FF-chiplet 
                // i.e. an entire FBP (2 LTCs + 2 FBPAs) is floorswept
		// For gh100, the LTC fs will not require the FBIO to be floor swept
                //AMAP_ASSERT((conf->fsLtcMask == conf->fsFbioMask) && "Invalid floorsweeping configuration for given litter");
                AMAP_ASSERT((conf->fsHalfFbpaEnMask == 0) && "Half FBPA floorsweeping is not supported for the given litter\n \
                                                              Please set fsHalfFbpaEnMask = 0 in DramConfParamsV1");
                break;

            default:
                AMAP_ASSERT(0 && "HBM2 not supported for given litter");
        }
    }

    void configLogicalLTC2Physical(DramConfV1 *conf, uint32_t numActiveLTCs, uint32_t *physicalLTC) {
        AMAP_ASSERT((numActiveLTCs < 25) && "We do not support more than 24 LTCs\n");
        for (uint32_t ltc = 0; ltc < numActiveLTCs; ltc++) {
            Ga100PhysicalLTCEnum[ltc] = physicalLTC[ltc];
            AMAP_ASSERT((physicalLTC[ltc] < 25) && " we do not support more than 24 physical LTCs\n");
            Ga100ReversePhysicalLTCEnum[physicalLTC[ltc]] = ltc;
        }
    }

    // Some of these functions need to move into a common place for all dram types
    // TODO when G5/G5X support is added.
    int32_t getNthSetBitIndex(uint64_t value, uint32_t n) {
        // PRINTF("value: %llx n: %d\n", value, n);
        if (n > 31)
            return -1;

        uint32_t count = 0;
        int32_t index = -1;
        while(count <= n) {
            if (value == 0) {
                return -1;
            }
            if(value & 1)
                count++;
            value = value >> 1;
            index++;
        }
        // PRINTF("index: %d\n", index);
        return index;
    }

    int32_t getNumSetBitIndex(uint64_t value, uint32_t n) {
        // PRINTF("value: %llx n: %d\n", value, n);
        if ((value == 0) || (n > 31))
            return -1;

        uint32_t count = 0;
        uint32_t index = 0;
        while (index <= n) {
            if (value & 1)
                count++;
            value = value >> 1;
            index++;
        }
        // PRINTF("index: %d\n", index);
        return count;
    }

    uint32_t getPhyColumn(const DramConfV1 *conf, uint32_t amapColumn) {
        uint32_t phyColumn = (amapColumn * AMAP_COL_SIZE) / conf->columnGran;
        // Account for more than one pseudo-channel
        // For HBM2 in PseudoChannel mode, column address is 5 bits (CA5:CA1)
        if(conf->numPseudoChannels == 2)
            phyColumn = phyColumn << 1;

        return phyColumn;
    }

    uint32_t getBurstOrder(const DramConfV1 *conf, uint32_t amapColumn) {
        uint32_t pcWidth = conf->dataBusWidth / conf->numPseudoChannels;
        uint32_t amapColumnsPerBeat = pcWidth/AMAP_COL_SIZE;
        uint32_t beatCount = amapColumn / amapColumnsPerBeat; 
        uint32_t beat = beatCount & (conf->burstLength - 1);
        return beat;
    }

    // Assuming a 4B aligned PA
    // bitOffset (failing bit position) between 0 - 31
    uint32_t getDqPin(const DramConfV1 *conf, uint32_t pseudoChannel, \
                                              uint64_t amapColumn, uint32_t bitOffset) {
        uint32_t dqIndex;
        uint32_t pcWidth = conf->dataBusWidth / conf->numPseudoChannels;

        // Divide the pseudoChannel into 4B chunks
        uint32_t numChunks = pcWidth / AMAP_COL_SIZE; 
        uint32_t chunkIndex = amapColumn & (numChunks - 1) ; 

        dqIndex = (chunkIndex * AMAP_COL_SIZE) + bitOffset;
        dqIndex = (pseudoChannel * pcWidth) + dqIndex;
        return dqIndex;
    }

    uint32_t getColumn4B(const DramConfV1 *conf, uint32_t inputColumn, uint32_t inputColWidth) {
        // amaplib gives a logical column that's 4B 
        uint32_t amapColumn = inputColumn * inputColWidth / 4;
        return amapColumn;
    }

    uint32_t getStackId(const DramConfV1 *conf, const DramParamsV1 *dramParams) {
        // For 8-bank dual-rank HBM, SID is bank bit 3
        //if(conf->numRanks == 2 && conf->numBanksPerRank == 8)
        //    return (dramParams->bank >> 3) & 1;
        // For 16-bank dual-rank HBM or others, return extBank
        return dramParams->extBank;
    }

    uint32_t getBank(const DramConfV1 *conf, const DramParamsV1 *dramParams) {
        // For 8-bank dual-rank HBM, bank bit 3 is SID, so remove it
        if(conf->numRanks == 2 && conf->numBanksPerRank == 8) 
            return (dramParams->bank & 0x7);
        // For other configurations, return bank as is.
        return dramParams->bank;
    }

    uint32_t getHwLtc(const DramConfV1 *conf, uint32_t vLtc) {
        uint64_t privEnumMask = conf->fsLtcMask;
        if (conf->litter == LITTER_GALIT1) {
            // in ga100 the priv ring enumeration does not go ascending order anymore, we need to reconstruct the true logical LTC mask from the physicla fuse bits
            // handle 24bit mask for ga100
            //uint32_t Ga100PhysicalLTCEnum[24] = { 0, 1, 6, 7, 4, 5, 10, 11, 8, 9, 2, 3, 12, 13, 22, 23, 16, 17, 14, 15, 20, 21, 18, 19 };
            //uint32_t Ga100ReversePhysicalLTCEnum[24] = { 0, 1, 10, 11, 4, 5, 2, 3, 8, 9, 6, 7, 12, 13, 18, 19, 16, 17, 22, 23, 20, 21, 14, 15 };
            privEnumMask = 0;
            for (int n = 0; n < 24; n++) {
                if ((1 << n) & conf->fsLtcMask) {
                    privEnumMask |= 1 << Ga100ReversePhysicalLTCEnum[n];
                }
            }
        }
        int32_t ltc = getNthSetBitIndex(privEnumMask, vLtc);
        if(ltc < 0)
            AMAP_ASSERT(0 && "getHwLtc: Invalid value of LTC mask or virtual LTC\n");

        if (conf->litter == LITTER_GALIT1) {
            return Ga100PhysicalLTCEnum[ltc];
        }
        else {
            return ltc;
        }
    }

    uint32_t getHwFbio(const DramConfV1 *conf, uint32_t vLtc) {
        // GP100/GV100 has two LTCs and two FBPAs/FBIOs per FBP
        // Floorsweeping is per FF-chiplet (a full FBP is floorswept)
        // FBIO id should be the same as the LTC id
        uint64_t privEnumMask = conf->fsFbioMask;
        if (conf->litter == LITTER_GALIT1) {
            // in ga100 the priv ring enumeration does not go ascending order anymore, we need to reconstruct the true logical LTC mask from the physicla fuse bits
            // handle 24bit mask for ga100
            //uint32_t Ga100PhysicalLTCEnum[24] = { 0, 1, 6, 7, 4, 5, 10, 11, 8, 9, 2, 3, 12, 13, 22, 23, 16, 17, 14, 15, 20, 21, 18, 19 };
            //uint32_t Ga100ReversePhysicalLTCEnum[24] = { 0, 1, 10, 11, 4, 5, 2, 3, 8, 9, 6, 7, 12, 13, 18, 19, 16, 17, 22, 23, 20, 21, 14, 15 };
            privEnumMask = 0;
            for (int n = 0; n < 24; n++) {
                if ((1 << n) & conf->fsFbioMask) {
                    privEnumMask |= 1 << Ga100ReversePhysicalLTCEnum[n];
                }
            }
        }
        int32_t fbio = getNthSetBitIndex(privEnumMask, vLtc);
        if(fbio < 0)
            AMAP_ASSERT(0 && "getHwLtc: Invalid value of FBIO mask or virtual LTC\n");
        
        if (conf->litter == LITTER_GALIT1) {
            return Ga100PhysicalLTCEnum[fbio];
        }
        else {
            return fbio;
        }
    }

    uint32_t getFbioSite(AmapLitter litter, uint32_t fbioId) {
        // On GV100, four FBIOs belong to a site
        // FBIOs 0-3 to Site A, 1-7 to Site B, 8-11 to Site C, 12-15 to Site D
        // (i.e., decided by bits [3:2] of the FBIO number
        // DRAM HAL returns site as a number rather than a letter
        uint32_t site = (fbioId >> 2) & 0x3; 
        if (litter == LITTER_GALIT1) {
            switch (fbioId) {
            case 0:
            case 1:
            case 4:
            case 5:
                site = 0;
                break;
            case 8:
            case 9:
            case 2:
            case 3:
                site = 1;
                break;
            case 6:
            case 7:
            case 10:
            case 11:
                site = 2;
                break;
            case 14:
            case 15:
            case 18:
            case 19:
                site = 3;
                break;
            case 22:
            case 23:
            case 12:
            case 13:
                site = 4;
                break;
            case 16:
            case 17:
            case 20:
            case 21:
                site = 5;
                break;
            }
        }
        return site;
    }

    uint32_t getFbioChannel(AmapLitter litter, uint32_t site, uint32_t fbioId, uint32_t subp, bool mapToFbioBrickIf=false) {
        
        // There can only be 4 HBM sites (A, B, C, D)
        // ga100 have 6 site
        if(site > 5)
            AMAP_ASSERT(0 && "getFbioChannel: Invalid site\n");

        // The subp-fbio mapping comes from a table maintained by the FBPA team according to which RTL is written
        // Please see: https://confluence.nvidia.com/display/dhal/Subp-FBIO+Mapping
        uint32_t channel = -1;
        const uint32_t numFbiosPerSite = 4;
        
        // At the FBIO i/f: {4, 5, 6, 7, 0, 1, 2, 3}
        uint32_t channelOrder[] = {4, 5, 6, 7, 0, 1, 2, 3};

        // At the FBIO/Brick i/f:          {c, d, g, h, a, b, e, f}
        uint32_t channelOrderAtBrickIf[] = {2, 3, 6, 7, 0, 1, 4, 5};

        // Account for subp swizzle on sites B and D for GP100
        if(litter == LITTER_GMLIT4) {
            if(site == 1 || site == 3)
                subp = (1 - subp);
        }

        uint32_t index = 2*(fbioId % numFbiosPerSite) + subp;
        if (litter == LITTER_GALIT1) {
            switch (fbioId) {
            case 0:
            case 8:
            case 6:
            case 14:
            case 22:
            case 16:
                index = subp;
                break;
            case 1:
            case 9:
            case 7:
            case 15:
            case 23:
            case 17:
                index = 2 + subp;
                break;
            case 4:
            case 2:
            case 10:
            case 18:
            case 12:
            case 20:
                index = 4 + subp;
                break;
            case 5:
            case 3:
            case 11:
            case 19:
            case 13:
            case 21:
                index = 6 + subp;
                break;
            }
        }
        channel = mapToFbioBrickIf ? channelOrderAtBrickIf[index] : channelOrder[index];
        return channel;
    }

    uint32_t getFbioFromChannel(AmapLitter litter, uint32_t site, uint32_t channel, bool mapFromFbioBrickIf=false) {

        AMAP_ASSERT((channel < 8) && "getFbioFromChannel: Invalid channel\n");

        // The subp-fbio mapping comes from a table maintained by the FBPA team according to which RTL is written
        // Please see: https://confluence.nvidia.com/display/dhal/Subp-FBIO+Mapping
        uint32_t hwfbio = -1;
        const uint32_t numFbiosPerSite = 4;

        // PA to channel at the FBIO i/f: {4, 5, 6, 7, 0, 1, 2, 3}
        uint32_t channelToPaMap[] = {2, 2, 3, 3, 0, 0, 1, 1};

        // PA to channel at the FBIO/Brick i/f: {c, d, g, h, a, b, e, f}
        uint32_t channelToPaMapAtBrickIf[] = {2, 2, 0, 0, 3, 3, 1, 1};

        uint32_t sitePAId[6][4] = { { 0, 1, 4, 5 }, {8, 9, 2, 3}, {6, 7, 10, 11}, {14, 15, 18, 19}, {22,23, 12, 13}, {16, 17, 20, 21} };


        uint32_t fbpa = mapFromFbioBrickIf ? channelToPaMapAtBrickIf[channel] : channelToPaMap[channel];
        hwfbio = (site * numFbiosPerSite) + fbpa;
        if (litter == LITTER_GALIT1) {
            hwfbio = sitePAId[site][fbpa];
        }
        return hwfbio;
    }

    uint32_t getSubpSwizzled(AmapLitter litter, uint32_t site, uint32_t subpIn) {
        // GP100 flips subp on HBM sites B and D
        if(litter == LITTER_GMLIT4) {
            if((site == 1) || (site == 3))
                return (subpIn == 0);
        }
        return subpIn;
    }
    
    void mapDramHal(const DramConfV1 *conf, uint32_t bitOffset, const DramParamsV1 *dramParams, HwParamsV1 *hwParams) {
        
        hwParams->ltcId = getHwLtc(conf, dramParams->partition);
        hwParams->fbioId = getHwFbio(conf, dramParams->partition);
        
        uint32_t site = getFbioSite(conf->litter, hwParams->fbioId);
        hwParams->site = site;
        hwParams->channel = getFbioChannel(conf->litter, site, hwParams->fbioId, dramParams->subPartition);

        // TODO: Deprecate subp as a HwParams output. 
        // "subp" is always logical and unswizzled as reported by amap. "channel" accounts for the swizzling if any.
        hwParams->subp = getSubpSwizzled(conf->litter, site, dramParams->subPartition);

        hwParams->column = getPhyColumn(conf, dramParams->column);
        hwParams->beat = getBurstOrder(conf, dramParams->column);
        hwParams->pin = getDqPin(conf, dramParams->pseudoChannel, dramParams->column, bitOffset);

        hwParams->rank = getStackId(conf, dramParams);
        hwParams->bank = getBank(conf, dramParams);

        hwParams->row = dramParams->row;
        hwParams->pseudoChannel = dramParams->pseudoChannel;
    }

    void mapHwFbioSubpToBrickIf(const DramHalChipConfV1 *conf, uint32_t hwFbio, uint32_t subp, uint32_t *site, uint32_t *channel) {
        *site = getFbioSite(conf->litter, hwFbio);
        // Get the channel at the FBIO/Brick interface
        *channel = getFbioChannel(conf->litter, *site, hwFbio, subp, true);
    }

    void mapBrickIfToHwFbioSubp(const DramHalChipConfV1 *conf, uint32_t site, uint32_t channel, uint32_t *hwFbio, uint32_t *subp) {
        // The channel input is at the FBIO/Brick interface
        *hwFbio = getFbioFromChannel(conf->litter, site, channel, true);
        // Account for subp swizzling on Pascal
        *subp = getSubpSwizzled(conf->litter, site, channel % 2);
    }

    uint32_t getFbioFromLtc(const DramConfV1 *conf, uint32_t ltcPartition) {
        return ltcPartition;
    }

    uint32_t getLtcFromFbio(const DramConfV1 *conf, uint32_t fbio) {
        return fbio;
    }

    void mapLogicalLTCToPhysical(const DramConfV1 *conf, const uint32_t logicalLTCID, uint32_t * physicalLTCID) {
        //*physicalLTCID = getNthSetBitIndex(conf->fsLtcMask, logicalLTCID);
        *physicalLTCID = getHwLtc(conf, logicalLTCID);
    }

    void mapPhysicalLTCToLogical(const DramConfV1 *conf, const uint32_t physicalLTCID, uint32_t * logicalLTCID) {
        uint32_t enumLTC = physicalLTCID;
        if (conf->litter == LITTER_GALIT1) {
            enumLTC = Ga100ReversePhysicalLTCEnum[physicalLTCID];
        }

        uint64_t privEnumMask = conf->fsLtcMask;
        if (conf->litter == LITTER_GALIT1) {
            // in ga100 the priv ring enumeration does not go ascending order anymore, we need to reconstruct the true logical LTC mask from the physicla fuse bits
            // handle 24bit mask for ga100
            privEnumMask = 0;
            for (int n = 0; n < 24; n++) {
                if ((1 << n) & conf->fsLtcMask) {
                    privEnumMask |= 1 << Ga100ReversePhysicalLTCEnum[n];
                }
            }
        }

        *logicalLTCID = getNumSetBitIndex(privEnumMask, enumLTC) - 1;
    }

    // FIXME: This function is currently not supported in this form.
    void revMapHwToAmap(const DramConfV1 *conf, const HwToAmapInputV1 *hwInput, DramParamsV1 *dramParams) {
        dramParams->column = getColumn4B(conf, hwInput->column, 32);
        dramParams->partition = getLtcFromFbio(conf, hwInput->fbioPartition);
        dramParams->subPartition = getSubpSwizzled(conf->litter, hwInput->fbioPartition, hwInput->subp);
        
        dramParams->row = hwInput->row;
        dramParams->bank = hwInput->bank;
        dramParams->extBank = hwInput->extBank;
        dramParams->pseudoChannel = hwInput->pseudoChannel;
    }

    void mapPhysicalSubpPCTological(const DramConfV1 *conf, uint32_t physicalSliceMask, uint32_t physicalSubp, uint32_t physicalPC, uint32_t *logicalSubp, uint32_t *logicalPC) {
        AMAP_ASSERT((physicalSliceMask < 16) && "we only support 4 bit slice mask per FBPA");
        uint32_t missingSlice = ~0;
        for (int i = 0; i < 4; i++) {
            // find which slice is floor swept.
            if ((1 << i) & physicalSliceMask) {
                missingSlice = i;
            }
        }
        if (missingSlice < 4) {
            AMAP_ASSERT((physicalSliceMask != missingSlice) && "the physical slice contradicts the slice mask");
            uint32_t physicalSlice = physicalSubp << 1 | (conf->numPseudoChannels == 4 ? (physicalPC >> 1) : physicalPC);
            uint32_t logicalSlice = physicalSlice;
            if (physicalSlice > missingSlice) {
                logicalSlice -= 1;
            }
            *logicalSubp = logicalSlice >> 1;
            *logicalPC = conf->numPseudoChannels == 4 ? ((logicalSlice & 1) << 1) | (physicalPC & 1) : logicalSlice & 1;
        }
    }

} // end of namespace hbm2
