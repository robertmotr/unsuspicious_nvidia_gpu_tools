/**
 * @file gddr5x.cpp
 * @brief Contains functions defined in the gddr5x namespace. See include/gddr5x.h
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

namespace gddr5x {

    void configHal(DramConfV1 *conf) {
                conf->dataBusWidth = 32;  // In bits; 32 bit wide data bus for GDDR5x
                conf->columnGran = 256;    // In bits; Each column is one burst for GDDR5X
    }

    // Some of these functions need to move into a common place for all dram types
    // TODO when G5/G5X support is added.
    int32_t getNthSetBitIndex(uint64_t value, uint32_t n) {
        // PRINTF("value: %llx n: %d\n", value, n);
        if ((value == 0) || (n > 31))
            return -1;

        uint32_t count = 0;
        int32_t index = -1;
        while(count <= n) {
            if(value & 1)
                count++;
            value = value >> 1;
            index++;
        }
        // PRINTF("index: %d\n", index);
        return index;
    }

    uint32_t getPhyColumn(const DramConfV1 *conf, uint32_t amapColumn) {
        uint32_t phyColumn = (amapColumn * AMAP_COL_SIZE) / conf->columnGran;
        // Account for more than one pseudo-channel
        // In QDR mode, CA6 is ignored. CA[5:0] is the PC0 column address, A[15:12, 9, 7] is the PC1 column address.
        // In DDR mode, A[6] is used. A[6] = 0 yields the lower 16B and A[6] = 1 yields the upper 16B of a 32B data.
        if(conf->burstLength == 8)
           phyColumn = (((amapColumn * AMAP_COL_SIZE) / (conf->columnGran / 2) & 0x1) << 5) | phyColumn;

        return phyColumn;
    }

    uint32_t getBurstOrder(const DramConfV1 *conf, uint32_t amapColumn, uint32_t bitOffset) {
        uint32_t pcWidth = conf->dataBusWidth / conf->numPseudoChannels;
        uint32_t beatCount = (bitOffset / pcWidth) + (amapColumn * AMAP_COL_SIZE / pcWidth); 
        uint32_t beat = beatCount & (conf->burstLength - 1);
        //beat runs from 0-15 and that works just fine in QDR mode.
        //In DDR mode, return the lower 3 bits of beat since phyColumn will take care of A[6]
        return beat;
    }

    // Assuming a 4B aligned PA
    // bitOffset (failing bit position) between 0 - 31
    uint32_t getDqPin(const DramConfV1 *conf, uint32_t pseudoChannel, \
                                              uint64_t amapColumn, uint32_t bitOffset) {
        uint32_t dqIndex;
        uint32_t pcWidth = conf->dataBusWidth / conf->numPseudoChannels;

        dqIndex = (pseudoChannel * pcWidth) + (bitOffset % pcWidth);
        return dqIndex;
    }

    uint32_t getColumn4B(const DramConfV1 *conf, uint32_t inputColumn, uint32_t inputColWidth) {
        // amaplib gives a logical column that's 4B 
        uint32_t amapColumn = inputColumn * inputColWidth / 4;
        return amapColumn;
    }

    uint32_t getStackId(const DramConfV1 *conf, const DramParamsV1 *dramParams) {
        return dramParams->extBank;
    }

    uint32_t getBank(const DramConfV1 *conf, const DramParamsV1 *dramParams) {
        return dramParams->bank;
    }

    uint32_t getHwLtc(const DramConfV1 *conf, uint32_t vLtc) {
        int32_t ltc = getNthSetBitIndex(conf->fsLtcMask, vLtc);
        if(ltc < 0)
            AMAP_ASSERT(0 && "getHwLtc: Invalid value of LTC mask or virtual LTC\n");
        return ltc;
    }

    uint32_t getHwFbio(const DramConfV1 *conf, uint32_t vLtc) {
        // GP100/GV100 has two LTCs and two FBPAs/FBIOs per FBP
        // Floorsweeping is per FF-chiplet (a full FBP is floorswept)
        // FBIO id should be the same as the LTC id
        int32_t fbio = getNthSetBitIndex(conf->fsFbioMask, vLtc);
        if(fbio < 0)
            AMAP_ASSERT(0 && "getHwLtc: Invalid value of FBIO mask or virtual LTC\n");
        return fbio;
    }

    uint32_t getFbioSite(const DramConfV1 *conf, uint32_t fbioId) {
        // On GV100, four FBIOs belong to a site
        // FBIOs 0-3 to Site A, 1-7 to Site B, 8-11 to Site C, 12-15 to Site D
        // (i.e., decided by bits [3:2] of the FBIO number
        // DRAM HAL returns site as a number rather than a letter
        uint32_t site = (fbioId >> 2) & 0x3; 
        return site;
    }

    uint32_t getFbioChannel(const DramConfV1 *conf, uint32_t site, uint32_t fbioId, uint32_t subp) {
        
        // There can only be 4 HBM sites (A, B, C, D)
        if(site > 3)
            AMAP_ASSERT(0 && "getFbioChannel: Invalid site\n");

        // The subp-fbio mapping comes from a table maintained by the FBPA team according to which RTL is written
        // Please see: [Insert link to wiki/confluence page]
        uint32_t channel = -1;
        const uint32_t numFbiosPerSite = 4;
        uint32_t channelOrder[] = {4, 5, 6, 7, 0, 1, 2, 3};

        // Account for subp swizzle on sites B and D for GP100
        if(conf->litter == LITTER_GMLIT4) {
            if(site == 1 || site == 3)
                subp = (1 - subp);
        }

        uint32_t index = 2*(fbioId % numFbiosPerSite) + subp;
        channel = channelOrder[index];
        return channel;
    }

    uint32_t getSubp(const DramConfV1 *conf, uint32_t site, uint32_t amapSubp) {
        // GP100 flips subp on HBM sites B and D
        if(conf->litter == LITTER_GMLIT4) {
            if((site == 1) || (site == 3))
                return (amapSubp == 0);
        }
        return amapSubp;
    }
    
    void mapDramHal(const DramConfV1 *conf, uint32_t bitOffset, const DramParamsV1 *dramParams, HwParamsV1 *hwParams) {
        
        AMAP_ASSERT((conf->numRanks == 1 && dramParams->extBank == 0) && "GDDR does not support dual rank. Invalid config passed to DRAM HAL");
        hwParams->ltcId = getHwLtc(conf, dramParams->partition);
        hwParams->fbioId = hwParams->ltcId / 2;
        
        //site does not apply to GDDR designs.
        hwParams->site = 0;
        hwParams->channel = 0; // channel is not applicable to GDDR memories
        hwParams->subp = hwParams->ltcId % 2;

        hwParams->column = getPhyColumn(conf, dramParams->column);
        hwParams->beat = getBurstOrder(conf, dramParams->column, bitOffset);
        hwParams->pin = getDqPin(conf, dramParams->pseudoChannel, dramParams->column, bitOffset);

        hwParams->rank = 0;
        hwParams->bank = getBank(conf, dramParams);

        hwParams->row = dramParams->row;
        hwParams->pseudoChannel = dramParams->pseudoChannel;
    }

    uint32_t getFbioFromLtc(const DramConfV1 *conf, uint32_t ltcPartition) {
        return ltcPartition;
    }

    uint32_t getLtcFromFbio(const DramConfV1 *conf, uint32_t fbio) {
        return fbio;
    }

    uint32_t getAmapSubp(const DramConfV1 *conf, uint32_t partition, uint32_t hwSubp) {
        // GP100 flips subp on HBM sites B and D
        // i.e. partitions 4-7 and 12-15 (4 partitions per site)
        // Since it's only flipping logic and only for GP100 for now, we can just call getSubp(..)
        // This might have to change if future litters handle subp differently.
        return getSubp(conf, partition, hwSubp);
    }
    
    void revMapHwToAmap(const DramConfV1 *conf, const HwToAmapInputV1 *hwInput, DramParamsV1 *dramParams) {
        dramParams->column = getColumn4B(conf, hwInput->column, 32);
        dramParams->partition = getLtcFromFbio(conf, hwInput->fbioPartition);
        dramParams->subPartition = getAmapSubp(conf, hwInput->fbioPartition, hwInput->subp);
        
        dramParams->row = hwInput->row;
        dramParams->bank = hwInput->bank;
        dramParams->extBank = hwInput->extBank;
        dramParams->pseudoChannel = hwInput->pseudoChannel;
    }

} // end of namespace hbm2
