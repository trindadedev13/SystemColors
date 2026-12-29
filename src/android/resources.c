/* Reads res/values/strings.xml and the configuration. */
#include <android/configuration.h>
#include <android/log.h>

#include "android/app.h"
#include "strings.h"

/* same as getString(getIdentifier(name, "string", getPackageName())) */
static void load_string(JNIEnv *env, jobject resources, jstring package,
                        jmethodID get_id, jmethodID get_string, int id)
{
        jstring name = (*env)->NewStringUTF(env, R_string_names[id]);
        jstring type = (*env)->NewStringUTF(env, "string");
        jint res = (*env)->CallIntMethod(env, resources, get_id, name, type,
                                         package);

        if (res != 0) {
                jstring value = (*env)->CallObjectMethod(env, resources,
                                                         get_string, res);

                if (value) {
                        const char *text =
                                (*env)->GetStringUTFChars(env, value, NULL);

                        if (text) {
                                strings_set(id, text);
                                (*env)->ReleaseStringUTFChars(env, value, text);
                        }
                }
        }
        if ((*env)->ExceptionCheck(env)) {
                (*env)->ExceptionDescribe(env);
                (*env)->ExceptionClear(env);
        }
}

void resources_load_strings(ANativeActivity *activity)
{
        jobject context = activity->clazz; /* despite the name, the instance */
        JNIEnv *env;
        jclass context_class, resources_class;
        jobject resources, package;
        jmethodID get_id, get_string;
        int i;

        if ((*activity->vm)
                    ->GetEnv(activity->vm, (void **)&env, JNI_VERSION_1_6) !=
            JNI_OK)
                return;
        if ((*env)->PushLocalFrame(env, 16) != 0)
                return;
        context_class = (*env)->GetObjectClass(env, context);
        resources = (*env)->CallObjectMethod(
                env, context,
                (*env)->GetMethodID(env, context_class, "getResources",
                                    "()Landroid/content/res/Resources;"));
        package = (*env)->CallObjectMethod(
                env, context,
                (*env)->GetMethodID(env, context_class, "getPackageName",
                                    "()Ljava/lang/String;"));
        resources_class = (*env)->GetObjectClass(env, resources);
        get_id = (*env)->GetMethodID(
                env, resources_class, "getIdentifier",
                "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)I");
        get_string = (*env)->GetMethodID(env, resources_class, "getString",
                                         "(I)Ljava/lang/String;");

        for (i = 0; i < R_string_count; ++i) {
                if ((*env)->PushLocalFrame(env, 8) != 0)
                        break;
                load_string(env, resources, package, get_id, get_string, i);
                (*env)->PopLocalFrame(env, NULL);
        }
        (*env)->PopLocalFrame(env, NULL);
}

float resources_read_config(ANativeActivity *activity, bool *dark)
{
        AConfiguration *config = AConfiguration_new();
        int32_t dpi;

        AConfiguration_fromAssetManager(config, activity->assetManager);
        dpi = AConfiguration_getDensity(config);
        *dark = AConfiguration_getUiModeNight(config) ==
                ACONFIGURATION_UI_MODE_NIGHT_YES;
        AConfiguration_delete(config);
        if (dpi <= 0 || dpi >= ACONFIGURATION_DENSITY_ANY)
                dpi = 420;
        return (float)dpi / 160;
}
