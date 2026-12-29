/* Reads the last frame back from the GPU. Tests only. */
#include "capture.h"

#include <stdlib.h>
#include <string.h>

#include "vk/vk_internal.h"

uint8_t *renderer_capture(uint32_t *width, uint32_t *height)
{
        struct gpu_buffer b = { 0 };
        VkBufferImageCopy cp = {
                .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
                .imageExtent = { vk.extent.width, vk.extent.height, 1 }
        };
        size_t i, size = (size_t)vk.extent.width * vk.extent.height * 4;
        VkCommandBuffer cmd = vk.cmds[vk.frame];
        uint8_t *pixels = NULL;

        vkDeviceWaitIdle(vk.dev);
        if (vk_create_buffer(&b, size, VK_BUFFER_USAGE_TRANSFER_DST_BIT) &&
            vk_begin(cmd)) {
                vk_image_barrier(cmd, vk.images[vk.last_image],
                                 VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                                 VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                 VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                 VK_ACCESS_MEMORY_WRITE_BIT,
                                 VK_PIPELINE_STAGE_TRANSFER_BIT,
                                 VK_ACCESS_TRANSFER_READ_BIT);
                vkCmdCopyImageToBuffer(cmd, vk.images[vk.last_image],
                                       VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                       b.buf, 1, &cp);
                vk_image_barrier(cmd, vk.images[vk.last_image],
                                 VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                 VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                                 VK_PIPELINE_STAGE_TRANSFER_BIT,
                                 VK_ACCESS_TRANSFER_READ_BIT,
                                 VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0);
                if (vk_submit_and_wait(cmd) &&
                    (pixels = malloc(size)) != NULL) {
                        memcpy(pixels, b.ptr, size);
                        if (vk.format.format == VK_FORMAT_B8G8R8A8_UNORM)
                                for (i = 0; i < size; i += 4) {
                                        uint8_t t = pixels[i];
                                        pixels[i] = pixels[i + 2];
                                        pixels[i + 2] = t;
                                }
                }
        }
        vk_destroy_buffer(&b);
        *width = vk.extent.width;
        *height = vk.extent.height;
        return pixels;
}
