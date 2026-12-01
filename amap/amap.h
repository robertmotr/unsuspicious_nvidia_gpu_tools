/*
 * amap.h - where in the GPU's memory chips a physical address is stored.
 *
 *     amap_conf_t    conf;
 *     amap_mapping_t mapping;
 *
 *     if (amapDecodePhysicalAddr(0x12345680, &conf, &mapping) == 0)
 *     {
 *         printf("FBPA %lu, chip %lu, channel %lu, bank %lu, row %lu\n",
 *                mapping.uHwFbpa, mapping.uHwSubPartition, mapping.uDramPseudoChannel,
 *                mapping.uDramBank, mapping.uDramRow);
 *     }
 *
 * The arithmetic is NVIDIA's own address-map library ("amaplib") and the DRAM layer under it
 * ("dram_hal"), compiled as they are from nvidia_source/drivers/common/. amaplib never touches
 * the GPU, so it has to be told how the card is laid out. amapDecodePhysicalAddr() asks the
 * driver for that as an ordinary user and hands it back in conf; amap_lib.cpp says where every
 * value comes from. GPU 0 only, RTX 40xx only.
 *
 * Words used below:
 *   FBPA            a DRAM controller. It drives two memory chips.
 *   subpartition    one of those two chips.
 *   pseudo channel  one half of a chip. A GDDR6 chip is two independent 16-bit channels.
 *   LTC             an L2 cache unit. There is one per memory chip, so 2 per FBPA.
 *   slice           an LTC is split into slices; an address goes through exactly one of them.
 *
 * Link build/libamap.a (run `make`) with g++, because amaplib is C++.
 */
#ifndef AMAP_H
#define AMAP_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef struct
{
    // what amaplib is configured with (NVIDIA's ConfParamsV1)
    uint64_t uNumPartitions;        // LTCs that exist on this card
    uint64_t uNumL2Slices;          // slices in one LTC
    uint64_t uNumBanks;             // DRAM banks in one pseudo channel
    uint64_t uDramPageSize;         // bytes in one DRAM row, both pseudo channels of a chip together
    uint64_t uNumPseudoChannels;    // pseudo channels in one chip
    uint64_t bTwoFBPAsPerFB;
    uint64_t bEccOn;                // always 0: DRAM ECC is assumed to be off
    uint64_t bBalancedLtc;          // every FBP has exactly one LTC

    // which hardware units exist: turns amaplib's numbers (0, 1, 2, ...) into hardware numbers
    uint64_t uLtcMask;              // bit n is set when hardware LTC n exists
    uint64_t uFbpaMask;             // bit n is set when hardware FBPA n exists

    // not needed for decoding
    uint64_t uRamType;              // NV2080_CTRL_FB_INFO_RAM_TYPE_GDDR6 or _GDDR6X
    uint64_t uRamSizeBytes;
} amap_conf_t;

/* Where one physical address is stored, and which L2 cache slice it goes through. */
typedef struct
{
    // Where the byte is stored, as amaplib numbers things. NVIDIA's driver uses these.
    uint64_t uDramPartition;        // LTC, counted 0 .. uNumPartitions-1
    uint64_t uDramSubPartition;
    uint64_t uDramPseudoChannel;
    uint64_t uDramBank;
    uint64_t uDramRow;
    uint64_t uDramColumn;           // position in the row, in units of 4 bytes

    // The same place as the hardware numbers things.
    uint64_t uHwLtc;
    uint64_t uHwFbpa;               // DRAM controller
    uint64_t uHwSubPartition;       // memory chip on that controller
    uint64_t uBurst;                // which 32-byte burst of the row
    uint64_t uBeat;                 // which 2-byte beat of that burst
    uint64_t uPin;                  // data pin that carries bit 0 of the addressed byte

    // Which way the access goes through the L2 cache. NVIDIA's driver uses these.
    uint64_t uLTCXbarSlice;         // slice of the LTC
    uint64_t uLTCXbarPadr;          // number of the 128-byte cache line within that slice
    uint64_t uL2SectorMask;         // one bit: which 32-byte sector of a 256-byte block
} amap_mapping_t;

int amapDecodePhysicalAddr(
    uint64_t        uPhysicalAddress,       // in
    amap_conf_t    *pAmapConf,              // out
    amap_mapping_t *pPhysicalMapping        // out
);

#ifdef __cplusplus
}
#endif

#endif /* AMAP_H */
