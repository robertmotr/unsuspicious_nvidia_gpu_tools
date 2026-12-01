/**
 * @file gddr5.cpp
 * @brief Contains functions defined in the gddr5 namespace. See include/gddr5.h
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

/* TODO: Work in progress! The mapping functions below are not all correct.
 */
namespace gddr5 {

    void configHal(DramConfV1 *conf) {
        
        switch(conf->litter) {

            case LITTER_GPLIT3:
            //case LITTER_GVLIT3: // Check?
                conf->dataBusWidth = 32;
                conf->numPseudoChannels = 1;
                conf->burstLength = 8;  // gddr5 burst length is 8 
                conf->columnGran = 8 * 32 / conf->numPseudoChannels; // Each column is 8 beats
                break;

            default:
                AMAP_ASSERT(0 && "gddr5 not supported for given litter");
        }
    }

    uint32_t getColumn(const DramConfV1 *conf, uint32_t amapColumn) {
        // amaplib gives a logical column that's 4B = 32 bits
        uint32_t amapColWidth = 32; // This needs to become a conf parameter?
        uint32_t phyColumn = (amapColumn * amapColWidth) / conf->columnGran;
        return phyColumn;
    }

    uint32_t getBeatCount(const DramConfV1 *conf, uint64_t pa, uint32_t bitOffset) {
        uint32_t pcWidth = conf->dataBusWidth/conf->numPseudoChannels;
        uint32_t beatsPer4B = 32/pcWidth;

        uint32_t beat = (pa/beatsPer4B) % conf->burstLength;
        beat = beat + (bitOffset/pcWidth);
        return beat;
    }

    // Assuming a 4B aligned PA
    // bitOffset (failing bit position) between 0 - 31
    uint32_t getPin(const DramConfV1 *conf, uint32_t pseudoChannel, \
                                            uint64_t pa, uint32_t bitOffset) {
        uint32_t pcWidth = conf->dataBusWidth / conf->numPseudoChannels;

        // WARN: Assuming pcWidth <= 32
        uint32_t offset = bitOffset % pcWidth;
        uint32_t dqIndex = offset + (pcWidth * pseudoChannel);
        return dqIndex;
    }

    uint32_t getSubp(const DramConfV1 *conf, uint32_t partition, uint32_t amapSubp) {
        return amapSubp;
    }
    
    void mapDramHal(const DramConfV1 *conf, uint64_t pa, uint32_t bitOffset, \
                          const DramParamsV1 *dramParams, HwParamsV1 *hwParams) {
        
        hwParams->column = getColumn(conf, dramParams->column);
        hwParams->beat = getBeatCount(conf, pa, bitOffset);
        hwParams->pin = getPin(conf, dramParams->pseudoChannel, pa, bitOffset);

        hwParams->subp = dramParams->subPartition;
        hwParams->row = dramParams->row;
        hwParams->bank = dramParams->bank;
        hwParams->rank = dramParams->extBank;
        hwParams->fbioId = dramParams->partition;
        hwParams->pseudoChannel = dramParams->pseudoChannel;
        
    }

} // end of namespace gddr5
