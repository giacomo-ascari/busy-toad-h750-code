#include "delay.h"
#include "pipeline_defs.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

// Delay

static inline void delay_compute_length(delay_t *delay, float length) {
    float length_i;
    delay->length_f = modff(length, &length_i);
    delay->length_i = (uint32_t)length_i;
}

uint32_t delay_calculate_size(uint32_t size) {
    uint32_t padding = (BLOCK_SIZE - (size % BLOCK_SIZE)) % BLOCK_SIZE;
    return size + padding;
}

void delay_init(delay_t *delay, float *data, uint32_t size, float length) {
    delay->data = data;
    delay->size = delay_calculate_size(size);
    for (uint32_t i = 0; i < delay->size; i++) {
        delay->data[i] = 0.f;
    }
    delay_compute_length(delay, length);
    delay->write_head = 0;
    delay->read_head = delay->size - delay->length_i;
}

void delay_write(delay_t *delay, float value) {
    delay->data[delay->write_head] = value;
    delay->write_head++;
    if (delay->write_head == delay->size) delay->write_head = 0;
}

void delay_write_block(delay_t *delay, float *values) {
    for (uint32_t i = 0; i< BLOCK_SIZE; i++) {
        delay->data[delay->write_head] = values[i];
        delay->write_head++;
        if (delay->write_head == delay->size) delay->write_head = 0;
    }
}

void delay_set_length(delay_t *delay, float length) {
    int32_t old_length_i = delay->length_i;
    delay_compute_length(delay, length);
    int32_t diff = old_length_i - (int32_t)delay->length_i;
    delay->read_head = (delay->read_head + diff) % delay->size;
}

float delay_read(delay_t *delay) {

    float value = delay->data[delay->read_head];
    float adj_value;

    if (delay->length_f != 0.f) {
        adj_value = delay->data[(delay->read_head + 1) % delay->size];
        value = value * (1.f - delay->length_f) + adj_value * delay->length_f;
    }

    delay->read_head++;
    if (delay->read_head == delay->size) delay->read_head = 0;
    
    return value;
}

float* delay_read_block(delay_t *delay) {

    for (uint32_t i = 0; i< BLOCK_SIZE; i++) {
        delay->buf[i] = delay->data[delay->read_head];
        delay->read_head++;
        if (delay->read_head == delay->size) delay->read_head = 0;
    }

    return delay->buf;
}


// Delay memory arena

void delay_arena_init(delay_arena_t *arena) {
    for (uint32_t i = 0; i < DELAY_HANDLERS_COUNT; i++) {
        arena->handlers[i].delay = &arena->delays[i];
        arena->handlers[i].start = DELAY_ARENA_LENGTH;
        arena->handlers[i].size = 0;
    }
}

delay_t* delay_arena_new_handler(delay_arena_t *arena, uint32_t size, float length) {

    uint32_t real_size =  delay_calculate_size(size);

    delay_arena_handlers_sort(arena);

    uint32_t handler_index = DELAY_HANDLERS_COUNT;
    uint32_t candidate_start = 0;
    uint32_t candidate_end = DELAY_ARENA_LENGTH;

    for (uint32_t i = 0; i < DELAY_HANDLERS_COUNT; i++) {
        if (arena->handlers[i].start == DELAY_ARENA_LENGTH) {
            // this handler is free, means that this can be our index
            // found handler
            handler_index = i;
            break;
        } else {
            uint32_t gap_start = arena->handlers[i].start + arena->handlers[i].size;
            uint32_t gap_end = (i-1 == DELAY_ARENA_LENGTH) ? DELAY_ARENA_LENGTH : arena->handlers[i+1].start;
            if (gap_end - gap_start >= real_size) {
                if (candidate_end - candidate_start > gap_end - gap_start) {
                    candidate_start = gap_start;
                    candidate_end = gap_end;
                }
            }
        }

    }

    if (handler_index == DELAY_HANDLERS_COUNT) return NULL;

    if (candidate_start == 0 && candidate_end == DELAY_ARENA_LENGTH && handler_index != 0) return NULL;

    arena->handlers[handler_index].start = candidate_start;
    arena->handlers[handler_index].size =  real_size;
    delay_init(arena->handlers[handler_index].delay, &arena->arena[candidate_start], real_size, length);

    return arena->handlers[handler_index].delay;
}

void delay_arena_delete_handler(delay_arena_t *arena, delay_t *delay) {
    for (uint32_t i = 0; i < DELAY_HANDLERS_COUNT; i++) {
        if (arena->handlers[i].delay == delay) {
            arena->handlers[i].start = DELAY_ARENA_LENGTH;
            arena->handlers[i].size = 0;
        }
    }
}


int delay_handler_compare(const void *a, const void *b) {
    delay_handler_t *x = a, *y = b;
    return x->start - y->start;
}

void delay_arena_handlers_sort(delay_arena_t *arena) {
    qsort(arena->handlers, DELAY_HANDLERS_COUNT, sizeof(delay_handler_t), delay_handler_compare);
}