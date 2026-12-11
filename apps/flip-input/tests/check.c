#include "solver.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned next_state(flip_type type, unsigned q, unsigned a, unsigned b)
{
    switch(type) {
    case FLIP_D: return a;
    case FLIP_T: return q ^ a;
    case FLIP_JK: return q ? !b : a;
    case FLIP_SR_LOW: a ^= 1; b ^= 1; break;
    default: break;
    }
    if(a && b) return 2; /* Forbidden SR combination. */
    return (q || a) && !b;
}

int main(void)
{
    const char *pins[][2] = {
        {"D", NULL}, {"T", NULL}, {"J", "K"}, {"S", "R"}, {"/S", "/R"},
    };
    unsigned transitions = 0, assignments = 0;
    for(flip_type type = FLIP_D; type < FLIP_TYPE_COUNT; type++) {
        assert(flip_label(type));
        for(unsigned q = 0; q < 2; q++) {
            for(unsigned next = 0; next < 2; next++) {
                flip_answer answer;
                assert(flip_solve(type, q, next, &answer));
                assert(answer.count == (pins[type][1] ? 2u : 1u));
                for(unsigned i = 0; i < answer.count; i++) {
                    assert(strcmp(answer.pins[i], pins[type][i]) == 0);
                    assert(answer.values[i] <= FF_X);
                }

                unsigned allowed = 0;
                for(unsigned a = 0; a < 2; a++) {
                    for(unsigned b = 0; b < answer.count; b++) {
                        bool matches = (answer.values[0] == FF_X || answer.values[0] == a)
                            && (answer.count == 1 || answer.values[1] == FF_X
                                || answer.values[1] == b);
                        assert(matches == (next_state(type, q, a, b) == next));
                        allowed += matches;
                        assignments++;
                    }
                }
                assert(allowed > 0);
                transitions++;
            }
        }
    }
    flip_answer answer = {0};
    assert(!flip_solve((flip_type)-1, 0, 0, &answer));
    assert(!flip_solve(FLIP_TYPE_COUNT, 0, 0, &answer));
    assert(!flip_solve(FLIP_D, 2, 0, &answer));
    assert(!flip_solve(FLIP_D, 0, 2, &answer));
    assert(!flip_solve(FLIP_D, 0, 0, NULL));
    assert(answer.count == 0);
    assert(!flip_label(FLIP_TYPE_COUNT));
    printf("PASS: %u transitions, %u binary assignments, invalid arguments\n",
        transitions, assignments);
}
