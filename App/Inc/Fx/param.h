#pragma once

#include "pipeline_defs.h"

typedef enum {
    UNIT_PURE = 0,
    UNIT_DECIBEL,
    UNIT_FREQ,
    UNIT_NOTE,
    UNIT_DRYWET,
    UNIT_METERS
} param_unit_t;

typedef enum {
    FILTER_NONE = 0,
    FILTER_LPF
} param_filter_t;

typedef struct {
    float value;
    float ref_value;
    float macro_step;
    float micro_step;
    float max, mix, def;
    param_unit_t unit;
    param_filter_t filter;
    char *title;
    char *description;
    uint8_t initialized;
} param_t;

void param_init(param_t *param, float def, float min, float max, float macro_step, float micro_step, param_unit_t unit, param_filter_t filter);
void param_empty(param_t *param);
float param_get(param_t *param);
void param_set(param_t *param, float value);
