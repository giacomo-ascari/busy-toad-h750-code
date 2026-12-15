#pragma once

#include "pipeline_defs.h"

#include "dsp.h"
#include "delay.h"
#include "param.h"

#define FX_BIQUADS_SIZE 6
#define FX_DELAYS_SIZE 4
#define FX_PARAMS_SIZE 18
#define FX_CHANNELS_SIZE 4

typedef enum {
    FX_NOOP = 0,
    FX_GAIN,
    FX_LOWPASS,
    FX_MKREVERB,
    FX_P6EQ,
    FX_TYPE_GUARD
} fx_type_t;

typedef struct _fx_t {
    fx_type_t type;
    param_t params[FX_PARAMS_SIZE];
    biquad_t biquads[FX_BIQUADS_SIZE];
    delay_t *delays[FX_DELAYS_SIZE];
    char *name;
    char *description;
    delay_arena_t *delay_arena;
    uint8_t initialized;
    uint32_t input_channels;
    uint32_t output_channels;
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

void fx_p6eq_init(fx_t *fx);
void fx_p6eq_process(fx_t *fx, float *in, float *out);
void fx_p6eq_deinit(fx_t *fx);

void fx_init(fx_t *fx, fx_type_t type, delay_arena_t *delay_arena);
void fx_process(fx_t *fx, float *in, float *out);
void fx_deinit(fx_t *fx);
uint32_t fx_count_params(fx_t *fx);

typedef struct {
    void (*initializer)(struct _fx_t *);
    void (*processor)(struct _fx_t *, float *, float *);
    void (*deinitializer)(struct _fx_t *);
    char *name;
    char *description;
} fx_definition_t;

