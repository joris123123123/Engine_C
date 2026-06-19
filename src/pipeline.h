#ifndef PIPELINE_H
#define PIPELINE_H

#include "app.h"
#include <linux/limits.h>
#include <stddef.h>
#include <vulkan/vulkan_core.h>

typedef struct ShaderFile {
  size_t size;
  char *code;
} ShaderFile;

VkShaderModule createShaderModule(App *pApp, ShaderFile *shaderFile);
void readFile(const char *filename, ShaderFile *shader);

void createRenderPass(App *pApp);
void createDescriptorSetLayout(App *pApp);
void createGraphicsPipeline(App *pApp);
void createFramebuffers(App *pApp);
void recordCommandBuffer(App *pApp, VkCommandBuffer commandBuffer,
                         uint32_t imageIndex);
void createCommandPool(App *pApp);
void createCommandBuffers(App *pApp);

uint32_t findMemoryType(App *pApp, uint32_t typeFilter,
                        VkMemoryPropertyFlags properties);
void createBuffer(App *pApp, VkDeviceSize size, VkBufferUsageFlags usage,
                  VkMemoryPropertyFlags properties, VkBuffer *buffer,
                  VkDeviceMemory *bufferMemory);
void copyBuffer(App *pApp, VkBuffer srcBuffer, VkBuffer dstBuffer,
                VkDeviceSize size);
void createVertexBuffer(App *pApp);
void createIndexBuffer(App *pApp);
void createUniformBuffers(App *pApp);
void createDescriptorPool(App *pApp);
void createDescriptorSets(App *pApp);
void updateUniformBuffer(App *pApp);
void createDepthResources(App *pApp);
VkFormat findDepthFormat(App *pApp);
void createImage(App *pApp, uint32_t width, uint32_t height, VkFormat format,
                 VkImageTiling tiling, VkImageUsageFlags usage,
                 VkMemoryPropertyFlags properties, VkImage *image,
                 VkDeviceMemory *imageMemory);
VkImageView createImageView(App *pApp, VkImage image, VkFormat format,
                            VkImageAspectFlags aspectFlags);

#endif
