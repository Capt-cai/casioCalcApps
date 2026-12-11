#include "solver.h"

static const struct {
    const char *label;
    ff_type core_type;
} types[] = {
    [FLIP_D]       = {"D", FF_D},
    [FLIP_T]       = {"T", FF_T},
    [FLIP_JK]      = {"JK", FF_JK},
    [FLIP_SR_HIGH] = {"SR (active high)", FF_SR},
    [FLIP_SR_LOW]  = {"SR (active low)", FF_SR},
};

const char *flip_label(flip_type type)
{
    return (unsigned)type < FLIP_TYPE_COUNT ? types[type].label : 0;
}

static unsigned invert_level(unsigned level)
{
    return level == FF_X ? FF_X : 1 - level;
}

bool flip_solve(flip_type type, unsigned q, unsigned next, flip_answer *answer)
{
    if(!answer || (unsigned)type >= FLIP_TYPE_COUNT) return false;
    ff_type core = types[type].core_type;
    ff_excitation excitation;
    if(!ff_get_excitation(core, q, next, &excitation)) return false;

    unsigned count = core == FF_SR || core == FF_JK ? 2 : 1;
    *answer = (flip_answer){
        .count = count,
        .pins = {ff_input_name(core, 0), count == 2 ? ff_input_name(core, 1) : 0},
        .values = {excitation.a, excitation.b},
    };
    if(type == FLIP_SR_LOW) {
        /* The core uses asserted-high inputs. Invert actual pin levels only. */
        answer->pins[0] = "/S";
        answer->pins[1] = "/R";
        answer->values[0] = invert_level(excitation.a);
        answer->values[1] = invert_level(excitation.b);
    }
    return true;
}
