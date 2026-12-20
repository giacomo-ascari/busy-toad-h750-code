#include "fader.h"


void fader_init(fader_t* fader, float duration) {
    fader->value = 0.f;
    fader->step = 1.f / duration / SR_F;
}

void fader_trigger(fader_t* fader, uint32_t mute) {
    fader->mute = mute;
    fader->value = 0.f;
}

static inline float clamp(float val, float lo, float hi) {
    if (val > hi) return hi;
    if (val < lo) return lo;
    return val;
}

float fader_step(fader_t* fader) {
    fader->value += fader->step;
    if (fader->mute) {
        return clamp(1.f - fader->value, 0.f, 1.f);
    } else {
        return clamp(fader->value, 0.f, 1.f);
    }
}

uint8_t fader_done(fader_t* fader) {
    return fader->value > 1.f;
}
