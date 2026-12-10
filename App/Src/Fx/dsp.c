#include "dsp.h"
#include "math.h"

// Coefficients https://webaudio.github.io/Audio-EQ-Cookbook/audio-eq-cookbook.html
// TDF-II https://ccrma.stanford.edu/~jos/fp/Transposed_Direct_Forms.html

void biquad_init(biquad_t *biquad) {
    biquad->b0 = 1.f;
    biquad->b1 = 0.f;
    biquad->b2 = 0.f;
    biquad->a1 = 0.f;
    biquad->a2 = 0.f;
    biquad->s1 = 0.f;
    biquad->s2 = 0.f;
}

void biquad_empty(biquad_t *biquad) {
    biquad->b0 = 0.f;
    biquad->b1 = 0.f;
    biquad->b2 = 0.f;
    biquad->a1 = 0.f;
    biquad->a2 = 0.f;
    biquad->s1 = 0.f;
    biquad->s2 = 0.f;
}

static inline uint8_t biquad_guard(float fc, float q_bw_s) {
    return (fc <= 0.f) || (fc >= SR_F / 2.f) || (q_bw_s <= 0.f);
}

static inline float angular_freq(float fc) {
    return fc * 2.f * PI /  SR_F;
}

static inline float a_from_gain_db(float gain_db) {
    return powf(10.f, gain_db / 40.f);
}

static inline float alpha_from_q(float q, float wc) {
    return sinf(wc) / (2 * q);
}

static inline float alpha_from_bw(float bw, float wc) {
    float sin_wc = sinf(wc);
    return sin_wc * sinhf(0.34657359f * bw * wc / sin_wc); // log(2)/2
}

static inline float alpha_from_s_a(float s, float a, float wc) {
    return sinf(wc) * 0.5f * sqrtf((a + 1.f / a) * (1.f / s - 1.f) + 2.f);
}

void biquad_lpf(biquad_t *biquad, float fc, float q) {
    if (biquad_guard(fc, q)) return;
    float wc = angular_freq(fc);
    float cos_wc = cosf(wc);
    float alpha = alpha_from_q(q, wc);

    float a0 = 1.f + alpha;
    biquad->b0 = (1.f - cos_wc) / (2 * a0);
    biquad->b1 = (1.f - cos_wc) / a0;
    biquad->b2 = biquad->b0;
    biquad->a1 = (-2.f * cos_wc) / a0;
    biquad->a2 = (1.f - alpha) / a0;
}

void biquad_hpf(biquad_t *biquad, float fc, float q) {
    if (biquad_guard(fc, q)) return;
    float wc = angular_freq(fc);
    float cos_wc = cosf(wc);
    float alpha = alpha_from_q(q, wc);

    float a0 = 1.f + alpha;
    biquad->b0 = (1.f + cos_wc) / (2 * a0);
    biquad->b1 = (-1.f + cos_wc) / a0;
    biquad->b2 = biquad->b0;
    biquad->a1 = (-2.f * cos_wc) / a0;
    biquad->a2 = (1.f - alpha) / a0;
}

void biquad_peaking(biquad_t *biquad, float fc, float bw, float gain_db) {
    if (biquad_guard(fc, bw)) return;
    float wc = angular_freq(fc);
    float cos_wc = cosf(wc);
    float a =  a_from_gain_db(gain_db);
    float alpha = alpha_from_bw(bw, wc);
    
    float a0 = 1.f + (alpha / a);
    biquad->b0 = (1.f + alpha * a) / a0;
    biquad->b1 = (-2.f * cos_wc) / a0;
    biquad->b2 = (1.f - alpha * a) / a0;
    biquad->a1 = (-2.f * cos_wc) / a0;
    biquad->a2 = (1.f - alpha / a) / a0;
}

void biquad_lowshelv(biquad_t *biquad, float fc, float s, float gain_db) {
    if (biquad_guard(fc, s)) return;
    float wc = angular_freq(fc);
    float cos_wc = cosf(wc);
    float a =  a_from_gain_db(gain_db);
    float alpha = alpha_from_s_a(s, a, wc);
    float two_sqrt_a_alpha = 2.f * sqrtf(a) * alpha;

    float a0 = (a + 1.f) + (a - 1.f) * cos_wc + two_sqrt_a_alpha;
    biquad->b0 = (a * ((a + 1.f) - (a - 1.f) * cos_wc + two_sqrt_a_alpha)) / a0;
    biquad->b1 = (2.f * a * ((a - 1.f) - (a + 1.f) * cos_wc)) / a0;
    biquad->b2 = (a * ((a + 1.f) - (a - 1.f) * cos_wc - two_sqrt_a_alpha)) / a0;
    biquad->a1 = (-2.f * ((a - 1.f) + (a + 1.f) * cos_wc)) / a0;
    biquad->a2 = ((a + 1.f) + (a - 1.f) * cos_wc - two_sqrt_a_alpha) / a0;
}

void biquad_highshelv(biquad_t *biquad, float fc, float s, float gain_db) {
    if (biquad_guard(fc, s)) return;
    float wc = angular_freq(fc);
    float cos_wc = cosf(wc);
    float a = a_from_gain_db(gain_db);
    float alpha = alpha_from_s_a(s, a, wc);
    float two_sqrt_a_alpha = 2.f * sqrtf(a) * alpha;

    float a0 = (a + 1.f) - (a - 1.f) * cos_wc + two_sqrt_a_alpha;
    biquad->b0 = a * ((a + 1.f) + (a - 1.f) * cos_wc+ two_sqrt_a_alpha) / a0;
    biquad->b1 = -2.f * a * ((a - 1.f) + (a + 1.f) * cos_wc) / a0;
    biquad->b2 = a * ((a + 1.f) + (a - 1.f) * cos_wc- two_sqrt_a_alpha) / a0;
    biquad->a1 = 2.f * ((a - 1.f) - (a + 1.f) * cos_wc) / a0;
    biquad->a2 = ((a + 1.f) - (a - 1.f) * cos_wc - two_sqrt_a_alpha) / a0;
}

float biquad_process(biquad_t *biquad, float x) {
    float y = biquad->s1 + biquad->b0 * x;
    biquad->s1 = biquad->s2 + biquad->b1 * x - biquad->a1 * y;
    biquad->s2 = biquad->b2 * x - biquad->a2 * y;
    return y;
}

void pan(float val, float *a, float *b, pan_type_t type) {
    switch (type) {
        case PAN_LINEAR:
            *a = val;
            *b = 1.f - val;
            break;
        case PAN_QUADRATIC:
            *a = sqrtf(val);
            *b = sqrtf(1.f - val);
            break;
        default: break;
    }
}
