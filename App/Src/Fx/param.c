#include "param.h"

void param_init(param_t *param, float def, float min, float max, float macro_step, float micro_step, param_unit_t unit, param_filter_t filter) {
    param->value = def;
    param->ref_value = def;
    param->macro_step = macro_step;
    param->micro_step = micro_step;
    param->max = max;
    param->mix = min;
    param->def = def;
    param->unit = unit;
    param->filter = filter;
    param->title = NULL;
    param->description = NULL;
    param->initialized = TRUE;
}

void param_empty(param_t *param) {
    param->initialized = FALSE;
}

float param_get(param_t *param) {
    if (!param->initialized) return 1.f;
    if (param->filter == FILTER_NONE) return param->ref_value;
    else if (param->filter == FILTER_LPF) {
        param->value = (param->value + param->ref_value) * 0.5;
    }
    return param->value;
}

void param_set(param_t *param, float value) {
    if (!param->initialized) return;
    param->ref_value = value;
}