#include "graph.h"
#include "tui.h"

#include <string.h>
#include <stdio.h>
#include <math.h>

/* ── Unicode box-drawing & block characters ────────────────────────── */
#define BOX_H    "\xe2\x94\x80"  /* ─ */
#define BOX_V    "\xe2\x94\x82"  /* │ */
#define BOX_TL   "\xe2\x94\x8c"  /* ┌ */
#define BOX_TR   "\xe2\x94\x90"  /* ┐ */
#define BOX_BL   "\xe2\x94\x94"  /* └ */
#define BOX_BR   "\xe2\x94\x98"  /* ┘ */
#define BOX_LT   "\xe2\x94\x9c"  /* ├ */
#define BOX_RT   "\xe2\x94\xa4"  /* ┤ */
#define BOX_BT   "\xe2\x94\xb4"  /* ┴ */
#define BOX_TT   "\xe2\x94\xac"  /* ┬ */

#define BLOCK_FULL "\xe2\x96\x88"  /* █ */
#define BLOCK_UP7  "\xe2\x96\x87"  /* ▇ */
#define BLOCK_UP6  "\xe2\x96\x86"  /* ▆ */
#define BLOCK_UP5  "\xe2\x96\x85"  /* ▅ */
#define BLOCK_UP4  "\xe2\x96\x84"  /* ▄ */
#define BLOCK_UP3  "\xe2\x96\x83"  /* ▃ */
#define BLOCK_UP2  "\xe2\x96\x82"  /* ▂ */
#define BLOCK_UP1  "\xe2\x96\x81"  /* ▁ */

#define DOT_EMPTY  "\xe2\x97\x8b"  /* ○ */
#define DOT_FILLED "\xe2\x97\x8f"  /* ● */
#define DASH_EM    "\xe2\x80\x94"  /* — */

static const char *bar_chars[] = {
    " ", BLOCK_UP1, BLOCK_UP2, BLOCK_UP3,
    BLOCK_UP4, BLOCK_UP5, BLOCK_UP6, BLOCK_UP7, BLOCK_FULL
};
#define BAR_LEVELS 8

/* ── Helpers ──────────────────────────────────────────────────────── */

/* Draw a horizontal line with box-drawing chars */
static void draw_hline(int row, int col, int width,
                       const char *l, const char *m, const char *r_end) {
    tui_move(row, col);
    tui_write(l);
    for (int i = 0; i < width - 2; i++) tui_write(m);
    tui_write(r_end);
}

/* Draw a box outline */
static void draw_box(int top, int left, int width, int height) {
    tui_write(TUI_GRAY);
    draw_hline(top, left, width, BOX_TL, BOX_H, BOX_TR);
    for (int r = 1; r < height - 1; r++) {
        tui_move(top + r, left);
        tui_write(BOX_V);
        tui_move(top + r, left + width - 1);
        tui_write(BOX_V);
    }
    draw_hline(top + height - 1, left, width, BOX_BL, BOX_H, BOX_BR);
    tui_write(TUI_RESET);
}

/* Print centered text on a row (plain width = number of visible chars) */
static void print_centered(int row, int screen_w, const char *pre,
                           const char *text, const char *post, int visible_len) {
    int col = (screen_w - visible_len) / 2;
    if (col < 1) col = 1;
    tui_move(row, col);
    tui_write(pre);
    tui_write(text);
    tui_write(post);
}

/* ── Main render ─────────────────────────────────────────────────── */

