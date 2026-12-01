// hwcounters list [TEXT]                 the signals whose name contains TEXT, and their groups
// hwcounters record SIGNALS... [-o FILE] [--fbp 0,2] [--period N] [--seconds N] [-- COMMAND...]
//                                        counts until Ctrl-C, for N seconds, or while COMMAND runs
//
//     hwcounters record fbpa0:0x39 -o run.csv -- ./my_experiment
//
// hwcounters.h explains SIGNALS and the CSV file.
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "hwcounters.h"

#define COLLECT_EVERY_US 10000

// Set by Ctrl-C, so that the count is ended properly.
static volatile sig_atomic_t bStopRequested;

static void requestStop(int signalNumber)
{
    (void)signalNumber;
    bStopRequested = 1;
}

int main(int argc, char *argv[])
{
    hwcounters_options_t options      = { 0 };
    char                 signals[4096] = "";
    const char          *pCsvPath     = "counters.csv";
    char               **ppCommand    = NULL;
    double               seconds      = 0;
    pid_t                child        = 0;
    struct timespec      start;
    struct timespec      now;

    if (argc >= 2 && strcmp(argv[1], "list") == 0) {
        return hwcountersList(argc >= 3 ? argv[2] : NULL) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc < 3 || strcmp(argv[1], "record") != 0) {
        fprintf(stderr, "usage: %s list [TEXT]\n"
                        "       %s record SIGNALS... [-o FILE] [--fbp 0,2] [--period N] [--seconds N] [-- COMMAND...]\n",
                argv[0], argv[0]);
        return EXIT_FAILURE;
    }

    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--") == 0) {
            ppCommand = &argv[i + 1];
            break;
        }
        if (argv[i][0] != '-') {                        // one more PERFMON:WHAT
            strncat(signals, argv[i], sizeof(signals) - strlen(signals) - 2);
            strcat(signals, " ");
            continue;
        }
        if (i + 1 == argc) {
            fprintf(stderr, "%s needs a value\n", argv[i]);
            return EXIT_FAILURE;
        }
        const char *pValue = argv[++i];

        if (strcmp(argv[i - 1], "-o") == 0) {
            pCsvPath = pValue;
        } else if (strcmp(argv[i - 1], "--period") == 0) {
            options.uPeriod = strtoull(pValue, NULL, 0);
        } else if (strcmp(argv[i - 1], "--seconds") == 0) {
            seconds = strtod(pValue, NULL);
        } else if (strcmp(argv[i - 1], "--fbp") == 0) {
            for (const char *pNumber = pValue; pNumber != NULL; pNumber = strchr(pNumber, ',')) {
                pNumber += (*pNumber == ',');
                options.uFbpMask |= 1ULL << strtoul(pNumber, NULL, 10);
            }
        } else {
            fprintf(stderr, "unknown option %s\n", argv[i - 1]);
            return EXIT_FAILURE;
        }
    }

    signal(SIGINT, requestStop);
    signal(SIGTERM, requestStop);
    if (hwcountersBegin(signals, &options) != 0) {
        return EXIT_FAILURE;
    }
    if (ppCommand != NULL && *ppCommand != NULL) {
        child = fork();
        if (child == 0) {
            execvp(ppCommand[0], ppCommand);
            perror(ppCommand[0]);
            _exit(127);
        }
    }

    // The GPU's buffer is emptied every 10 ms, so the recording can be as long as memory allows.
    clock_gettime(CLOCK_MONOTONIC, &start);
    while (!bStopRequested) {
        usleep(COLLECT_EVERY_US);
        if (hwcountersCollect() != 0) {
            break;
        }
        if (child > 0 && waitpid(child, NULL, WNOHANG) == child) {
            child = 0;
            break;
        }
        clock_gettime(CLOCK_MONOTONIC, &now);
        if (seconds > 0 && (now.tv_sec - start.tv_sec) + (now.tv_nsec - start.tv_nsec) / 1e9 >= seconds) {
            break;
        }
    }
    int result = hwcountersEnd(pCsvPath);

    if (child > 0) {
        waitpid(child, NULL, 0);
    }
    return result == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
