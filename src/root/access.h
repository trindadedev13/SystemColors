#ifndef ACCESS_H
#define ACCESS_H

#include "root/message.h"

/* What the app is allowed to do. */
enum access {
        ACCESS_NONE,
        ACCESS_SHELL, /* Shizuku started by adb: only Material You, material.h */
        ACCESS_ROOT /* everything: overlay.h */
};

/* Opens the shell, if it is not open yet: first with su and then with Shizuku.
 * May ask the user for permission and wait for the answer. */
enum access access_open(progress_fn, struct message *);

#endif
