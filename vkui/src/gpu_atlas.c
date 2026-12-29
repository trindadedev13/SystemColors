/* Glyph atlas texture and its descriptor set. */
#include "gpu.h"

#include <string.h>

bool vkui_gpu_create_atlas(struct vkui_gpu *vk, const struct vkui_atlas *a)
{
        VkImageCreateInfo image_info = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
                .imageType = VK_IMAGE_TYPE_2D,
                .format = VK_FORMAT_R8_UNORM,
                .extent = { a->width, a->height, 1 },
                .mipLevels = 1,
                .arrayLayers = 1,
                .samples = VK_SAMPLE_COUNT_1_BIT,
                .tiling = VK_IMAGE_TILING_OPTIMAL,
                .usage = VK_IMAGE_USAGE_SAMPLED_BIT |
                         VK_IMAGE_USAGE_TRANSFER_DST_BIT
        };
        VkMemoryRequirements req;
        VkMemoryAllocateInfo alloc = {
                .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO
        };
        VkSamplerCreateInfo sai = {
                .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
                .magFilter = VK_FILTER_LINEAR,
                .minFilter = VK_FILTER_LINEAR,
                .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE
        };
        VkBufferImageCopy cp = {
                .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
                .imageExtent = { a->width, a->height, 1 }
        };
        VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                                    1 };
        VkDescriptorPoolCreateInfo dpi = {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
                .maxSets = 1,
                .poolSizeCount = 1,
                .pPoolSizes = &ps
        };
        VkDescriptorSetAllocateInfo dai = {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
                .descriptorSetCount = 1,
                .pSetLayouts = &vk->dsl
        };
        VkDescriptorImageInfo dii = {
                .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        };
        VkWriteDescriptorSet w = {
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .descriptorCount = 1,
                .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                .pImageInfo = &dii
        };
        struct gpu_buffer staging = { 0 };
        int type;
        bool supported;

        VK_TRY(vk->CreateImage(vk->dev, &image_info, NULL, &vk->atlas),
               "vkCreateImage");
        vk->GetImageMemoryRequirements(vk->dev, vk->atlas, &req);
        type = vkui_gpu_memory_type(vk, req.memoryTypeBits,
                                    VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        alloc.allocationSize = req.size;
        alloc.memoryTypeIndex =
                (uint32_t)(type >= 0 ? type :
                                       vkui_gpu_memory_type(
                                               vk, req.memoryTypeBits, 0));
        VK_TRY(vk->AllocateMemory(vk->dev, &alloc, NULL, &vk->atlas_mem),
               "vkAllocateMemory");
        VK_TRY(vk->BindImageMemory(vk->dev, vk->atlas, vk->atlas_mem, 0),
               "vkBindImageMemory");

        supported = vkui_gpu_create_buffer(vk, &staging,
                                           (VkDeviceSize)a->width * a->height,
                                           VK_BUFFER_USAGE_TRANSFER_SRC_BIT) &&
                    vkui_gpu_begin(vk, vk->cmds[0]);
        if (supported) {
                memcpy(staging.ptr, a->pixels, (size_t)a->width * a->height);
                vkui_gpu_image_barrier(vk, vk->cmds[0], vk->atlas,
                                       VK_IMAGE_LAYOUT_UNDEFINED,
                                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                       VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, 0,
                                       VK_PIPELINE_STAGE_TRANSFER_BIT,
                                       VK_ACCESS_TRANSFER_WRITE_BIT);
                vk->CmdCopyBufferToImage(vk->cmds[0], staging.buf, vk->atlas,
                                         VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                         1, &cp);
                vkui_gpu_image_barrier(vk, vk->cmds[0], vk->atlas,
                                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                       VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                       VK_PIPELINE_STAGE_TRANSFER_BIT,
                                       VK_ACCESS_TRANSFER_WRITE_BIT,
                                       VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                       VK_ACCESS_SHADER_READ_BIT);
                supported = vkui_gpu_submit_and_wait(vk, vk->cmds[0]);
        }
        vkui_gpu_destroy_buffer(vk, &staging);
        if (!supported)
                return false;

        vk->atlas_view =
                vkui_gpu_create_view(vk, vk->atlas, VK_FORMAT_R8_UNORM);
        if (!vk->atlas_view)
                return vkui_gpu_fail(vk, "vkCreateImageView", 0);
        VK_TRY(vk->CreateSampler(vk->dev, &sai, NULL, &vk->sampler),
               "vkCreateSampler");
        VK_TRY(vk->CreateDescriptorPool(vk->dev, &dpi, NULL, &vk->dpool),
               "vkCreateDescriptorPool");
        dai.descriptorPool = vk->dpool;
        VK_TRY(vk->AllocateDescriptorSets(vk->dev, &dai, &vk->ds),
               "vkAllocateDescriptorSets");
        dii.imageView = vk->atlas_view;
        dii.sampler = vk->sampler;
        w.dstSet = vk->ds;
        vk->UpdateDescriptorSets(vk->dev, 1, &w, 0, NULL);
        return true;
}
