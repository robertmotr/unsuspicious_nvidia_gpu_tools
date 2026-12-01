/*
 * rmspy.h - at which physical address of the GPU's memory a CUDA buffer is, without root.
 *
 *     uint64_t uPhysicalAddress;
 *     uint64_t uContiguousBytes;
 *
 *     cudaMalloc(&pBuffer, 2 << 20);
 *     if (rmspyGetPhysicalAddr != NULL &&
 *         rmspyGetPhysicalAddr(pBuffer, &uPhysicalAddress, &uContiguousBytes) == 0)
 *     {
 *         printf("0x%lx\n", uPhysicalAddress);        // what amapDecodePhysicalAddr() takes
 *     }
 *
 * Run the program with the library loaded in front of it:
 *
 *     LD_PRELOAD=build/librmspy.so ./my_cuda_program
 *
 * The library watches the program's own requests to the NVIDIA driver and keeps the driver's
 * answers; rmspy_lib.c says which. The function is declared weak, so a program that is run
 * without the library still starts, and sees NULL as the function's address.
 *
 * RMSPY_LOG=1 in the environment prints every block and mapping the library sees on stderr.
 * The library keeps up to 65536 buffers at a time, and says so on stderr when that is too few.
 */
#ifndef RMSPY_H
#define RMSPY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/*
 * Returns 0, or -1 after printing why: the address is in no buffer that was made while the
 * library was loaded, or the driver did not allocate the buffer as one physical run.
 */
int rmspyGetPhysicalAddr(
    const void *pGpuAddress,        // in: an address inside a GPU buffer, such as a cudaMalloc pointer
    uint64_t   *pPhysicalAddress,   // out: where that byte is, counted from the start of the GPU's memory
    uint64_t   *pContiguousBytes    // out: how many bytes from there on are physically consecutive
) __attribute__((weak));

#ifdef __cplusplus
}
#endif

#endif /* RMSPY_H */
