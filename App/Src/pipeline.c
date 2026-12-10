#include "pipeline.h"
#include "delay.h"
#include "fx.h"
#include "pipeline_defs.h"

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

    for (uint32_t i = 0; i < FX_MAX_COUNT; i++) fx_empty(&pipeline->fxs[i]);

    /* FX for testing purposes */

    fx_init(&pipeline->fxs[0], FX_GAIN, pipeline->delay_arena);
    param_set(&pipeline->fxs[0].params[0], 1.f);

    fx_init(&pipeline->fxs[1], FX_NOOP, pipeline->delay_arena);

    fx_init(&pipeline->fxs[2], FX_LOWPASS, pipeline->delay_arena);

    fx_init(&pipeline->fxs[3], FX_MKREVERB, pipeline->delay_arena);
}

void pipeline_process(pipeline_t* pipeline) {

    if (!pipeline->linein.ready) return;

    raw_source_process(&pipeline->linein);

    static uint32_t testSample = 0;
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        float s = 0.5f * sinf(2.f * PI * 1000.f * (float)testSample / SR_F);
        pipeline->lineinleft.buf[i] = s;
        pipeline->lineinright.buf[i] = s;
        testSample++;
    }
    testSample %= SR_I;



    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        pipeline->lineoutleft.buf[i] = pipeline->lineinleft.buf[i] * 0.5f;
        pipeline->lineoutright.buf[i] = pipeline->lineinright.buf[i] * 0.5f;
        pipeline->hpoutleft.buf[i] = pipeline->lineinleft.buf[i] * 0.5f;
        pipeline->hpoutright.buf[i] = pipeline->lineinright.buf[i] * 0.5f;
    }

    // float *buf_in = pipeline->lineinleft.buf;
    // float *buf_out = pipeline->fx_buf_b;

    // for (uint32_t i = 0; i < FX_MAX_COUNT; i++) {

    //     if (i == pipeline->fx_count-1) {
    //         buf_out = pipeline->lineoutleft.buf;
    //     }

    //     fx_process(&pipeline->fxs[i], buf_in, buf_out);

    //     if (i % 2) {
    //         buf_in = pipeline->fx_buf_a;
    //         buf_out = pipeline->fx_buf_b;
    //     } else {
    //         buf_in = pipeline->fx_buf_b;
    //         buf_out = pipeline->fx_buf_a;
    //     }
    // }

    // fx_process(&pipeline->fxs[0], pipeline->lineinleft.buf, pipeline->lineoutleft.buf);

    //memcpy(pipeline->lineoutright.buf, pipeline->lineoutleft.buf, BLOCK_SIZE);
    //memcpy(pipeline->hpoutleft.buf, pipeline->lineoutleft.buf, BLOCK_SIZE);
    //memcpy(pipeline->hpoutright.buf, pipeline->lineoutleft.buf, BLOCK_SIZE);
    raw_sink_process(&pipeline->lineout);
    raw_sink_process(&pipeline->hpout);
}