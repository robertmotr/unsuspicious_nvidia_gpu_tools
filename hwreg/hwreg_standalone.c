// hwreg [--fbpa N] ADDRESS...      reads registers of GPU 0 through the driver, as an ordinary user
//
//     hwreg 22438                  NV_PTOP_SCAL_NUM_FBPS, the number of FBPs on the chip
//     hwreg --fbpa 2 9A0100        NV_PFB_FBPA_PM of DRAM controller 2
//
// ADDRESS is hexadecimal and comes from NVIDIA's register manual,
// nvidia_source/drivers/common/inc/hwref/ada/ad102/dev_*.h. Prints one line per register; the
// exit status is 1 if one could not be read. rm_client/rm_client.h says how the driver reads a
// register for us, and which ones it refuses.
//
// --fbpa: every DRAM controller (FBPA) has its own copy of the NV_PFB_FBPA_* registers. The
// manual gives their addresses in the "broadcast" range 0x9A0000 .. 0x9A3FFF, which stands for
// all controllers at once. With --fbpa N, a broadcast address is read from controller N's copy:
// 0x9A0100 becomes 0x900100 for N = 0, 0x904100 for N = 1, 0x908100 for N = 2.
//
// 4080 (lab card, driver 580.178.04, ordinary user): read at its broadcast address, NV_PFB_FBPA_PM
// gave controller 0's copy. Controllers 4 and 5, which that card does not have, read 0xbadfffff.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <nvmisc.h>                 // DRF_BASE, DRF_EXTENT, DRF_SIZE

// The register manual. AD103's (RTX 4080) copies of these two differ only in the chip's name.
#include "ada/ad102/dev_fbpa.h"     // NV_PFB_FBPA (the broadcast range), NV_PFB_FBPA_0 (controller 0's)
#include "ada/ad102/hwproject.h"    // NV_FBPA_PRI_STRIDE, NV_SCAL_LITTER_NUM_FBPAS

#include "rm_client.h"

int main(int argc, char *argv[])
{
    rm_client_t rmClient;
    bool        bFbpaGiven   = (argc > 2 && strcmp(argv[1], "--fbpa") == 0);
    NvU32       uFbpa        = 0;
    int         firstAddress = 1;
    int         result       = EXIT_SUCCESS;

    if (bFbpaGiven) {
        uFbpa        = strtoul(argv[2], NULL, 0);
        firstAddress = 3;
    }
    if (firstAddress >= argc || uFbpa >= NV_SCAL_LITTER_NUM_FBPAS) {
        fprintf(stderr, "usage: %s [--fbpa N] ADDRESS...   (hexadecimal register addresses of GPU 0, N from 0 to %d)\n",
                argv[0], NV_SCAL_LITTER_NUM_FBPAS - 1);
        return EXIT_FAILURE;
    }
    if (rm_client_open(&rmClient, 0 /* GPU 0 */) != NV_OK) {
        return EXIT_FAILURE;
    }

    for (int i = firstAddress; i < argc; i++) {
        char              *pEnd;
        unsigned long long uParsed  = strtoull(argv[i], &pEnd, 16);
        NvU32              uAddress = uParsed;
        NvU32              uValue;

        if (pEnd == argv[i] || *pEnd != '\0' || uParsed > NV_U32_MAX) {
            fprintf(stderr, "%s is not a hexadecimal register address\n", argv[i]);
            result = EXIT_FAILURE;
            continue;
        }

        if (bFbpaGiven) {
            if (uAddress < DRF_BASE(NV_PFB_FBPA) || uAddress > DRF_EXTENT(NV_PFB_FBPA)) {
                fprintf(stderr, "0x%08x is not in the DRAM controllers' broadcast range (0x%08x .. 0x%08x)\n",
                        uAddress, DRF_BASE(NV_PFB_FBPA), DRF_EXTENT(NV_PFB_FBPA));
                result = EXIT_FAILURE;
                continue;
            }
            // integdev_gpu_drv/integ/gpu_drv/stage_rel/drivers/resman/src/physical/gpu/mem_sys/arch/pascal/mem_sys_partition_gp100.c:111 - RM's formula for one controller's copy
            uAddress = DRF_BASE(NV_PFB_FBPA_0) + uFbpa * NV_FBPA_PRI_STRIDE + uAddress % DRF_SIZE(NV_PFB_FBPA_0);
        }

        NV_STATUS status = rm_read_register(&rmClient, uAddress, &uValue);

        if (status == NV_OK) {
            printf("0x%08x = 0x%08x\n", uAddress, uValue);
        } else if (status == NV_ERR_GENERIC) {
            // open-gpu-kernel-modules/src/nvidia/src/kernel/gpu/gpu_access.c:1632 - only root passes for a register that is not on the list
            printf("0x%08x   refused: not on the driver's user register list (or not a register address)\n", uAddress);
            result = EXIT_FAILURE;
        } else {
            printf("0x%08x   %s\n", uAddress, nvstatusToString(status));
            result = EXIT_FAILURE;
        }
    }

    rm_client_close(&rmClient);
    return result;
}
