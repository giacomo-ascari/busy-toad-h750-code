#pragma once

#include "pipeline_defs.h"

#define DELAY_ARENA_LENGTH 96000
#define DELAY_HANDLERS_COUNT 32

typedef struct {
    float *data;
    uint32_t size;

    uint32_t length_i;
    float length_f;

    uint32_t write_head;
    uint32_t read_head;

    float buf[BLOCK_SIZE];

} delay_t;


uint32_t delay_calculate_size(uint32_t size); // to call to make sure space is available from the arena

void delay_init(delay_t *delay, float *data, uint32_t size, float length);

void delay_set_length(delay_t *delay, float length); // set the delay line length

void delay_write(delay_t *delay, float value); // 1 in
void delay_write_block(delay_t *delay, float *values); // 1 block in

float delay_read(delay_t *delay); // 1 out, supports fractional
float* delay_read_block(delay_t *delay); // 1 block out, does NOT support fractional yet

typedef struct {
    delay_t *delay;
    uint32_t start;
    uint32_t size;
} delay_handler_t;

typedef struct {
    float arena[DELAY_ARENA_LENGTH];
    delay_t delays[DELAY_HANDLERS_COUNT];
    delay_handler_t handlers[DELAY_HANDLERS_COUNT];
} delay_arena_t;

void delay_arena_init(delay_arena_t *arena);
delay_t* delay_arena_new_handler(delay_arena_t *arena, uint32_t size, float length);
void delay_arena_delete_handler(delay_arena_t *arena, delay_t *delay);
void delay_arena_handlers_sort(delay_arena_t *arena);
