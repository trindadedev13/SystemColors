#include "root/access.h"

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

enum access access_open(progress_fn progress, struct message *m)
{
        int uid, error;

        if (!shell_is_open()) {
                progress(R_string_status_asking_root);
                shell_use(SHELL_SU);
        }
        /* long timeout: the user may have to answer the root manager */
        uid = shell_uid(60);
        if (uid != ROOT_UID && uid != SHELL_UID) {
                progress(R_string_status_asking_shizuku);
                shell_use(SHELL_SHIZUKU);
                uid = shell_uid(15);
        }
        if (uid == ROOT_UID)
                return ACCESS_ROOT;
        if (uid == SHELL_UID)
                return ACCESS_SHELL;

        error = shell_shizuku_error();
        shell_use(SHELL_SU); /* where the next try begins */
        message_fail(m, error == -1 ? R_string_error_no_root : error, NULL);
        return ACCESS_NONE;
}
