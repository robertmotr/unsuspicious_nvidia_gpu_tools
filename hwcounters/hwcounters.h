/*
 * hwcounters.h - count hardware events inside the memory system of GPU 0 (RTX 4080 or 4090).
 *
 *     hwcountersBegin("fbpa0:0x39", NULL);        // DRAM reads, writes and row activates
 *     my_kernel<<<1, 1>>>(buffer);
 *     cudaDeviceSynchronize();
 *     hwcountersEnd("counters.csv");              // stop, print totals, write the snapshots
 *
 * How the GPU counts:
 *
 *     hardware block (DRAM controller, L2 cache slice)
 *        |  thousands of SIGNALS: wires that are 1 while something happens ("activate sent").
 *        |  The block's select register puts one GROUP of them on the block's signal bus.
 *        v
 *     PERFMON: twelve counters, each counts the clock cycles in which one bus wire is 1.
 *        |  On every pulse it sends its counts off in a 32-byte RECORD and starts again from 0.
 *        v
 *     PMA: sends the pulse to all perfmons, adds a record with the time, and writes the records
 *        |  into a buffer in system memory. The CPU is not involved, so nothing is slowed down.
 *        v
 *     the records of one pulse = one SNAPSHOT = one line of the CSV file
 *
 * Every FBP (memory partition; an RTX 4080 has four) has the same twelve perfmons:
 *
 *     fbp0               the partition as a whole
 *     fbpa0              its DRAM controller
 *     fbpa0s0, fbpa0s1   the DRAM controller again, one perfmon per memory chip
 *     ltc0s0 .. ltc1s3   the eight slices of its two L2 cache units
 *
 * What to count is written as PERFMON:WHAT. Several, separated by spaces, count at once:
 *
 *     fbpa0:0x39                every signal of fbpa0's group 0x39 (the first 12, in bus order)
 *     fbpa0:NAME,NAME[3],one    signals of one group by name. [3] is bit 3 of a signal that
 *                               carries a number. "one" is always 1, "zero" always 0.
 *
 * `./hwcounters list` prints every name with its group. Each PERFMON:WHAT is counted on
 * every FBP, by that FBP's copy of the perfmon.
 *
 * The CSV file:
 *
 *     snapshot,gpu_time_ns,interval_ns,complete,fbp0:fbpa0.cycles,fbp0:fbpa0.<signal>,...
 *
 *     gpu_time_ns   when the pulse was sent. A kernel reads the same clock with the PTX
 *                   instruction  mov.u64 %r, %globaltimer;
 *     complete      0 if a record of this snapshot went missing; its columns are then empty.
 *                   That perfmon's next record covers both intervals (up to 65535 per counter).
 *     cycles        how many clock cycles that perfmon counted for
 *
 * No root is needed where the driver allows profiling for everyone (RmProfilingAdminOnly: 0 in
 * /proc/driver/nvidia/params). Only one count can run on a GPU at a time, Nsight Compute included.
 * Link build/libhwcounters.a (run `make`).
 */
#ifndef HWCOUNTERS_H
#define HWCOUNTERS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* Leave a field 0 for its default. */
typedef struct
{
    uint64_t uPeriod;       // PMA clock cycles between snapshots. Default 1024, about 0.5 us
    uint64_t uFbpMask;      // bit n set: count on FBP n. Default: every FBP the card has
    uint64_t uBufferMiB;    // size of the buffer the GPU writes into. Default 256
} hwcounters_options_t;

/*
 * Starts counting. Everything from its return to the call of hwcountersEnd() is counted.
 * Returns 0, or -1 after printing why.
 */
int hwcountersBegin(
    const char                 *pSignals,   // in
    const hwcounters_options_t *pOptions    // in, may be NULL
);

/*
 * Empties the GPU's buffer into ours. Only a recording that would fill the buffer needs this
 * (256 MiB hold about one second of four perfmons at the default period): call it every few
 * milliseconds. Returns 0, or -1 after printing why.
 */
int hwcountersCollect(void);

/*
 * Stops counting, prints the totals on stderr and writes one line per snapshot to the CSV file.
 * Returns 0, or -1 after printing why.
 */
int hwcountersEnd(
    const char *pCsvPath                    // in, NULL for no file
);

/*
 * Prints every signal whose name contains the text, with the group to count it with.
 */
int hwcountersList(
    const char *pText                       // in, NULL for all signals
);

#ifdef __cplusplus
}
#endif

#endif /* HWCOUNTERS_H */
