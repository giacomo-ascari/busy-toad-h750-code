#include "sink.h"

#include "events.h"

void sink_init(sink_t* sink) {
    sink->gain = 1.f;
    for (uint32_t i = 0; i < PIPELINE_CHANNEL_BLOCK_SIZE; i++) {
        sink->buf[i] = 0.f;
    }
}

void raw_sink_init(raw_stereo_sink_t* raw_sink, format_t format, sink_t* left_sink, sink_t* right_sink) {
    raw_sink->raw_format = format;
    raw_sink->left_sink = left_sink;
    raw_sink->right_sink = right_sink;
    raw_sink->ready = 0;
}

void raw_sink_set(raw_stereo_sink_t* raw_sink, int32_t* raw_buf) {
    log_event(PIP_SINK_SET, 0);
    raw_sink->raw_buf = raw_buf;
    raw_sink->ready = 1;
}

void raw_sink_process(raw_stereo_sink_t* raw_sink) {
    // assumes sink is ready
    for (uint32_t i = 0; i < PIPELINE_CHANNEL_BLOCK_SIZE; i++) {
        raw_sink->raw_buf[i*2] = float_to_raw(raw_sink->left_sink->buf[i], raw_sink->raw_format);
        raw_sink->raw_buf[i*2+1] = float_to_raw(raw_sink->right_sink->buf[i], raw_sink->raw_format);
    }
    raw_sink->ready = 0;
}