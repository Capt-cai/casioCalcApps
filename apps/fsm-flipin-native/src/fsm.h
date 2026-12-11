#ifndef FLIPFSM_FSM_H
#define FLIPFSM_FSM_H

#include <stdbool.h>
#include <stdint.h>

#define FSM_MAX_PATTERNS 16
#define FSM_MAX_BITS 16
#define FSM_MAX_STATES (1 + FSM_MAX_PATTERNS * (FSM_MAX_BITS - 1))

typedef struct {
    uint8_t next, z;
} fsm_edge;

typedef struct {
    char prefix[FSM_MAX_BITS];
    fsm_edge edge[2];
} fsm_state;

typedef struct {
    unsigned count;
    fsm_state states[FSM_MAX_STATES];
} fsm_model;

bool fsm_build(fsm_model *model, const char *const patterns[], unsigned count);
void fsm_name(unsigned state, char name[3]);

#endif
