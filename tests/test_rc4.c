#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rc4.h"

static int checks = 0;
static int failures = 0;

static void check(int condition, const char *message)
{
    checks++;
    if (!condition) {
        failures++;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

static int hex_value(char character)
{
    if (character >= '0' && character <= '9') {
        return character - '0';
    }
    if (character >= 'a' && character <= 'f') {
        return character - 'a' + 10;
    }
    if (character >= 'A' && character <= 'F') {
        return character - 'A' + 10;
    }
    return -1;
}

static size_t hex_to_bytes(const char *hex, uint8_t *output, size_t capacity)
{
    size_t length = strlen(hex);
    size_t index;

    if (length % 2 != 0 || length / 2 > capacity) {
        fprintf(stderr, "Invalid hex fixture: %s\n", hex);
        exit(2);
    }
    for (index = 0; index < length / 2; index++) {
        int high = hex_value(hex[index * 2]);
        int low = hex_value(hex[index * 2 + 1]);
        if (high < 0 || low < 0) {
            fprintf(stderr, "Invalid hex fixture: %s\n", hex);
            exit(2);
        }
        output[index] = (uint8_t)((high << 4) | low);
    }
    return length / 2;
}

static void bytes_to_hex(const uint8_t *data, size_t length, char *output)
{
    static const char digits[] = "0123456789abcdef";
    size_t index;

    for (index = 0; index < length; index++) {
        output[index * 2] = digits[data[index] >> 4];
        output[index * 2 + 1] = digits[data[index] & 0x0f];
    }
    output[length * 2] = '\0';
}

static void check_crypt_hex(const char *key_hex, const char *input_hex,
                            const char *expected_hex, const char *message)
{
    uint8_t key[256];
    uint8_t input[256];
    uint8_t output[256];
    char actual_hex[513];
    size_t key_length = hex_to_bytes(key_hex, key, sizeof(key));
    size_t input_length = hex_to_bytes(input_hex, input, sizeof(input));
    size_t expected_length = strlen(expected_hex);

    if (rc4_crypt(key, key_length, input, output, input_length, 0) != RC4_OK) {
        check(0, message);
        return;
    }
    bytes_to_hex(output, input_length, actual_hex);
    if (strcmp(actual_hex, expected_hex) != 0) {
        fprintf(stderr, "  %s: expected %s, got %s\n", message, expected_hex, actual_hex);
    }
    check(expected_length == input_length * 2 && strcmp(actual_hex, expected_hex) == 0, message);
}

static void check_keystream(const char *key_hex, size_t discard,
                            const char *expected_hex, const char *message)
{
    uint8_t key[256];
    uint8_t zeros[64];
    uint8_t output[64];
    char actual_hex[129];
    size_t key_length = hex_to_bytes(key_hex, key, sizeof(key));
    size_t expected_length = strlen(expected_hex) / 2;

    memset(zeros, 0, sizeof(zeros));
    if (rc4_crypt(key, key_length, zeros, output, expected_length, discard) != RC4_OK) {
        check(0, message);
        return;
    }
    bytes_to_hex(output, expected_length, actual_hex);
    if (strcmp(actual_hex, expected_hex) != 0) {
        fprintf(stderr, "  %s: expected %s, got %s\n", message, expected_hex, actual_hex);
    }
    check(strcmp(actual_hex, expected_hex) == 0, message);
}

static void test_classic_vectors(void)
{
    check_crypt_hex("4b6579", "506c61696e74657874", "bbf316e8d940af0ad3",
                    "Key/Plaintext classic vector");
    check_crypt_hex("57696b69", "7065646961", "1021bf0420", "Wiki/pedia classic vector");
    check_crypt_hex("536563726574", "41747461636b206174206461776e",
                    "45a01f645fc35b383552544b9bf5",
                    "Secret/Attack at dawn classic vector");
}

static void test_rfc6229_keystreams(void)
{
    check_keystream("0102030405", 0, "b2396305f03dc027ccc3524a0a1118a8",
                    "RFC 6229 40-bit key offset 0");
    check_keystream("0102030405", 16, "6982944f18fc82d589c403a47a0d0919",
                    "RFC 6229 40-bit key offset 16");
    check_keystream("01020304050607", 0, "293f02d47f37c9b633f2af5285feb46b",
                    "RFC 6229 56-bit key offset 0");
    check_keystream("0102030405060708", 0, "97ab8a1bf0afb96132f2f67258da15a8",
                    "RFC 6229 64-bit key offset 0");
    check_keystream("0102030405060708090a0b0c0d0e0f10", 0,
                    "9ac7cc9a609d1ef7b2932899cde41b97",
                    "RFC 6229 128-bit key offset 0");
}

static void test_streaming_matches_keystream(void)
{
    const uint8_t key[] = {1, 2, 3, 4, 5};
    uint8_t expected_first[16];
    uint8_t expected_second[16];
    uint8_t first[16];
    uint8_t second[16];
    uint8_t zeros[16];
    rc4_ctx ctx;

    hex_to_bytes("b2396305f03dc027ccc3524a0a1118a8", expected_first, sizeof(expected_first));
    hex_to_bytes("6982944f18fc82d589c403a47a0d0919", expected_second, sizeof(expected_second));
    memset(zeros, 0, sizeof(zeros));

    check(rc4_init(&ctx, key, sizeof(key)) == RC4_OK, "streaming init");
    check(rc4_process(&ctx, zeros, first, sizeof(first)) == RC4_OK, "first stream chunk");
    check(memcmp(first, expected_first, sizeof(first)) == 0, "first chunk matches RFC 6229");
    check(rc4_process(&ctx, zeros, second, sizeof(second)) == RC4_OK, "second stream chunk");
    check(memcmp(second, expected_second, sizeof(second)) == 0, "second chunk matches RFC 6229");
    rc4_wipe(&ctx);

    check(rc4_init(&ctx, key, sizeof(key)) == RC4_OK, "discard streaming init");
    check(rc4_discard(&ctx, 16) == RC4_OK, "discard 16 bytes");
    memset(first, 0, sizeof(first));
    check(rc4_process(&ctx, zeros, first, sizeof(first)) == RC4_OK, "stream after discard");
    check(memcmp(first, expected_second, sizeof(first)) == 0, "discard matches offset 16");
    rc4_wipe(&ctx);
}

static void test_roundtrip(void)
{
    const uint8_t key[] = "a test key";
    const char *message = "The quick brown fox jumps over the lazy dog.";
    uint8_t plaintext[128];
    uint8_t ciphertext[128];
    uint8_t decrypted[128];
    size_t length = strlen(message);

    memcpy(plaintext, message, length);
    check(rc4_crypt(key, sizeof(key) - 1, plaintext, ciphertext, length, 0) == RC4_OK,
          "encrypt succeeds");
    check(memcmp(plaintext, ciphertext, length) != 0, "ciphertext differs from plaintext");
    check(rc4_crypt(key, sizeof(key) - 1, ciphertext, decrypted, length, 0) == RC4_OK,
          "decrypt succeeds");
    check(memcmp(plaintext, decrypted, length) == 0, "decrypt restores plaintext");
}

static void test_in_place_and_chunking(void)
{
    const uint8_t key[] = {9, 8, 7, 6, 5, 4, 3, 2, 1};
    uint8_t original[96];
    uint8_t one_shot[96];
    uint8_t in_place[96];
    uint8_t chunked[96];
    size_t index;
    size_t offset;
    rc4_ctx ctx;

    for (index = 0; index < sizeof(original); index++) {
        original[index] = (uint8_t)(index * 7 + 3);
    }
    memcpy(in_place, original, sizeof(original));
    check(rc4_crypt(key, sizeof(key), original, one_shot, sizeof(original), 0) == RC4_OK,
          "one-shot encryption");
    check(rc4_crypt(key, sizeof(key), in_place, in_place, sizeof(in_place), 0) == RC4_OK,
          "in-place encryption");
    check(memcmp(one_shot, in_place, sizeof(one_shot)) == 0, "in-place matches one-shot");

    check(rc4_init(&ctx, key, sizeof(key)) == RC4_OK, "chunked init");
    offset = 0;
    while (offset < sizeof(chunked)) {
        size_t chunk = (offset % 5) + 1;
        if (chunk > sizeof(chunked) - offset) {
            chunk = sizeof(chunked) - offset;
        }
        check(rc4_process(&ctx, original + offset, chunked + offset, chunk) == RC4_OK,
              "chunk process");
        offset += chunk;
    }
    rc4_wipe(&ctx);
    check(memcmp(one_shot, chunked, sizeof(one_shot)) == 0, "chunked matches one-shot");
}

static void test_zero_length_and_errors(void)
{
    const uint8_t key[] = {1};
    uint8_t key_long[257];
    rc4_ctx ctx;
    uint8_t byte = 0;

    memset(key_long, 0x22, sizeof(key_long));
    check(rc4_init(NULL, key, 1) == RC4_ERR_ARG, "init rejects null context");
    check(rc4_init(&ctx, NULL, 1) == RC4_ERR_KEY, "init rejects null key");
    check(rc4_init(&ctx, key, 0) == RC4_ERR_KEY, "init rejects empty key");
    check(rc4_init(&ctx, key_long, sizeof(key_long)) == RC4_ERR_KEY,
          "init rejects oversized key");
    check(rc4_init(&ctx, key_long, 256) == RC4_OK, "init accepts 256-byte key");
    rc4_wipe(&ctx);

    check(rc4_discard(NULL, 4) == RC4_ERR_ARG, "discard rejects null context");
    check(rc4_process(NULL, &byte, &byte, 1) == RC4_ERR_ARG,
          "process rejects null context");
    check(rc4_init(&ctx, key, 1) == RC4_OK, "init for process errors");
    check(rc4_process(&ctx, NULL, &byte, 1) == RC4_ERR_ARG, "process rejects null input");
    check(rc4_process(&ctx, &byte, NULL, 1) == RC4_ERR_ARG, "process rejects null output");
    check(rc4_process(&ctx, NULL, NULL, 0) == RC4_OK, "zero-length process accepts null buffers");
    check(rc4_discard(&ctx, 0) == RC4_OK, "discard zero is a no-op");
    rc4_wipe(&ctx);

    check(rc4_crypt(NULL, 1, &byte, &byte, 1, 0) == RC4_ERR_KEY,
          "one-shot rejects null key");
    check(rc4_crypt(key, 0, &byte, &byte, 1, 0) == RC4_ERR_KEY,
          "one-shot rejects empty key");
    check(rc4_crypt(key, 1, NULL, NULL, 0, 0) == RC4_OK,
          "one-shot accepts zero-length null buffers");
}

static void test_discard_equivalence(void)
{
    const uint8_t key[] = {4, 3, 2, 1};
    uint8_t zeros[32];
    uint8_t expected[8];
    uint8_t via_one_shot[8];
    uint8_t via_split[8];
    rc4_ctx ctx;

    memset(zeros, 0, sizeof(zeros));
    check(rc4_crypt(key, sizeof(key), zeros, via_one_shot, 8, 24) == RC4_OK,
          "one-shot discard 24");
    check(rc4_init(&ctx, key, sizeof(key)) == RC4_OK, "split discard init");
    check(rc4_discard(&ctx, 10) == RC4_OK, "discard part one");
    check(rc4_discard(&ctx, 14) == RC4_OK, "discard part two");
    check(rc4_process(&ctx, zeros, via_split, 8) == RC4_OK, "process after split discard");
    rc4_wipe(&ctx);
    memcpy(expected, via_one_shot, sizeof(expected));
    check(memcmp(expected, via_split, sizeof(expected)) == 0,
          "split discard equals single discard");
}

static void test_wipe(void)
{
    rc4_ctx ctx;
    const uint8_t key[] = {1, 2, 3};
    size_t index;

    memset(&ctx, 0xAA, sizeof(ctx));
    rc4_wipe(&ctx);
    for (index = 0; index < sizeof(ctx); index++) {
        if (((const uint8_t *)&ctx)[index] != 0) {
            check(0, "wipe clears every byte");
            return;
        }
    }
    check(1, "wipe clears every byte");
    rc4_wipe(NULL);
    check(rc4_init(&ctx, key, sizeof(key)) == RC4_OK, "reinit after wipe");
    rc4_wipe(&ctx);
    check(ctx.i == 0 && ctx.j == 0, "wipe leaves indices zero");
}

static void test_key_lengths_and_large_stream(void)
{
    uint8_t key[256];
    uint8_t plain[32];
    uint8_t cipher[32];
    uint8_t restored[32];
    size_t key_length;
    size_t index;

    for (index = 0; index < sizeof(plain); index++) {
        plain[index] = (uint8_t)(index * 9 + 1);
    }
    for (key_length = 1; key_length <= RC4_KEY_LENGTH_MAX; key_length++) {
        for (index = 0; index < key_length; index++) {
            key[index] = (uint8_t)(index * 13 + key_length);
        }
        if (rc4_crypt(key, key_length, plain, cipher, sizeof(plain), 0) != RC4_OK) {
            check(0, "key length encryption failed");
            return;
        }
        if (rc4_crypt(key, key_length, cipher, restored, sizeof(cipher), 0) != RC4_OK ||
            memcmp(plain, restored, sizeof(plain)) != 0) {
            check(0, "key length round trip failed");
            return;
        }
    }
    check(1, "all key lengths from 1 to 256 round-trip");

    {
        const size_t large_length = 100000;
        uint8_t *large_plain = (uint8_t *)malloc(large_length);
        uint8_t *large_cipher = (uint8_t *)malloc(large_length);
        uint8_t *large_chunked = (uint8_t *)malloc(large_length);
        uint8_t *large_restored = (uint8_t *)malloc(large_length);
        rc4_ctx ctx;
        size_t offset;

        if (large_plain == NULL || large_cipher == NULL ||
            large_chunked == NULL || large_restored == NULL) {
            free(large_plain);
            free(large_cipher);
            free(large_chunked);
            free(large_restored);
            check(0, "large stream allocation failed");
            return;
        }
        for (index = 0; index < large_length; index++) {
            large_plain[index] = (uint8_t)(index * 17 + 5);
        }
        check(rc4_crypt(key, 16, large_plain, large_cipher, large_length, 0) == RC4_OK,
              "large one-shot encryption");
        check(rc4_init(&ctx, key, 16) == RC4_OK, "large chunked init");
        offset = 0;
        while (offset < large_length) {
            size_t chunk = 777;
            if (chunk > large_length - offset) {
                chunk = large_length - offset;
            }
            if (rc4_process(&ctx, large_plain + offset, large_chunked + offset, chunk) != RC4_OK) {
                check(0, "large chunk failed");
                break;
            }
            offset += chunk;
        }
        rc4_wipe(&ctx);
        check(memcmp(large_cipher, large_chunked, large_length) == 0,
              "large chunked equals one-shot");
        check(rc4_crypt(key, 16, large_cipher, large_restored, large_length, 0) == RC4_OK,
              "large decrypt");
        check(memcmp(large_plain, large_restored, large_length) == 0,
              "large round trip");
        free(large_plain);
        free(large_cipher);
        free(large_chunked);
        free(large_restored);
    }
}

static void test_discard_roundtrip(void)
{
    const uint8_t key[] = {1, 2, 3};
    uint8_t plain[] = "discarded stream";
    uint8_t cipher[sizeof plain];
    uint8_t restored[sizeof plain];

    check(rc4_crypt(key, sizeof(key), plain, cipher, sizeof(plain), 100) == RC4_OK,
          "encrypt with discard");
    check(rc4_crypt(key, sizeof(key), cipher, restored, sizeof(cipher), 100) == RC4_OK,
          "decrypt with discard");
    check(memcmp(plain, restored, sizeof(plain)) == 0, "same discard restores data");
}

int main(void)
{
    test_classic_vectors();
    test_rfc6229_keystreams();
    test_streaming_matches_keystream();
    test_roundtrip();
    test_in_place_and_chunking();
    test_zero_length_and_errors();
    test_discard_equivalence();
    test_wipe();
    test_key_lengths_and_large_stream();
    test_discard_roundtrip();

    printf("RC4 tests: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
