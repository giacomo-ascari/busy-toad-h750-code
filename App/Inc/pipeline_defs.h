#pragma once

#include <stdint.h>

#define PIPELINE_BLOCK_SIZE 64
#define PIPELINE_BUFFER_SIZE PIPELINE_BLOCK_SIZE*2
#define PIPELINE_SR_F 48950.0f
#define PIPELINE_SR_I 48950
// PIPELINE_BLOCK_SIZE counts raw interleaved L/R elements per DMA half-buffer;
// per-channel float buffers hold half that many samples.
#define PIPELINE_CHANNEL_BLOCK_SIZE (PIPELINE_BLOCK_SIZE / 2)

#define FLOAT_TO_INT16 (32768.0f)
#define INT16_TO_FLOAT (1.0f / 32768.0f)

#define FLOAT_TO_INT24 (8388608.0f)
#define INT24_TO_FLOAT (1.0f / 8388608.0f)

#define FLOAT_TO_INT32 (2147483648.0f)
#define INT32_TO_FLOAT (1.0f / 2147483648.0f)

typedef enum {
    INT24,
    INT32
} format_t;

// Codec I2S words are 24-bit two's complement right-aligned in a 32-bit slot;
// the top 8 bits come back as 0 from RX, not sign-extended, so that must be done in software.
static inline float raw_to_float(int32_t raw, format_t format) {
    if (format == INT24) {
        uint32_t u = (uint32_t)raw & 0x00FFFFFFu;
        if (u & 0x00800000u) {
            u |= 0xFF000000u;
        }
        return (float)(int32_t)u * INT24_TO_FLOAT;
    }
    return (float)raw * INT32_TO_FLOAT;
}

static inline int32_t float_to_raw(float sample, format_t format) {
    if (sample > 1.0f) {
        sample = 1.0f;
    } else if (sample < -1.0f) {
        sample = -1.0f;
    }
    return (int32_t)(sample * ((format == INT24) ? FLOAT_TO_INT24 : FLOAT_TO_INT32));
}
