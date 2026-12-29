/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ROOT_SHELL_H
#define ROOT_SHELL_H

#include <stdbool.h>
#include <stddef.h>

/* A single shell stays open and receives commands on its stdin, so the root
 * manager asks (and notifies) only once. Use from one thread at a time. */

enum shell_kind { SHELL_SU, SHELL_SHIZUKU };

/* Chooses how the next shell is opened. An open one of another kind is closed. */
void shell_use(enum shell_kind);

/* How to get a shell from Shizuku, which needs Java: see android/shizuku.c. It
 * stores its stdin and stdout, or returns a string id with what went wrong.
 * Success is -1. */
typedef int (*shizuku_opener)(int *in, int *out);
void shell_set_shizuku(shizuku_opener);
int shell_shizuku_error(void); /* string id from the last try, or -1 */

/* Runs cmd and returns its exit status, or -1 if the shell died or took longer
 * than timeout_s. stdout and stderr go to out (the middle is dropped if it does
 * not fit). */
int shell_run(int timeout_s, char *out, size_t cap, const char *cmd);

bool shell_is_open(void);

#endif
