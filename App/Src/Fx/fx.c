#include "fx.h"
#include "delay.h"
#include "dsp.h"
#include "param.h"
#include "pipeline_defs.h"
#include <stdint.h>

fx_definition_t fx_definitions[FX_TYPE_GUARD] = {
    { fx_noop_init, fx_noop_monoprocess, NULL, fx_noop_deinit, 1, 1, "NOOP", "Nothing"},
    { fx_gain_init, fx_gain_monoprocess, NULL, fx_gain_deinit, 1, 1, "GAIN", "Basic gain control"},
    { fx_lowpass_init, fx_lowpass_monoprocess, NULL, fx_lowpass_deinit, 1, 1, "LPF", "Low pass IIR filter"},
    { fx_mkreverb_init, fx_mkreverb_monoprocess, NULL, fx_mkreverb_deinit, 1, 1, "MKREV", "M. K. inspired reverb"},
    { fx_p6eq_init, fx_p6eq_monoprocess, NULL, fx_p6eq_deinit, 1, 1, "P6EQ", "6-bands parametric equalizer"},
    { fx_mixer_init, NULL, fx_mixer_quadprocess, fx_mixer_deinit, 4, 1, "MIX", "Additive 4-channel mixer"},
};

void fx_init(fx_t *fx, fx_type_t type, delay_arena_t *delay_arena) {
    /* Common */
    fx->type = type;
    fx->name = fx_definitions[type].name;
    fx->description = fx_definitions[type].description;
    fx->delay_arena = delay_arena;
    fx->initialized = TRUE;
    for (uint32_t i = 0; i < FX_DELAYS_SIZE; i++) fx->delays[i] = NULL;
    fx->input_channels = fx_definitions[type].input_channels;
    fx->output_channels = fx_definitions[type].output_channels;
    /* Defined initializer */
    fx_definitions[fx->type].initializer(fx);
}

void fx_process(fx_t *fx, float *in0, float *in1, float *in2, float *in3, float *out0, float *out1, float *out2, float *out3) {
    if (fx->initialized) {
        if (fx_definitions[fx->type].monoprocessor) {
            fx_definitions[fx->type].monoprocessor(fx, in0, out0);
        } else if (fx_definitions[fx->type].quadprocessor) {
            fx_definitions[fx->type].quadprocessor(fx, in0, in1, in2, in3, out0, out1, out2, out3);
        }
    }
}

void fx_deinit(fx_t *fx) {
    if (fx->initialized) {
        fx_definitions[fx->type].deinitializer(fx);
    }
}

uint32_t fx_count_params(fx_t *fx) {
    uint32_t value = 0;
    if (!fx->initialized) {
        return 0;
    }
    for (uint32_t i = 0; i < FX_PARAMS_SIZE; i++) {
        if (fx->params[i].initialized) {
            value++;
        }
    }
    return value;
}


// NOOP FX

void fx_noop_init(fx_t *fx) { }

void fx_noop_monoprocess(fx_t *fx, float *in, float *out) { }

void fx_noop_deinit(fx_t *fx) { }


// GAIN FX

param_definition_t fx_gain_puregain = { 0.1f, 0.01f, 4.f, 0.25f, 1.f, UNIT_PURE, FILTER_LPF, "Gain (pure)", ""};
//param_definition_t fx_gain_dbgain = { 0.5f, 0.05f, 12.f, -12.f, 0.f, UNIT_DECIBEL, FILTER_LPF, "Gain (dB)", ""};

void fx_gain_init(fx_t *fx) {
    param_init(&fx->params[0], &fx_gain_puregain);
}

void fx_gain_monoprocess(fx_t *fx, float *in, float *out) {
    float gain = param_get(&fx->params[0]);
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        out[i] = in[i] * gain;
    }
}

void fx_gain_deinit(fx_t *fx) { }


// LOWPASS FX

param_definition_t fx_lowpass_fc = { 20.f, 1.f, 20000.f, 20.f, 440.f, UNIT_FREQ, FILTER_LPF, "Center frequency", ""};
param_definition_t fx_lowpass_puregain = { 0.1f, 0.01f, 4.f, 0.25f, 1.f, UNIT_PURE, FILTER_LPF, "Gain (pure)", ""};

void fx_lowpass_init(fx_t *fx) {
    biquad_init(&fx->biquads[0]);
    param_init(&fx->params[0], &fx_lowpass_fc);
    param_init(&fx->params[1], &fx_lowpass_puregain);
}

