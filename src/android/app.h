#ifndef APP_H
#define APP_H

#include <android/native_activity.h>

/* Used on the UI thread of VkUi, which is attached to the JVM. */

/* resources.c */
void resources_load_strings(ANativeActivity *);

/* shizuku.c: once is enough */
void shizuku_init(ANativeActivity *);

#endif
