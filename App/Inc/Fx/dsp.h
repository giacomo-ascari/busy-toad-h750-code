#pragma once

#include "pipeline_defs.h"

typedef struct {
    float b0, b1, b2;
    float a1, a2;
    float s1, s2;
} biquad_t; 

void biquad_init(biquad_t *biquad);
void biquad_empty(biquad_t *biquad);
void biquad_lpf(biquad_t *biquad, float fc, float q);
void biquad_hpf(biquad_t *biquad, float fc, float q);
void biquad_peaking(biquad_t *biquad, float fc, float bw, float gain_db);
void biquad_lowshelv(biquad_t *biquad, float fc, float s, float gain_db);
void biquad_highshelv(biquad_t *biquad, float fc, float s, float gain_db);
float biquad_process(biquad_t *biquad, float x);

typedef enum {
    PAN_LINEAR,
    PAN_QUADRATIC,
} pan_type_t;

void pan(float val, float *a, float *b, pan_type_t type);
