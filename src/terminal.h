/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MPC_TERMINAL_H
#define MPC_TERMINAL_H
#include <stddef.h>
#include <sys/types.h>

enum { TERM_COLS=52, TERM_ROWS=18, TERM_HISTORY=256 };
enum term_action { TERM_ROTATE, TERM_DATA, TERM_SHIFT, TERM_PLAY, TERM_BACKSPACE, TERM_INTERRUPT };
struct term {
    char cell[TERM_ROWS][TERM_COLS];
    char history[TERM_HISTORY][TERM_COLS];
    unsigned history_next, history_count;
    unsigned live_history, clear_serial;
    int row, col, saved_row, saved_col;
    unsigned sel, shift, wrap, cursor;
    unsigned state, num, nparam, have_num, private_mode;
    unsigned param[10];
};
void term_init(struct term *t);
void term_feed(struct term *t, const void *buf, size_t len);
int term_input(struct term *t, enum term_action action, int delta);
const char *term_line(const struct term *t, int index);
int term_view_first(const struct term *t, int rows, unsigned fader);
char term_candidate(const struct term *t);

/* Starts the OS login program with no authentication-altering arguments.
 * The caller is responsible for closing the returned master and reaping pid.
 * No provisioned credentials are stored or used here. If no path is specified,
 * looks at the conventional system paths. */
int terminal_open_login(const char *path, pid_t *pid);
#endif
