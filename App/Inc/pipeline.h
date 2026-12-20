#pragma once

#include "fx.h"
#include "stm32h7xx_hal.h"
#include "stm32h7xx_hal_i2s.h"
#include "stm32h7xx_hal_pcd.h"

#include "pipeline_defs.h"
#include "sink.h"
#include "source.h"
#include "delay.h"
#include "fader.h"
#include <stdint.h>


// Audio graph definitions

#define FX_SIZE 12

#define LINKS_SIZE 24
#define NODES_SIZE FX_SIZE

typedef enum {
    NODE_FX,
    NODE_SOURCE,
    NODE_SINK,
} node_type_t;

typedef struct {
    node_type_t type;
    uint32_t fixed; // for the big input and output
    fx_t *fx;
} node_t;

typedef struct {
    node_t *source_node;
    uint32_t *source_port;
    node_t *sink_node;
    uint32_t *sink_port;
    float buf[BLOCK_SIZE];
} link_t;





// Audio pipeline definitions

typedef enum {
    PIP_STARTING = 0,
    PIP_STARTED,
    PIP_STOPPING,
    PIP_STOPPED
} pipeline_state_t; // it's a circle :)

typedef struct {

    pipeline_state_t state;
    fader_t fader;

    source_t lineinleft, lineinright;
    sink_t lineoutleft, lineoutright, hpoutleft, hpoutright;

    raw_stereo_source_t linein;
    raw_stereo_sink_t lineout;
    raw_stereo_sink_t hpout;

    fx_t fxs[FX_SIZE];
    node_t nodes[NODES_SIZE];
    link_t links[LINKS_SIZE];
    float fx_buf_a[BLOCK_SIZE];
    float fx_buf_b[BLOCK_SIZE];

    float zeroes[BLOCK_SIZE];

    delay_arena_t *delay_arena;

} pipeline_t;

void pipeline_init(pipeline_t*, format_t linein_fmt, format_t lineout_fmt, format_t hpout_fmt);
void pipeline_process(pipeline_t*);

void pipeline_start_async(pipeline_t*);
void pipeline_stop_async(pipeline_t*);
uint8_t pipeline_has_started(pipeline_t*);
uint8_t pipeline_has_stopped(pipeline_t*);

void pipeline_start_sync(pipeline_t*);
void pipeline_stop_sync(pipeline_t*);