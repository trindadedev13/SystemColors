/* SPDX-License-Identifier: GPL-3.0-only */
/* A Vulkan 1.0 2D renderer: one pipeline, one texture (the glyph atlas) and one
 * list of triangles per frame. */
#include "gpu.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool vulkui_gpu_fail(VulkUIGPU *vk, const char *what, VkResult r)
{
        snprintf(vk->error, sizeof((VulkUI *)0)->error, "%s failed (%d)", what,
                 (int)r);
        return false;
}

bool vulkui_attach(VulkUI *ui, const VulkUISurface *surface)
{
        VulkUIGPU *vk;

        vulkui_detach(ui);
        ui->error[0] = '\0';
        vk = ui->gpu = calloc(1, sizeof *vk);
        if (!vk) {
                strcpy(ui->error, "Out of memory");
                return false;
        }
        vk->error = ui->error;
        vk->width = surface->width;
        vk->height = surface->height;
        vk->capture = surface->capture;
        if (vulkui_gpu_open_device(vk, surface) &&
            vulkui_gpu_create_pipeline(vk) && vulkui_gpu_create_commands(vk) &&
            vulkui_gpu_create_atlas(vk, &ui->atlas) &&
            vulkui_gpu_create_swapchain(vk))
                return true;
        vulkui_detach(ui);
        return false;
}

void vulkui_detach(VulkUI *ui)
{
        VulkUIGPU *vk = ui->gpu;
        int i;

        if (!vk)
                return;
        /* nothing was created on the device until every function is loaded */
        if (vk->dev && vk->CmdDraw) {
                vk->DeviceWaitIdle(vk->dev);
                vulkui_gpu_destroy_images(vk);
                vk->DestroySwapchainKHR(vk->dev, vk->swapchain, NULL);
                for (i = 0; i < FRAMES_IN_FLIGHT; ++i) {
                        vulkui_gpu_destroy_buffer(vk, &vk->vertices[i]);
                        vk->DestroyFence(vk->dev, vk->fences[i], NULL);
                        vk->DestroySemaphore(vk->dev, vk->acquired[i], NULL);
                }
                vk->DestroyCommandPool(vk->dev, vk->cmd_pool, NULL);
                vk->DestroyDescriptorPool(vk->dev, vk->dpool, NULL);
                vk->DestroySampler(vk->dev, vk->sampler, NULL);
                vk->DestroyImageView(vk->dev, vk->atlas_view, NULL);
                vk->DestroyImage(vk->dev, vk->atlas, NULL);
                vk->FreeMemory(vk->dev, vk->atlas_mem, NULL);
                vk->DestroyPipeline(vk->dev, vk->pipeline, NULL);
                vk->DestroyPipelineLayout(vk->dev, vk->layout, NULL);
                vk->DestroyDescriptorSetLayout(vk->dev, vk->dsl, NULL);
                vk->DestroyRenderPass(vk->dev, vk->render_pass, NULL);
                vk->DestroyDevice(vk->dev, NULL);
        }
        if (vk->surface)
                vk->DestroySurfaceKHR(vk->instance, vk->surface, NULL);
        if (vk->instance && vk->DestroyInstance)
                vk->DestroyInstance(vk->instance, NULL);
        /* libvulkan stays loaded: some drivers crash when it is not */
        free(vk);
        ui->gpu = NULL;
}

bool vulkui_is_attached(const VulkUI *ui)
{
        return ui->gpu != NULL;
}

void vulkui_surface_size(const VulkUI *ui, uint32_t *width, uint32_t *height)
{
        *width = ui->gpu ? ui->gpu->extent.width : 0;
        *height = ui->gpu ? ui->gpu->extent.height : 0;
}

void vulkui_surface_changed(VulkUI *ui, uint32_t width, uint32_t height)
{
        if (!ui->gpu)
                return;
        ui->gpu->rebuild = true;
        if (width > 0 && height > 0) {
                ui->gpu->width = width;
                ui->gpu->height = height;
        }
}

/* copies the vertices to a buffer that the GPU is not using */
static bool upload(VulkUIGPU *vk, VulkUIBuffer *b, const VulkUI *ui)
{
        VkDeviceSize size = ui->vertex_count * sizeof *ui->vertices;

        if (size > b->size) {
                vulkui_gpu_destroy_buffer(vk, b);
                if (!vulkui_gpu_create_buffer(vk, b, size + size / 2,
                                              VK_BUFFER_USAGE_VERTEX_BUFFER_BIT))
                        return false;
        }
        if (size > 0)
                memcpy(b->ptr, ui->vertices, size);
        return true;
}

static VkRect2D scissor(const VulkUIGPU *vk, VulkUIRect r)
{
        float w = (float)vk->extent.width, h = (float)vk->extent.height;
        int32_t x0 = (int32_t)vulkui_clamp(floorf(r.x), 0, w);
        int32_t y0 = (int32_t)vulkui_clamp(floorf(r.y), 0, h);
        int32_t x1 = (int32_t)vulkui_clamp(ceilf(r.x + r.w), (float)x0, w);
        int32_t y1 = (int32_t)vulkui_clamp(ceilf(r.y + r.h), (float)y0, h);
        VkRect2D o = { { x0, y0 },
                       { (uint32_t)(x1 - x0), (uint32_t)(y1 - y0) } };

        return o;
}

