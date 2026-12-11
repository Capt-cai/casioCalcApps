#include <gint/display.h>
#include <gint/keyboard.h>
#include "solver.h"

#define NAVY C_RGB(2, 5, 8)
#define PAPER C_RGB(31, 31, 29)
#define GOLD C_RGB(31, 27, 16)
#define GREEN C_RGB(2, 12, 10)
#define MINT C_RGB(25, 30, 27)

static const int shortcuts[] = {KEY_1, KEY_2, KEY_3, KEY_4, KEY_5};

static void frame(const char *title, const char *footer)
{
    dclear(PAPER);
    drect(0, 0, DWIDTH - 1, 29, NAVY);
    dtext(12, 8, C_WHITE, title);
    drect(0, 198, DWIDTH - 1, DHEIGHT - 1, NAVY);
    dtext(12, 205, C_WHITE, footer);
}

static void menu_row(int row, bool selected)
{
    if(selected) drect(12, 56 + row * 25, DWIDTH - 13, 78 + row * 25, GOLD);
}

static int select_row(int key, int selected, int count)
{
    if(key == KEY_UP) return (selected + count - 1) % count;
    if(key == KEY_DOWN) return (selected + 1) % count;
    return selected;
}

static int choose_type(int selected)
{
    for(;;) {
        frame("FlipIn  /  Flip-flop inputs", "1-5 or UP/DOWN + EXE     EXIT Close");
        dtext(12, 36, NAVY, "Select flip-flop type");
        for(int i = 0; i < FLIP_TYPE_COUNT; i++) {
            menu_row(i, i == selected);
            dprint(21, 61 + i * 25, NAVY, "%d   %s", i + 1, flip_label(i));
        }
        dupdate();

        int key = getkey().key;
        if(key == KEY_EXIT) return -1;
        if(key == KEY_EXE) return selected;
        for(int i = 0; i < FLIP_TYPE_COUNT; i++) {
            if(key == shortcuts[i]) return i;
        }
        selected = select_row(key, selected, FLIP_TYPE_COUNT);
    }
}

static int choose_transition(flip_type type, int selected)
{
    for(;;) {
        frame(flip_label(type), "1-4 or UP/DOWN + EXE     EXIT Types");
        dtext(12, 36, NAVY, "Select current Q -> next Q");
        for(int i = 0; i < 4; i++) {
            menu_row(i, i == selected);
            dprint(21, 61 + i * 25, NAVY, "%d   %d -> %d", i + 1, i / 2, i % 2);
        }
        dupdate();

        int key = getkey().key;
        if(key == KEY_EXIT) return -1;
        if(key == KEY_EXE) return selected;
        for(int i = 0; i < 4; i++) {
            if(key == shortcuts[i]) return i;
        }
        selected = select_row(key, selected, 4);
    }
}

static void show_result(flip_type type, unsigned q, unsigned next)
{
    flip_answer answer;
    if(!flip_solve(type, q, next, &answer)) return;

    frame(flip_label(type), "EXE or EXIT  Change transition");
    dprint(12, 43, NAVY, "Current Q = %u     ->     Next Q = %u", q, next);
    dtext(12, 74, GREEN, "Required inputs");

    bool has_x = false;
    for(unsigned i = 0; i < answer.count; i++) {
        int left = 12 + (int)i * 188;
        unsigned value = answer.values[i];
        drect(left, 96, left + 175, 145, MINT);
        dprint(left + 15, 115, GREEN, "%s  =  %c",
            answer.pins[i], value == FF_X ? 'X' : (int)('0' + value));
        has_x |= value == FF_X;
    }
    if(has_x) dtext(12, 155, GREEN, "X = either 0 or 1");
    if(type == FLIP_SR_LOW) dtext(12, 176, NAVY, "/S and /R are active at 0.");
    else dtext(12, 176, NAVY, "Apply at the active clock edge.");
    dupdate();

    for(;;) {
        int key = getkey().key;
        if(key == KEY_EXE || key == KEY_EXIT) return;
    }
}

int main(void)
{
    int selected_type = 0;
    for(;;) {
        int type = choose_type(selected_type);
        if(type < 0) return 0;
        selected_type = type;
        int selected_transition = 0;
        for(;;) {
            int transition = choose_transition(type, selected_transition);
            if(transition < 0) break;
            selected_transition = transition;
            show_result(type, transition / 2, transition % 2);
        }
    }
}
