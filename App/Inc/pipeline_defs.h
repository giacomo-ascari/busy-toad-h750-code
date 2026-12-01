#pragma once

#include <stdint.h>

#define PIPELINE_BLOCK_SIZE 64
#define PIPELINE_BUFFER_SIZE PIPELINE_BLOCK_SIZE*2
#define PIPELINE_SR_F 48950.0f
#define PIPELINE_SR_I 48950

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
