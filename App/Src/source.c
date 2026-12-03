#include "source.h"


void source_init(source_t* source) {
    source->gain = 1.f;
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        source->buf[i] = 0.f;
    }
}

void raw_source_init(raw_stereo_source_t* raw_source, format_t format, source_t* left_source, source_t* right_source) {
    raw_source->raw_format = format;
    raw_source->left_source = left_source;
    raw_source->right_source = right_source;
    raw_source->ready = 0;
}

void raw_source_set(raw_stereo_source_t* raw_source, int32_t* raw_buf) {
    raw_source->raw_buf = raw_buf;
    raw_source->ready = 1;
}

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

void raw_source_process(raw_stereo_source_t* raw_source) {
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        raw_source->left_source->buf[i] = raw_source->left_source->gain * raw_to_float(raw_source->raw_buf[i*2], raw_source->raw_format);
        raw_source->right_source->buf[i] = raw_source->right_source->gain * raw_to_float(raw_source->raw_buf[i*2+1], raw_source->raw_format);
    }
    raw_source->ready = 0;
}