static void record(VulkUIGPU *vk, VkCommandBuffer cmd, const VulkUI *ui)
{
        VkViewport viewport = { .width = (float)vk->extent.width,
                                .height = (float)vk->extent.height,
                                .maxDepth = 1 };
        float scale[2] = { 2.f / viewport.width, 2.f / viewport.height };
        VkDeviceSize zero = 0;
        size_t i;

        if (ui->vertex_count == 0)
                return;
        vk->CmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, vk->pipeline);
        vk->CmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                  vk->layout, 0, 1, &vk->ds, 0, NULL);
        vk->CmdSetViewport(cmd, 0, 1, &viewport);
        vk->CmdPushConstants(cmd, vk->layout, VK_SHADER_STAGE_VERTEX_BIT, 0,
                             sizeof scale, scale);
        vk->CmdBindVertexBuffers(cmd, 0, 1, &vk->vertices[vk->frame].buf,
                                 &zero);
        for (i = 0; i < ui->draw_count; ++i) {
                const VulkUIDraw *d = &ui->draws[i];
                VkRect2D area = scissor(vk, d->clip);

                if (d->count == 0 || area.extent.width == 0 ||
                    area.extent.height == 0)
                        continue;
                vk->CmdSetScissor(cmd, 0, 1, &area);
                vk->CmdDraw(cmd, d->count, 1, d->first, 0);
        }
}

static VulkUIResult rebuild(VulkUIGPU *vk)
{
        return vulkui_gpu_create_swapchain(vk) ? VULKUI_RETRY : VULKUI_FAILED;
}

static VulkUIResult fail(VulkUIGPU *vk, const char *what, VkResult r)
{
        vulkui_gpu_fail(vk, what, r);
        return VULKUI_FAILED;
}

static bool submit(VulkUIGPU *vk, const VulkUI *ui, uint32_t image)
{
        VkCommandBuffer cmd = vk->cmds[vk->frame];
        VkPipelineStageFlags wait_stage =
                VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VulkUIColor bg = ui->theme.background;
        VkClearValue clear = {
                .color = { .float32 = { (float)(bg & 255) / 255.f,
                                        (float)(bg >> 8 & 255) / 255.f,
                                        (float)(bg >> 16 & 255) / 255.f, 1.f } }
        };
        VkRenderPassBeginInfo rp = {
                .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
                .renderPass = vk->render_pass,
                .framebuffer = vk->framebuffers[image],
                .renderArea = { .extent = vk->extent },
                .clearValueCount = 1,
                .pClearValues = &clear
        };
        VkSubmitInfo si = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
                            .waitSemaphoreCount = 1,
                            .pWaitSemaphores = &vk->acquired[vk->frame],
                            .pWaitDstStageMask = &wait_stage,
                            .commandBufferCount = 1,
                            .pCommandBuffers = &cmd,
                            .signalSemaphoreCount = 1,
                            .pSignalSemaphores = &vk->rendered[image] };

        if (!upload(vk, &vk->vertices[vk->frame], ui) ||
            !vulkui_gpu_begin(vk, cmd))
                return false;
        vk->CmdBeginRenderPass(cmd, &rp, VK_SUBPASS_CONTENTS_INLINE);
        record(vk, cmd, ui);
        vk->CmdEndRenderPass(cmd);
        VK_TRY(vk->EndCommandBuffer(cmd), "vkEndCommandBuffer");
        vk->ResetFences(vk->dev, 1, &vk->fences[vk->frame]);
        VK_TRY(vk->QueueSubmit(vk->queue, 1, &si, vk->fences[vk->frame]),
               "vkQueueSubmit");
        return true;
}

VulkUIResult vulkui_present(VulkUI *ui)
{
        VulkUIGPU *vk = ui->gpu;
        VkPresentInfoKHR pi = { .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
                                .waitSemaphoreCount = 1,
                                .swapchainCount = 1 };
        uint32_t image;
        VkResult r;

        if (!vk) {
                strcpy(ui->error, "Not attached to a surface");
                return VULKUI_FAILED;
        }
        if (vk->rebuild)
                return rebuild(vk);

        vk->WaitForFences(vk->dev, 1, &vk->fences[vk->frame], VK_TRUE,
                          UINT64_MAX);
        r = vk->AcquireNextImageKHR(vk->dev, vk->swapchain, UINT64_MAX,
                                    vk->acquired[vk->frame], VK_NULL_HANDLE,
                                    &image);
        if (r == VK_ERROR_OUT_OF_DATE_KHR)
                return rebuild(vk);
        /* SUBOPTIMAL is normal on rotated Android screens: still usable */
        if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR)
                return fail(vk, "vkAcquireNextImageKHR", r);
        if (!submit(vk, ui, image))
                return VULKUI_FAILED;

        vk->frame = (vk->frame + 1) % FRAMES_IN_FLIGHT;
        vk->last_image = image;
        pi.pSwapchains = &vk->swapchain;
        pi.pWaitSemaphores = &vk->rendered[image];
        pi.pImageIndices = &image;
        r = vk->QueuePresentKHR(vk->queue, &pi);
        if (r == VK_ERROR_OUT_OF_DATE_KHR)
                return rebuild(vk);
        if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR)
                return fail(vk, "vkQueuePresentKHR", r);
        return VULKUI_OK;
}
