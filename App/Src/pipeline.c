#include "pipeline.h"
#include "delay.h"
#include "fx.h"
#include "pipeline_defs.h"
#include "fader.h"

#include <stdint.h>
#include <string.h>
#include <math.h>

__attribute__((section(".sram"))) delay_arena_t delay_arena;

void pipeline_init(pipeline_t* pipeline, format_t linein_fmt, format_t lineout_fmt, format_t hpout_fmt) {

    pipeline->delay_arena = &delay_arena;
    delay_arena_init(pipeline->delay_arena);

    source_init(&pipeline->lineinleft);
    source_init(&pipeline->lineinright);
    raw_source_init(&pipeline->linein, linein_fmt, &pipeline->lineinleft, &pipeline->lineinright);

    sink_init(&pipeline->lineoutleft);
    sink_init(&pipeline->lineoutright);
    raw_sink_init(&pipeline->lineout, lineout_fmt, &pipeline->lineoutleft, &pipeline->lineoutright);

    sink_init(&pipeline->hpoutleft);
    sink_init(&pipeline->hpoutright);
    raw_sink_init(&pipeline->hpout, hpout_fmt, &pipeline->hpoutleft, &pipeline->hpoutright);

    memset(pipeline->zeroes, 0, sizeof(pipeline->zeroes));

    fader_init(&pipeline->fader, 0.010f);
    pipeline_start_async(pipeline);

    /* FX for testing purposes */

    fx_init(&pipeline->fxs[0], FX_GAIN, pipeline->delay_arena);

    fx_init(&pipeline->fxs[1], FX_LOWPASS, pipeline->delay_arena);

    fx_init(&pipeline->fxs[2], FX_MKREVERB, pipeline->delay_arena);
}

// #define PASSTHROUGH
// #define TESTSINE

void pipeline_process(pipeline_t* pipeline) {

    if (!pipeline->linein.ready) return; // driver

    raw_source_process(&pipeline->linein);

    #ifdef PASSTHROUGH
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        pipeline->lineoutleft.buf[i] = pipeline->lineinleft.buf[i];
        pipeline->lineoutright.buf[i] = pipeline->lineinright.buf[i];
        pipeline->hpoutleft.buf[i] = pipeline->lineinleft.buf[i];
        pipeline->hpoutright.buf[i] = pipeline->lineinright.buf[i];
    }
    #endif

    #ifdef TESTSINE
    static uint32_t testSample = 0;
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        float s = 0.5f * sinf(2.f * PI * 440.f * (float)testSample / SR_F);
        pipeline->lineinleft.buf[i] = s;
        pipeline->lineinright.buf[i] = s;
        testSample++;
    }
    testSample %= SR_I;
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        pipeline->lineoutleft.buf[i] = pipeline->lineinleft.buf[i];
        pipeline->lineoutright.buf[i] = pipeline->lineinright.buf[i];
        pipeline->hpoutleft.buf[i] = pipeline->lineinleft.buf[i];
        pipeline->hpoutright.buf[i] = pipeline->lineinright.buf[i];
    }
    #endif

    #ifndef PASSTHROUGH
    #ifndef TESTSINE

    if (pipeline->state != PIP_STOPPED) {

        float *buf_in = pipeline->lineinleft.buf;
        float *buf_out = pipeline->fx_buf_b;

        for (uint32_t i = 0; i < FX_SIZE; i++) {

            if (i == FX_SIZE-1) {
                buf_out = pipeline->lineoutleft.buf;
            }

            fx_process(&pipeline->fxs[i], buf_in, NULL, NULL, NULL, buf_out, NULL, NULL, NULL);

            if (i % 2) {
                buf_in = pipeline->fx_buf_a;
                buf_out = pipeline->fx_buf_b;
            } else {
                buf_in = pipeline->fx_buf_b;
                buf_out = pipeline->fx_buf_a;
            }
        }

        if (!fader_done(&pipeline->fader)) {
            for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
                float gain = fader_step(&pipeline->fader);
                pipeline->lineoutleft.buf[i] *= gain;
                pipeline->lineoutright.buf[i] *= gain;
                pipeline->hpoutleft.buf[i] *= gain;
                pipeline->hpoutright.buf[i] *= gain;
            }
        } else {
            if (pipeline->state == PIP_STARTING) {
                pipeline->state = PIP_STARTED;
            } else if (pipeline->state == PIP_STOPPING) {
                pipeline->state = PIP_STOPPED;
            }
        }

    } else {

        // To replace by setting the sinks into a mute mode that skips deinterleaving
        // and format conversion.
        memcpy(pipeline->lineoutleft.buf, pipeline->zeroes, sizeof(float) * BLOCK_SIZE);
        memcpy(pipeline->lineoutright.buf, pipeline->zeroes, sizeof(float) * BLOCK_SIZE);
        memcpy(pipeline->hpoutleft.buf, pipeline->zeroes, sizeof(float) * BLOCK_SIZE);
        memcpy(pipeline->hpoutright.buf, pipeline->zeroes, sizeof(float) * BLOCK_SIZE);
    }

    #endif
    #endif

    raw_sink_process(&pipeline->lineout);
    raw_sink_process(&pipeline->hpout);
}

void pipeline_start_async(pipeline_t* pipeline) {
    pipeline->state = PIP_STARTING;
    fader_trigger(&pipeline->fader, 0);
}

void pipeline_stop_async(pipeline_t* pipeline) {
    pipeline->state = PIP_STOPPING;
    fader_trigger(&pipeline->fader, 1);
}

uint8_t pipeline_has_started(pipeline_t* pipeline) {
    return pipeline->state == PIP_STARTED;
}

uint8_t pipeline_has_stopped(pipeline_t* pipeline) {
    return pipeline->state == PIP_STOPPED;
}

void pipeline_start_sync(pipeline_t* pipeline) {
    pipeline_start_async(pipeline);
    while (!pipeline_has_started(pipeline)) {}
    return;
}

void pipeline_stop_sync(pipeline_t* pipeline) {
    pipeline_stop_async(pipeline);
    while (!pipeline_has_stopped(pipeline)) {}
    return;
}