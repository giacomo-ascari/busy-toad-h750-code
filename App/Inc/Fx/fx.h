#pragma once

#include "pipeline_defs.h"

#include "dsp.h"
#include "delay.h"
#include "param.h"

#define FX_BIQUADS_SIZE 6
#define FX_DELAYS_SIZE 4
#define FX_PARAMS_SIZE 18
#define FX_CHANNELS_SIZE 4

// Notes/assumptions:
// - FX definitions are always correct
// - Input/output buffers are always provided according to input/output_channels, starting from 0
// - Usage of channels exceeding input/output_channels will lead to undefined behaviour
// - Never write to the input buffers!!!
// - It's responsibility of the FX to not write to an output exceeding input/output_channels
// - It's responsibility of the pipeline to provide the minimum amount of i/o  according to input/output_channels

typedef enum {
    FX_NOOP = 0,
    FX_GAIN,
    FX_LOWPASS,
    FX_MKREVERB,
    FX_P6EQ,
    FX_MIXER,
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


// Custom FX implementations

void fx_noop_init(fx_t *fx);
void fx_noop_monoprocess(fx_t *fx, float *in, float *out);
void fx_noop_deinit(fx_t *fx);

void fx_gain_init(fx_t *fx);
void fx_gain_monoprocess(fx_t *fx, float *in, float *out);
void fx_gain_deinit(fx_t *fx);

void fx_lowpass_init(fx_t *fx);
void fx_lowpass_monoprocess(fx_t *fx, float *in, float *out);
void fx_lowpass_deinit(fx_t *fx);

void fx_mkreverb_init(fx_t *fx);
void fx_mkreverb_monoprocess(fx_t *fx, float *in, float *out);
void fx_mkreverb_deinit(fx_t *fx);

void fx_p6eq_init(fx_t *fx);
void fx_p6eq_monoprocess(fx_t *fx, float *in, float *out);
void fx_p6eq_deinit(fx_t *fx);

void fx_mixer_init(fx_t *fx);
void fx_mixer_quadprocess(fx_t *fx, float *in0, float *in1, float *in2, float *in3, float *out0, float *out1, float *out2, float *out3);
void fx_mixer_deinit(fx_t *fx);


// Abstract FX

void fx_init(fx_t *fx, fx_type_t type, delay_arena_t *delay_arena);
void fx_process(fx_t *fx, float *in0, float *in1, float *in2, float *in3, float *out0, float *out1, float *out2, float *out3);
void fx_deinit(fx_t *fx);
uint32_t fx_count_params(fx_t *fx);

typedef struct {
    void (*initializer)(struct _fx_t *);
    void (*monoprocessor)(struct _fx_t *, float *, float *);
    void (*quadprocessor)(fx_t *, float *, float *, float *, float *, float *, float *, float *, float *);
    void (*deinitializer)(struct _fx_t *);
    uint32_t input_channels;
    uint32_t output_channels;
    char *name;
    char *description;
} fx_definition_t;

