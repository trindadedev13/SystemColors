#include "vk/vk_internal.h"

void vk_destroy_images(void)
{
        uint32_t i;
        for (i = 0; i < vk.image_count; ++i) {
                vkDestroyFramebuffer(vk.dev, vk.framebuffers[i], NULL);
                vkDestroyImageView(vk.dev, vk.views[i], NULL);
                vkDestroySemaphore(vk.dev, vk.rendered[i], NULL);
                vk.framebuffers[i] = VK_NULL_HANDLE;
                vk.views[i] = VK_NULL_HANDLE;
                vk.rendered[i] = VK_NULL_HANDLE;
        }
        vk.image_count = 0;
}

bool vk_create_swapchain(void)
{
        VkSurfaceCapabilitiesKHR caps;
        VkSwapchainCreateInfoKHR info = {
                .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
                .surface = vk.surface,
                .imageFormat = vk.format.format,
                .imageColorSpace = vk.format.colorSpace,
                .imageArrayLayers = 1,
                .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
                .presentMode = VK_PRESENT_MODE_FIFO_KHR,
                .clipped = VK_TRUE,
                .oldSwapchain = vk.swapchain
        };
        VkSemaphoreCreateInfo si = {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO
        };
        VkSwapchainKHR fresh = VK_NULL_HANDLE;
        VkResult r;
        uint32_t i, n;

        vkDeviceWaitIdle(vk.dev);
        VK_TRY(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vk.gpu, vk.surface,
                                                         &caps),
               "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");

        vk.extent = caps.currentExtent;
        if (vk.extent.width == UINT32_MAX) {
                vk.extent.width = vk.width;
                vk.extent.height = vk.height;
        }
        if (vk.extent.width == 0 || vk.extent.height == 0)
                return vk_fail("Window without size", 0);

        info.imageExtent = vk.extent;
        info.minImageCount = caps.minImageCount + 1;
        if (caps.maxImageCount && info.minImageCount > caps.maxImageCount)
                info.minImageCount = caps.maxImageCount;
        /* IDENTITY: Android rotates the image for us when needed */
        info.preTransform =
                caps.supportedTransforms &
                                VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR ?
                        VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR :
                        caps.currentTransform;
        info.compositeAlpha =
                caps.supportedCompositeAlpha &
                                VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR ?
                        VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR :
                        VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
#ifdef RENDERER_CAPTURE
        info.imageUsage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
#endif

        r = vkCreateSwapchainKHR(vk.dev, &info, NULL, &fresh);
        vk_destroy_images();
        vkDestroySwapchainKHR(vk.dev, vk.swapchain, NULL);
        vk.swapchain = fresh;
        VK_TRY(r, "vkCreateSwapchainKHR");

        VK_TRY(vkGetSwapchainImagesKHR(vk.dev, vk.swapchain, &n, NULL),
               "vkGetSwapchainImagesKHR");
        if (n > MAX_IMAGES)
                return vk_fail("Too many swapchain images", (VkResult)n);
        VK_TRY(vkGetSwapchainImagesKHR(vk.dev, vk.swapchain, &n, vk.images),
               "vkGetSwapchainImagesKHR");
        vk.image_count = n;

        for (i = 0; i < n; ++i) {
                VkFramebufferCreateInfo fi = {
                        .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
                        .renderPass = vk.render_pass,
                        .attachmentCount = 1,
                        .pAttachments = &vk.views[i],
                        .width = vk.extent.width,
                        .height = vk.extent.height,
                        .layers = 1
                };
                vk.views[i] = vk_create_view(vk.images[i], vk.format.format);
                if (!vk.views[i])
                        return vk_fail("vkCreateImageView", 0);
                VK_TRY(vkCreateFramebuffer(vk.dev, &fi, NULL,
                                           &vk.framebuffers[i]),
                       "vkCreateFramebuffer");
                VK_TRY(vkCreateSemaphore(vk.dev, &si, NULL, &vk.rendered[i]),
                       "vkCreateSemaphore");
        }
        vk.rebuild = false;
        return true;
}
