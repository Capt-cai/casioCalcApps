#ifndef FLIP_INPUT_SOLVER_H
#define FLIP_INPUT_SOLVER_H

#include "flipflop.h"

typedef enum {
    FLIP_D, FLIP_T, FLIP_JK, FLIP_SR_HIGH, FLIP_SR_LOW, FLIP_TYPE_COUNT
} flip_type;

typedef struct {
    unsigned count;
    const char *pins[2];
    unsigned values[2];
} flip_answer;

const char *flip_label(flip_type type);
bool flip_solve(flip_type type, unsigned q, unsigned next, flip_answer *answer);

#endif
