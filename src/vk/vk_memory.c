#include "vk/vk_internal.h"

#include <string.h>

int vk_memory_type(uint32_t bits, VkMemoryPropertyFlags wanted)
{
        uint32_t i;
        for (i = 0; i < vk.mem.memoryTypeCount; ++i)
                if ((bits & (1u << i)) &&
                    (vk.mem.memoryTypes[i].propertyFlags & wanted) == wanted)
                        return (int)i;
        return -1;
}

bool vk_create_buffer(struct gpu_buffer *b, VkDeviceSize size,
                      VkBufferUsageFlags usage)
{
        VkBufferCreateInfo bi = { .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
                                  .size = size,
                                  .usage = usage };
        VkMemoryRequirements req;
        VkMemoryAllocateInfo alloc = {
                .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO
        };

        VK_TRY(vkCreateBuffer(vk.dev, &bi, NULL, &b->buf), "vkCreateBuffer");
        vkGetBufferMemoryRequirements(vk.dev, b->buf, &req);
        alloc.allocationSize = req.size;
        /* the spec guarantees this memory type exists for buffers */
        alloc.memoryTypeIndex = (uint32_t)vk_memory_type(
                req.memoryTypeBits,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VK_TRY(vkAllocateMemory(vk.dev, &alloc, NULL, &b->mem),
               "vkAllocateMemory");
        VK_TRY(vkBindBufferMemory(vk.dev, b->buf, b->mem, 0),
               "vkBindBufferMemory");
        VK_TRY(vkMapMemory(vk.dev, b->mem, 0, VK_WHOLE_SIZE, 0, &b->ptr),
               "vkMapMemory");
        return true;
}

void vk_destroy_buffer(struct gpu_buffer *b)
{
        vkDestroyBuffer(vk.dev, b->buf, NULL);
        vkFreeMemory(vk.dev, b->mem, NULL);
        memset(b, 0, sizeof *b);
}
