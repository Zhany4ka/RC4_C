#include <stdio.h>
#include <string.h>

#include "rc4.h"

int main(void)
{
    static const char message[] = "This is a plaintext message.";
    static const uint8_t key[] = "Key";
    unsigned char ciphertext[sizeof(message) - 1];
    unsigned char decryptedtext[sizeof(message)];
    size_t length = strlen(message);

    if (rc4_crypt(key, sizeof(key) - 1, (const uint8_t *)message,
                  ciphertext, length, 0) != RC4_OK) {
        fputs("Could not encrypt the demo message.\n", stderr);
        return 1;
    }

    printf("Plaintext: %s\n", message);
    printf("Ciphertext: ");
    for (size_t index = 0; index < length; index++) {
        printf("%02X", ciphertext[index]);
    }
    printf("\n");

    if (rc4_crypt(key, sizeof(key) - 1, ciphertext,
                  decryptedtext, length, 0) != RC4_OK) {
        fputs("Could not decrypt the demo message.\n", stderr);
        return 1;
    }
    decryptedtext[length] = 0;
    printf("Decryptedtext: %s\n", decryptedtext);

    return 0;
}
