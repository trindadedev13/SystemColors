/* Shared by the files in src/vk only. The rest of the app uses renderer.h. */
#ifndef VK_INTERNAL_H
#define VK_INTERNAL_H

#include "vk/renderer.h"

#define FRAMES_IN_FLIGHT 2
#define MAX_IMAGES 16

struct gpu_buffer {
        VkBuffer buf;
        VkDeviceMemory mem;
        void *ptr;
};

/* All zero means nothing created: renderer_shutdown() accepts partial states. */
struct vk_state {
        VkInstance instance;
        VkSurfaceKHR surface;
        VkPhysicalDevice gpu;
        VkPhysicalDeviceMemoryProperties mem;
        VkDevice dev;
        uint32_t family;
        VkQueue queue;

        VkSurfaceFormatKHR format;
        VkSwapchainKHR swapchain;
        VkExtent2D extent;
        uint32_t image_count, last_image;
        VkImage images[MAX_IMAGES];
        VkImageView views[MAX_IMAGES];
        VkFramebuffer framebuffers[MAX_IMAGES];
        VkSemaphore rendered[MAX_IMAGES]; /* per image: presenting may lag */
        bool rebuild;

        VkRenderPass render_pass;
        VkDescriptorSetLayout dsl;
        VkDescriptorPool dpool;
        VkDescriptorSet ds;
        VkPipelineLayout layout;
        VkPipeline pipeline;

        VkImage atlas;
        VkDeviceMemory atlas_mem;
        VkImageView atlas_view;
        VkSampler sampler;

        VkCommandPool cmd_pool;
        VkCommandBuffer cmds[FRAMES_IN_FLIGHT];
        VkFence fences[FRAMES_IN_FLIGHT];
        VkSemaphore acquired[FRAMES_IN_FLIGHT];
        struct gpu_buffer vertices[FRAMES_IN_FLIGHT];
        unsigned frame;

        uint32_t width, height; /* platform fallback size */
};

extern struct vk_state vk;

/* records the error and returns false */
bool vk_fail(const char *what, VkResult);

#define VK_TRY(expr, what)                        \
        do {                                      \
                VkResult r_ = (expr);             \
                if (r_ != VK_SUCCESS)             \
                        return vk_fail(what, r_); \
        } while (0)

/* vk_device.c */
bool vk_open_device(const struct renderer_platform *);

/* vk_memory.c */
int vk_memory_type(uint32_t bits, VkMemoryPropertyFlags wanted);
bool vk_create_buffer(struct gpu_buffer *, VkDeviceSize, VkBufferUsageFlags);
void vk_destroy_buffer(struct gpu_buffer *);

/* vk_pipeline.c */
bool vk_create_pipeline(void);

/* vk_commands.c */
bool vk_create_commands(void);
bool vk_begin(VkCommandBuffer);
bool vk_submit_and_wait(VkCommandBuffer);
void vk_image_barrier(VkCommandBuffer, VkImage, VkImageLayout from,
                      VkImageLayout to, VkPipelineStageFlags src_stage,
                      VkAccessFlags src_access, VkPipelineStageFlags dst_stage,
                      VkAccessFlags dst_access);
VkImageView vk_create_view(VkImage, VkFormat);

/* vk_atlas.c */
bool vk_create_atlas(const struct atlas *);

/* vk_swapchain.c */
bool vk_create_swapchain(void);
void vk_destroy_images(void);

#endif
