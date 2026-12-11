#include <gint/display.h>
#include <gint/keyboard.h>
#include <stdlib.h>
#include <string.h>
#include "fsm.h"

#define NAVY C_RGB(2, 5, 8)
#define PAPER C_RGB(31, 31, 29)
#define GOLD C_RGB(31, 27, 16)
#define GREEN C_RGB(2, 12, 10)
#define MINT C_RGB(25, 30, 27)
#define PAGE_ROWS 7u

int flipin_run(void);

static const int digit_keys[] = {
    KEY_0, KEY_1, KEY_2, KEY_3, KEY_4,
    KEY_5, KEY_6, KEY_7, KEY_8, KEY_9,
};

static void frame(const char *title, const char *footer)
{
    dclear(PAPER);
    drect(0, 0, DWIDTH - 1, 29, NAVY);
    dtext(12, 8, C_WHITE, title);
    drect(0, 198, DWIDTH - 1, DHEIGHT - 1, NAVY);
    dtext(12, 205, C_WHITE, footer);
}

static int choose_tool(const char *title, const char *first, const char *second,
    bool selected, const char *footer)
{
    for(;;) {
        frame(title, footer);
        int y = selected ? 105 : 64;
        drect(12, y - 5, 383, y + 21, GOLD);
        dtext(20, 64, NAVY, first);
        dtext(20, 105, NAVY, second);
        dupdate();

        int key = getkey().key;
        if(key == KEY_EXIT) return -1;
        if(key == KEY_1) return 0;
        if(key == KEY_2) return 1;
        if(key == KEY_EXE) return selected;
        if(key == KEY_UP || key == KEY_DOWN) selected = !selected;
    }
}

static void results(const fsm_model *model, const fsm_moore_model *moore)
{
    unsigned page = 0;
    unsigned count = moore ? moore->count : model->count;
    unsigned pages = (count + PAGE_ROWS - 1) / PAGE_ROWS;
    int right = moore ? 288 : 318;
    for(;;) {
        frame(moore ? "Moore FSM  /  Overlap" : "Mealy FSM  /  Overlap",
            "LEFT/RIGHT Page     EXIT Menu");
        dprint(268, 8, C_WHITE, "Page %u/%u", page + 1, pages);
        dtext(12, 37, NAVY, "State  Prefix");
        dtext(230, 37, NAVY, "w=0");
        dtext(right, 37, NAVY, "w=1");
        if(moore) dtext(352, 37, NAVY, "Z");
        for(unsigned row = 0; row < PAGE_ROWS; row++) {
            unsigned i = page * PAGE_ROWS + row;
            if(i >= count) break;
            fsm_moore_state const *m = moore ? &moore->states[i] : NULL;
            fsm_state const *s = &model->states[m ? m->prefix_index : i];
            char name[3], zero[3], one[3];
            fsm_name(i, name);
            fsm_name(m ? m->next[0] : s->edge[0].next, zero);
            fsm_name(m ? m->next[1] : s->edge[1].next, one);
            int y = 55 + 18 * (int)row;
            if(row % 2 == 0) drect(8, y - 2, 386, y + 14, C_RGB(28, 29, 28));
            dtext(12, y, NAVY, name);
            dtext(67, y, NAVY, s->prefix[0] ? s->prefix : "Empty");
            if(m) {
                dtext(230, y, NAVY, zero);
                dtext(right, y, NAVY, one);
                dprint(352, y, m->z ? GREEN : NAVY, "%u", (unsigned)m->z);
            }
            else {
                dprint(230, y, s->edge[0].z ? GREEN : NAVY, "%s/%u", zero, (unsigned)s->edge[0].z);
                dprint(right, y, s->edge[1].z ? GREEN : NAVY, "%s/%u", one, (unsigned)s->edge[1].z);
            }
        }
        dtext(12, 181, GREEN, moore ? "Initial: A     Z = output of this state"
            : "Initial: A     Cells: Next state / Z");
        dupdate();
        int key = getkey().key;
        if(key == KEY_EXIT) return;
        if(key == KEY_LEFT && page > 0) page--;
        if((key == KEY_RIGHT || key == KEY_EXE) && page + 1 < pages) page++;
    }
}

static void pattern_tool(bool use_moore)
{
    static fsm_model model;
    static fsm_moore_model moore;
    char entries[FSM_MAX_PATTERNS][FSM_MAX_BITS + 1] = {{0}};
    const char *patterns[FSM_MAX_PATTERNS];
    char count_text[3] = "";
    const char *error = "";
    unsigned count = 0;
    int field = -1;

    for(;;) {
        bool count_field = field < 0;
        char *entry = count_field ? count_text : entries[field];
        size_t length = strlen(entry);
        frame(use_moore ? "Moore Pattern Detection" : "FSM Pattern Detection",
            count_field ? "0-9 Enter     DEL Erase     EXE Next     EXIT Menu"
                        : "0/1 Enter     DEL Erase     EXE Next     EXIT Back");
        if(count_field) dtext(12, 48, NAVY, "Number of patterns (1-16)");
        else dprint(12, 48, NAVY, "Pattern %d of %u (1-16 bits)", field + 1, count);
        drect(12, 77, 383, 119, MINT);
        dprint(23, 91, NAVY, "%s_", entry);
        dtext(12, 134, C_RED, error);
        dupdate();

        int key = getkey().key;
        if(key == KEY_EXIT) {
            if(count_field) return;
            field--;
            error = "";
        }
        else if(key == KEY_DEL) {
            if(length > 0) entry[length - 1] = '\0';
            error = "";
        }
        else if(key == KEY_EXE) {
            if(count_field) {
                count = (unsigned)atoi(entry);
                if(count < 1 || count > FSM_MAX_PATTERNS) {
                    error = "Enter a count from 1 to 16.";
                    continue;
                }
            }
            else if(!length) {
                error = "Enter at least one bit.";
                continue;
            }
            field++;
            error = "";
            if(field == (int)count) {
                for(unsigned i = 0; i < count; i++) patterns[i] = entries[i];
                if(fsm_build(&model, patterns, count)) {
                    if(use_moore) fsm_to_moore(&model, &moore);
                    results(&model, use_moore ? &moore : NULL);
                }
                return;
            }
        }
        else {
            for(unsigned digit = 0; digit < 10; digit++) {
                if(key != digit_keys[digit]) continue;
                if(!count_field && digit > 1) error = "Use only 0 and 1.";
                else if(length == (count_field ? 2u : FSM_MAX_BITS)) {
                    error = count_field ? "Enter up to two digits." : "Maximum 16 bits.";
                }
                else {
                    entry[length] = '0' + (char)digit;
                    entry[length + 1] = '\0';
                    error = "";
                }
                break;
            }
        }
    }
}

int main(void)
{
    bool flip = false;
    for(;;) {
        int tool = choose_tool("FlipFSM", "1   FSM Pattern Detection", "2   FlipIn",
            flip, "1/2 or UP/DOWN + EXE     EXIT Close");
        if(tool < 0) return 0;
        flip = tool == 1;
        if(flip) flipin_run();
        else {
            int mode = choose_tool("FSM Pattern Detection", "1   Mealy", "2   Moore",
                false, "1/2 or UP/DOWN + EXE     EXIT Menu");
            if(mode >= 0) pattern_tool(mode == 1);
        }
    }
}
