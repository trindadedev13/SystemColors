/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "root/shell.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static enum shell_kind kind = SHELL_SU;
static pid_t su_pid = -1; /* SHELL_SU only */
static int shell_in = -1, shell_out = -1;
static shizuku_opener open_shizuku;
static int shizuku_error = -1;

static void shell_close(void)
{
        int i;

        if (shell_in >= 0)
                close(shell_in);
        if (shell_out >= 0)
                close(shell_out);
        shell_in = shell_out = -1;
        if (su_pid > 0) {
                /* su may already be root and ignore the signal; then it exits
                 * by itself, because its stdin was closed */
                kill(su_pid, SIGTERM);
                for (i = 0; i < 20 && waitpid(su_pid, NULL, WNOHANG) == 0; ++i)
                        usleep(10000);
        }
        su_pid = -1;
}

void shell_use(enum shell_kind k)
{
        if (k != kind)
                shell_close();
        kind = k;
}

void shell_set_shizuku(shizuku_opener fn)
{
        open_shizuku = fn;
}

int shell_shizuku_error(void)
{
        return shizuku_error;
}

static bool su_open(void)
{
        int in[2], out[2];

        if (pipe2(in, O_CLOEXEC) != 0)
                return false;
        if (pipe2(out, O_CLOEXEC) != 0) {
                close(in[0]);
                close(in[1]);
                return false;
        }

        su_pid = fork();
        if (su_pid == 0) {
                dup2(in[0], 0);
                dup2(out[1], 1);
                dup2(out[1], 2);
                signal(SIGPIPE, SIG_DFL);
                execlp("su", "su", (char *)NULL);
                execl("/system/bin/su", "su", (char *)NULL);
                execl("/debug_ramdisk/su", "su", (char *)NULL);
                execl("/data/adb/ksu/bin/su", "su", (char *)NULL);
                _exit(127);
        }
        close(in[0]);
        close(out[1]);
        shell_in = in[1];
        shell_out = out[0];
        if (su_pid < 0) {
                shell_close();
                return false;
        }
        return true;
}

bool shell_is_open(void)
{
        return shell_in >= 0;
}

static bool shell_open(void)
{
        if (shell_is_open())
                return true;
        /* a shell that closes early is an error of write(), not our end */
        signal(SIGPIPE, SIG_IGN);
        if (kind == SHELL_SU)
                return su_open();
        if (!open_shizuku)
                return false;
        shizuku_error = open_shizuku(&shell_in, &shell_out);
        return shizuku_error == -1;
}

static int64_t now_ms(void)
{
        struct timespec t;

        clock_gettime(CLOCK_MONOTONIC, &t);
        return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

static bool write_all(const char *p)
{
        size_t n = strlen(p);

        while (n > 0) {
                ssize_t w = write(shell_in, p, n);

                if (w < 0 && errno == EINTR)
                        continue;
                if (w <= 0)
                        return false;
                p += w;
                n -= (size_t)w;
        }
        return true;
}

static bool wait_output(int64_t deadline)
{
        for (;;) {
                struct pollfd fd = { shell_out, POLLIN, 0 };
                int64_t left = deadline - now_ms();
                int r = left > 0 ? poll(&fd, 1, (int)left) : 0;

                if (r >= 0 || errno != EINTR)
                        return r > 0;
        }
}

int shell_run(int timeout_s, char *out, size_t cap, const char *cmd)
{
        static unsigned serial;
        const size_t keep = 64; /* longer than the end mark */
        char mark[32], tail[96];
        int64_t deadline = now_ms() + timeout_s * 1000LL;
        size_t n = 0, mark_len;
        bool ok;

        out[0] = '\0';
        if (!shell_open())
                return -1;

        /* A subshell without stdin: "su 1000" inside cmd must not swallow the
         * commands that come later. The mark tells where the output ends. */
        mark_len = (size_t)snprintf(mark, sizeof mark, "\n@END%u ", ++serial);
        snprintf(tail, sizeof tail,
                 "\n) </dev/null 2>&1; echo \"\n@END%u $?\"\n", serial);
        ok = write_all("(\n") && write_all(cmd) && write_all(tail);

        while (ok && wait_output(deadline)) {
                char *end;
                ssize_t r;

                if (n + 1 >= cap) {
                        memmove(out + cap / 2, out + n - keep, keep);
                        n = cap / 2 + keep;
                }
                r = read(shell_out, out + n, cap - 1 - n);
                if (r < 0 && errno == EINTR)
                        continue;
                if (r <= 0)
                        break;
                n += (size_t)r;
                out[n] = '\0';

                end = strstr(out, mark);
                if (end && strchr(end + mark_len, '\n')) {
                        *end = '\0';
                        return atoi(end + mark_len);
                }
        }
        shell_close();
        return -1;
}
