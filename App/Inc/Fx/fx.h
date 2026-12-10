#pragma once

#include "pipeline_defs.h"

#include "dsp.h"
#include "delay.h"
#include "param.h"

#define FX_BIQUADS_COUNT 6
#define FX_DELAYS_COUNT 4
#define FX_PARAMS_COUNT 4


typedef enum {
    FX_NOOP = 0,
    FX_GAIN,
    FX_LOWPASS,
    FX_MKREVERB,
    FX_TYPE_GUARD
} fx_type_t;

typedef struct _fx_t {
    fx_type_t type;
    param_t params[FX_PARAMS_COUNT];
    biquad_t biquads[FX_BIQUADS_COUNT];
    delay_t *delays[FX_DELAYS_COUNT];
    char *name;
    char *description;
    delay_arena_t *delay_arena;
    uint8_t initialized;
} fx_t;

void fx_noop_init(fx_t *fx);
void fx_noop_process(fx_t *fx, float *in, float *out);
void fx_noop_deinit(fx_t *fx);

void fx_gain_init(fx_t *fx);
void fx_gain_process(fx_t *fx, float *in, float *out);
void fx_gain_deinit(fx_t *fx);

void fx_lowpass_init(fx_t *fx);
void fx_lowpass_process(fx_t *fx, float *in, float *out);
void fx_lowpass_deinit(fx_t *fx);

void fx_mkreverb_init(fx_t *fx);
void fx_mkreverb_process(fx_t *fx, float *in, float *out);
void fx_mkreverb_deinit(fx_t *fx);

void fx_init(fx_t *fx, fx_type_t type, delay_arena_t *delay_arena);
void fx_empty(fx_t *fx);
void fx_process(fx_t *fx, float *in, float *out);
void fx_deinit(fx_t *fx);

typedef struct {
    void (*initializer)(struct _fx_t *);
    void (*processor)(struct _fx_t *, float *, float *);
    void (*deinitializer)(struct _fx_t *);
    char *name;
    char *description;
} fx_definition_t;

