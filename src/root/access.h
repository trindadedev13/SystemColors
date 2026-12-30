/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ACCESS_H
#define ACCESS_H

#include "root/message.h"

/* What the app is allowed to do. */
enum access {
        ACCESS_NONE,
        ACCESS_SHELL, /* Shizuku started by adb: only Material You, material.h */
        ACCESS_ROOT /* everything: overlay.h or android_palette.h */
};

/* Which ones to try. */
enum access_mode {
        ACCESS_MODE_AUTO, /* su and then Shizuku */
        ACCESS_MODE_ROOT, /* only su */
        ACCESS_MODE_SHIZUKU /* only Shizuku, which may be running as root */
};

/* Opens the shell, if the right one is not open yet. May ask the user for
 * permission and wait for the answer. */
enum access access_open(enum access_mode, progress_fn, struct message *);

#endif
