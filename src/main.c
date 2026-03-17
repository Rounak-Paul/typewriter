#define TUI_IMPLEMENTATION
#include "tui.h"

#include "typing.h"
#include "graph.h"
#include "words.h"

#include <stdlib.h>

typedef enum {
    STATE_MENU,
    STATE_TYPING,
    STATE_RESULTS
} AppState;

static const int durations[] = { 15, 30, 60 };
static int       menu_sel    = 1;  /* default: 30 s */

static void render_menu(void) {
    int w, h;
    tui_get_size(&w, &h);

    for (int r = 1; r <= h; r++) {
        tui_move(r, 1);
        tui_write(TUI_CLEAR_LINE);
    }

    int cy = h / 2 - 4;

    /* Logo */
    tui_print_at(cy, (w - 10) / 2,
                 "%s%stypewriter%s", TUI_BOLD, TUI_YELLOW, TUI_RESET);

    tui_print_at(cy + 2, (w - 19) / 2,
                 "%sa typing speed test%s", TUI_GRAY, TUI_RESET);

    /* Duration selector */
    tui_print_at(cy + 5, (w - 22) / 2,
                 "%sDuration:%s", TUI_BOLD, TUI_RESET);

    for (int i = 0; i < 3; i++) {
        char label[16];
        snprintf(label, sizeof(label), "%ds", durations[i]);
        int col = (w - 22) / 2 + 12 + i * 8;
        if (i == menu_sel)
            tui_print_at(cy + 5, col,
                         "%s%s[%s]%s", TUI_BOLD, TUI_YELLOW, label, TUI_RESET);
        else
            tui_print_at(cy + 5, col,
                         "%s %s %s", TUI_GRAY, label, TUI_RESET);
    }

    tui_print_at(cy + 8, (w - 44) / 2,
                 "%s[1/2/3] select   [enter] start   [esc] quit%s",
                 TUI_GRAY, TUI_RESET);

    tui_flush();
}

int main(void) {
    words_init();

    if (tui_init() != 0) {
        fprintf(stderr, "Failed to initialize terminal\n");
        return 1;
    }
    atexit(tui_cleanup);

    AppState   state = STATE_MENU;
    TypingTest test;
    TestResult result;
    int        running = 1;

    render_menu();

    while (running) {
        int key;

        switch (state) {

        case STATE_MENU:
            key = tui_read_key(100);
            if (key == TUI_KEY_NONE) break;

            if (key == TUI_KEY_ESC || key == TUI_KEY_CTRL_C || key == 'q') {
                running = 0;
            } else if (key == '1') {
                menu_sel = 0; render_menu();
            } else if (key == '2') {
                menu_sel = 1; render_menu();
            } else if (key == '3') {
                menu_sel = 2; render_menu();
            } else if (key == TUI_KEY_ENTER || key == TUI_KEY_NEWLINE) {
                typing_init(&test, durations[menu_sel]);
                state = STATE_TYPING;
                typing_render(&test);
            }
            break;

        case STATE_TYPING:
            key = tui_read_key(50);

            if (key != TUI_KEY_NONE) {
                int r = typing_handle_key(&test, key);
                if (r == -1) {
                    state = STATE_MENU;
                    render_menu();
                    break;
                }
                if (r == 2) {
                    typing_init(&test, durations[menu_sel]);
                    typing_render(&test);
                    break;
                }
            }

            if (typing_update(&test)) {
                result = typing_get_result(&test);
                state  = STATE_RESULTS;
                graph_render_results(&result);
                break;
            }

            typing_render(&test);
            break;

        case STATE_RESULTS:
            key = tui_read_key(100);
            if (key == TUI_KEY_NONE) break;

            if (key == TUI_KEY_ESC || key == TUI_KEY_CTRL_C || key == 'q') {
                state = STATE_MENU;
                render_menu();
            } else if (key == TUI_KEY_TAB) {
                typing_init(&test, durations[menu_sel]);
                state = STATE_TYPING;
                typing_render(&test);
            }
            break;
        }
    }

    return 0;
}
