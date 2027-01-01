# C API reference

Include `rc4.h` and compile `src/rc4.c` with your program:

```sh
cc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude app.c src/rc4.c -o app
```

The API is C17 and uses only `<stddef.h>` and `<stdint.h>`.

## Types

```c
typedef struct {
    uint8_t s[256];
    uint8_t i;
    uint8_t j;
} rc4_ctx;
```

One context represents one stream. Treat the fields as read-only unless you
are implementing the cipher itself.

## Constants

| Name | Value | Meaning |
| --- | ---: | --- |
| `RC4_KEY_LENGTH_MAX` | `256` | Largest accepted key length in bytes |
| `RC4_OK` | `0` | Success |
| `RC4_ERR_ARG` | `-1` | Invalid pointer argument |
| `RC4_ERR_KEY` | `-2` | NULL, empty or too-long key |

## Functions

### `int rc4_init(rc4_ctx *ctx, const uint8_t *key, size_t key_length)`

Runs the KSA and resets `i`/`j`. Returns `RC4_ERR_ARG` for a NULL `ctx`,
`RC4_ERR_KEY` for a NULL/empty key or a key longer than 256 bytes, otherwise
`RC4_OK`. The previous contents of `ctx` are overwritten.

### `int rc4_discard(rc4_ctx *ctx, size_t bytes)`

Advances the keystream by `bytes` PRGA steps. `bytes == 0` is a no-op.
Returns `RC4_ERR_ARG` for a NULL context. Discarding a large number of bytes
takes time proportional to that number; it cannot be done in O(1) because the
state evolves with each step.

### `int rc4_process(rc4_ctx *ctx, const uint8_t *input, uint8_t *output, size_t length)`

XORs `length` bytes of `input` with the keystream into `output`. `input` and
`output` may point to the same buffer. When `length == 0`, both pointers may be
NULL. Returns `RC4_ERR_ARG` for a NULL context or for a NULL input/output with
non-zero length.

### `int rc4_crypt(const uint8_t *key, size_t key_length, const uint8_t *input, uint8_t *output, size_t length, size_t discard)`

One-shot wrapper: initialise, optionally discard `discard` bytes, process the
buffer and wipe the temporary context. Returns the first error from
`rc4_init`/`rc4_process`, otherwise `RC4_OK`. `input` and `output` follow the
same rules as `rc4_process`.

### `void rc4_wipe(rc4_ctx *ctx)`

Overwrites the whole context with zeros through a `volatile` pointer so the
compiler is unlikely to optimise the store away. NULL is accepted as a no-op.

## Threading and lifetime

- Use one `rc4_ctx` per stream; do not share a context between threads without
  external locking.
- Call `rc4_wipe()` after use if the key material or keystream position is
  sensitive in your threat model (though for a broken historical cipher this
  is mostly hygiene).
- A context is not portable across implementations: the permutation layout is
  an implementation detail, not a serialisation format.

## Example

```c
#include <string.h>
#include "rc4.h"

int main(void) {
    const uint8_t key[] = "Key";
    const uint8_t plaintext[] = "Plaintext";
    uint8_t ciphertext[sizeof(plaintext) - 1];
    uint8_t restored[sizeof(plaintext) - 1];

    if (rc4_crypt(key, sizeof(key) - 1, plaintext, ciphertext,
                  sizeof(ciphertext), 0) != RC4_OK) {
        return 1;
    }
    /* ciphertext is bbf316e8d940af0ad3 */

    if (rc4_crypt(key, sizeof(key) - 1, ciphertext, restored,
                  sizeof(restored), 0) != RC4_OK) {
        return 1;
    }
    return memcmp(plaintext, restored, sizeof(restored)) == 0 ? 0 : 1;
}
```

See [ALGORITHM.md](ALGORITHM.md) for the algorithm and
[TEST_VECTORS.md](TEST_VECTORS.md) for known answers used by the tests.
