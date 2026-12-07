#pragma once

#include "fx.h"
#include "stm32h7xx_hal.h"
#include "stm32h7xx_hal_i2s.h"
#include "stm32h7xx_hal_pcd.h"

#include "pipeline_defs.h"
#include "sink.h"
#include "source.h"
#include "delay.h"

#define STARTUP_RAMP_MS 100U
#define STARTUP_RAMP_SAMPLES ((uint32_t)(SR_F * STARTUP_RAMP_MS / 1000.0f))

#define FX_MAX_COUNT 8

typedef struct {
    source_t lineinleft, lineinright;
    sink_t lineoutleft, lineoutright, hpoutleft, hpoutright;

    raw_stereo_source_t linein;
    raw_stereo_sink_t lineout;
    raw_stereo_sink_t hpout;

    fx_t fxs[FX_MAX_COUNT];
    uint32_t fx_count;
    float fx_buf_a[BLOCK_SIZE];
    float fx_buf_b[BLOCK_SIZE];

    delay_arena_t *delay_arena;

} pipeline_t;

void pipeline_init(pipeline_t*, format_t linein_fmt, format_t lineout_fmt, format_t hpout_fmt);
void pipeline_process(pipeline_t*);