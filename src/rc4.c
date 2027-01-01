#include "rc4.h"

static void swap_bytes(uint8_t *a, uint8_t *b)
{
    uint8_t temporary = *a;
    *a = *b;
    *b = temporary;
}

int rc4_init(rc4_ctx *ctx, const uint8_t *key, size_t key_length)
{
    size_t index;
    uint8_t j = 0;

    if (ctx == NULL) {
        return RC4_ERR_ARG;
    }
    if (key == NULL || key_length == 0 || key_length > RC4_KEY_LENGTH_MAX) {
        return RC4_ERR_KEY;
    }

    for (index = 0; index < 256; index++) {
        ctx->s[index] = (uint8_t)index;
    }
    for (index = 0; index < 256; index++) {
        j = (uint8_t)(j + ctx->s[index] + key[index % key_length]);
        swap_bytes(&ctx->s[index], &ctx->s[j]);
    }
    ctx->i = 0;
    ctx->j = 0;
    return RC4_OK;
}

int rc4_discard(rc4_ctx *ctx, size_t bytes)
{
    size_t index;

    if (ctx == NULL) {
        return RC4_ERR_ARG;
    }
    for (index = 0; index < bytes; index++) {
        ctx->i = (uint8_t)(ctx->i + 1);
        ctx->j = (uint8_t)(ctx->j + ctx->s[ctx->i]);
        swap_bytes(&ctx->s[ctx->i], &ctx->s[ctx->j]);
    }
    return RC4_OK;
}

int rc4_process(rc4_ctx *ctx, const uint8_t *input, uint8_t *output, size_t length)
{
    size_t index;

    if (ctx == NULL) {
        return RC4_ERR_ARG;
    }
    if (length > 0 && (input == NULL || output == NULL)) {
        return RC4_ERR_ARG;
    }

    for (index = 0; index < length; index++) {
        uint8_t key_stream_byte;
        ctx->i = (uint8_t)(ctx->i + 1);
        ctx->j = (uint8_t)(ctx->j + ctx->s[ctx->i]);
        swap_bytes(&ctx->s[ctx->i], &ctx->s[ctx->j]);
        key_stream_byte = ctx->s[(uint8_t)(ctx->s[ctx->i] + ctx->s[ctx->j])];
        output[index] = (uint8_t)(input[index] ^ key_stream_byte);
    }
    return RC4_OK;
}

int rc4_crypt(const uint8_t *key, size_t key_length,
              const uint8_t *input, uint8_t *output, size_t length,
              size_t discard)
{
    rc4_ctx ctx;
    int status;

    status = rc4_init(&ctx, key, key_length);
    if (status != RC4_OK) {
        return status;
    }
    if (discard > 0) {
        status = rc4_discard(&ctx, discard);
    }
    if (status == RC4_OK) {
        status = rc4_process(&ctx, input, output, length);
    }
    rc4_wipe(&ctx);
    return status;
}

void rc4_wipe(rc4_ctx *ctx)
{
    size_t index;
    volatile uint8_t *bytes;

    if (ctx == NULL) {
        return;
    }
    bytes = (volatile uint8_t *)ctx;
    for (index = 0; index < sizeof(*ctx); index++) {
        bytes[index] = 0;
    }
}
