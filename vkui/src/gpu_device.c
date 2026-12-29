/* Instance, GPU, queue and surface format. */
#include "gpu.h"

#include <dlfcn.h>

static bool create_instance(struct vkui_gpu *vk, const struct vkui_surface *p)
{
        PFN_vkGetInstanceProcAddr gipa;
        PFN_vkCreateInstance vkCreateInstance;
        const char *extensions[] = { VK_KHR_SURFACE_EXTENSION_NAME,
                                     p->extension };
        const char *layer = "VK_LAYER_KHRONOS_validation";
        VkApplicationInfo app = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                                  .pEngineName = "VkUi",
                                  .apiVersion = VK_API_VERSION_1_0 };
        VkInstanceCreateInfo info = {
                .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
                .pApplicationInfo = &app,
                .enabledExtensionCount = 2,
                .ppEnabledExtensionNames = extensions,
                .enabledLayerCount = p->validate ? 1 : 0,
                .ppEnabledLayerNames = &layer
        };

        if (!vk->lib)
                vk->lib = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
        if (!vk->lib)
                vk->lib = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
        if (!vk->lib) {
                return vkui_gpu_fail(vk, "This device has no Vulkan", 0);
        }
        gipa = (PFN_vkGetInstanceProcAddr)dlsym(vk->lib,
                                                "vkGetInstanceProcAddr");
        vkCreateInstance =
                gipa ? (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance") :
                       NULL;
        if (!vkCreateInstance)
                return vkui_gpu_fail(vk, "vkGetInstanceProcAddr", 0);
        VK_TRY(vkCreateInstance(&info, NULL, &vk->instance),
               "vkCreateInstance");

#define LOAD(n)                                         \
        vk->n = (PFN_vk##n)gipa(vk->instance, "vk" #n); \
        if (!vk->n)                                     \
                return vkui_gpu_fail(vk, "vk" #n, 0);
        VK_INSTANCE_FUNCTIONS(LOAD)
#undef LOAD

        VK_TRY(p->create(vk->instance, gipa, p->arg, &vk->surface),
               "Surface creation");
        return true;
}

static bool create_device(struct vkui_gpu *vk)
{
        VkPhysicalDevice fis[8];
        uint32_t n = 8, i, j;
        float prio = 1;
        const char *extension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceQueueCreateInfo qi = {
                .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                .queueCount = 1,
                .pQueuePriorities = &prio
        };
        VkDeviceCreateInfo di = { .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                                  .queueCreateInfoCount = 1,
                                  .pQueueCreateInfos = &qi,
                                  .enabledExtensionCount = 1,
                                  .ppEnabledExtensionNames = &extension };
        VkResult r = vk->EnumeratePhysicalDevices(vk->instance, &n, fis);

        if (r != VK_SUCCESS && r != VK_INCOMPLETE)
                return vkui_gpu_fail(vk, "vkEnumeratePhysicalDevices", r);
        for (i = 0; i < n && !vk->gpu; ++i) {
                VkQueueFamilyProperties families[16];
                uint32_t nf = 16;
                vk->GetPhysicalDeviceQueueFamilyProperties(fis[i], &nf,
                                                           families);
                for (j = 0; j < nf; ++j) {
                        VkBool32 supported = VK_FALSE;
                        if (!(families[j].queueFlags & VK_QUEUE_GRAPHICS_BIT))
                                continue;
                        vk->GetPhysicalDeviceSurfaceSupportKHR(
                                fis[i], j, vk->surface, &supported);
                        if (supported) {
                                vk->gpu = fis[i];
                                vk->family = j;
                                break;
                        }
                }
        }
        if (!vk->gpu) {
                return vkui_gpu_fail(
                        vk, "No Vulkan GPU can draw to this screen", 0);
        }

        vk->GetPhysicalDeviceMemoryProperties(vk->gpu, &vk->mem);
        qi.queueFamilyIndex = vk->family;
        VK_TRY(vk->CreateDevice(vk->gpu, &di, NULL, &vk->dev),
               "vkCreateDevice");
#define LOAD(n)                                                     \
        vk->n = (PFN_vk##n)vk->GetDeviceProcAddr(vk->dev, "vk" #n); \
        if (!vk->n)                                                 \
                return vkui_gpu_fail(vk, "vk" #n, 0);
        VK_DEVICE_FUNCTIONS(LOAD)
#undef LOAD
        vk->GetDeviceQueue(vk->dev, vk->family, 0, &vk->queue);
        return true;
}

static bool pick_format(struct vkui_gpu *vk)
{
        VkSurfaceFormatKHR f[64];
        uint32_t n = 64, i;
        VkResult r = vk->GetPhysicalDeviceSurfaceFormatsKHR(vk->gpu,
                                                            vk->surface, &n, f);

        if ((r != VK_SUCCESS && r != VK_INCOMPLETE) || n == 0)
                return vkui_gpu_fail(vk, "vkGetPhysicalDeviceSurfaceFormatsKHR",
                                     r);
        vk->format = f[0];
        /* UNORM: colors are already sRGB and must reach the screen unchanged */
        for (i = 0; i < n; ++i) {
                if ((f[i].format == VK_FORMAT_R8G8B8A8_UNORM ||
                     f[i].format == VK_FORMAT_B8G8R8A8_UNORM) &&
                    f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                        vk->format = f[i];
                        break;
                }
        }
        return true;
}

bool vkui_gpu_open_device(struct vkui_gpu *vk, const struct vkui_surface *p)
{
        return create_instance(vk, p) && create_device(vk) && pick_format(vk);
}
