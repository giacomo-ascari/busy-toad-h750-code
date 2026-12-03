#include "fx.h"
#include "dsp.h"
#include "param.h"
#include "pipeline_defs.h"

fx_definition_t fx_definitions[FX_TYPE_GUARD] = {
    { fx_noop_init, fx_noop_process, "NOOP", "Wastes time by copying the samples"},
    { fx_gain_init, fx_gain_process, "GAIN", ""},
    { fx_lowpass_init, fx_lowpass_process, "LPF", ""}
};

void fx_init(fx_t *fx, fx_type_t type) {
    fx_definitions[type].initializer(fx);
    fx->type = type;
    fx->name = fx_definitions[type].name;
    fx->description = fx_definitions[type].description;
}

void fx_process(fx_t *fx, float *in, float *out) {
    fx_definitions[fx->type].processor(fx, in, out);
}

void fx_noop_init(fx_t *fx) {
    //fx->biquads ...;
    //fx->params ...;
    fx->params_count = 0;
}

void fx_noop_process(fx_t *fx, float *in, float *out) {
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        out[i] = in[i];
    }
    // or
    // memcpy(out, in, BLOCK_SIZE*sizeof(float));
}

void fx_gain_init(fx_t *fx) {
    param_init(&fx->params[0], 1.f, 0.f, 2.f, 0.1f, 0.05f, UNIT_SCALAR, FILTER_NONE);
    fx->params_count = 1;
}

void fx_gain_process(fx_t *fx, float *in, float *out) {
    float gain = param_get(&fx->params[0]);
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        out[i] = in[i] * gain;
    }
}

void fx_lowpass_init(fx_t *fx) {
    biquad_init(&fx->biquads[0]);
    param_init(&fx->params[0], 500.f, 20.f, 20000.f, 50.f, 1.f, UNIT_FREQ, FILTER_LPF);
    param_init(&fx->params[1], 0.5f, 0.f, 10.f, 1.f, 0.1f, UNIT_SCALAR, FILTER_LPF);
    fx->params_count = 2;
    biquad_lpf(&fx->biquads[0], param_get(&fx->params[0]), param_get(&fx->params[1]));
}

void fx_lowpass_process(fx_t *fx, float *in, float *out) {
    biquad_lpf(&fx->biquads[0], param_get(&fx->params[0]), param_get(&fx->params[1]));
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        out[i] = biquad_process(&fx->biquads[0], in[i]);
    }
}