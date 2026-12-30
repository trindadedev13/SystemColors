/* SPDX-License-Identifier: GPL-3.0-only */
/* root_tool TASK...: runs tasks as the app does, in the same process, and
 * prints the message of each one. TASK: check, restore, apply:COLOR,
 * custom, gray:COLOR, style:STYLE:COLOR or is_one_ui. use:auto, use:root and use:shizuku
 * choose the access of the next ones.
 * Without root it uses a fake Shizuku, if FAKE_SHIZUKU is set: "ok", "denied"
 * or "root". */
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "R.h"
#include "root/material.h"
#include "root/shell.h"
#include "root/task.h"

static int open_fake_shizuku(int *in, int *out)
{
        const char *mode = getenv("FAKE_SHIZUKU");
        int a[2], b[2];

        if (!mode)
                return R_string_error_shizuku_not_running;
        if (strcmp(mode, "denied") == 0)
                return R_string_error_shizuku_denied;
        if (pipe2(a, O_CLOEXEC) != 0 || pipe2(b, O_CLOEXEC) != 0)
                return R_string_error_shizuku_failed;
        if (fork() == 0) {
                dup2(a[0], 0);
                dup2(b[1], 1);
                setenv("FAKE_UID", strcmp(mode, "root") == 0 ? "0" : "2000", 1);
                unsetenv("FAKE_NO_ROOT");
                signal(SIGPIPE, SIG_DFL);
                execlp("sh", "sh", (char *)NULL);
                _exit(127);
        }
        close(a[0]);
        close(b[1]);
        *in = a[1];
        *out = b[0];
        return -1;
}

static struct task_status run(enum task t, const struct palette_request *r)
{
        struct task_status s;

        task_start(t, r);
        do {
                usleep(5000);
                task_get_status(&s);
        } while (s.busy);
        return s;
}

static struct task_status apply(const char *what)
{
        struct palette_request r = { .style = STYLE_CLASSIC };
        struct task_status s = run(TASK_CHECK, NULL);
        const char *color = strrchr(what, ':');
        char key[32];
        int i;

        if (!s.ready)
                return s;
        if (color)
                r.seed = (uint32_t)strtoul(color + 1, NULL, 16);
        if (sscanf(what, "style:%31[^:]", key) == 1)
                r.style = style_from_key(key);
        r.gray = strncmp(what, "gray", 4) == 0;
        if (strcmp(what, "custom") == 0) {
                /* 65 unrelated colors, neutrals included */
                for (i = 0; i < PALETTE_SIZE; ++i)
                        r.colors[i] = (int32_t)(0xff000000u |
                                                (uint32_t)i * 0x03a7c5u);
        } else {
                struct recipe recipe = { r.seed, r.style, SPEC_2021, false };

                scheme_generate(&recipe, s.original, r.colors);
        }
        return run(TASK_APPLY, &r);
}

int main(int argc, char **argv)
{
        struct task_status s = { .failed = true };
        int i;

        material_set_dir(getenv("DATA") ? getenv("DATA") : ".");
        shell_set_shizuku(open_fake_shizuku);
        for (i = 1; i < argc; ++i) {
                if (strncmp(argv[i], "use:", 4) == 0) {
                        task_set_access_mode(strcmp(argv[i], "use:root") == 0 ?
                                                     ACCESS_MODE_ROOT :
                                             strcmp(argv[i], "use:shizuku") ==
                                                             0 ?
                                                     ACCESS_MODE_SHIZUKU :
                                                     ACCESS_MODE_AUTO);
                        continue;
                }
                if (strcmp(argv[i], "is_one_ui") == 0) {
                        puts(run(TASK_CHECK, NULL).one_ui ? "yes" : "no");
                        continue;
                }
                if (strcmp(argv[i], "check") == 0)
                        s = run(TASK_CHECK, NULL);
                else if (strcmp(argv[i], "restore") == 0)
                        s = run(TASK_RESTORE, NULL);
                else
                        s = apply(argv[i]);
                printf("%s %s\n", R_string_names[s.message.string_id],
                       s.message.arg);
        }
        return s.failed;
}
