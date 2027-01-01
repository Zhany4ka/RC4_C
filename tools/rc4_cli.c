/* Small command-line front end for the educational RC4 library. */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rc4.h"

#define RC4_TOOL_VERSION "0.1.0"
#define IO_CHUNK_SIZE 4096u

static void print_usage(FILE *stream)
{
    fprintf(stream,
            "rc4-tool %s - educational RC4 command-line utility\n"
            "\n"
            "WARNING: RC4 is cryptographically broken. Never use this tool to\n"
            "protect real data. It exists for study, test vectors and experiments.\n"
            "\n"
            "Usage:\n"
            "  rc4-tool --key-hex HEX [input option] [options]\n"
            "\n"
            "Key (exactly one):\n"
            "  --key-hex HEX       Key bytes as an even-length hexadecimal string\n"
            "  --key-text TEXT     Key bytes as UTF-8/ASCII text\n"
            "  --key-file PATH     Key bytes read from a file in binary mode\n"
            "\n"
            "Input (at most one; default: read raw bytes from stdin):\n"
            "  --input-hex HEX     Input bytes as hexadecimal\n"
            "  --input-text TEXT   Input bytes as UTF-8/ASCII text\n"
            "  --input-file PATH   Read raw bytes from a file\n"
            "\n"
            "Options:\n"
            "  --drop N            Discard N keystream bytes before processing\n"
            "  --output-raw        Write raw bytes to stdout instead of hex\n"
            "  --upper             Print hex digits in upper case\n"
            "  --output-file PATH  Write raw bytes to a file\n"
            "  --self-test         Run the built-in known-answer test\n"
            "  --version           Print the tool version\n"
            "  -h, --help          Show this help\n"
            "\n"
            "Encryption and decryption are the same XOR operation.\n",
            RC4_TOOL_VERSION);
}

static int hex_digit(char character)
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

/* Returns 0 on success, -1 for invalid hex, -2 for allocation failure. */
static int parse_hex(const char *text, uint8_t **output, size_t *output_length)
{
    size_t length = strlen(text);
    size_t index;
    uint8_t *bytes;

    if (length % 2 != 0) {
        return -1;
    }
    *output_length = length / 2;
    bytes = (uint8_t *)malloc(*output_length > 0 ? *output_length : 1);
    if (bytes == NULL) {
        return -2;
    }
    for (index = 0; index < *output_length; index++) {
        int high = hex_digit(text[index * 2]);
        int low = hex_digit(text[index * 2 + 1]);
        if (high < 0 || low < 0) {
            free(bytes);
            return -1;
        }
        bytes[index] = (uint8_t)((high << 4) | low);
    }
    *output = bytes;
    return 0;
}

static void print_hex(const uint8_t *bytes, size_t length, FILE *stream, int uppercase)
{
    static const char lower_digits[] = "0123456789abcdef";
    static const char upper_digits[] = "0123456789ABCDEF";
    const char *digits = uppercase ? upper_digits : lower_digits;
    size_t index;

    for (index = 0; index < length; index++) {
        fputc(digits[bytes[index] >> 4], stream);
        fputc(digits[bytes[index] & 0x0f], stream);
    }
    fputc('\n', stream);
}

static int run_self_test(void)
{
    static const uint8_t key[] = "Key";
    static const uint8_t input[] = "Plaintext";
    static const uint8_t expected[] = {
        0xbb, 0xf3, 0x16, 0xe8, 0xd9, 0x40, 0xaf, 0x0a, 0xd3
    };
    static const uint8_t drop_key[] = {1, 2, 3, 4, 5};
    static const uint8_t expected_drop[] = {
        0x69, 0x82, 0x94, 0x4f, 0x18, 0xfc, 0x82, 0xd5,
        0x89, 0xc4, 0x03, 0xa4, 0x7a, 0x0d, 0x09, 0x19
    };
    uint8_t output[sizeof(input) - 1];
    uint8_t zeros[sizeof(expected_drop)] = {0};
    uint8_t dropped[sizeof(expected_drop)];

    if (rc4_crypt(key, sizeof(key) - 1, input, output, sizeof(output), 0) != RC4_OK) {
        return 1;
    }
    if (memcmp(output, expected, sizeof(expected)) != 0) {
        return 1;
    }
    if (rc4_crypt(drop_key, sizeof(drop_key), zeros, dropped, sizeof(dropped), 16) != RC4_OK) {
        return 1;
    }
    if (memcmp(dropped, expected_drop, sizeof(expected_drop)) != 0) {
        return 1;
    }
    printf("self-test: OK (2 vectors: Key/Plaintext and RFC 6229 drop=16)\n");
    return 0;
}

static int read_all(FILE *stream, uint8_t **output, size_t *output_length)
{
    size_t capacity = IO_CHUNK_SIZE;
    size_t length = 0;
    uint8_t *buffer = (uint8_t *)malloc(capacity);

    if (buffer == NULL) {
        return -1;
    }
    for (;;) {
        size_t read;
        if (length == capacity) {
            size_t new_capacity = capacity * 2;
            uint8_t *grown = (uint8_t *)realloc(buffer, new_capacity);
            if (grown == NULL || new_capacity < capacity) {
                free(buffer);
                return -1;
            }
            buffer = grown;
            capacity = new_capacity;
        }
        read = fread(buffer + length, 1, capacity - length, stream);
        length += read;
        if (read == 0) {
            if (ferror(stream)) {
                free(buffer);
                return -1;
            }
            break;
        }
    }
    *output = buffer;
    *output_length = length;
    return 0;
}

