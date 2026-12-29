#include "vk/vk_internal.h"

bool vk_create_commands(void)
{
        VkCommandPoolCreateInfo pi = {
                .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
                .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
                .queueFamilyIndex = vk.family
        };
        VkCommandBufferAllocateInfo alloc = {
                .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
                .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
                .commandBufferCount = FRAMES_IN_FLIGHT
        };
        VkFenceCreateInfo fi = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
                                 .flags = VK_FENCE_CREATE_SIGNALED_BIT };
        VkSemaphoreCreateInfo si = {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO
        };
        int i;

        VK_TRY(vkCreateCommandPool(vk.dev, &pi, NULL, &vk.cmd_pool),
               "vkCreateCommandPool");
        alloc.commandPool = vk.cmd_pool;
        VK_TRY(vkAllocateCommandBuffers(vk.dev, &alloc, vk.cmds),
               "vkAllocateCommandBuffers");
        for (i = 0; i < FRAMES_IN_FLIGHT; ++i) {
                VK_TRY(vkCreateFence(vk.dev, &fi, NULL, &vk.fences[i]),
                       "vkCreateFence");
                VK_TRY(vkCreateSemaphore(vk.dev, &si, NULL, &vk.acquired[i]),
                       "vkCreateSemaphore");
                if (!vk_create_buffer(&vk.vertices[i],
                                      MAX_VERTICES * sizeof(struct vertex),
                                      VK_BUFFER_USAGE_VERTEX_BUFFER_BIT))
                        return false;
        }
        return true;
}

bool vk_begin(VkCommandBuffer cmd)
{
        VkCommandBufferBeginInfo bi = {
                .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
                .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
        };
        VK_TRY(vkBeginCommandBuffer(cmd, &bi), "vkBeginCommandBuffer");
        return true;
}

/* ends the command buffer, submits it and waits for the GPU */
bool vk_submit_and_wait(VkCommandBuffer cmd)
{
        VkSubmitInfo si = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
                            .commandBufferCount = 1,
                            .pCommandBuffers = &cmd };
        VK_TRY(vkEndCommandBuffer(cmd), "vkEndCommandBuffer");
        VK_TRY(vkQueueSubmit(vk.queue, 1, &si, VK_NULL_HANDLE),
               "vkQueueSubmit");
        VK_TRY(vkQueueWaitIdle(vk.queue), "vkQueueWaitIdle");
        return true;
}

void vk_image_barrier(VkCommandBuffer cmd, VkImage image, VkImageLayout from,
                      VkImageLayout to, VkPipelineStageFlags src_stage,
                      VkAccessFlags src_access, VkPipelineStageFlags dst_stage,
                      VkAccessFlags dst_access)
{
        VkImageMemoryBarrier b = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
                .srcAccessMask = src_access,
                .dstAccessMask = dst_access,
                .oldLayout = from,
                .newLayout = to,
                .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .image = image,
                .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }
        };
        vkCmdPipelineBarrier(cmd, src_stage, dst_stage, 0, 0, NULL, 0, NULL, 1,
                             &b);
}

VkImageView vk_create_view(VkImage image, VkFormat fmt)
{
        VkImageView o = VK_NULL_HANDLE;
        VkImageViewCreateInfo info = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                .image = image,
                .viewType = VK_IMAGE_VIEW_TYPE_2D,
                .format = fmt,
                .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }
        };
        if (vkCreateImageView(vk.dev, &info, NULL, &o) != VK_SUCCESS)
                return VK_NULL_HANDLE;
        return o;
}
