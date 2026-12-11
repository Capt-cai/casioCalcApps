#include "fsm.h"
#include <string.h>

_Static_assert(FSM_MAX_STATES <= UINT8_MAX + 1u, "Edge index must fit in uint8_t");
_Static_assert(FSM_MAX_MOORE_STATES <= 26u + 26u * 26u, "Names must fit in two letters");

static int find_prefix(const fsm_model *model, const char *prefix)
{
    for(unsigned i = 0; i < model->count; i++) {
        if(strcmp(model->states[i].prefix, prefix) == 0) return (int)i;
    }
    return -1;
}

bool fsm_build(fsm_model *model, const char *const patterns[], unsigned count)
{
    if(!model || !patterns || count < 1 || count > FSM_MAX_PATTERNS) return false;

    unsigned lengths[FSM_MAX_PATTERNS];
    for(unsigned i = 0; i < count; i++) {
        const char *pattern = patterns[i];
        if(!pattern) return false;
        size_t length = strspn(pattern, "01");
        if(!length || length > FSM_MAX_BITS || pattern[length]) return false;
        lengths[i] = (unsigned)length;
    }

    model->count = 1;
    model->states[0].prefix[0] = '\0';
    for(unsigned i = 0; i < count; i++) {
        char prefix[FSM_MAX_BITS];
        for(unsigned length = 1; length < lengths[i]; length++) {
            memcpy(prefix, patterns[i], length);
            prefix[length] = '\0';
            if(find_prefix(model, prefix) < 0) {
                strcpy(model->states[model->count++].prefix, prefix);
            }
        }
    }

    for(unsigned i = 0; i < model->count; i++) {
        fsm_state *state = &model->states[i];
        unsigned length = (unsigned)strlen(state->prefix) + 1;
        char candidate[FSM_MAX_BITS + 1];
        strcpy(candidate, state->prefix);
        candidate[length] = '\0';
        for(unsigned bit = 0; bit < 2; bit++) {
            candidate[length - 1] = '0' + (char)bit;
            fsm_edge *edge = &state->edge[bit];
            edge->z = 0;
            for(unsigned p = 0; p < count; p++) {
                unsigned len = lengths[p];
                if(len <= length && strcmp(candidate + length - len, patterns[p]) == 0) {
                    edge->z = 1;
                    break;
                }
            }

            /* Try longest suffix first. The empty state always matches. */
            const char *suffix = candidate;
            int next = find_prefix(model, suffix);
            while(next < 0) next = find_prefix(model, ++suffix);
            edge->next = (uint8_t)next;
        }
    }
    return true;
}

void fsm_to_moore(const fsm_model *mealy, fsm_moore_model *moore)
{
    /* Map each reachable (prefix, output) pair to its state index plus one. */
    uint16_t indexes[FSM_MAX_STATES][2] = {{1, 0}};
    moore->count = 1;
    moore->states[0] = (fsm_moore_state){0};

    /* Discover states from the initial state, following input 0 before 1. */
    for(unsigned i = 0; i < moore->count; i++) {
        fsm_moore_state *state = &moore->states[i];
        for(unsigned bit = 0; bit < 2; bit++) {
            fsm_edge edge = mealy->states[state->prefix_index].edge[bit];
            uint16_t *index = &indexes[edge.next][edge.z];
            if(!*index) {
                moore->states[moore->count++] = (fsm_moore_state){
                    .prefix_index = edge.next, .z = edge.z,
                };
                *index = (uint16_t)moore->count;
            }
            state->next[bit] = (uint16_t)(*index - 1);
        }
    }
}

void fsm_name(unsigned state, char name[3])
{
    unsigned pos = 0;
    if(state >= 26) name[pos++] = (char)('A' + state / 26 - 1);
    name[pos++] = (char)('A' + state % 26);
    name[pos] = '\0';
}
