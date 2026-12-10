#include "fx.h"
#include "delay.h"
#include "dsp.h"
#include "param.h"
#include "pipeline_defs.h"

fx_definition_t fx_definitions[FX_TYPE_GUARD] = {
    { fx_noop_init, fx_noop_process, fx_noop_deinit, "NOOP", "Wastes time by copying the samples"},
    { fx_gain_init, fx_gain_process, fx_gain_deinit, "GAIN", "Simple gain control"},
    { fx_lowpass_init, fx_lowpass_process, fx_lowpass_deinit, "LPF", "Low pass IIR filter"},
    { fx_mkreverb_init, fx_mkreverb_process, fx_mkreverb_deinit, "MKREV", "M. K. inspired reverb"}
};

void fx_init(fx_t *fx, fx_type_t type, delay_arena_t *delay_arena) {
    /* Common */
    fx->type = type;
    fx->name = fx_definitions[type].name;
    fx->description = fx_definitions[type].description;
    fx->delay_arena = delay_arena;
    fx->initialized = TRUE;
    /* Empty inits */
    for (uint32_t i = 0; i < FX_PARAMS_COUNT; i++) param_empty(&fx->params[i]);
    for (uint32_t i = 0; i < FX_BIQUADS_COUNT; i++) biquad_empty(&fx->biquads[i]);
    for (uint32_t i = 0; i < FX_DELAYS_COUNT; i++) fx->delays[i] = NULL;
    /* Defined initializer */
    fx_definitions[fx->type].initializer(fx);
}

void fx_empty(fx_t *fx) {
    fx->initialized = FALSE;
}

void fx_process(fx_t *fx, float *in, float *out) {
    if (fx->initialized) fx_definitions[fx->type].processor(fx, in, out);
}

void fx_deinit(fx_t *fx) {
    if (fx->initialized) fx_definitions[fx->type].deinitializer(fx);
}


// NOOP FX

void fx_noop_init(fx_t *fx) {
    //fx->params ...;
    //fx->delays ...;
    //fx->biquads ...;
}

void fx_noop_process(fx_t *fx, float *in, float *out) {
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        out[i] = in[i];
    }
}

void fx_noop_deinit(fx_t *fx) { }

// GAIN FX

void fx_gain_init(fx_t *fx) {
    param_init(&fx->params[0], 1.f, 0.f, 2.f, 0.1f, 0.05f, UNIT_PURE, FILTER_NONE);
}

void fx_gain_process(fx_t *fx, float *in, float *out) {
    float gain = param_get(&fx->params[0]);
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        out[i] = in[i] * gain;
    }
}

void fx_gain_deinit(fx_t *fx) { }

// LOWPASS FX

void fx_lowpass_init(fx_t *fx) {
    biquad_init(&fx->biquads[0]);
    param_init(&fx->params[0], 500.f, 20.f, 20000.f, 50.f, 1.f, UNIT_FREQ, FILTER_LPF);
    param_init(&fx->params[1], 0.5f, 0.f, 10.f, 1.f, 0.1f, UNIT_PURE, FILTER_LPF);
}

void fx_lowpass_process(fx_t *fx, float *in, float *out) {
    biquad_lpf(&fx->biquads[0], param_get(&fx->params[0]), param_get(&fx->params[1]));
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        out[i] = biquad_process(&fx->biquads[0], in[i]);
    }
}

void fx_lowpass_deinit(fx_t *fx) { }

// MKREVERB FX

void fx_mkreverb_init(fx_t *fx) {

    param_init(&fx->params[0], 0.5f, 0.f, 1.f, 0.1f, .01f, UNIT_DRYWET, FILTER_LPF); // tone control
    param_init(&fx->params[1], 16.f, 2.f, 20.f, 1.f, 0.1f, UNIT_METERS, FILTER_LPF); // room size
    param_init(&fx->params[2], 0.5f, 0.f, 1.f, 0.1f, 0.01f, UNIT_PURE, FILTER_LPF); // decay
    param_init(&fx->params[3], 0.5f, 0.f, 1.f, 0.1f, 0.01f, UNIT_DRYWET, FILTER_LPF); // dry/wet

    biquad_init(&fx->biquads[0]);
    biquad_init(&fx->biquads[1]);

    float max_delay0 = 20.f / C_AIR * SR_F + 16.f;
    float max_delay1 = 20.f / C_AIR * SR_F / PHI + 16.f;
    float l0 = param_get(&fx->params[1]) / C_AIR * SR_F;
    float l1 = l0 / PHI;
    fx->delays[0] = delay_arena_new_handler(fx->delay_arena, max_delay0, l0);
    fx->delays[1] = delay_arena_new_handler(fx->delay_arena, max_delay1, l1);
    if (fx->delays[0] == NULL || fx->delays[0] == NULL) {
        l0++;
    }
}

void fx_mkreverb_process(fx_t *fx, float *in, float *out) {

    biquad_lpf(&fx->biquads[0], 700.f, HALF_SQRT_TWO);
    biquad_hpf(&fx->biquads[1], 700.f, HALF_SQRT_TWO);

    float tone = param_get(&fx->params[0]);
    //float room = param_get(&fx->params[1]);
    float decay = param_get(&fx->params[2]);
    float drywet = param_get(&fx->params[3]);


    float a, b;
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        a = delay_read(fx->delays[0]);
        b = delay_read(fx->delays[1]);

        float in_filt = biquad_process(&fx->biquads[0], in[i]) * tone * 2.f
            + in[i] * biquad_process(&fx->biquads[1], in[i]) * (1.f - tone * 2.f);

        out[i] = in[i] * drywet + (a + b) * (1.f - drywet); // dry/wet coeff.s

        delay_write(fx->delays[0], (-a + b + in_filt) * 0.5f * decay);
        delay_write(fx->delays[1], (a + b + in_filt) * 0.5f * decay);
    }
}

void fx_mkreverb_deinit(fx_t *fx) { 
    delay_arena_delete_handler(fx->delay_arena, fx->delays[0]);
    delay_arena_delete_handler(fx->delay_arena, fx->delays[1]);
}