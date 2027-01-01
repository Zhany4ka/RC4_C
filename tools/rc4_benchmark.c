/* Approximate one-shot RC4 throughput on the current machine. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "rc4.h"

#define MAX_BUFFER (1024u * 1024u)

static double now_seconds(void)
{
    struct timespec timestamp;

    if (timespec_get(&timestamp, TIME_UTC) != TIME_UTC) {
        return 0.0;
    }
    return (double)timestamp.tv_sec + (double)timestamp.tv_nsec / 1e9;
}

int main(void)
{
    static const uint8_t key[] = {
        0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef,
        0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe
    };
    static const size_t sizes[] = {64, 1024, 65536, MAX_BUFFER};
    static const unsigned iterations[] = {200000, 20000, 500, 20};
    uint8_t *input = (uint8_t *)malloc(MAX_BUFFER);
    uint8_t *output = (uint8_t *)malloc(MAX_BUFFER);
    size_t size_index;
    uint8_t checksum = 0;

    if (input == NULL || output == NULL) {
        fputs("Out of memory.\n", stderr);
        free(input);
        free(output);
        return 1;
    }
    for (size_t index = 0; index < MAX_BUFFER; index++) {
        input[index] = (uint8_t)(index * 31u + 7u);
    }

    printf("size_bytes  iterations  seconds  throughput_MB_per_s\n");
    for (size_index = 0; size_index < sizeof(sizes) / sizeof(sizes[0]); size_index++) {
        size_t size = sizes[size_index];
        unsigned iteration;
        double started;
        double elapsed;

        if (rc4_crypt(key, sizeof(key), input, output, size, 0) != RC4_OK) {
            fputs("Warmup failed.\n", stderr);
            free(input);
            free(output);
            return 1;
        }
        started = now_seconds();
        for (iteration = 0; iteration < iterations[size_index]; iteration++) {
            if (rc4_crypt(key, sizeof(key), input, output, size, 0) != RC4_OK) {
                fputs("Benchmark run failed.\n", stderr);
                free(input);
                free(output);
                return 1;
            }
            checksum ^= output[iteration % size];
        }
        elapsed = now_seconds() - started;
        if (elapsed <= 0.0) {
            elapsed = 1e-9;
        }
        printf("%-11zu %-11u %-8.4f %.1f\n", size, iterations[size_index], elapsed,
               ((double)size * (double)iterations[size_index]) / (1024.0 * 1024.0) / elapsed);
    }
    printf("checksum: %02x (kept so the compiler cannot remove the work)\n", checksum);

    free(input);
    free(output);
    return 0;
}
