#pragma once

#include <stdint.h>

#define MAX_EVENTS 1024

typedef enum {
    PIP_INIT,
    PIP_PROCESS,
    PIP_SOURCE_SET,
    PIP_SINK_SET,
    DMA_HP_HALF,
    DMA_HP_FULL,
    DMA_COD_HALF,
    DMA_COD_FULL
} event_type_t;

typedef struct {
    event_type_t type;
    uint32_t tick;
} event_t;

void events_start_logging(void);
void events_stop_logging(void);
void log_event(event_type_t type, uint32_t tick);