/* Returns 1 when matched, 0 when not an option value, -1 when value is missing. */
static int option_value(const char *argument, const char *name, int argc,
                        char **argv, int *index, const char **value)
{
    size_t name_length = strlen(name);

    if (strcmp(argument, name) == 0) {
        if (*index + 1 >= argc) {
            return -1;
        }
        *value = argv[++(*index)];
        return 1;
    }
    if (strncmp(argument, name, name_length) == 0 &&
        argument[name_length] == '=') {
        *value = argument + name_length + 1;
        return 1;
    }
    return 0;
}

static int report_missing(const char *argument)
{
    fprintf(stderr, "Missing value for %s\n", argument);
    return 2;
}

int main(int argc, char **argv)
{
    const char *key_hex = NULL;
    const char *key_text = NULL;
    const char *key_file = NULL;
    const char *input_hex = NULL;
    const char *input_text = NULL;
    const char *input_file = NULL;
    const char *output_file = NULL;
    const char *drop_text = NULL;
    int output_raw = 0;
    int uppercase = 0;
    int index;
    int status = 1;
    uint8_t *key = NULL;
    uint8_t *input = NULL;
    uint8_t *output = NULL;
    size_t key_length = 0;
    size_t input_length = 0;
    size_t drop = 0;

    for (index = 1; index < argc; index++) {
        const char *argument = argv[index];
        const char *value = NULL;
        int matched;

        if (strcmp(argument, "--help") == 0 || strcmp(argument, "-h") == 0) {
            print_usage(stdout);
            return 0;
        }
        if (strcmp(argument, "--version") == 0) {
            printf("rc4-tool %s\n", RC4_TOOL_VERSION);
            return 0;
        }
        if (strcmp(argument, "--self-test") == 0) {
            if (run_self_test() != 0) {
                fprintf(stderr, "self-test failed\n");
                return 1;
            }
            return 0;
        }
        if (strcmp(argument, "--output-raw") == 0) {
            output_raw = 1;
            continue;
        }
        if (strcmp(argument, "--upper") == 0) {
            uppercase = 1;
            continue;
        }

        matched = option_value(argument, "--key-hex", argc, argv, &index, &value);
        if (matched < 0) {
            return report_missing(argument);
        }
        if (matched > 0) {
            if (key_hex != NULL) {
                fprintf(stderr, "Key options may be specified only once.\n");
                return 2;
            }
            key_hex = value;
            continue;
        }
        matched = option_value(argument, "--key-text", argc, argv, &index, &value);
        if (matched < 0) {
            return report_missing(argument);
        }
        if (matched > 0) {
            if (key_text != NULL) {
                fprintf(stderr, "Key options may be specified only once.\n");
                return 2;
            }
            key_text = value;
            continue;
        }
        matched = option_value(argument, "--key-file", argc, argv, &index, &value);
        if (matched < 0) {
            return report_missing(argument);
        }
        if (matched > 0) {
            if (key_file != NULL) {
                fprintf(stderr, "Key options may be specified only once.\n");
                return 2;
            }
            key_file = value;
            continue;
        }

        matched = option_value(argument, "--input-hex", argc, argv, &index, &value);
        if (matched < 0) {
            return report_missing(argument);
        }
        if (matched > 0) {
            if (input_hex != NULL) {
                fprintf(stderr, "Input options may be specified only once.\n");
                return 2;
            }
            input_hex = value;
            continue;
        }
        matched = option_value(argument, "--input-text", argc, argv, &index, &value);
        if (matched < 0) {
            return report_missing(argument);
        }
        if (matched > 0) {
            if (input_text != NULL) {
                fprintf(stderr, "Input options may be specified only once.\n");
                return 2;
            }
            input_text = value;
            continue;
        }
        matched = option_value(argument, "--input-file", argc, argv, &index, &value);
        if (matched < 0) {
            return report_missing(argument);
        }
        if (matched > 0) {
            if (input_file != NULL) {
                fprintf(stderr, "Input options may be specified only once.\n");
                return 2;
            }
            input_file = value;
            continue;
        }

        matched = option_value(argument, "--drop", argc, argv, &index, &value);
        if (matched < 0) {
            return report_missing(argument);
        }
        if (matched > 0) {
            if (drop_text != NULL) {
                fprintf(stderr, "--drop may be specified only once.\n");
                return 2;
            }
            drop_text = value;
            continue;
        }
        matched = option_value(argument, "--output-file", argc, argv, &index, &value);
        if (matched < 0) {
            return report_missing(argument);
        }
        if (matched > 0) {
            if (output_file != NULL) {
                fprintf(stderr, "--output-file may be specified only once.\n");
                return 2;
            }
            output_file = value;
            continue;
        }

        fprintf(stderr, "Unknown option: %s\n", argument);
        fprintf(stderr, "Try --help for usage.\n");
        return 2;
    }

    if ((key_hex != NULL) + (key_text != NULL) + (key_file != NULL) != 1) {
        fprintf(stderr, "Specify exactly one key option: --key-hex, --key-text or --key-file.\n");
        return 2;
    }
    if ((input_hex != NULL) + (input_text != NULL) + (input_file != NULL) > 1) {
        fprintf(stderr, "Specify at most one input source.\n");
        return 2;
    }

    if (key_hex != NULL) {
        int parsed = parse_hex(key_hex, &key, &key_length);
        if (parsed == -1) {
            fprintf(stderr, "Invalid key hex: expected an even number of hexadecimal digits.\n");
            return 2;
        }
        if (parsed == -2) {
            fprintf(stderr, "Out of memory while reading the key.\n");
            return 1;
        }
    } else if (key_text != NULL) {
        key_length = strlen(key_text);
        key = (uint8_t *)malloc(key_length > 0 ? key_length : 1);
        if (key == NULL) {
            fprintf(stderr, "Out of memory while reading the key.\n");
            return 1;
        }
        memcpy(key, key_text, key_length);
    } else {
        FILE *stream = fopen(key_file, "rb");
        if (stream == NULL) {
            fprintf(stderr, "Could not open key file: %s\n", key_file);
            return 1;
        }
        if (read_all(stream, &key, &key_length) != 0) {
            fprintf(stderr, "Could not read key file: %s\n", key_file);
            fclose(stream);
            return 1;
        }
        fclose(stream);
    }

    if (drop_text != NULL) {
        char *end = NULL;
        unsigned long long value;
        const char *digit;
        int numeric = drop_text[0] != '\0';

        for (digit = drop_text; numeric && *digit != '\0'; digit++) {
            if (*digit < '0' || *digit > '9') {
                numeric = 0;
            }
        }
        errno = 0;
        value = strtoull(drop_text, &end, 10);
        if (!numeric || end == NULL || *end != '\0' ||
            errno == ERANGE || value > (unsigned long long)SIZE_MAX) {
            fprintf(stderr, "Invalid --drop value: expected a non-negative integer.\n");
            free(key);
            return 2;
        }
        drop = (size_t)value;
    }

    if (input_hex != NULL) {
        int parsed = parse_hex(input_hex, &input, &input_length);
        if (parsed == -1) {
            fprintf(stderr, "Invalid input hex: expected an even number of hexadecimal digits.\n");
            free(key);
            return 2;
        }
        if (parsed == -2) {
            fprintf(stderr, "Out of memory while reading the input.\n");
            free(key);
            return 1;
        }
    } else if (input_text != NULL) {
        input_length = strlen(input_text);
        input = (uint8_t *)malloc(input_length > 0 ? input_length : 1);
        if (input == NULL) {
            fprintf(stderr, "Out of memory while reading the input.\n");
            free(key);
            return 1;
        }
        memcpy(input, input_text, input_length);
    } else if (input_file != NULL) {
        FILE *stream = fopen(input_file, "rb");
        if (stream == NULL) {
            fprintf(stderr, "Could not open input file: %s\n", input_file);
            free(key);
            return 1;
        }
        if (read_all(stream, &input, &input_length) != 0) {
            fprintf(stderr, "Could not read input file: %s\n", input_file);
            fclose(stream);
            free(key);
            return 1;
        }
        fclose(stream);
    } else {
        if (read_all(stdin, &input, &input_length) != 0) {
            fprintf(stderr, "Could not read input from stdin.\n");
            free(key);
            return 1;
        }
    }

    output = (uint8_t *)malloc(input_length > 0 ? input_length : 1);
    if (output == NULL) {
        fprintf(stderr, "Out of memory while preparing output.\n");
        goto cleanup;
    }
    if (rc4_crypt(key, key_length, input, output, input_length, drop) != RC4_OK) {
        fprintf(stderr, "RC4 failed: check the key length (1-%u bytes).\n",
                RC4_KEY_LENGTH_MAX);
        goto cleanup;
    }

    if (output_file != NULL) {
        FILE *stream = fopen(output_file, "wb");
        if (stream == NULL) {
            fprintf(stderr, "Could not open output file: %s\n", output_file);
            goto cleanup;
        }
        if (input_length > 0 && fwrite(output, 1, input_length, stream) != input_length) {
            fprintf(stderr, "Could not write output file: %s\n", output_file);
            fclose(stream);
            goto cleanup;
        }
        if (fclose(stream) != 0) {
            fprintf(stderr, "Could not close output file: %s\n", output_file);
            goto cleanup;
        }
    } else if (output_raw) {
        if (input_length > 0 && fwrite(output, 1, input_length, stdout) != input_length) {
            fprintf(stderr, "Could not write output to stdout.\n");
            goto cleanup;
        }
    } else {
        print_hex(output, input_length, stdout, uppercase);
    }
    status = 0;

cleanup:
    free(output);
    free(input);
    free(key);
    return status;
}
