/* Instance, GPU, queue and surface format. */
#include "vk/vk_internal.h"

#include <dlfcn.h>

#define DEFINE(n) PFN_vk##n vk##n;
VK_INSTANCE_FUNCTIONS(DEFINE)
VK_DEVICE_FUNCTIONS(DEFINE)
#undef DEFINE

static void *lib;

static bool create_instance(const struct renderer_platform *p)
{
        PFN_vkGetInstanceProcAddr gipa;
        PFN_vkCreateInstance vkCreateInstance;
        const char *extensions[] = { VK_KHR_SURFACE_EXTENSION_NAME,
                                     p->extension };
        const char *layer = "VK_LAYER_KHRONOS_validation";
        VkApplicationInfo app = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                                  .pApplicationName = "oneui-cores",
                                  .apiVersion = VK_API_VERSION_1_0 };
        VkInstanceCreateInfo info = {
                .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
                .pApplicationInfo = &app,
                .enabledExtensionCount = 2,
                .ppEnabledExtensionNames = extensions,
                .enabledLayerCount = p->validate ? 1 : 0,
                .ppEnabledLayerNames = &layer
        };

        if (!lib)
                lib = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
        if (!lib)
                lib = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
        if (!lib) {
                return vk_fail("This device has no Vulkan", 0);
        }
        gipa = (PFN_vkGetInstanceProcAddr)dlsym(lib, "vkGetInstanceProcAddr");
        vkCreateInstance =
                gipa ? (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance") :
                       NULL;
        if (!vkCreateInstance)
                return vk_fail("vkGetInstanceProcAddr", 0);
        VK_TRY(vkCreateInstance(&info, NULL, &vk.instance), "vkCreateInstance");

#define LOAD(n)                                        \
        vk##n = (PFN_vk##n)gipa(vk.instance, "vk" #n); \
        if (!vk##n)                                    \
                return vk_fail("vk" #n, 0);
        VK_INSTANCE_FUNCTIONS(LOAD)
#undef LOAD

        VK_TRY(p->create_surface(vk.instance, gipa, p->arg, &vk.surface),
               "Surface creation");
        return true;
}

static bool create_device(void)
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
        VkResult r = vkEnumeratePhysicalDevices(vk.instance, &n, fis);

        if (r != VK_SUCCESS && r != VK_INCOMPLETE)
                return vk_fail("vkEnumeratePhysicalDevices", r);
        for (i = 0; i < n && !vk.gpu; ++i) {
                VkQueueFamilyProperties families[16];
                uint32_t nf = 16;
                vkGetPhysicalDeviceQueueFamilyProperties(fis[i], &nf, families);
                for (j = 0; j < nf; ++j) {
                        VkBool32 supported = VK_FALSE;
                        if (!(families[j].queueFlags & VK_QUEUE_GRAPHICS_BIT))
                                continue;
                        vkGetPhysicalDeviceSurfaceSupportKHR(
                                fis[i], j, vk.surface, &supported);
                        if (supported) {
                                vk.gpu = fis[i];
                                vk.family = j;
                                break;
                        }
                }
        }
        if (!vk.gpu) {
                return vk_fail("No Vulkan GPU can draw to this screen", 0);
        }

        vkGetPhysicalDeviceMemoryProperties(vk.gpu, &vk.mem);
        qi.queueFamilyIndex = vk.family;
        VK_TRY(vkCreateDevice(vk.gpu, &di, NULL, &vk.dev), "vkCreateDevice");
#define LOAD(n)                                                  \
        vk##n = (PFN_vk##n)vkGetDeviceProcAddr(vk.dev, "vk" #n); \
        if (!vk##n)                                              \
                return vk_fail("vk" #n, 0);
        VK_DEVICE_FUNCTIONS(LOAD)
#undef LOAD
        vkGetDeviceQueue(vk.dev, vk.family, 0, &vk.queue);
        return true;
}

static bool pick_format(void)
{
        VkSurfaceFormatKHR f[64];
        uint32_t n = 64, i;
        VkResult r =
                vkGetPhysicalDeviceSurfaceFormatsKHR(vk.gpu, vk.surface, &n, f);

        if ((r != VK_SUCCESS && r != VK_INCOMPLETE) || n == 0)
                return vk_fail("vkGetPhysicalDeviceSurfaceFormatsKHR", r);
        vk.format = f[0];
        /* UNORM: colors are already sRGB and must reach the screen unchanged */
        for (i = 0; i < n; ++i) {
                if ((f[i].format == VK_FORMAT_R8G8B8A8_UNORM ||
                     f[i].format == VK_FORMAT_B8G8R8A8_UNORM) &&
                    f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                        vk.format = f[i];
                        break;
                }
        }
        return true;
}

bool vk_open_device(const struct renderer_platform *p)
{
        return create_instance(p) && create_device() && pick_format();
}
