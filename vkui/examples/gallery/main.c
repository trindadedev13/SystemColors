/* All that a NativeActivity needs. */
#include "gallery.h"
#include "vkui/android.h"

static const struct vkui_android_app app = { .log_tag = "vkui-gallery",
                                             .frame = gallery_frame,
                                             .back = gallery_back };

__attribute__((visibility("default"))) void
ANativeActivity_onCreate(ANativeActivity *activity, void *saved, size_t size)
{
        (void)saved;
        (void)size;
        vkui_android_run(activity, &app);
}
