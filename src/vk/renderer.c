/* Minimal Vulkan 1.0 2D renderer: one pipeline, one texture (the glyph atlas)
 * and one triangle list per frame. */
#include "vk/vk_internal.h"

#include <stdio.h>
#include <string.h>

struct vk_state vk;
static char error_text[160];

const char *renderer_error(void)
{
        return error_text;
}

bool vk_fail(const char *what, VkResult r)
{
        snprintf(error_text, sizeof error_text, "%s failed (%d)", what, (int)r);
        return false;
}

bool renderer_init(const struct renderer_platform *p, const struct atlas *a)
{
        error_text[0] = '\0';
        vk.width = p->width;
        vk.height = p->height;
        if (vk_open_device(p) && vk_create_pipeline() && vk_create_commands() &&
            vk_create_atlas(a) && vk_create_swapchain())
                return true;
        renderer_shutdown();
        return false;
}

void renderer_shutdown(void)
{
        int i;

        /* nothing was created on the device until every function is loaded */
        if (vk.dev && vkCmdDraw) {
                vkDeviceWaitIdle(vk.dev);
                vk_destroy_images();
                vkDestroySwapchainKHR(vk.dev, vk.swapchain, NULL);
                for (i = 0; i < FRAMES_IN_FLIGHT; ++i) {
                        vk_destroy_buffer(&vk.vertices[i]);
                        vkDestroyFence(vk.dev, vk.fences[i], NULL);
                        vkDestroySemaphore(vk.dev, vk.acquired[i], NULL);
                }
                vkDestroyCommandPool(vk.dev, vk.cmd_pool, NULL);
                vkDestroyDescriptorPool(vk.dev, vk.dpool, NULL);
                vkDestroySampler(vk.dev, vk.sampler, NULL);
                vkDestroyImageView(vk.dev, vk.atlas_view, NULL);
                vkDestroyImage(vk.dev, vk.atlas, NULL);
                vkFreeMemory(vk.dev, vk.atlas_mem, NULL);
                vkDestroyPipeline(vk.dev, vk.pipeline, NULL);
                vkDestroyPipelineLayout(vk.dev, vk.layout, NULL);
                vkDestroyDescriptorSetLayout(vk.dev, vk.dsl, NULL);
                vkDestroyRenderPass(vk.dev, vk.render_pass, NULL);
                vkDestroyDevice(vk.dev, NULL);
        }
        if (vk.surface)
                vkDestroySurfaceKHR(vk.instance, vk.surface, NULL);
        if (vk.instance && vkDestroyInstance)
                vkDestroyInstance(vk.instance, NULL);
        memset(&vk, 0, sizeof vk);
}

void renderer_size(uint32_t *width, uint32_t *height)
{
        *width = vk.extent.width;
        *height = vk.extent.height;
}

void renderer_request_resize(void)
{
        vk.rebuild = true;
}

enum render_result renderer_draw(const struct vertex *vertices, size_t n,
                                 uint32_t background)
{
        unsigned q = vk.frame;
        VkCommandBuffer cmd = vk.cmds[q];
        VkPipelineStageFlags wait_stage =
                VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkClearValue clear = {
                .color = { .float32 = { (float)(background & 255) / 255.f,
                                        (float)(background >> 8 & 255) / 255.f,
                                        (float)(background >> 16 & 255) / 255.f,
                                        1.f } }
        };
        VkRenderPassBeginInfo rp = {
                .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
                .renderPass = vk.render_pass,
                .clearValueCount = 1,
                .pClearValues = &clear
        };
        VkSubmitInfo si = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
                            .waitSemaphoreCount = 1,
                            .pWaitSemaphores = &vk.acquired[q],
                            .pWaitDstStageMask = &wait_stage,
                            .commandBufferCount = 1,
                            .pCommandBuffers = &cmd,
                            .signalSemaphoreCount = 1 };
        VkPresentInfoKHR pi = { .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
                                .waitSemaphoreCount = 1,
                                .swapchainCount = 1,
                                .pSwapchains = &vk.swapchain };
        VkViewport viewport = { 0, 0, 0, 0, 0, 1 };
        VkDeviceSize zero = 0;
        float scale[2];
        uint32_t image;
        VkResult r;

        if (vk.rebuild)
                return vk_create_swapchain() ? RENDER_RETRY : RENDER_FAILED;

        vkWaitForFences(vk.dev, 1, &vk.fences[q], VK_TRUE, UINT64_MAX);
        r = vkAcquireNextImageKHR(vk.dev, vk.swapchain, UINT64_MAX,
                                  vk.acquired[q], VK_NULL_HANDLE, &image);
        if (r == VK_ERROR_OUT_OF_DATE_KHR)
                return vk_create_swapchain() ? RENDER_RETRY : RENDER_FAILED;
        /* SUBOPTIMAL is normal on rotated Android screens: still usable */
        if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) {
                vk_fail("vkAcquireNextImageKHR", r);
                return RENDER_FAILED;
        }

        if (n > MAX_VERTICES)
                n = MAX_VERTICES;
        memcpy(vk.vertices[q].ptr, vertices, n * sizeof *vertices);

        if (!vk_begin(cmd))
                return RENDER_FAILED;
        rp.framebuffer = vk.framebuffers[image];
        rp.renderArea.extent = vk.extent;
        viewport.width = (float)vk.extent.width;
        viewport.height = (float)vk.extent.height;
        scale[0] = 2.f / viewport.width;
        scale[1] = 2.f / viewport.height;
        vkCmdBeginRenderPass(cmd, &rp, VK_SUBPASS_CONTENTS_INLINE);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.layout,
                                0, 1, &vk.ds, 0, NULL);
        vkCmdSetViewport(cmd, 0, 1, &viewport);
        vkCmdSetScissor(cmd, 0, 1, &rp.renderArea);
        vkCmdPushConstants(cmd, vk.layout, VK_SHADER_STAGE_VERTEX_BIT, 0, 8,
                           scale);
        vkCmdBindVertexBuffers(cmd, 0, 1, &vk.vertices[q].buf, &zero);
        vkCmdDraw(cmd, (uint32_t)n, 1, 0, 0);
        vkCmdEndRenderPass(cmd);
        r = vkEndCommandBuffer(cmd);
        if (r == VK_SUCCESS) {
                vkResetFences(vk.dev, 1, &vk.fences[q]);
                si.pSignalSemaphores = &vk.rendered[image];
                r = vkQueueSubmit(vk.queue, 1, &si, vk.fences[q]);
        }
        if (r != VK_SUCCESS) {
                vk_fail("vkQueueSubmit", r);
                return RENDER_FAILED;
        }

        vk.frame = (q + 1) % FRAMES_IN_FLIGHT;
        vk.last_image = image;
        pi.pWaitSemaphores = &vk.rendered[image];
        pi.pImageIndices = &image;
        r = vkQueuePresentKHR(vk.queue, &pi);
        if (r == VK_ERROR_OUT_OF_DATE_KHR)
                return vk_create_swapchain() ? RENDER_RETRY : RENDER_FAILED;
        if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) {
                vk_fail("vkQueuePresentKHR", r);
                return RENDER_FAILED;
        }
        return RENDER_OK;
}
