/* SPDX-License-Identifier: GPL-3.0-only */
#include "root/access.h"

#include <stdbool.h>
#include <stdlib.h>

#include "R.h"
#include "root/shell.h"

#define ROOT_UID 0
#define SHELL_UID 2000

/* uid of the shell, or -1 */
static int shell_uid(int timeout_s)
{
        char out[256];

        return shell_run(timeout_s, out, sizeof out, "id -u") == 0 ? atoi(out) :
                                                                     -1;
}

static bool usable(int uid)
{
        return uid == ROOT_UID || uid == SHELL_UID;
}

static int open_su(progress_fn progress)
{
        shell_use(SHELL_SU);
        if (!shell_is_open())
                progress(R_string_status_asking_root);
        /* long timeout: the user may have to answer the root manager */
        return shell_uid(60);
}

static int open_shizuku(progress_fn progress)
{
        shell_use(SHELL_SHIZUKU);
        if (!shell_is_open())
                progress(R_string_status_asking_shizuku);
        return shell_uid(15);
}

enum access access_open(enum access_mode mode, progress_fn progress,
                        struct message *m)
{
        int uid = -1, error = R_string_error_root_denied;

        /* the one that worked before is still good */
        if (mode == ACCESS_MODE_AUTO && shell_is_open())
                uid = shell_uid(60);
        if (!usable(uid) && mode != ACCESS_MODE_SHIZUKU)
                uid = open_su(progress);
        if (!usable(uid) && mode != ACCESS_MODE_ROOT) {
                uid = open_shizuku(progress);
                error = shell_shizuku_error();
                if (error == -1)
                        error = R_string_error_shizuku_failed;
                if (mode == ACCESS_MODE_AUTO &&
                    error == R_string_error_shizuku_not_running)
                        error = R_string_error_no_access;
        }
        if (uid == ROOT_UID)
                return ACCESS_ROOT;
        if (uid == SHELL_UID)
                return ACCESS_SHELL;
        shell_use(SHELL_SU); /* closes what is not usable */
        message_fail(m, error, NULL);
        return ACCESS_NONE;
}
