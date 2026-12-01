#include "events.h"

static event_t events[MAX_EVENTS];
static volatile uint32_t event_count = 0;
static volatile uint8_t logging_enabled = 0;

void events_start_logging(void) {
    logging_enabled = 1;
}

void events_stop_logging(void) {
    logging_enabled = 0;
}

void log_event(event_type_t type, uint32_t tick) {
    if (!logging_enabled) return;
    events[event_count].type = type;
    events[event_count].tick = tick;
    event_count++;
    if (event_count >= MAX_EVENTS) {
        event_count = 0;
    }
}
