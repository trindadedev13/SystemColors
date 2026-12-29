/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MESSAGE_H
#define MESSAGE_H

#include <stdbool.h>

/* what is going on or what went wrong; the text is a string resource */
struct message {
        int string_id;
        char arg[256]; /* value for %1$s, if the string has one */
};

/* called with each step of a task */
typedef void (*progress_fn)(int string_id);

/* Fills in the message and returns false. arg may be NULL. Control characters
 * become spaces, so command output can be used. */
bool message_fail(struct message *, int string_id, const char *arg);

#endif
