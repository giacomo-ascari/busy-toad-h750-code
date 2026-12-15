#include "param.h"


void param_init(param_t *param, param_definition_t *definition) {
    param->value = definition->def;
    param->ref_value = definition->def;
    param->definition = definition;
    param->initialized = TRUE;
}

float param_get(param_t *param) {
    if (!param->initialized) return 1.f;
    if (param->definition->filter == FILTER_NONE) return param->ref_value;
    else if (param->definition->filter == FILTER_LPF) {
        param->value = (param->value + param->ref_value) * 0.5;
    }
    return param->value;
}

void param_set(param_t *param, float value) {
    if (!param->initialized) return;
    param->ref_value = value;
}
