#include "source.h"

#include "events.h"

void source_init(source_t* source) {
    source->gain = 1.f;
    for (uint32_t i = 0; i < PIPELINE_BLOCK_SIZE; i++) {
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
    log_event(PIP_SOURCE_SET, 0);
    raw_source->raw_buf = raw_buf;
    raw_source->ready = 1;
}

void raw_source_process(raw_stereo_source_t* raw_source) {
    // assumes source is ready
    const float formatter = (raw_source->raw_format == INT32) ? INT32_TO_FLOAT : INT32_TO_FLOAT;
    for (uint32_t i = 0; i < PIPELINE_BLOCK_SIZE; i++) {
        raw_source->left_source->buf[i] = formatter * raw_source->raw_buf[i*2];
        raw_source->right_source->buf[i] = formatter * raw_source->raw_buf[i*2+1];
    }
    raw_source->ready = 0;
}