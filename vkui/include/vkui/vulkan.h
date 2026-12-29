/* Connects a struct vkui to a Vulkan surface. libvulkan is loaded at runtime:
 * there is no need to link it, only to have its headers. */
#ifndef VKUI_VULKAN_H
#define VKUI_VULKAN_H

#include <vulkan/vulkan.h>

#include "vkui/vkui.h"

#ifdef __cplusplus
extern "C" {
#endif

struct vkui_surface {
        /* instance extension that it needs, for example
         * VK_KHR_ANDROID_SURFACE_EXTENSION_NAME */
        const char *extension;
        VkResult (*create)(VkInstance, PFN_vkGetInstanceProcAddr, void *arg,
                           VkSurfaceKHR *);
        void *arg; /* for create */
        /* only used if the surface does not know its size */
        uint32_t width, height;
        bool validate; /* turns the validation layers on */
        bool capture; /* allows vkui_capture() */
};

/* Creates the device and everything else. On failure the ui stays detached. */
bool vkui_attach(struct vkui *, const struct vkui_surface *);
/* Before the surface goes away. Does nothing if it is not attached. */
void vkui_detach(struct vkui *);
bool vkui_is_attached(const struct vkui *);

/* size of the surface, for struct vkui_frame */
void vkui_surface_size(const struct vkui *, uint32_t *width, uint32_t *height);
/* the surface may have another size now */
void vkui_surface_changed(struct vkui *);

enum vkui_result {
        VKUI_OK,
        VKUI_RETRY, /* the size may have changed: make the frame again */
        VKUI_FAILED /* detach and attach again */
};

/* Shows the last frame. */
enum vkui_result vkui_present(struct vkui *);

/* RGBA pixels of the last presented frame, or NULL; free() them. */
uint8_t *vkui_capture(struct vkui *, uint32_t *width, uint32_t *height);

#ifdef __cplusplus
}
#endif

#endif
