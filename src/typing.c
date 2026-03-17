#include "typing.h"
#include "words.h"
#include "tui.h"

#include <string.h>
#include <math.h>
#include <stdio.h>

/* ------------------------------------------------------------------ */
/*  Helpers                                                           */
/* ------------------------------------------------------------------ */

static void count_stats(const TypingTest *t,
                        int *out_correct, int *out_incorrect,
                        int *out_extra, int *out_missed,
                        int *out_total)
{
    int correct = 0, incorrect = 0, extra = 0, missed = 0, total = 0;
    int last = t->current_word + 1;
    if (last > t->num_words) last = t->num_words;

    for (int i = 0; i < last; i++) {
        const Word *w = &t->words[i];
        int min_len = w->typed_len < w->target_len ? w->typed_len : w->target_len;

        for (int j = 0; j < min_len; j++) {
            if (w->typed[j] == w->target[j])
                correct++;
            else
                incorrect++;
        }

        if (w->typed_len > w->target_len)
            extra += w->typed_len - w->target_len;

        /* Only count missed for words already submitted (past words) */
        if (i < t->current_word && w->typed_len < w->target_len)
            missed += w->target_len - w->typed_len;

        total += w->typed_len;

        /* Spaces between completed words count as correct chars */
        if (i < t->current_word) {
            correct++;
            total++;
        }
    }

    if (out_correct)   *out_correct   = correct;
    if (out_incorrect) *out_incorrect = incorrect;
    if (out_extra)     *out_extra     = extra;
    if (out_missed)    *out_missed    = missed;
    if (out_total)     *out_total     = total;
}

static float calc_wpm(int chars, double secs) {
    if (secs <= 0.0) return 0.0f;
    return (chars / 5.0f) / ((float)secs / 60.0f);
}

static double elapsed(const TypingTest *t) {
    if (!t->started) return 0.0;
    return tui_time() - t->start_time;
}

static double remaining(const TypingTest *t) {
    double r = t->duration - elapsed(t);
    return r > 0.0 ? r : 0.0;
}

/* ------------------------------------------------------------------ */
/*  Init                                                              */
/* ------------------------------------------------------------------ */

void typing_init(TypingTest *t, int duration_secs) {
    memset(t, 0, sizeof(*t));
    t->duration      = (double)duration_secs;
    t->visible_lines = 3;

    int count = duration_secs * 4;
    if (count > MAX_WORDS) count = MAX_WORDS;
    if (count < 20) count = 20;
    t->num_words = count;

    for (int i = 0; i < count; i++) {
        const char *w = words_get_random();
        int len = (int)strlen(w);
        if (len > MAX_TYPED) len = MAX_TYPED;
        memcpy(t->words[i].target, w, len);
        t->words[i].target[len] = '\0';
        t->words[i].target_len  = len;
        t->words[i].typed_len   = 0;
        t->words[i].typed[0]    = '\0';
    }

    tui_get_size(&t->term_width, &t->term_height);
    t->text_width = t->term_width - 10;
    if (t->text_width > 70) t->text_width = 70;
    if (t->text_width < 30) t->text_width = 30;
    t->text_left = (t->term_width - t->text_width) / 2;
    t->text_top  = t->term_height / 2 - 1;
}

/* ------------------------------------------------------------------ */
/*  Input                                                             */
/* ------------------------------------------------------------------ */

int typing_handle_key(TypingTest *t, int key) {
    if (t->finished) return 1;

    if (key == TUI_KEY_ESC || key == TUI_KEY_CTRL_C)
        return -1;

    if (key == TUI_KEY_TAB)
        return 2;

    /* Start timer on first real keystroke */
    if (!t->started && (key == TUI_KEY_BACKSPACE || key == TUI_KEY_CTRL_W ||
                        key == ' ' || (key >= 33 && key <= 126))) {
        t->started         = 1;
        t->start_time      = tui_time();
        t->last_sample_time = t->start_time;
    }

    Word *cw = &t->words[t->current_word];

    if (key == TUI_KEY_BACKSPACE) {
        if (cw->typed_len > 0) {
            cw->typed_len--;
            cw->typed[cw->typed_len] = '\0';
        } else if (t->current_word > 0) {
            /* Go back to previous word */
            t->current_word--;
        }
        return 0;
    }

    if (key == TUI_KEY_CTRL_W) {
        cw->typed_len = 0;
        cw->typed[0]  = '\0';
        return 0;
    }

    if (key == ' ') {
        /* Only advance if something was typed or at least one word completed */
        if (cw->typed_len > 0 || t->current_word > 0) {
            if (t->current_word < t->num_words - 1)
                t->current_word++;
        }
        return 0;
    }

    /* Printable character */
    if (key >= 33 && key <= 126) {
        if (cw->typed_len < MAX_TYPED - 1) {
            cw->typed[cw->typed_len] = (char)key;
            cw->typed_len++;
            cw->typed[cw->typed_len] = '\0';
        }
        return 0;
    }

    return 0;
}

