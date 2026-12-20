#pragma once

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define BLOCK_SIZE 16
#define STEREO_BLOCK_SIZE (BLOCK_SIZE * 2)
#define STEREO_BUFFER_SIZE (STEREO_BLOCK_SIZE * 2)
#define SR_F 48000.0f
#define SR_I 48000
#define PI 3.14159265f
#define PHI 1.61803399f
#define C_AIR 343.f
#define HALF_SQRT_TWO 0.707106781f
#define EXP_R_F 100.0f
#define EXP_R_I 100
// measured end-to-end latency
// 1.181 ms @ 16 hw ~0.514 ms
// 1.849 ms @ 32 hw ~0.516 ms
// 3.182 ms @ 64 hw ~0.515 ms
// latency = blocksize * 2 / sr + 0.515

#define TRUE 1u
#define FALSE 0u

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
