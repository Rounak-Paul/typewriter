#ifndef TYPING_H
#define TYPING_H

#define MAX_WORDS   2000
#define MAX_TYPED   30
#define MAX_SAMPLES 600

typedef struct {
    char target[MAX_TYPED + 1];
    char typed[MAX_TYPED + 1];
    int  target_len;
    int  typed_len;
} Word;

typedef struct {
    Word   words[MAX_WORDS];
    int    num_words;
    int    current_word;

    /* Timer */
    double start_time;
    double duration;
    int    started;
    int    finished;

    /* Banked stats from recycled words (survive buffer shifts) */
    int    banked_correct;     /* chars from fully correct words */
    int    banked_incorrect;   /* wrong keystrokes */
    int    banked_extra;       /* chars beyond word length */
    int    banked_missed;      /* chars not typed in submitted words */
    int    banked_total_keys;  /* all keystrokes */
    int    banked_correct_words;
    int    banked_incorrect_words;
    int    banked_word_count;  /* how many submitted words have been banked */

    /* Per-second WPM history for graphing */
    float  wpm_history[MAX_SAMPLES];
    float  raw_wpm_history[MAX_SAMPLES];
    int    history_len;
    double last_sample_time;

    /* Display layout */
    int    term_width;
    int    term_height;
    int    scroll_word;      /* First word visible on screen */
    int    text_width;       /* Width of the typing area */
    int    text_left;        /* Left margin */
    int    text_top;         /* Top row of typing area */
    int    visible_lines;    /* Number of visible lines of text */
} TypingTest;

typedef struct {
    float  wpm;
    float  raw_wpm;
    float  accuracy;
    int    correct_chars;
    int    incorrect_chars;
    int    extra_chars;
    int    missed_chars;
    int    correct_words;
    int    incorrect_words;
    int    total_words;
    float *wpm_history;
    float *raw_wpm_history;
    int    history_len;
    double duration;
} TestResult;

/* Initialise a new typing test with the given duration in seconds */
void typing_init(TypingTest *t, int duration_secs);

/* Process a keypress. Returns: 0 = continue, 1 = time up, 2 = restart, -1 = quit */
int typing_handle_key(TypingTest *t, int key);

/* Tick: sample WPM, check timer. Returns 1 when time is up */
int typing_update(TypingTest *t);

/* Draw the typing screen */
void typing_render(TypingTest *t);

/* Compute final results (call after test finishes) */
TestResult typing_get_result(TypingTest *t);

#endif
