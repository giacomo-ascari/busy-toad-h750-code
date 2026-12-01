#include "pipeline.h"

#include "events.h"

#include <stdint.h>
#include <string.h>
#include <math.h>

/* Diagnostic: set to 1 to replace the line-in signal with a generated 1 kHz
 * sine so the DAC/TX path can be checked independently of the ADC/RX path. */
#define PIPELINE_TEST_TONE 1

void pipeline_init(pipeline_t* pipeline, format_t linein_fmt, format_t lineout_fmt, format_t hpout_fmt) {

    log_event(PIP_INIT, HAL_GetTick());

    source_init(&pipeline->lineinleft);
    source_init(&pipeline->lineinright);
    raw_source_init(&pipeline->linein, linein_fmt, &pipeline->lineinleft, &pipeline->lineinright);

    sink_init(&pipeline->lineoutleft);
    sink_init(&pipeline->lineoutright);
    raw_sink_init(&pipeline->lineout, lineout_fmt, &pipeline->lineoutleft, &pipeline->lineoutright);

    sink_init(&pipeline->hpoutleft);
    sink_init(&pipeline->hpoutright);
    raw_sink_init(&pipeline->hpout, hpout_fmt, &pipeline->hpoutleft, &pipeline->hpoutright);

    return;
}

static volatile uint32_t block_count = 0;


void pipeline_process(pipeline_t* pipeline) {

    if (!pipeline->linein.ready) return;

    log_event(PIP_PROCESS, HAL_GetTick());

    raw_source_process(&pipeline->linein);

#if PIPELINE_TEST_TONE
    static uint32_t testSample = 0;
    for (uint32_t i = 0; i < PIPELINE_CHANNEL_BLOCK_SIZE; i++) {
        float s = 0.5f * sinf(2.f * PI * 1000.f * (float)testSample / PIPELINE_SR_F);
        pipeline->lineinleft.buf[i] = s;
        pipeline->lineinright.buf[i] = s;
        testSample++;
    }
    testSample %= PIPELINE_SR_I;
#endif

    for (uint32_t i = 0; i < PIPELINE_CHANNEL_BLOCK_SIZE; i++) {
        pipeline->lineoutleft.buf[i] = pipeline->lineinleft.buf[i] * 0.5f;
        pipeline->lineoutright.buf[i] = pipeline->lineinright.buf[i] * 0.5f;
        pipeline->hpoutleft.buf[i] = pipeline->lineinleft.buf[i] * 0.5f;
        pipeline->hpoutright.buf[i] = pipeline->lineinright.buf[i] * 0.5f;

        //pipeline->lineoutleft.buf[i] = (block_count % 2) ? 0.5f : -0.5f;
        //pipeline->lineoutright.buf[i] = (block_count % 2) ? 0.5f : -0.5f;
    }

    raw_sink_process(&pipeline->lineout);
    raw_sink_process(&pipeline->hpout);
    block_count++;
}