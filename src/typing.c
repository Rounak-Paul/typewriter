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
                        int *out_correct_chars,   /* chars in fully correct words */
                        int *out_incorrect_chars,  /* wrong keystrokes */
                        int *out_extra_chars,      /* chars typed beyond word length */
                        int *out_missed_chars,     /* chars not typed in submitted words */
                        int *out_total_keystrokes) /* all keystrokes (for raw wpm) */
{
    /* Start with banked stats from recycled words */
    int correct_chars = t->banked_correct;
    int incorrect_chars = t->banked_incorrect;
    int extra = t->banked_extra;
    int missed = t->banked_missed;
    int total_keys = t->banked_total_keys;

    int last = t->current_word + 1;
    if (last > t->num_words) last = t->num_words;

    for (int i = 0; i < last; i++) {
        const Word *w = &t->words[i];
        int is_submitted = (i < t->current_word);

        int min_len = w->typed_len < w->target_len ? w->typed_len : w->target_len;

        /* Check if word is perfectly correct */
        int word_correct = (w->typed_len == w->target_len);
        for (int j = 0; j < min_len && word_correct; j++) {
            if (w->typed[j] != w->target[j])
                word_correct = 0;
        }

        /* Count individual char errors for accuracy */
        int word_misses = 0;
        for (int j = 0; j < min_len; j++) {
            if (w->typed[j] != w->target[j])
                word_misses++;
        }

        int word_extra = 0;
        if (w->typed_len > w->target_len)
            word_extra = w->typed_len - w->target_len;

        extra += word_extra;

        if (is_submitted && w->typed_len < w->target_len)
            missed += w->target_len - w->typed_len;

        /* MonkeyType WPM: only chars from fully correct submitted words */
        if (is_submitted && word_correct)
            correct_chars += w->target_len + 1; /* +1 for the space */

        incorrect_chars += word_misses + word_extra;

        /* Raw WPM: every keystroke */
        total_keys += w->typed_len;
        if (is_submitted)
            total_keys++; /* space */
    }

    if (out_correct_chars)    *out_correct_chars   = correct_chars;
    if (out_incorrect_chars)  *out_incorrect_chars  = incorrect_chars;
    if (out_extra_chars)      *out_extra_chars      = extra;
    if (out_missed_chars)     *out_missed_chars     = missed;
    if (out_total_keystrokes) *out_total_keystrokes = total_keys;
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

static void add_word(TypingTest *t) {
    if (t->num_words >= MAX_WORDS) return;
    Word *w = &t->words[t->num_words];
    const char *s = words_get_random();
    int len = (int)strlen(s);
    if (len > MAX_TYPED) len = MAX_TYPED;
    memcpy(w->target, s, len);
    w->target[len] = '\0';
    w->target_len  = len;
    w->typed_len   = 0;
    w->typed[0]    = '\0';
    t->num_words++;
}

/* Compute stats for a single submitted word and add to banked totals */
static void bank_word(TypingTest *t, const Word *w) {
    int min_len = w->typed_len < w->target_len ? w->typed_len : w->target_len;

    int word_correct = (w->typed_len == w->target_len);
    for (int j = 0; j < min_len && word_correct; j++) {
        if (w->typed[j] != w->target[j])
            word_correct = 0;
    }

    int misses = 0;
    for (int j = 0; j < min_len; j++) {
        if (w->typed[j] != w->target[j])
            misses++;
    }

    int word_extra = 0;
    if (w->typed_len > w->target_len)
        word_extra = w->typed_len - w->target_len;

    if (word_correct)
        t->banked_correct += w->target_len + 1;

    t->banked_incorrect += misses + word_extra;
    t->banked_extra     += word_extra;

    if (w->typed_len < w->target_len)
        t->banked_missed += w->target_len - w->typed_len;

    t->banked_total_keys += w->typed_len + 1; /* +1 for space */

    if (word_correct)
        t->banked_correct_words++;
    else if (w->typed_len > 0)
        t->banked_incorrect_words++;

    t->banked_word_count++;
}

/* Recycle: bank stats from old words, then shift buffer */
static void recycle_words(TypingTest *t) {
    if (t->current_word < 100) return;
    int shift = t->current_word - 10;

    /* Bank stats for all submitted words being shifted out */
    for (int i = 0; i < shift && i < t->current_word; i++)
        bank_word(t, &t->words[i]);

    int remaining = t->num_words - shift;
    memmove(t->words, t->words + shift, (size_t)remaining * sizeof(Word));
    t->num_words     -= shift;
    t->current_word  -= shift;
    t->scroll_word   -= shift;
    if (t->scroll_word < 0) t->scroll_word = 0;
}

static void ensure_words(TypingTest *t) {
    /* Keep at least 80 words ahead of cursor */
    if (t->num_words - t->current_word < 80) {
        recycle_words(t);
        while (t->num_words - t->current_word < 200 && t->num_words < MAX_WORDS)
            add_word(t);
    }
}

void typing_init(TypingTest *t, int duration_secs) {
    memset(t, 0, sizeof(*t));
    t->duration      = (double)duration_secs;
    t->visible_lines = 3;
    t->num_words     = 0;

    /* Pre-fill 200 words */
    while (t->num_words < 200)
        add_word(t);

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
            ensure_words(t);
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
    /* Current word should stay pinned to the 2nd visible line (index 1)
     * once typing has advanced past the first line, so the cursor never
     * drifts down to the last visible line before scrolling. */
    int pin_line = t->visible_lines > 1 ? 1 : 0;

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

        if (line <= pin_line) break;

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

    int total_keys = 0;
    count_stats(t, &r.correct_chars, &r.incorrect_chars,
                &r.extra_chars, &r.missed_chars, &total_keys);

    r.wpm     = calc_wpm(r.correct_chars, t->duration);
    r.raw_wpm = calc_wpm(total_keys, t->duration);

    /* Accuracy = correct keystrokes / total keystrokes */
    int correct_keys = total_keys - r.incorrect_chars;
    if (correct_keys < 0) correct_keys = 0;
    r.accuracy = total_keys > 0
               ? (float)correct_keys / (float)total_keys * 100.0f
               : 100.0f;

    int last = t->current_word + 1;
    if (last > t->num_words) last = t->num_words;

    /* Start with banked word counts */
    r.correct_words   = t->banked_correct_words;
    r.incorrect_words = t->banked_incorrect_words;
    r.total_words     = t->banked_word_count;

    /* Add words still in the buffer */
    for (int i = 0; i < last; i++) {
        const Word *w = &t->words[i];
        if (w->typed_len == w->target_len &&
            memcmp(w->typed, w->target, w->target_len) == 0)
            r.correct_words++;
        else if (w->typed_len > 0)
            r.incorrect_words++;
        r.total_words++;
    }

    r.wpm_history     = t->wpm_history;
    r.raw_wpm_history = t->raw_wpm_history;
    r.history_len     = t->history_len;
    r.duration        = t->duration;

    return r;
}
