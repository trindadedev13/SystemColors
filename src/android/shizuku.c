/* SPDX-License-Identifier: GPL-3.0-only */
/* Gets a shell from Shizuku through ShizukuProvider.java, in
 * java/dev/trindade/syscolors. */
#include "android/app.h"

#include "R.h"
#include "root/shell.h"

static JavaVM *vm;
static jclass provider;
static jmethodID open_shell;

/* what openShell() returns when there is no shell */
static const int errors[] = { R_string_error_shizuku_not_running,
                              R_string_error_shizuku_denied,
                              R_string_error_shizuku_failed };

static int call_open_shell(JNIEnv *env, int *in, int *out)
{
        jint values[2] = { 2, 0 };
        jintArray array =
                (*env)->CallStaticObjectMethod(env, provider, open_shell);
        jsize n = 0;

        if ((*env)->ExceptionCheck(env)) {
                (*env)->ExceptionDescribe(env);
                (*env)->ExceptionClear(env);
        } else if (array) {
                n = (*env)->GetArrayLength(env, array);
                (*env)->GetIntArrayRegion(env, array, 0, n < 2 ? n : 2, values);
        }
        if (n < 2)
                return errors[values[0]];
        *in = values[0];
        *out = values[1];
        return -1;
}

/* called from the worker thread of root/task.c */
static int open_from_worker(int *in, int *out)
{
        JNIEnv *env;
        int result;

        if ((*vm)->AttachCurrentThread(vm, &env, NULL) != JNI_OK)
                return R_string_error_shizuku_failed;
        result = call_open_shell(env, in, out);
        (*vm)->DetachCurrentThread(vm);
        return result;
}

/* A native thread's FindClass only sees Android's own classes, so this goes
 * through the class loader of the app. */
void shizuku_init(ANativeActivity *activity)
{
        JNIEnv *env;
        jclass context, loader_class, found;
        jobject loader;

        vm = activity->vm;
        if (provider ||
            (*vm)->GetEnv(vm, (void **)&env, JNI_VERSION_1_6) != JNI_OK ||
            (*env)->PushLocalFrame(env, 16) != 0)
                return;
        context = (*env)->GetObjectClass(env, activity->clazz);
        loader = (*env)->CallObjectMethod(
                env, activity->clazz,
                (*env)->GetMethodID(env, context, "getClassLoader",
                                    "()Ljava/lang/ClassLoader;"));
        loader_class = (*env)->GetObjectClass(env, loader);
        found = (*env)->CallObjectMethod(
                env, loader,
                (*env)->GetMethodID(env, loader_class, "loadClass",
                                    "(Ljava/lang/String;)Ljava/lang/Class;"),
                (*env)->NewStringUTF(env,
                                     "dev.trindade.syscolors.ShizukuProvider"));
        if (found)
                open_shell = (*env)->GetStaticMethodID(env, found, "openShell",
                                                       "()[I");
        if ((*env)->ExceptionCheck(env)) {
                (*env)->ExceptionDescribe(env);
                (*env)->ExceptionClear(env);
        } else {
                provider = (*env)->NewGlobalRef(env, found);
                shell_set_shizuku(open_from_worker);
        }
        (*env)->PopLocalFrame(env, NULL);
}