void graph_render_results(const TestResult *r) {
    int w, h;
    tui_get_size(&w, &h);

    /* Clear */
    for (int row = 1; row <= h; row++) {
        tui_move(row, 1);
        tui_write(TUI_CLEAR_LINE);
    }

    /* ── Title ──────────────────────────────────────────────────── */
    print_centered(2, w, TUI_BOLD TUI_YELLOW, "typewriter", TUI_RESET, 10);
    print_centered(3, w, TUI_GRAY, DASH_EM " results " DASH_EM, TUI_RESET, 13);

    /* ── Stat cards ─────────────────────────────────────────────── */
    /*  Three boxes side by side:  [  WPM  ] [  Raw  ] [  Acc  ]   */
    int card_w = 16;
    int gap    = 2;
    int total  = card_w * 3 + gap * 2;
    int card_left = (w - total) / 2;
    if (card_left < 2) card_left = 2;

    int card_top = 5;
    int card_h   = 5;

    /* Card 1 – WPM */
    {
        int cl = card_left;
        draw_box(card_top, cl, card_w, card_h);
        tui_print_at(card_top + 1, cl + (card_w - 3) / 2,
                     "%s%swpm%s", TUI_DIM, TUI_GRAY, TUI_RESET);
        char val[16]; snprintf(val, sizeof(val), "%.0f", r->wpm);
        int vl = (int)strlen(val);
        tui_print_at(card_top + 2, cl + (card_w - vl) / 2,
                     "%s%s%s%s", TUI_BOLD, TUI_YELLOW, val, TUI_RESET);
    }

    /* Card 2 – Raw WPM */
    {
        int cl = card_left + card_w + gap;
        draw_box(card_top, cl, card_w, card_h);
        tui_print_at(card_top + 1, cl + (card_w - 3) / 2,
                     "%s%sraw%s", TUI_DIM, TUI_GRAY, TUI_RESET);
        char val[16]; snprintf(val, sizeof(val), "%.0f", r->raw_wpm);
        int vl = (int)strlen(val);
        tui_print_at(card_top + 2, cl + (card_w - vl) / 2,
                     "%s%s%s%s", TUI_BOLD, TUI_CYAN, val, TUI_RESET);
    }

    /* Card 3 – Accuracy */
    {
        int cl = card_left + (card_w + gap) * 2;
        draw_box(card_top, cl, card_w, card_h);
        tui_print_at(card_top + 1, cl + (card_w - 3) / 2,
                     "%s%sacc%s", TUI_DIM, TUI_GRAY, TUI_RESET);
        char val[16]; snprintf(val, sizeof(val), "%.1f%%", r->accuracy);
        int vl = (int)strlen(val);
        const char *color = r->accuracy >= 95.0f ? TUI_GREEN :
                            r->accuracy >= 80.0f ? TUI_YELLOW : TUI_RED;
        tui_print_at(card_top + 2, cl + (card_w - vl) / 2,
                     "%s%s%s%s", TUI_BOLD, color, val, TUI_RESET);
    }

    /* ── Character & word breakdown ─────────────────────────────── */
    int detail_row = card_top + card_h + 1;
    {
        char line[256];
        snprintf(line, sizeof(line),
                 "%d correct  %d incorrect  %d extra  %d missed",
                 r->correct_chars, r->incorrect_chars,
                 r->extra_chars, r->missed_chars);
        int vlen = (int)strlen(line);
        int col = (w - vlen - 8) / 2;
        if (col < 2) col = 2;
        tui_print_at(detail_row, col,
                     "%schars  %s%d%s %s%d%s %s%d%s %s%d%s",
                     TUI_GRAY,
                     TUI_GREEN,  r->correct_chars,   TUI_GRAY,
                     TUI_RED,    r->incorrect_chars,  TUI_GRAY,
                     TUI_YELLOW, r->extra_chars,      TUI_GRAY,
                     TUI_DIM,    r->missed_chars,     TUI_RESET);

        int words_len = 30;
        col = (w - words_len) / 2;
        if (col < 2) col = 2;
        tui_print_at(detail_row + 1, col,
                     "%swords  %s%d%s correct  %s%d%s incorrect%s",
                     TUI_GRAY,
                     TUI_GREEN, r->correct_words,   TUI_GRAY,
                     TUI_RED,   r->incorrect_words,  TUI_GRAY,
                     TUI_RESET);
    }

    /* ── WPM-over-time bar chart ────────────────────────────────── */
    if (r->history_len >= 2) {
        int graph_top_row = detail_row + 3;

        /* Available space for graph */
        int avail_h = h - graph_top_row - 4;
        if (avail_h < 4)  avail_h = 4;
        if (avail_h > 14) avail_h = 14;
        int gh = avail_h;  /* graph rows (each row = 8 sub-levels via block chars) */

        int y_label_w = 5;  /* "120 " */
        int avail_w   = w - card_left * 2 - y_label_w - 1;
        if (avail_w < 10) avail_w = 10;
        int gw = avail_w;
        if (gw > r->history_len * 3) gw = r->history_len * 3;
        if (gw > 80) gw = 80;

        int gl = card_left + y_label_w;

        /* Y-axis range */
        float max_wpm = 20.0f;
        for (int i = 0; i < r->history_len; i++) {
            if (r->wpm_history[i]     > max_wpm) max_wpm = r->wpm_history[i];
            if (r->raw_wpm_history[i] > max_wpm) max_wpm = r->raw_wpm_history[i];
        }
        max_wpm = ceilf(max_wpm / 20.0f) * 20.0f;

        /* Resample data points into gw columns */
        float wpm_col[120], raw_col[120];
        for (int c = 0; c < gw && c < 120; c++) {
            /* Average data points that fall into this column */
            int i_start = c * r->history_len / gw;
            int i_end   = (c + 1) * r->history_len / gw;
            if (i_end <= i_start) i_end = i_start + 1;
            if (i_end > r->history_len) i_end = r->history_len;
            float sum_w = 0, sum_r = 0;
            int cnt = 0;
            for (int i = i_start; i < i_end; i++) {
                sum_w += r->wpm_history[i];
                sum_r += r->raw_wpm_history[i];
                cnt++;
            }
            wpm_col[c] = cnt > 0 ? sum_w / cnt : 0;
            raw_col[c] = cnt > 0 ? sum_r / cnt : 0;
        }

        /* Title */
        tui_print_at(graph_top_row - 1, card_left,
                     "%s%swpm over time%s", TUI_DIM, TUI_WHITE, TUI_RESET);

        /* Y-axis label + grid rows */
        int total_sub = gh * BAR_LEVELS;  /* total sub-cell levels */

        for (int row = 0; row < gh; row++) {
            int screen_row = graph_top_row + row;
            /* Y label at top, middle, bottom */
            float label_val = max_wpm * (1.0f - (float)row / (float)(gh));
            if (row == 0 || row == gh / 2) {
                tui_print_at(screen_row, card_left,
                             "%s%3.0f%s ", TUI_GRAY, label_val, TUI_RESET);
            } else {
                tui_print_at(screen_row, card_left, "    ");
            }

            /* Y-axis line */
            tui_move(screen_row, gl);
            tui_write(TUI_GRAY);
            tui_write(BOX_V);
            tui_write(TUI_RESET);

            /* Bar cells for this row */
            for (int c = 0; c < gw && c < 120; c++) {
                /* How many sub-levels this column fills */
                float wpm_frac = wpm_col[c] / max_wpm;
                float raw_frac = raw_col[c] / max_wpm;
                if (wpm_frac > 1.0f) wpm_frac = 1.0f;
                if (raw_frac > 1.0f) raw_frac = 1.0f;

                int wpm_sub = (int)(wpm_frac * total_sub + 0.5f);
                int raw_sub = (int)(raw_frac * total_sub + 0.5f);

                /* This row covers sub-levels: row_top .. row_bot */
                int row_top = total_sub - (row * BAR_LEVELS);
                int row_bot = row_top - BAR_LEVELS;

                /* WPM bar character */
                int wpm_fill = 0;
                if (wpm_sub >= row_top)
                    wpm_fill = BAR_LEVELS;
                else if (wpm_sub > row_bot)
                    wpm_fill = wpm_sub - row_bot;

                /* Raw bar character */
                int raw_fill = 0;
                if (raw_sub >= row_top)
                    raw_fill = BAR_LEVELS;
                else if (raw_sub > row_bot)
                    raw_fill = raw_sub - row_bot;

                tui_move(screen_row, gl + 1 + c);

                if (wpm_fill > 0) {
                    tui_write(TUI_YELLOW);
                    tui_write(bar_chars[wpm_fill]);
                    tui_write(TUI_RESET);
                } else if (raw_fill > 0) {
                    tui_write(TUI_GRAY);
                    tui_write(bar_chars[raw_fill]);
                    tui_write(TUI_RESET);
                }
                /* else leave blank */
            }
        }

        /* Bottom Y label */
        tui_print_at(graph_top_row + gh, card_left,
                     "%s  0%s ", TUI_GRAY, TUI_RESET);

        /* X-axis */
        int axis_row = graph_top_row + gh;
        tui_move(axis_row, gl);
        tui_write(TUI_GRAY);
        tui_write(BOX_BL);
        for (int c = 0; c < gw; c++) tui_write(BOX_H);
        tui_write(TUI_RESET);

        /* X-axis tick labels */
        tui_print_at(axis_row + 1, gl + 1,
                     "%s0s%s", TUI_GRAY, TUI_RESET);

        if (r->history_len > 4) {
            int mid = r->history_len / 2;
            char buf[16];
            snprintf(buf, sizeof(buf), "%ds", mid);
            int mid_col = gl + 1 + gw / 2 - (int)strlen(buf) / 2;
            tui_print_at(axis_row + 1, mid_col,
                         "%s%s%s", TUI_GRAY, buf, TUI_RESET);
        }
        {
            char buf[16];
            snprintf(buf, sizeof(buf), "%ds", r->history_len);
            int end_col = gl + gw - (int)strlen(buf) + 1;
            tui_print_at(axis_row + 1, end_col,
                         "%s%s%s", TUI_GRAY, buf, TUI_RESET);
        }

        /* Legend */
        tui_print_at(axis_row + 2, card_left,
                     "  %s%s%s wpm   %s%s%s raw",
                     TUI_YELLOW, BLOCK_FULL, TUI_RESET,
                     TUI_GRAY, BLOCK_FULL, TUI_RESET);
    }

    /* ── Footer ─────────────────────────────────────────────────── */
    print_centered(h - 1, w, TUI_GRAY,
                   "[tab] restart   [esc] menu", TUI_RESET, 26);

    tui_flush();
}
