/* SPDX-License-Identifier: GPL-3.0-only */
#include "theme/theme_store.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static char dir[400];
static struct theme themes[MAX_THEMES]; /* newest first */
static int count;

static void theme_path(char *buf, size_t cap, int id)
{
        snprintf(buf, cap, "%s/%d.theme", dir, id);
}

static int newest_first(const void *a, const void *b)
{
        return ((const struct theme *)b)->id - ((const struct theme *)a)->id;
}

void theme_store_open(const char *data_dir)
{
        struct dirent *e;
        DIR *d;

        count = 0;
        snprintf(dir, sizeof dir, "%s/themes", data_dir);
        mkdir(dir, 0700);
        d = opendir(dir);
        if (!d)
                return;
        while (count < MAX_THEMES && (e = readdir(d)) != NULL) {
                char path[512], name[32];
                int id = atoi(e->d_name);

                snprintf(name, sizeof name, "%d.theme", id);
                if (id <= 0 || strcmp(name, e->d_name) != 0)
                        continue;
                theme_path(path, sizeof path, id);
                if (theme_read(path, &themes[count]))
                        themes[count++].id = id;
        }
        closedir(d);
        qsort(themes, (size_t)count, sizeof *themes, newest_first);
}

int theme_store_count(void)
{
        return count;
}

const struct theme *theme_store_get(int index)
{
        return &themes[index];
}

static int find(int id)
{
        int i;

        for (i = 0; i < count; ++i)
                if (themes[i].id == id)
                        return i;
        return -1;
}

bool theme_store_save(struct theme *t)
{
        char path[512];
        int id = t->id, index = find(id);

        if (index < 0) {
                if (count == MAX_THEMES)
                        return false;
                id = count > 0 ? themes[0].id + 1 : 1;
        }
        theme_path(path, sizeof path, id);
        if (!theme_write(path, t))
                return false;

        if (index < 0) {
                memmove(themes + 1, themes, (size_t)count * sizeof *themes);
                ++count;
                index = 0;
        }
        t->id = id;
        themes[index] = *t;
        return true;
}

bool theme_store_delete(int id)
{
        char path[512];
        int index = find(id);

        if (index < 0)
                return false;
        theme_path(path, sizeof path, id);
        if (remove(path) != 0)
                return false;
        --count;
        memmove(themes + index, themes + index + 1,
                (size_t)(count - index) * sizeof *themes);
        return true;
}