/* ------------------------------------------------------------------ */
/*  Update (timer + WPM sampling)                                     */
/* ------------------------------------------------------------------ */

int typing_update(TypingTest *t) {
    if (!t->started || t->finished)
        return t->finished;

    double now = tui_time();
    double el  = now - t->start_time;

    /* Sample WPM every second */
    if (now - t->last_sample_time >= 1.0 && t->history_len < MAX_SAMPLES) {
        int correct, incorrect, extra, missed, total;
        count_stats(t, &correct, &incorrect, &extra, &missed, &total);

        t->wpm_history[t->history_len]     = calc_wpm(correct, el);
        t->raw_wpm_history[t->history_len] = calc_wpm(total, el);
        t->history_len++;
        t->last_sample_time = now;
    }

    if (el >= t->duration) {
        t->finished = 1;
        /* Final sample */
        if (t->history_len < MAX_SAMPLES) {
            int correct, incorrect, extra, missed, total;
            count_stats(t, &correct, &incorrect, &extra, &missed, &total);
            t->wpm_history[t->history_len]     = calc_wpm(correct, t->duration);
            t->raw_wpm_history[t->history_len] = calc_wpm(total, t->duration);
            t->history_len++;
        }
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/*  Scrolling / viewport                                              */
/* ------------------------------------------------------------------ */

static int word_display_len(const Word *w) {
    return w->typed_len > w->target_len ? w->typed_len : w->target_len;
}

static void update_scroll(TypingTest *t) {
    /* Count how many lines the current word is relative to scroll_word */
    for (;;) {
        int line = 0, x = 0;
        for (int i = t->scroll_word; i <= t->current_word && i < t->num_words; i++) {
            int wlen = word_display_len(&t->words[i]);
            if (x > 0 && x + wlen > t->text_width) {
                line++;
                x = 0;
            }
            x += wlen + 1;
        }

        if (line < t->visible_lines) break;

        /* Skip one line of words from the top */
        int sx = 0;
        int old_scroll = t->scroll_word;
        for (int i = t->scroll_word; i < t->num_words; i++) {
            int wlen = word_display_len(&t->words[i]);
            if (sx > 0 && sx + wlen > t->text_width) {
                t->scroll_word = i;
                break;
            }
            sx += wlen + 1;
            if (i == t->num_words - 1) {
                t->scroll_word = i;
            }
        }
        if (t->scroll_word == old_scroll) break; /* safety */
    }
}

/* ------------------------------------------------------------------ */
/*  Render                                                            */
/* ------------------------------------------------------------------ */

void typing_render(TypingTest *t) {
    int w, h;
    tui_get_size(&w, &h);
    t->term_width  = w;
    t->term_height = h;
    t->text_width  = w - 10;
    if (t->text_width > 70) t->text_width = 70;
    if (t->text_width < 30) t->text_width = 30;
    t->text_left = (w - t->text_width) / 2;
    t->text_top  = h / 2 - 1;

    /* Clear only our area by overwriting each row */
    for (int r = 1; r <= h; r++) {
        tui_move(r, 1);
        tui_write(TUI_CLEAR_LINE);
    }

    /* Title */
    tui_print_at(2, (w - 10) / 2, "%s%stypewriter%s", TUI_BOLD, TUI_YELLOW, TUI_RESET);

    /* Timer and live WPM */
    {
        int correct, incorrect, extra, missed, total;
        count_stats(t, &correct, &incorrect, &extra, &missed, &total);
        float wpm_val = calc_wpm(correct, elapsed(t));
        double rem = remaining(t);

        if (t->started) {
            tui_print_at(4, t->text_left, "%s%s%.0f%s",
                         TUI_BOLD, TUI_YELLOW, ceil(rem), TUI_RESET);

            char wbuf[32];
            snprintf(wbuf, sizeof(wbuf), "%.0f wpm", wpm_val);
            int wlen = (int)strlen(wbuf);
            tui_print_at(4, t->text_left + t->text_width - wlen,
                         "%s%s%s", TUI_CYAN, wbuf, TUI_RESET);
        } else {
            tui_print_at(4, t->text_left, "%s%s%d%s",
                         TUI_BOLD, TUI_YELLOW, (int)t->duration, TUI_RESET);
        }
    }

    /* Scroll viewport */
    update_scroll(t);

    /* Render words */
    int line = 0, x = 0;
    int top  = t->text_top;
    int left = t->text_left;

    for (int i = t->scroll_word; i < t->num_words && line < t->visible_lines; i++) {
        Word *word = &t->words[i];
        int wdl = word_display_len(word);

        /* Word wrap */
        if (x > 0 && x + wdl > t->text_width) {
            line++;
            x = 0;
            if (line >= t->visible_lines) break;
        }

        tui_move(top + line, left + x);

        int is_current = (i == t->current_word);
        int is_past    = (i < t->current_word);

        /* Render target characters */
        for (int j = 0; j < word->target_len; j++) {
            char ch[2] = { word->target[j], '\0' };

            if ((is_past && j < word->typed_len) ||
                (is_current && j < word->typed_len)) {
                /* Typed characters */
                if (word->typed[j] == word->target[j])
                    tui_write(TUI_WHITE);
                else
                    tui_write(TUI_RED);
                tui_write(ch);
                tui_write(TUI_RESET);
            } else if (is_past && j >= word->typed_len) {
                /* Missed characters on submitted word */
                tui_write(TUI_DIM);
                tui_write(TUI_RED);
                tui_write(ch);
                tui_write(TUI_RESET);
            } else if (is_current && j == word->typed_len) {
                /* Cursor position */
                tui_write(TUI_REVERSE);
                tui_write(ch);
                tui_write(TUI_RESET);
            } else {
                /* Not yet typed */
                tui_write(TUI_GRAY);
                tui_write(ch);
                tui_write(TUI_RESET);
            }
        }

        /* Render extra characters (typed beyond word length) */
        for (int j = word->target_len; j < word->typed_len; j++) {
            char ch[2] = { word->typed[j], '\0' };
            tui_write(TUI_BR_RED);
            tui_write(ch);
            tui_write(TUI_RESET);
        }

        /* Cursor after word when all target chars typed */
        if (is_current && word->typed_len >= word->target_len) {
            tui_write(TUI_REVERSE);
            tui_write(" ");
            tui_write(TUI_RESET);
        }

        x += wdl + 1;
    }

    /* Footer */
    tui_print_at(h - 2, (w - 32) / 2,
                 "%s[tab] restart   [esc] quit%s", TUI_GRAY, TUI_RESET);

    tui_flush();
}

/* ------------------------------------------------------------------ */
/*  Results                                                           */
/* ------------------------------------------------------------------ */

TestResult typing_get_result(TypingTest *t) {
    TestResult r;
    memset(&r, 0, sizeof(r));

    int total_typed = 0;
    count_stats(t, &r.correct_chars, &r.incorrect_chars,
                &r.extra_chars, &r.missed_chars, &total_typed);

    r.wpm     = calc_wpm(r.correct_chars, t->duration);
    r.raw_wpm = calc_wpm(total_typed, t->duration);

    int denom = r.correct_chars + r.incorrect_chars + r.extra_chars;
    r.accuracy = denom > 0 ? (float)r.correct_chars / (float)denom * 100.0f : 100.0f;

    int last = t->current_word + 1;
    if (last > t->num_words) last = t->num_words;
    r.total_words = last;

    for (int i = 0; i < last; i++) {
        const Word *w = &t->words[i];
        if (w->typed_len == w->target_len &&
            memcmp(w->typed, w->target, w->target_len) == 0)
            r.correct_words++;
        else if (w->typed_len > 0)
            r.incorrect_words++;
    }

    r.wpm_history     = t->wpm_history;
    r.raw_wpm_history = t->raw_wpm_history;
    r.history_len     = t->history_len;
    r.duration        = t->duration;

    return r;
}
