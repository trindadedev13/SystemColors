/* Shared by the files gpu_*.c only. */
#ifndef VKUI_GPU_H
#define VKUI_GPU_H

#include "gpu_api.h"
#include "vkui/vulkan.h"

#include "internal.h"

#define FRAMES_IN_FLIGHT 2
#define MAX_IMAGES 16

struct gpu_buffer {
        VkDeviceSize size;
        VkBuffer buf;
        VkDeviceMemory mem;
        void *ptr;
};

/* All zero means nothing created: closing accepts partial states. */
struct vkui_gpu {
        char *error; /* the one of struct vkui */
        void *lib; /* libvulkan */
#define DECLARE(n) PFN_vk##n n;
        VK_INSTANCE_FUNCTIONS(DECLARE)
        VK_DEVICE_FUNCTIONS(DECLARE)
#undef DECLARE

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

        uint32_t width, height; /* if the surface does not know */
        bool capture;
};

/* records the error and returns false */
bool vkui_gpu_fail(struct vkui_gpu *, const char *what, VkResult);

#define VK_TRY(expr, what)                                  \
        do {                                                \
                VkResult r_ = (expr);                       \
                if (r_ != VK_SUCCESS)                       \
                        return vkui_gpu_fail(vk, what, r_); \
        } while (0)

/* gpu_device.c */
bool vkui_gpu_open_device(struct vkui_gpu *, const struct vkui_surface *);

/* gpu_memory.c */
int vkui_gpu_memory_type(struct vkui_gpu *, uint32_t bits,
                         VkMemoryPropertyFlags wanted);
bool vkui_gpu_create_buffer(struct vkui_gpu *, struct gpu_buffer *,
                            VkDeviceSize, VkBufferUsageFlags);
void vkui_gpu_destroy_buffer(struct vkui_gpu *, struct gpu_buffer *);

/* gpu_pipeline.c */
bool vkui_gpu_create_pipeline(struct vkui_gpu *);

/* gpu_commands.c */
bool vkui_gpu_create_commands(struct vkui_gpu *);
bool vkui_gpu_begin(struct vkui_gpu *, VkCommandBuffer);
bool vkui_gpu_submit_and_wait(struct vkui_gpu *, VkCommandBuffer);
void vkui_gpu_image_barrier(struct vkui_gpu *, VkCommandBuffer, VkImage,
                            VkImageLayout from, VkImageLayout to,
                            VkPipelineStageFlags src_stage,
                            VkAccessFlags src_access,
                            VkPipelineStageFlags dst_stage,
                            VkAccessFlags dst_access);
VkImageView vkui_gpu_create_view(struct vkui_gpu *, VkImage, VkFormat);

/* gpu_atlas.c */
bool vkui_gpu_create_atlas(struct vkui_gpu *, const struct vkui_atlas *);

/* gpu_swapchain.c */
bool vkui_gpu_create_swapchain(struct vkui_gpu *);
void vkui_gpu_destroy_images(struct vkui_gpu *);

#endif
