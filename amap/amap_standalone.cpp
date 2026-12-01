// standalone binary you can run to figure out address <--> phys. mapping
// just `./amap address` and will print details to stdout

#include <cstdio>
#include <cstdlib>

#include "amap.h"

static void printConf(const amap_conf_t *pAmapConf)
{
    printf("card layout, as the driver reports it\n");
    printf("  LTCs %lu (mask 0x%lx), slices per LTC %lu\n",
           pAmapConf->uNumPartitions, pAmapConf->uLtcMask, pAmapConf->uNumL2Slices);
    printf("  FBPA mask 0x%lx, two FBPAs per FBP %lu, balanced LTC %lu\n",
           pAmapConf->uFbpaMask, pAmapConf->bTwoFBPAsPerFB, pAmapConf->bBalancedLtc);
    printf("  DRAM page size %lu, pseudo channels %lu\n",
           pAmapConf->uDramPageSize, pAmapConf->uNumPseudoChannels);
    printf("  RAM type %lu, RAM size %lu MiB\n",
           pAmapConf->uRamType, pAmapConf->uRamSizeBytes >> 20);
    printf("  assumed, not asked (see amap_lib.cpp): banks %lu, ECC %lu\n",
           pAmapConf->uNumBanks, pAmapConf->bEccOn);
}

static void printMapping(uint64_t uPhysicalAddress, const amap_mapping_t *pMapping)
{
    printf("\n0x%lx\n", uPhysicalAddress);
    printf("  DRAM, amaplib numbers   LTC %lu, subpartition %lu, pseudo channel %lu, bank %lu, row %lu, column %lu\n",
           pMapping->uDramPartition, pMapping->uDramSubPartition, pMapping->uDramPseudoChannel,
           pMapping->uDramBank, pMapping->uDramRow, pMapping->uDramColumn);
    printf("  DRAM, hardware numbers  LTC %lu, FBPA %lu, subpartition %lu, burst %lu, beat %lu, pin %lu\n",
           pMapping->uHwLtc, pMapping->uHwFbpa, pMapping->uHwSubPartition,
           pMapping->uBurst, pMapping->uBeat, pMapping->uPin);
    printf("  L2 path                 slice %lu, line 0x%lx, sector mask 0x%lx\n",
           pMapping->uLTCXbarSlice, pMapping->uLTCXbarPadr, pMapping->uL2SectorMask);
}

int main(int argc, char *argv[])
{
    amap_conf_t    conf;
    amap_mapping_t mapping;

    if (argc < 2) {
        fprintf(stderr, "usage: %s ADDRESS...   (hexadecimal physical addresses of GPU 0)\n", argv[0]);
        return EXIT_FAILURE;
    }

    for (int i = 1; i < argc; i++) {
        uint64_t uPhysicalAddress = strtoull(argv[i], NULL, 16);

        if (amapDecodePhysicalAddr(uPhysicalAddress, &conf, &mapping) != 0) {
            return EXIT_FAILURE;
        }
        if (i == 1) {
            printConf(&conf);
        }
        printMapping(uPhysicalAddress, &mapping);
    }
    return EXIT_SUCCESS;
}
