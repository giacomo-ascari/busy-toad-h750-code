#pragma once

#include "pipeline_defs.h"

typedef struct {
    float gain;
    float buf[PIPELINE_CHANNEL_BLOCK_SIZE];
} sink_t;

void sink_init(sink_t*);

typedef struct {
    int32_t *raw_buf;
    format_t raw_format;
    sink_t *left_sink;
    sink_t *right_sink;
    uint8_t ready;
} raw_stereo_sink_t;

void raw_sink_init(raw_stereo_sink_t*, format_t, sink_t* left_sink, sink_t* right_sink);
void raw_sink_set(raw_stereo_sink_t* raw_sink, int32_t* raw_buf);
void raw_sink_process(raw_stereo_sink_t* raw_sink);
