/* Example: encrypt and decrypt a message with the one-shot API. */
#include <stdio.h>
#include <string.h>

#include "rc4.h"

static void print_hex(const uint8_t *bytes, size_t length)
{
    size_t index;

    for (index = 0; index < length; index++) {
        printf("%02x", bytes[index]);
    }
}

int main(int argc, char **argv)
{
    static const uint8_t key[] = "example key";
    const char *message = argc > 1 ? argv[1] : "round trip example";
    unsigned char plaintext[4096];
    unsigned char ciphertext[4096];
    unsigned char decrypted[4096];
    size_t length = strlen(message);

    if (length == 0 || length > sizeof(plaintext)) {
        fprintf(stderr, "Message must be between 1 and %zu bytes.\n", sizeof(plaintext));
        return 2;
    }
    memcpy(plaintext, message, length);

    if (rc4_crypt(key, sizeof(key) - 1, plaintext, ciphertext, length, 0) != RC4_OK) {
        fprintf(stderr, "Encryption failed.\n");
        return 1;
    }
    printf("ciphertext: ");
    print_hex(ciphertext, length);
    printf("\n");

    if (rc4_crypt(key, sizeof(key) - 1, ciphertext, decrypted, length, 0) != RC4_OK) {
        fprintf(stderr, "Decryption failed.\n");
        return 1;
    }
    if (memcmp(plaintext, decrypted, length) != 0) {
        fprintf(stderr, "Round trip mismatch.\n");
        return 1;
    }
    printf("round trip OK: %s\n", message);
    return 0;
}
