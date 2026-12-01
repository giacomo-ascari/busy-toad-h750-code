#pragma once

#include "pipeline_defs.h"

typedef struct {
    float gain;
    float buf[PIPELINE_CHANNEL_BLOCK_SIZE];
} source_t;

void source_init(source_t*);

typedef struct {
    int32_t *raw_buf;
    format_t raw_format;
    source_t *left_source;
    source_t *right_source;
    uint8_t ready;
} raw_stereo_source_t;

void raw_source_init(raw_stereo_source_t*, format_t, source_t* left_source, source_t* right_source);
void raw_source_set(raw_stereo_source_t*, int32_t* raw_buf);
void raw_source_process(raw_stereo_source_t*);
