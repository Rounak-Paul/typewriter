/*
 * tui.h - Header-only Terminal UI Library
 *
 * A minimal, zero-dependency TUI library using ANSI escape codes and POSIX termios.
 *
 * Usage:
 *   #define TUI_IMPLEMENTATION
 *   #include "tui.h"
 *
 * Define TUI_IMPLEMENTATION in exactly one C file before including this header.
 */
#ifndef TUI_H
#define TUI_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/time.h>

/* --- Style codes --- */
#define TUI_RESET       "\033[0m"
#define TUI_BOLD        "\033[1m"
#define TUI_DIM         "\033[2m"
#define TUI_UNDERLINE   "\033[4m"
#define TUI_REVERSE     "\033[7m"

/* --- Foreground colors --- */
#define TUI_BLACK       "\033[30m"
#define TUI_RED         "\033[31m"
#define TUI_GREEN       "\033[32m"
#define TUI_YELLOW      "\033[33m"
#define TUI_BLUE        "\033[34m"
#define TUI_MAGENTA     "\033[35m"
#define TUI_CYAN        "\033[36m"
#define TUI_WHITE       "\033[37m"
#define TUI_GRAY        "\033[90m"
#define TUI_BR_RED      "\033[91m"
#define TUI_BR_GREEN    "\033[92m"
#define TUI_BR_YELLOW   "\033[93m"
#define TUI_BR_CYAN     "\033[96m"

/* --- Background colors --- */
#define TUI_BG_RED      "\033[41m"
#define TUI_BG_DEFAULT  "\033[49m"

/* --- Key codes --- */
#define TUI_KEY_NONE      -1
#define TUI_KEY_ESC       27
#define TUI_KEY_TAB       9
#define TUI_KEY_ENTER     13
#define TUI_KEY_BACKSPACE 127
#define TUI_KEY_CTRL_W    23
#define TUI_KEY_CTRL_C    3
#define TUI_KEY_NEWLINE   10

/* --- Screen commands --- */
#define TUI_CLEAR         "\033[2J"
#define TUI_HOME          "\033[H"
#define TUI_HIDE_CURSOR   "\033[?25l"
#define TUI_SHOW_CURSOR   "\033[?25h"
#define TUI_CLEAR_LINE    "\033[2K"
#define TUI_ALT_SCREEN    "\033[?1049h"
#define TUI_MAIN_SCREEN   "\033[?1049l"

/* --- Function declarations --- */
int    tui_init(void);
void   tui_cleanup(void);
void   tui_get_size(int *width, int *height);
void   tui_clear(void);
void   tui_move(int row, int col);
void   tui_print_at(int row, int col, const char *fmt, ...);
int    tui_read_key(int timeout_ms);
double tui_time(void);
void   tui_flush(void);
void   tui_write(const char *s);

/* ========================================================================= */
#ifdef TUI_IMPLEMENTATION
/* ========================================================================= */

#include <stdarg.h>
#include <errno.h>

static struct termios tui__orig_termios;
static int tui__initialized = 0;

/* Output buffer for batched writes - reduces flicker */
#define TUI__BUF_SIZE (1 << 16)
static char tui__buffer[TUI__BUF_SIZE];
static int  tui__buf_len = 0;

static void tui__buf_append(const char *s, int len) {
    if (tui__buf_len + len >= TUI__BUF_SIZE) {
        write(STDOUT_FILENO, tui__buffer, tui__buf_len);
        tui__buf_len = 0;
    }
    if (len >= TUI__BUF_SIZE) {
        write(STDOUT_FILENO, s, len);
        return;
    }
    memcpy(tui__buffer + tui__buf_len, s, len);
    tui__buf_len += len;
}

void tui_flush(void) {
    if (tui__buf_len > 0) {
        write(STDOUT_FILENO, tui__buffer, tui__buf_len);
        tui__buf_len = 0;
    }
}

void tui_write(const char *s) {
    tui__buf_append(s, (int)strlen(s));
}

int tui_init(void) {
    if (tui__initialized) return 0;

    if (tcgetattr(STDIN_FILENO, &tui__orig_termios) == -1) return -1;

    struct termios raw = tui__orig_termios;
    raw.c_iflag &= ~(unsigned long)(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~(unsigned long)(OPOST);
    raw.c_cflag |= (unsigned long)(CS8);
    raw.c_lflag &= ~(unsigned long)(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN]  = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) return -1;

    tui_write(TUI_ALT_SCREEN);
    tui_write(TUI_HIDE_CURSOR);
    tui_write(TUI_CLEAR);
    tui_write(TUI_HOME);
    tui_flush();

    tui__initialized = 1;
    return 0;
}

void tui_cleanup(void) {
    if (!tui__initialized) return;

    tui_write(TUI_SHOW_CURSOR);
    tui_write(TUI_RESET);
    tui_write(TUI_MAIN_SCREEN);
    tui_flush();

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &tui__orig_termios);
    tui__initialized = 0;
}

void tui_get_size(int *width, int *height) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0) {
        *width  = 80;
        *height = 24;
    } else {
        *width  = ws.ws_col;
        *height = ws.ws_row;
    }
}

void tui_clear(void) {
    tui_write(TUI_CLEAR);
    tui_write(TUI_HOME);
}

void tui_move(int row, int col) {
    char buf[32];
    int n = snprintf(buf, sizeof(buf), "\033[%d;%dH", row, col);
    if (n > 0) tui__buf_append(buf, n);
}

void tui_print_at(int row, int col, const char *fmt, ...) {
    tui_move(row, col);
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    int len = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (len > 0 && len < (int)sizeof(buf)) {
        tui__buf_append(buf, len);
    }
}

int tui_read_key(int timeout_ms) {
    fd_set fds;
    struct timeval tv;

    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);

    if (timeout_ms >= 0) {
        tv.tv_sec  = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;
    }

    int ret;
    do {
        ret = select(STDIN_FILENO + 1, &fds, NULL, NULL,
                     timeout_ms >= 0 ? &tv : NULL);
    } while (ret == -1 && errno == EINTR);

    if (ret <= 0) return TUI_KEY_NONE;

    unsigned char c;
    if (read(STDIN_FILENO, &c, 1) != 1) return TUI_KEY_NONE;

    /* Consume escape sequences (arrow keys etc.) but return ESC */
    if (c == 27) {
        struct timeval esc_tv = { 0, 50000 };
        FD_ZERO(&fds);
        FD_SET(STDIN_FILENO, &fds);
        if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &esc_tv) > 0) {
            unsigned char seq[8];
            /* Drain the escape sequence */
            while (read(STDIN_FILENO, seq, 1) == 1) {
                FD_ZERO(&fds);
                FD_SET(STDIN_FILENO, &fds);
                esc_tv.tv_sec = 0;
                esc_tv.tv_usec = 10000;
                if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &esc_tv) <= 0)
                    break;
            }
        }
        return TUI_KEY_ESC;
    }

    return (int)c;
}

double tui_time(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (double)tv.tv_sec + (double)tv.tv_usec / 1000000.0;
}

/* ========================================================================= */
#endif /* TUI_IMPLEMENTATION */
/* ========================================================================= */
#endif /* TUI_H */
