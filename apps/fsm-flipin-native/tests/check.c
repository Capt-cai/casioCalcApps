#include "fsm.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static fsm_model model;
static fsm_moore_model moore;
static unsigned checks;

static bool ends_in(const char *text, unsigned length, const char *tail, unsigned size)
{
    return length >= size && memcmp(text + length - size, tail, size) == 0;
}

static void check_moore_graph(void)
{
    fsm_to_moore(&model, &moore);
    assert(moore.count <= 2 * model.count);
    assert(moore.states[0].prefix_index == 0 && moore.states[0].z == 0);
    bool seen[FSM_MAX_STATES][2] = {{false}};
    bool reached[FSM_MAX_MOORE_STATES] = {true};
    for(unsigned i = 0; i < moore.count; i++) {
        const fsm_moore_state *state = &moore.states[i];
        assert(reached[i] && state->prefix_index < model.count && state->z < 2);
        assert(!seen[state->prefix_index][state->z]);
        seen[state->prefix_index][state->z] = true;
        for(unsigned bit = 0; bit < 2; bit++) {
            unsigned next = state->next[bit];
            assert(next < moore.count);
            reached[next] = true;
            fsm_edge edge = model.states[state->prefix_index].edge[bit];
            assert(moore.states[next].prefix_index == edge.next);
            assert(moore.states[next].z == edge.z);
        }
    }
}

static void check_streams(const char *const patterns[], unsigned count)
{
    assert(fsm_build(&model, patterns, count));
    check_moore_graph();
    for(unsigned value = 0; value < 256; value++) {
        char stream[8];
        unsigned state = 0, moore_index = 0;
        for(unsigned i = 0; i < 8; i++) {
            unsigned bit = (value >> (7 - i)) & 1u;
            stream[i] = (char)('0' + bit);

            unsigned best = 0;
            char expected[FSM_MAX_BITS] = "";
            bool z = false;
            for(unsigned p = 0; p < count; p++) {
                unsigned length = (unsigned)strlen(patterns[p]);
                z |= ends_in(stream, i + 1, patterns[p], length);
                for(unsigned size = best + 1; size < length && size <= i + 1; size++) {
                    if(ends_in(stream, i + 1, patterns[p], size)) {
                        memcpy(expected, patterns[p], size);
                        expected[size] = '\0';
                        best = size;
                    }
                }
            }

            fsm_edge edge = model.states[state].edge[bit];
            assert(edge.next < model.count);
            assert(edge.z == z);
            assert(strcmp(model.states[edge.next].prefix, expected) == 0);
            state = edge.next;
            moore_index = moore.states[moore_index].next[bit];
            assert(moore.states[moore_index].z == z);
            assert(strcmp(model.states[moore.states[moore_index].prefix_index].prefix,
                expected) == 0);
            checks++;
        }
    }
}

int main(void)
{
    const char *const sample[] = {"1001", "1111"};
    const char *const prefixes[] = {"", "1", "10", "100", "11", "111"};
    const fsm_edge expected[][2] = {
        {{0, 0}, {1, 0}}, {{2, 0}, {4, 0}}, {{3, 0}, {1, 0}},
        {{0, 0}, {1, 1}}, {{2, 0}, {5, 0}}, {{2, 0}, {5, 1}},
    };
    assert(fsm_build(&model, sample, 2));
    assert(model.count == 6);
    for(unsigned i = 0; i < 6; i++) {
        assert(strcmp(model.states[i].prefix, prefixes[i]) == 0);
        for(unsigned bit = 0; bit < 2; bit++) {
            assert(model.states[i].edge[bit].next == expected[i][bit].next);
            assert(model.states[i].edge[bit].z == expected[i][bit].z);
        }
    }
    check_streams(sample, 2);
    assert(moore.count == 8);
    const char *const ones[] = {"1111"};
    assert(fsm_build(&model, ones, 1));
    check_moore_graph();
    assert(moore.count == 5);
    assert(moore.states[3].z == 0 && moore.states[3].next[1] == 4);
    assert(moore.states[4].z == 1 && moore.states[4].next[1] == 4);
    const char *const nested[] = {"01", "010", "01"};
    check_streams(nested, 3);
    const char *const simultaneous[] = {"0", "00", "000"};
    check_streams(simultaneous, 3);

    const char *const small[] = {
        "0", "1", "00", "01", "10", "11",
        "000", "001", "010", "011", "100", "101", "110", "111",
    };
    for(unsigned i = 0; i < 14; i++) {
        check_streams(small + i, 1);
        for(unsigned j = i + 1; j < 14; j++) {
            const char *const pair[] = {small[i], small[j]};
            check_streams(pair, 2);
        }
    }
    assert(checks == 221184);

    char data[FSM_MAX_PATTERNS][FSM_MAX_BITS + 1];
    const char *wide[FSM_MAX_PATTERNS];
    for(unsigned i = 0; i < FSM_MAX_PATTERNS; i++) {
        strcpy(data[i], "0000010101010101");
        for(unsigned bit = 0; bit < 4; bit++) data[i][bit] += (i >> (3 - bit)) & 1u;
        wide[i] = data[i];
    }
    assert(fsm_build(&model, wide, FSM_MAX_PATTERNS));
    assert(model.count == 207);
    for(unsigned i = 0; i < model.count; i++) {
        assert(model.states[i].edge[0].next < model.count);
        assert(model.states[i].edge[1].next < model.count);
    }
    check_moore_graph();
    assert(moore.count == 211);

    char name[3];
    fsm_name(26, name);
    assert(strcmp(name, "AA") == 0);
    fsm_name(240, name);
    assert(strcmp(name, "IG") == 0);
    fsm_name(FSM_MAX_MOORE_STATES - 1, name);
    assert(strcmp(name, "RN") == 0);
    assert(!fsm_build(&model, sample, 0));
    assert(!fsm_build(&model, sample, FSM_MAX_PATTERNS + 1));
    assert(!fsm_build(&model, (const char *[]){"102"}, 1));
    assert(!fsm_build(&model, (const char *[]){""}, 1));
    assert(!fsm_build(&model, (const char *[]){"01010101010101010"}, 1));
    assert(model.count == 207);
    printf("PASS: 108 pattern sets, %u stream steps per mode, sample rows, "
        "207 Mealy / 211 Moore states, invalid inputs\n", checks);
}
