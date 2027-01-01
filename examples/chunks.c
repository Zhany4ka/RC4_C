/* Example: streaming in chunks must equal the one-shot result. */
#include <stdio.h>
#include <string.h>

#include "rc4.h"

int main(void)
{
    static const uint8_t key[] = {1, 3, 3, 7};
    static const char message[] = "chunked RC4 processing produces the same stream";
    unsigned char input[sizeof(message) - 1];
    unsigned char one_shot[sizeof(message) - 1];
    unsigned char chunked[sizeof(message) - 1];
    unsigned char in_place[sizeof(message) - 1];
    rc4_ctx ctx;
    size_t length = sizeof(input);
    size_t offset;
    size_t index;

    memcpy(input, message, length);
    if (rc4_crypt(key, sizeof(key), input, one_shot, length, 0) != RC4_OK) {
        fputs("one-shot encryption failed\n", stderr);
        return 1;
    }

    if (rc4_init(&ctx, key, sizeof(key)) != RC4_OK) {
        fputs("init failed\n", stderr);
        return 1;
    }
    offset = 0;
    while (offset < length) {
        size_t chunk = (offset % 4) + 1;
        if (chunk > length - offset) {
            chunk = length - offset;
        }
        if (rc4_process(&ctx, input + offset, chunked + offset, chunk) != RC4_OK) {
            fputs("chunk encryption failed\n", stderr);
            rc4_wipe(&ctx);
            return 1;
        }
        offset += chunk;
    }
    rc4_wipe(&ctx);

    memcpy(in_place, input, length);
    if (rc4_crypt(key, sizeof(key), in_place, in_place, length, 0) != RC4_OK) {
        fputs("in-place encryption failed\n", stderr);
        return 1;
    }

    for (index = 0; index < length; index++) {
        if (chunked[index] != one_shot[index] || in_place[index] != one_shot[index]) {
            fputs("stream mismatch\n", stderr);
            return 1;
        }
    }
    printf("%zu bytes: one-shot, chunked and in-place results match\n", length);
    return 0;
}
