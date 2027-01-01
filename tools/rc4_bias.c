/*
 * Demonstrates the well-known bias of the second RC4 output byte toward zero.
 * Pseudo-random 16-byte keys are generated deterministically; the first two
 * keystream bytes are collected for each key. Educational use only.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rc4.h"

#define DEFAULT_KEYS 200000u

static uint64_t next_random(uint64_t *state)
{
    uint64_t value = *state;

    value ^= value >> 12;
    value ^= value << 25;
    value ^= value >> 27;
    *state = value;
    return value * UINT64_C(2685821657736338717);
}

int main(int argc, char **argv)
{
    unsigned long requested = DEFAULT_KEYS;
    unsigned long keys;
    unsigned long zeros_first = 0;
    unsigned long zeros_second = 0;
    unsigned long key_index;
    uint64_t state = UINT64_C(0x9e3779b97f4a7c15);
    const uint8_t zero_plaintext[2] = {0, 0};

    if (argc > 1) {
        char *end = NULL;
        unsigned long value = strtoul(argv[1], &end, 10);
        if (argv[1][0] == '\0' || end == NULL || *end != '\0' ||
            value == 0 || value > 10000000ul) {
            fprintf(stderr, "Usage: %s [key_count between 1 and 10000000]\n", argv[0]);
            return 2;
        }
        requested = value;
    }

    for (key_index = 0; key_index < requested; key_index++) {
        uint8_t key[16];
        uint8_t first_bytes[2] = {0, 0};
        uint64_t first_half = next_random(&state);
        uint64_t second_half = next_random(&state);
        memcpy(key, &first_half, sizeof(first_half));
        memcpy(key + sizeof(first_half), &second_half, sizeof(second_half));
        if (rc4_crypt(key, sizeof(key), zero_plaintext, first_bytes, 2, 0) != RC4_OK) {
            fputs("rc4_crypt failed\n", stderr);
            return 1;
        }
        if (first_bytes[0] == 0) {
            zeros_first++;
        }
        if (first_bytes[1] == 0) {
            zeros_second++;
        }
    }
    keys = requested;
    printf("keys: %lu\n", keys);
    printf("first keystream byte == 0:  %lu (%.4f%%)\n", zeros_first,
           100.0 * (double)zeros_first / (double)keys);
    printf("second keystream byte == 0: %lu (%.4f%%)\n", zeros_second,
           100.0 * (double)zeros_second / (double)keys);
    printf("uniform expectation:        %.4f%%\n", 100.0 / 256.0);
    printf("known second-byte bias:     about %.4f%% (2/256)\n", 200.0 / 256.0);
    return 0;
}
