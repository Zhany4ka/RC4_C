# Migration from the original demo

The original repository had two file-local functions in `Main.c`:

```c
void rc4(unsigned char *plaintext, unsigned char *ciphertext,
         int length, unsigned char *key, int keylength);
void rc4_decrypt(unsigned char *ciphertext, unsigned char *plaintext,
                 int length, unsigned char *key, int keylength);
```

They were replaced by the documented library API in `include/rc4.h`. The
cipher output is identical.

## Old code

```c
#include <string.h>

/* declared in the old Main.c */
void rc4(unsigned char *plaintext, unsigned char *ciphertext,
         int length, unsigned char *key, int keylength);

unsigned char message[] = "Hello";
unsigned char ciphertext[5];
unsigned char key[] = "Key";
rc4(message, ciphertext, 5, key, 3);
```

## New code

```c
#include <stdint.h>
#include "rc4.h"

uint8_t message[] = "Hello";
uint8_t ciphertext[5];
static const uint8_t key[] = "Key";

int status = rc4_crypt(key, sizeof(key) - 1, message, ciphertext, 5, 0);
if (status != RC4_OK) {
    /* handle RC4_ERR_KEY / RC4_ERR_ARG */
}
```

Compile with `src/rc4.c`:

```sh
cc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude app.c src/rc4.c -o app
```

## Notes

- `length` and `keylength` are `size_t`; keys are limited to 1–256 bytes and
  empty/oversized keys return `RC4_ERR_KEY`.
- `rc4_crypt()` accepts `input == output` for in-place processing.
- The old functions did not validate arguments; the new API returns negative
  error codes and leaves output untouched on validation failures.
- The old demo's behaviour and output were preserved in `Main.c`, including the
  sample ciphertext `BFF71EF2975DB952C6393A4406DF2CE1682538063F7208ED1BE570C2`.
- For streaming, use `rc4_init`, `rc4_process`, `rc4_discard` and `rc4_wipe`
  from [API.md](API.md).
