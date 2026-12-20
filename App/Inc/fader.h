#pragma once

#include "pipeline_defs.h"


typedef struct {
    uint32_t mute;
    float value;
    float step;
} fader_t;

void fader_init(fader_t*, float duration);
void fader_trigger(fader_t*, uint32_t mute);
float fader_step(fader_t*);
uint8_t fader_done(fader_t*);