/* SPDX-License-Identifier: GPL-3.0-only */
#include "root/task.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "R.h"
#include "root/android_palette.h"
#include "root/material.h"
#include "root/overlay.h"
#include "root/shell.h"

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static struct task_status status;
static void (*listener)(void *);
static void *listener_arg;
static enum access_mode access_mode;

struct job {
        enum task task;
        enum access_mode mode;
        struct palette_request request;
};

void task_set_listener(void (*fn)(void *), void *arg)
{
        pthread_mutex_lock(&lock);
        listener = fn;
        listener_arg = arg;
        pthread_mutex_unlock(&lock);
}

void task_set_access_mode(enum access_mode mode)
{
        pthread_mutex_lock(&lock);
        access_mode = mode;
        pthread_mutex_unlock(&lock);
}

void task_set_one_ui(bool one_ui)
{
        pthread_mutex_lock(&lock);
        status.one_ui = one_ui;
        pthread_mutex_unlock(&lock);
}

void task_get_status(struct task_status *s)
{
        pthread_mutex_lock(&lock);
        *s = status;
        pthread_mutex_unlock(&lock);
}

/* call with the lock held */
static void set_message(bool failed, int string_id, const char *arg)
{
        status.failed = failed;
        status.message.string_id = string_id;
        strcpy(status.message.arg, arg);
        if (listener)
                listener(listener_arg);
}

static void show_progress(int string_id)
{
        pthread_mutex_lock(&lock);
        set_message(false, string_id, "");
        pthread_mutex_unlock(&lock);
}

static int success_message(enum task t, enum access access, bool has_backup)
{
        switch (t) {
        case TASK_APPLY:
                return access == ACCESS_ROOT ? R_string_status_applied :
                                               R_string_status_applied_shizuku;
        case TASK_RESTORE:
                return R_string_status_restored;
        default:
                return access == ACCESS_SHELL ? R_string_status_ready_shizuku :
                       has_backup             ? R_string_status_ready_backup :
                                                R_string_status_ready;
        }
}

static bool run_as_root(const struct job *job, struct message *m)
{
        const struct palette_request *r = &job->request;

        switch (job->task) {
        case TASK_APPLY:
                return overlay_apply(r->colors, r->gray, show_progress, m);
        case TASK_RESTORE:
                return overlay_restore(show_progress, m);
        default:
                return overlay_check(m);
        }
}

static bool run_as_root_elsewhere(const struct job *job, struct message *m)
{
        const struct palette_request *r = &job->request;

        switch (job->task) {
        case TASK_APPLY:
                return android_palette_apply(r->colors, r->seed, r->style,
                                             show_progress, m);
        case TASK_RESTORE:
                return android_palette_restore(show_progress, m);
        default:
                return true;
        }
}

static bool run_as_shell(const struct job *job, struct message *m)
{
        const struct palette_request *r = &job->request;

        if (job->task != TASK_CHECK)
                android_palette_hide(); /* one made with root */
        switch (job->task) {
        case TASK_APPLY:
                return material_apply(r->seed, r->style, show_progress, m);
        case TASK_RESTORE:
                return material_restore(show_progress, m);
        default:
                return true;
        }
}

static void *work(void *arg)
{
        struct job *job = arg;
        struct message m = { 0 };
        int32_t original[PALETTE_SIZE];
        bool ok = false, has_backup = false, has_original = false, open,
             one_ui = false;
        int sdk = 0;
        enum access access = access_open(job->mode, show_progress, &m);

        if (access != ACCESS_NONE)
                one_ui = overlay_is_one_ui();
        if (access == ACCESS_ROOT)
                ok = one_ui ? run_as_root(job, &m) :
                              run_as_root_elsewhere(job, &m);
        else if (access == ACCESS_SHELL)
                ok = run_as_shell(job, &m);

        open = access != ACCESS_NONE && shell_is_open();
        if (open && one_ui && access == ACCESS_ROOT) {
                has_backup = overlay_has_backup();
                has_original = overlay_read_original(original);
        } else if (open) {
                has_backup = material_has_backup();
                sdk = material_android_sdk();
        }

        pthread_mutex_lock(&lock);
        /* what worked with the other kind of access does not count */
        status.ready = open &&
                       (ok || (status.ready && status.access == access));
        status.access = open ? access : ACCESS_NONE;
        if (open) {
                status.one_ui = status.one_ui || one_ui;
                status.has_backup = has_backup;
                status.has_original = has_original;
                status.android_sdk = sdk;
                if (has_original)
                        memcpy(status.original, original, sizeof original);
        }
        status.no_access = access == ACCESS_NONE;
        status.busy = false;
        if (ok)
                set_message(false,
                            success_message(job->task, access, has_backup), "");
        else
                set_message(true, m.string_id, m.arg);
        pthread_mutex_unlock(&lock);
        free(job);
        return NULL;
}

bool task_start(enum task t, const struct palette_request *request)
{
        struct job *job;
        pthread_attr_t attr;
        pthread_t thread;
        bool started = false;

        pthread_mutex_lock(&lock);
        if (!status.busy && (job = calloc(1, sizeof *job)) != NULL) {
                if (!status.has_original)
                        palette_default(status.original);
                job->task = t;
                job->mode = access_mode;
                if (request)
                        job->request = *request;
                pthread_attr_init(&attr);
                pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
                started = pthread_create(&thread, &attr, work, job) == 0;
                pthread_attr_destroy(&attr);
                if (!started)
                        free(job);
                status.busy = started;
                status.no_access = false;
        }
        pthread_mutex_unlock(&lock);
        return started;
}
