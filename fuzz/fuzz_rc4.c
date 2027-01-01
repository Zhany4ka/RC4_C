/* libFuzzer entry point for the one-shot API. Build with clang -fsanitize=fuzzer. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "rc4.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    size_t key_length;
    size_t payload_length;
    size_t drop;
    const uint8_t *key;
    const uint8_t *payload;
    uint8_t *encrypted;
    uint8_t *decrypted;

    if (size < 2) {
        return 0;
    }
    key_length = (size_t)data[0] % (RC4_KEY_LENGTH_MAX + 1u);
    if (key_length == 0 || key_length > size - 2) {
        return 0;
    }
    key = data + 1;
    payload = data + 1 + key_length;
    payload_length = size - 1 - key_length;
    if (payload_length > 65536u) {
        payload_length = 65536u;
    }
    drop = (size_t)data[size - 1];

    encrypted = (uint8_t *)malloc(payload_length > 0 ? payload_length : 1);
    decrypted = (uint8_t *)malloc(payload_length > 0 ? payload_length : 1);
    if (encrypted == NULL || decrypted == NULL) {
        free(encrypted);
        free(decrypted);
        return 0;
    }

    if (rc4_crypt(key, key_length, payload, encrypted, payload_length, drop) == RC4_OK &&
        rc4_crypt(key, key_length, encrypted, decrypted, payload_length, drop) == RC4_OK) {
        if (memcmp(payload, decrypted, payload_length) != 0) {
            abort();
        }
    }

    free(encrypted);
    free(decrypted);
    return 0;
}
