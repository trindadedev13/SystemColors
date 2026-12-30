/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef TASK_H
#define TASK_H

#include <stdbool.h>
#include <stdint.h>

#include "material/scheme.h"
#include "root/access.h"

/* Runs the privileged work on its own thread and publishes the result. */

enum task { TASK_CHECK, TASK_APPLY, TASK_RESTORE };

/* What to apply. With ACCESS_ROOT the colors go exactly as they are; with
 * ACCESS_SHELL only the seed and the style are used. */
struct palette_request {
        int32_t colors[PALETTE_SIZE];
        bool gray; /* no color at all */
        uint32_t seed;
        enum palette_style style;
};

/* a copy of the state, for the UI to draw */
struct task_status {
        bool busy;
        bool ready; /* everything was checked */
        enum access access;
        bool one_ui; /* a Samsung: from the system, or found with the access */
        int android_sdk; /* only with ACCESS_SHELL */
        bool no_access; /* the last task found neither root nor Shizuku */
        bool failed; /* message is an error */
        bool has_backup;
        bool has_original; /* original came from the device */
        int32_t original[PALETTE_SIZE];
        struct message message;
};

/* fn is called from the worker whenever the state changes; NULL turns it off */
void task_set_listener(void (*fn)(void *), void *arg);
void task_get_status(struct task_status *);

/* for who can tell that it is One UI without any access */
void task_set_one_ui(bool);

/* for the next tasks */
void task_set_access_mode(enum access_mode);

/* does not block; false if another task is running. request: only TASK_APPLY */
bool task_start(enum task, const struct palette_request *);

#endif
