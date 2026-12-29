/* SPDX-License-Identifier: GPL-3.0-only */
#include "root/message.h"

#include <stdio.h>

bool message_fail(struct message *m, int string_id, const char *arg)
{
        char *c;

        m->string_id = string_id;
        snprintf(m->arg, sizeof m->arg, "%.200s", arg ? arg : "");
        for (c = m->arg; *c; ++c)
                if ((unsigned char)*c < 32)
                        *c = ' ';
        return false;
}
