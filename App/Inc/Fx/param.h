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
    float macro_step;
    float micro_step;
    float max, min, def;
    param_unit_t unit;
    param_filter_t filter;
    char *title;
    char *description;
} param_definition_t;

typedef struct {
    float value;
    float ref_value;
    param_definition_t *definition;
    uint8_t initialized;
} param_t;

void param_init(param_t *param, param_definition_t *definition);
float param_get(param_t *param);
void param_set(param_t *param, float value);
