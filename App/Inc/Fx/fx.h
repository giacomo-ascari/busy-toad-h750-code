#pragma once

#include "pipeline_defs.h"

#include "dsp.h"
#include "param.h"

typedef enum {
    FX_NOOP = 0,
    FX_GAIN,
    FX_LOWPASS,
    FX_TYPE_GUARD
} fx_type_t;

typedef struct _fx_t {
    fx_type_t type;
    biquad_t biquads[6];
    param_t params[4];
    uint32_t params_count;
    char *name;
    char *description;
} fx_t;

void fx_noop_init(fx_t *fx);
void fx_noop_process(fx_t *fx, float *in, float *out);

void fx_gain_init(fx_t *fx);
void fx_gain_process(fx_t *fx, float *in, float *out);

void fx_lowpass_init(fx_t *fx);
void fx_lowpass_process(fx_t *fx, float *in, float *out);

void fx_init(fx_t *fx, fx_type_t type);
void fx_process(fx_t *fx, float *in, float *out);

typedef struct {
    void (*initializer)(struct _fx_t *);
    void (*processor)(struct _fx_t *, float *, float *);
    char *name;
    char *description;
} fx_definition_t;