void fx_lowpass_monoprocess(fx_t *fx, float *in, float *out) {
    biquad_lpf(&fx->biquads[0], param_get(&fx->params[0]), param_get(&fx->params[1]));
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        out[i] = biquad_process(&fx->biquads[0], in[i]);
    }
}

void fx_lowpass_deinit(fx_t *fx) { }


// MKREVERB FX

param_definition_t fx_mkreverb_tonecontrol = { 0.1f, 0.01f, 4.f, 0.25f, 1.f, UNIT_PURE, FILTER_LPF, "Gain (pure)", ""};
param_definition_t fx_mkreverb_roomsize = { 1.f, 0.1f, 20.f, 2.f, 16.f, UNIT_METERS, FILTER_LPF, "Room size", ""};
param_definition_t fx_mkreverb_puregain = { 0.1f, 0.01f, 4.f, 0.25f, 1.f, UNIT_PURE, FILTER_LPF, "Gain (pure)", ""};
param_definition_t fx_mkreverb_drywet = { 0.1f, 0.01f, 1.f, 0.f, 0.5f, UNIT_DRYWET, FILTER_LPF, "Dry/wet", ""};

void fx_mkreverb_init(fx_t *fx) {
    param_init(&fx->params[0], &fx_mkreverb_tonecontrol); // tone control
    param_init(&fx->params[1], &fx_mkreverb_roomsize); // room size
    param_init(&fx->params[2], &fx_mkreverb_puregain); // decay
    param_init(&fx->params[3], &fx_mkreverb_drywet); // dry/wet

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

void fx_mkreverb_monoprocess(fx_t *fx, float *in, float *out) {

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


// P6EQ FX

param_definition_t fx_p6eq_fc[6] = {
    { 20.f, 1.f, 20000.f, 20.f, 100.f, UNIT_FREQ, FILTER_LPF, "EQ Fc 0", ""},
    { 20.f, 1.f, 20000.f, 20.f, 200.f, UNIT_FREQ, FILTER_LPF, "EQ Fc 1", ""},
    { 20.f, 1.f, 20000.f, 20.f, 400.f, UNIT_FREQ, FILTER_LPF, "EQ Fc 2", ""},
    { 20.f, 1.f, 20000.f, 20.f, 800.f, UNIT_FREQ, FILTER_LPF, "EQ Fc 3", ""},
    { 20.f, 1.f, 20000.f, 20.f, 1600.f, UNIT_FREQ, FILTER_LPF, "EQ Fc 4", ""},
    { 20.f, 1.f, 20000.f, 20.f, 3200.f, UNIT_FREQ, FILTER_LPF, "EQ Fc 5", ""} };

void fx_p6eq_init(fx_t *fx) {
    for (uint32_t i = 0; i < 6; i++) {
        param_init(&fx->params[i], &fx_p6eq_fc[i]);
    }
}

void fx_p6eq_monoprocess(fx_t *fx, float *in, float *out) {

}

void fx_p6eq_deinit(fx_t *fx) {

}


// MIXER FX

param_definition_t fx_mixer_puregain = { 0.1f, 0.01f, 4.f, 0.25f, 1.f, UNIT_PURE, FILTER_LPF, "Gain (pure)", ""};
//param_definition_t fx_mixer_dbgain = { 0.5f, 0.05f, 12.f, -12.f, 0.f, UNIT_DECIBEL, FILTER_LPF, "Gain (dB)", ""};

void fx_mixer_init(fx_t *fx) {
    param_init(&fx->params[0], &fx_mixer_puregain);
    param_init(&fx->params[1], &fx_mixer_puregain);
    param_init(&fx->params[2], &fx_mixer_puregain);
    param_init(&fx->params[3], &fx_mixer_puregain);
}

void fx_mixer_quadprocess(fx_t *fx, float *in0, float *in1, float *in2, float *in3, float *out0, float *out1, float *out2, float *out3) {
    float gain = param_get(&fx->params[0]);
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        out0[i] = in0[i] * gain;
    }
    gain = param_get(&fx->params[1]);
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        out0[i] += in1[i] * gain;
    }
    gain = param_get(&fx->params[2]);
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        out0[i] += in2[i] * gain;
    }
    gain = param_get(&fx->params[3]);
    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        out0[i] += in3[i] * gain;
    }
}

void fx_mixer_deinit(fx_t *fx) {

}
