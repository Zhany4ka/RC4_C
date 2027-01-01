/*
 * RC4 stream cipher for historical study.
 *
 * RC4 is cryptographically broken and must not be used to protect data.
 * See README.md and SECURITY.md. This API exists to demonstrate the
 * algorithm, test known vectors and experiment with its biases.
 */
#ifndef RC4_H
#define RC4_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RC4_KEY_LENGTH_MAX 256u
#define RC4_OK 0
#define RC4_ERR_ARG (-1)
#define RC4_ERR_KEY (-2)

/* Cipher state: the 256-byte permutation and the two indices. */
typedef struct {
    uint8_t s[256];
    uint8_t i;
    uint8_t j;
} rc4_ctx;

/*
 * Initialise the key-scheduling phase. key_length must be between 1 and
 * RC4_KEY_LENGTH_MAX. Returns RC4_OK or an error code.
 */
int rc4_init(rc4_ctx *ctx, const uint8_t *key, size_t key_length);

/*
 * Advance the keystream by `bytes` positions without producing output.
 * This is the classic "drop" used to study initial-keystream biases.
 */
int rc4_discard(rc4_ctx *ctx, size_t bytes);

/*
 * XOR `length` bytes of input with the keystream into output.
 * input and output may be the same buffer. A NULL input/output is accepted
 * only when length is zero.
 */
int rc4_process(rc4_ctx *ctx, const uint8_t *input, uint8_t *output, size_t length);

/*
 * Convenience wrapper: initialise, drop `discard` bytes, process `length`
 * bytes, then wipe the context. Returns RC4_OK or an error code.
 */
int rc4_crypt(const uint8_t *key, size_t key_length,
              const uint8_t *input, uint8_t *output, size_t length,
              size_t discard);

/* Reset the context to all zeros in a way the compiler should not elide. */
void rc4_wipe(rc4_ctx *ctx);

#ifdef __cplusplus
}
#endif

#endif /* RC4_H */
