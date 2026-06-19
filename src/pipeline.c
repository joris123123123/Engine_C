#include "pipeline.h"

#include "app.h"
#include "loadObjects.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

VkShaderModule createShaderModule(App *pApp, ShaderFile *shaderFile) {
  VkShaderModuleCreateInfo createInfo = {
      .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
      .codeSize = shaderFile->size,
      .pCode = (const uint32_t *)(const void *)shaderFile->code};

  VkShaderModule shaderModule;
  if (vkCreateShaderModule(pApp->device, &createInfo, NULL, &shaderModule) !=
      VK_SUCCESS) {
    printf("failed to create shader module!\n");
    exit(7);
  }

  return shaderModule;
}

void readFile(const char *filename, ShaderFile *shader) {
  FILE *pFile;

  pFile = fopen(filename, "rb");
  if (pFile == NULL) {
    printf("Failed to open %s\n", filename);
    exit(7);
  }

  fseek(pFile, 0L, SEEK_END);
  shader->size = ftell(pFile);

  fseek(pFile, 0L, SEEK_SET);

  shader->code = (char *)malloc(sizeof(char) * shader->size);
  size_t readCount = fread(shader->code, sizeof(char), shader->size, pFile);
  (void)readCount;

  fclose(pFile);
}

void createRenderPass(App *pApp) {
  VkAttachmentDescription colorAttachment = {
      .format = pApp->swapChainImageFormat,
      .samples = VK_SAMPLE_COUNT_1_BIT,
      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
      .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
      .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
      .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
      .finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR};

  VkAttachmentDescription depthAttachment = {
      .format = findDepthFormat(pApp),
      .samples = VK_SAMPLE_COUNT_1_BIT,
      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
      .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
      .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
      .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
      .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
      .finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};

  VkAttachmentReference colorAttachmentRef = {
      .attachment = 0, .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};

  VkAttachmentReference depthAttachmentRef = {
      .attachment = 1,
      .layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};

  VkSubpassDescription subpass = {
      .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
      .colorAttachmentCount = 1,
      .pColorAttachments = &colorAttachmentRef,
      .pDepthStencilAttachment = &depthAttachmentRef};

  VkSubpassDependency dependency = {
      .srcSubpass = VK_SUBPASS_EXTERNAL,
      .dstSubpass = 0,
      .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                      VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
      .srcAccessMask = 0,
      .dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                      VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
      .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                       VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT};

  VkAttachmentDescription attachments[2] = {colorAttachment, depthAttachment};

  VkRenderPassCreateInfo renderPassInfo = {
      .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
      .attachmentCount = 2,
      .pAttachments = attachments,
      .subpassCount = 1,
      .pSubpasses = &subpass,
      .dependencyCount = 1,
      .pDependencies = &dependency};

  if (vkCreateRenderPass(pApp->device, &renderPassInfo, NULL,
                         &pApp->renderPass) != VK_SUCCESS) {
    printf("failed to create render pass!\n");
    exit(8);
  }
}

void createDescriptorSetLayout(App *pApp) {
  VkDescriptorSetLayoutBinding uboLayoutBinding = {
      .binding = 0,
      .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
      .descriptorCount = 1,

      .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
      .pImmutableSamplers = NULL};

  VkDescriptorSetLayoutCreateInfo layoutInfo = {
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
      .bindingCount = 1,
      .pBindings = &uboLayoutBinding};

  if (vkCreateDescriptorSetLayout(pApp->device, &layoutInfo, NULL,
                                  &pApp->descriptorSetLayout) != VK_SUCCESS) {
    printf("failed to create descriptor set layout!");
    exit(7);
  }
}

void createGraphicsPipeline(App *pApp) {
  ShaderFile vertShader = {0};
  ShaderFile fragShader = {0};
  readFile("shaders/vert.spv", &vertShader);
  readFile("shaders/frag.spv", &fragShader);

  VkShaderModule vertShaderModule = createShaderModule(pApp, &vertShader);
  VkShaderModule fragShaderModule = createShaderModule(pApp, &fragShader);

  VkPipelineShaderStageCreateInfo vertShaderStageInfo = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
      .stage = VK_SHADER_STAGE_VERTEX_BIT,
      .module = vertShaderModule,
      .pName = "main"};

  VkPipelineShaderStageCreateInfo fragShaderStageInfo = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
      .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
      .module = fragShaderModule,
      .pName = "main"};

  VkPipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo,
                                                    fragShaderStageInfo};

  VkVertexInputBindingDescription bindingDescription =
      Vertex_getBindingDescription();
  VkVertexInputAttributeDescription attributeDescriptions[2];
  Vertex_getAttributeDescriptions(attributeDescriptions);

  VkPipelineVertexInputStateCreateInfo vertexInputInfo = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
      .vertexBindingDescriptionCount = 1,
      .pVertexBindingDescriptions = &bindingDescription,
      .vertexAttributeDescriptionCount = 2,
      .pVertexAttributeDescriptions = attributeDescriptions};

  uint32_t dynamicStatesSize = 2;
  VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT,
                                    VK_DYNAMIC_STATE_SCISSOR};

  VkPipelineDynamicStateCreateInfo dynamicState = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
      .dynamicStateCount = dynamicStatesSize,
      .pDynamicStates = dynamicStates};

  VkPipelineInputAssemblyStateCreateInfo inputAssembly = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
      .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
      .primitiveRestartEnable = VK_FALSE};

  VkPipelineViewportStateCreateInfo viewportState = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
      .viewportCount = 1,
      .pViewports = NULL,
      .scissorCount = 1,
      .pScissors = NULL};

  VkPipelineRasterizationStateCreateInfo rasterizer = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
      .depthClampEnable = VK_FALSE,
      .rasterizerDiscardEnable = VK_FALSE,
      .polygonMode = VK_POLYGON_MODE_FILL,
      .lineWidth = 1.0f,
      .cullMode = VK_CULL_MODE_BACK_BIT,
      .frontFace = VK_FRONT_FACE_CLOCKWISE,
      .depthBiasEnable = VK_FALSE,
      .depthBiasConstantFactor = 0.0f,
      .depthBiasClamp = 0.0f,
      .depthBiasSlopeFactor = 0.0f};

  VkPipelineMultisampleStateCreateInfo multisampling = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
      .sampleShadingEnable = VK_FALSE,
      .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
      .minSampleShading = 1.0f,
      .pSampleMask = NULL,
      .alphaToCoverageEnable = VK_FALSE,
      .alphaToOneEnable = VK_FALSE};

  VkPipelineDepthStencilStateCreateInfo depthStencil = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
      .depthTestEnable = VK_TRUE,
      .depthWriteEnable = VK_TRUE,
      .depthCompareOp = VK_COMPARE_OP_LESS,
      .depthBoundsTestEnable = VK_FALSE,
      .stencilTestEnable = VK_FALSE};

  VkPipelineColorBlendAttachmentState colorBlendAttachment = {
      .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
      .blendEnable = VK_FALSE,
      .srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
      .dstColorBlendFactor = VK_BLEND_FACTOR_ZERO,
      .colorBlendOp = VK_BLEND_OP_ADD,
      .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
      .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
      .alphaBlendOp = VK_BLEND_OP_ADD};

  VkPipelineColorBlendStateCreateInfo colorBlending = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
      .logicOpEnable = VK_FALSE,
      .logicOp = VK_LOGIC_OP_COPY,
      .attachmentCount = 1,
      .pAttachments = &colorBlendAttachment,
      .blendConstants[0] = 0.0f,
      .blendConstants[1] = 0.0f,
      .blendConstants[2] = 0.0f,
      .blendConstants[3] = 0.0f};

  VkPipelineLayoutCreateInfo pipelineLayoutInfo = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
      .setLayoutCount = 1,
      .pSetLayouts = &pApp->descriptorSetLayout,
      .pushConstantRangeCount = 0,
      .pPushConstantRanges = NULL};

  if (vkCreatePipelineLayout(pApp->device, &pipelineLayoutInfo, NULL,
                             &pApp->pipelineLayout) != VK_SUCCESS) {
    printf("failed to create pipeline layout!");
    exit(7);
  }

  {
    size_t cacheSize = 0;
    void *cacheData = NULL;
    FILE *f = fopen("pipeline_cache.bin", "rb");
    if (f) {
      fseek(f, 0, SEEK_END);
      long fileSize = ftell(f);
      if (fileSize > 0) {
        cacheSize = (size_t)fileSize;
        cacheData = malloc(cacheSize);
        fseek(f, 0, SEEK_SET);
        fread(cacheData, 1, cacheSize, f);
      }
      fclose(f);
    }

    VkPipelineCacheCreateInfo pipelineCacheInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO,
        .initialDataSize = cacheSize,
        .pInitialData = cacheData};
    if (vkCreatePipelineCache(pApp->device, &pipelineCacheInfo, NULL,
                              &pApp->pipelineCache) != VK_SUCCESS) {
      printf("failed to create pipeline cache!");
      exit(7);
    }
    free(cacheData);
  }

  VkGraphicsPipelineCreateInfo pipelineInfo = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
      .stageCount = 2,
      .flags = 0,
      .pStages = shaderStages,
      .pVertexInputState = &vertexInputInfo,
      .pInputAssemblyState = &inputAssembly,
      .pViewportState = &viewportState,
      .pRasterizationState = &rasterizer,
      .pMultisampleState = &multisampling,
      .pDepthStencilState = &depthStencil,
      .pColorBlendState = &colorBlending,
      .pDynamicState = &dynamicState,
      .layout = pApp->pipelineLayout,
      .renderPass = pApp->renderPass,
      .subpass = 0,
      .basePipelineHandle = VK_NULL_HANDLE,
      .basePipelineIndex = -1};

  if (vkCreateGraphicsPipelines(pApp->device, pApp->pipelineCache, 1,
                                &pipelineInfo, NULL,
                                &pApp->graphicsPipeline) != VK_SUCCESS) {
    printf("Failed to create graphics pipeline!\n");
    exit(9);
  }

  free(vertShader.code);
  free(fragShader.code);
  vkDestroyShaderModule(pApp->device, fragShaderModule, NULL);
  vkDestroyShaderModule(pApp->device, vertShaderModule, NULL);
}

void createFramebuffers(App *pApp) {
  pApp->swapChainFramebuffers = (VkFramebuffer *)malloc(
      pApp->swapChainImageCount * sizeof(VkFramebuffer));

  for (uint32_t i = 0; i < pApp->swapChainImageCount; i++) {
    VkImageView attachments[2] = {pApp->swapChainImageViews[i],
                                  pApp->depthImageView};

    VkFramebufferCreateInfo framebufferInfo = {
        .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
        .renderPass = pApp->renderPass,
        .attachmentCount = 2,
        .pAttachments = attachments,
        .width = pApp->swapChainExtent.width,
        .height = pApp->swapChainExtent.height,
        .layers = 1};

    if (vkCreateFramebuffer(pApp->device, &framebufferInfo, NULL,
                            &pApp->swapChainFramebuffers[i]) != VK_SUCCESS) {
      printf("failed to create framebuffer!\n");
      exit(10);
    }
  }
}

void recordCommandBuffer(App *pApp, VkCommandBuffer commandBuffer,
                         uint32_t imageIndex) {
  VkCommandBufferBeginInfo beginInfo = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
      .flags = 0,
      .pInheritanceInfo = NULL};

  if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
    printf("failed to begin recording command buffer!\n");
    exit(13);
  }

  VkRenderPassBeginInfo renderPassInfo = {
      .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
      .renderPass = pApp->renderPass,
      .framebuffer = pApp->swapChainFramebuffers[imageIndex],
      .renderArea.offset.x = 0,
      .renderArea.offset.y = 0,
      .renderArea.extent = pApp->swapChainExtent};

  VkClearValue clearValues[2];
  clearValues[0].color = (VkClearColorValue){{0.0f, 0.0f, 0.0f, 1.0f}};
  clearValues[1].depthStencil = (VkClearDepthStencilValue){1.0f, 0};
  renderPassInfo.clearValueCount = 2;
  renderPassInfo.pClearValues = clearValues;

  vkCmdBeginRenderPass(commandBuffer, &renderPassInfo,
                       VK_SUBPASS_CONTENTS_INLINE);

  vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                    pApp->graphicsPipeline);

  VkBuffer vertexBuffers[] = {pApp->vertexBuffer};
  VkDeviceSize offsets[] = {0};
  vkCmdBindVertexBuffers(commandBuffer, 0, 1, vertexBuffers, offsets);

  vkCmdBindIndexBuffer(commandBuffer, pApp->indexBuffer, 0,
                       VK_INDEX_TYPE_UINT16);

  VkViewport viewport = {.x = 0.0f,
                         .y = 0.0f,
                         .width = (float)pApp->swapChainExtent.width,
                         .height = (float)pApp->swapChainExtent.height,
                         .minDepth = 0.0f,
                         .maxDepth = 1.0f};
  vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

  VkRect2D scissor = {
      .offset.x = 0, .offset.y = 0, .extent = pApp->swapChainExtent};
  vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

  vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                          pApp->pipelineLayout, 0, 1,
                          &pApp->descriptorSets[pApp->currentFrame], 0, NULL);

  vkCmdDrawIndexed(commandBuffer, INDICES_COUNT, 1, 0, 0, 0);

  vkCmdEndRenderPass(commandBuffer);

  if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
    printf("failed to record command buffer!\n");
    exit(14);
  }
}

void createCommandPool(App *pApp) {
  VkCommandPoolCreateInfo poolInfo = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
      .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
      .queueFamilyIndex = pApp->queueFamilyIndices.graphicsFamily};

  if (vkCreateCommandPool(pApp->device, &poolInfo, NULL, &pApp->commandPool) !=
      VK_SUCCESS) {
    printf("failed to create command pool!\n");
    exit(11);
  }

  VkCommandPoolCreateInfo copyPoolInfo = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
      .flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
      .queueFamilyIndex = pApp->queueFamilyIndices.graphicsFamily};

  if (vkCreateCommandPool(pApp->device, &copyPoolInfo, NULL,
                          &pApp->copyCommandPool) != VK_SUCCESS) {
    printf("failed to create copy command pool!\n");
    exit(11);
  }
}

void createCommandBuffers(App *pApp) {
  pApp->commandBuffers =
      (VkCommandBuffer *)malloc(sizeof(VkCommandBuffer) * MAX_FRAMES_IN_FLIGHT);

  VkCommandBufferAllocateInfo allocInfo = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .commandPool = pApp->commandPool,
      .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
      .commandBufferCount = MAX_FRAMES_IN_FLIGHT};

  if (vkAllocateCommandBuffers(pApp->device, &allocInfo,
                               pApp->commandBuffers) != VK_SUCCESS) {
    printf("failed to allocate command buffers!\n");
    exit(12);
  }
}

uint32_t findMemoryType(App *pApp, uint32_t typeFilter,
                        VkMemoryPropertyFlags properties) {
  for (uint32_t i = 0; i < pApp->memProperties.memoryTypeCount; i++) {
    if ((typeFilter & (1 << i)) &&
        (pApp->memProperties.memoryTypes[i].propertyFlags & properties) ==
            properties) {
      return i;
    }
  }

  printf("failed to find suitable memory type!\n");
  exit(20);
  return 0;
}

void createBuffer(App *pApp, VkDeviceSize size, VkBufferUsageFlags usage,
                  VkMemoryPropertyFlags properties, VkBuffer *buffer,
                  VkDeviceMemory *bufferMemory) {
  VkBufferCreateInfo bufferInfo = {.sType =
                                       VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
                                   .size = size,
                                   .usage = usage,
                                   .sharingMode = VK_SHARING_MODE_EXCLUSIVE};

  if (vkCreateBuffer(pApp->device, &bufferInfo, NULL, buffer) != VK_SUCCESS) {
    printf("failed to create buffer!\n");
    exit(21);
  }

  VkMemoryRequirements memRequirements;
  vkGetBufferMemoryRequirements(pApp->device, *buffer, &memRequirements);

  VkMemoryAllocateInfo allocInfo = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
      .allocationSize = memRequirements.size,
      .memoryTypeIndex =
          findMemoryType(pApp, memRequirements.memoryTypeBits, properties)};

  if (vkAllocateMemory(pApp->device, &allocInfo, NULL, bufferMemory) !=
      VK_SUCCESS) {
    printf("failed to allocate buffer memory!\n");
    exit(22);
  }

  vkBindBufferMemory(pApp->device, *buffer, *bufferMemory, 0);
}

void copyBuffer(App *pApp, VkBuffer srcBuffer, VkBuffer dstBuffer,
                VkDeviceSize size) {
  VkCommandBufferAllocateInfo allocInfo = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
      .commandPool = pApp->copyCommandPool,
      .commandBufferCount = 1};

  VkCommandBuffer commandBuffer;
  vkAllocateCommandBuffers(pApp->device, &allocInfo, &commandBuffer);

  VkCommandBufferBeginInfo beginInfo = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
      .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};

  vkBeginCommandBuffer(commandBuffer, &beginInfo);

  VkBufferCopy copyRegion = {0};
  copyRegion.size = size;
  vkCmdCopyBuffer(commandBuffer, srcBuffer, dstBuffer, 1, &copyRegion);

  vkEndCommandBuffer(commandBuffer);

  VkSubmitInfo submitInfo = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
                             .commandBufferCount = 1,
                             .pCommandBuffers = &commandBuffer};

  vkQueueSubmit(pApp->graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
  vkQueueWaitIdle(pApp->graphicsQueue);

  vkFreeCommandBuffers(pApp->device, pApp->copyCommandPool, 1, &commandBuffer);
}

void createVertexBuffer(App *pApp) {
  VkDeviceSize bufferSize = sizeof(struct Vertex) * VERTEX_COUNT;

  VkBuffer stagingBuffer;
  VkDeviceMemory stagingBufferMemory;
  createBuffer(pApp, bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
               VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                   VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
               &stagingBuffer, &stagingBufferMemory);

  void *data;
  vkMapMemory(pApp->device, stagingBufferMemory, 0, bufferSize, 0, &data);
  memcpy(data, vertices, (size_t)bufferSize);
  vkUnmapMemory(pApp->device, stagingBufferMemory);

  createBuffer(pApp, bufferSize,
               VK_BUFFER_USAGE_TRANSFER_DST_BIT |
                   VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
               VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &pApp->vertexBuffer,
               &pApp->vertexBufferMemory);

  copyBuffer(pApp, stagingBuffer, pApp->vertexBuffer, bufferSize);

  vkDestroyBuffer(pApp->device, stagingBuffer, NULL);
  vkFreeMemory(pApp->device, stagingBufferMemory, NULL);
}

void createIndexBuffer(App *pApp) {
  VkDeviceSize bufferSize = sizeof(uint16_t) * INDICES_COUNT;

  VkBuffer stagingBuffer;
  VkDeviceMemory stagingBufferMemory;
  createBuffer(pApp, bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
               VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                   VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
               &stagingBuffer, &stagingBufferMemory);

  void *data;
  vkMapMemory(pApp->device, stagingBufferMemory, 0, bufferSize, 0, &data);
  memcpy(data, indices, (size_t)bufferSize);
  vkUnmapMemory(pApp->device, stagingBufferMemory);

  createBuffer(pApp, bufferSize,
               VK_BUFFER_USAGE_TRANSFER_DST_BIT |
                   VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
               VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &pApp->indexBuffer,
               &pApp->indexBufferMemory);

  copyBuffer(pApp, stagingBuffer, pApp->indexBuffer, bufferSize);

  vkDestroyBuffer(pApp->device, stagingBuffer, NULL);
  vkFreeMemory(pApp->device, stagingBufferMemory, NULL);
}

void createUniformBuffers(App *pApp) {
  VkDeviceSize bufferSize = sizeof(struct UniformBuffer);

  pApp->uniformBuffers =
      (VkBuffer *)malloc(sizeof(VkBuffer) * MAX_FRAMES_IN_FLIGHT);
  pApp->uniformBuffersMemory =
      (VkDeviceMemory *)malloc(sizeof(VkDeviceMemory) * MAX_FRAMES_IN_FLIGHT);
  pApp->uniformBuffersMapped =
      (void **)malloc(sizeof(void *) * MAX_FRAMES_IN_FLIGHT);

  for (size_t i = 0; i < (size_t)MAX_FRAMES_IN_FLIGHT; i++) {
    createBuffer(pApp, bufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                     VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 &pApp->uniformBuffers[i], &pApp->uniformBuffersMemory[i]);

    vkMapMemory(pApp->device, pApp->uniformBuffersMemory[i], 0, bufferSize, 0,
                &pApp->uniformBuffersMapped[i]);
  }
}

void createDescriptorPool(App *pApp) {
  VkDescriptorPoolSize poolSize = {0};
  poolSize.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  poolSize.descriptorCount = MAX_FRAMES_IN_FLIGHT;

  VkDescriptorPoolCreateInfo poolInfo = {
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
      .poolSizeCount = 1,
      .pPoolSizes = &poolSize,
      .maxSets = MAX_FRAMES_IN_FLIGHT};

  if (vkCreateDescriptorPool(pApp->device, &poolInfo, NULL,
                             &pApp->descriptorPool) != VK_SUCCESS) {
    printf("failed to create descriptor pool!\n");
    exit(23);
  }
}

void createDescriptorSets(App *pApp) {
  VkDescriptorSetLayout layouts[MAX_FRAMES_IN_FLIGHT];
  for (size_t i = 0; i < (size_t)MAX_FRAMES_IN_FLIGHT; i++) {
    layouts[i] = pApp->descriptorSetLayout;
  }

  VkDescriptorSetAllocateInfo allocInfo = {
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
      .descriptorPool = pApp->descriptorPool,
      .descriptorSetCount = MAX_FRAMES_IN_FLIGHT,
      .pSetLayouts = layouts};

  pApp->descriptorSets =
      (VkDescriptorSet *)malloc(sizeof(VkDescriptorSet) * MAX_FRAMES_IN_FLIGHT);

  if (vkAllocateDescriptorSets(pApp->device, &allocInfo,
                               pApp->descriptorSets) != VK_SUCCESS) {
    printf("failed to allocate descriptor sets!\n");
    exit(24);
  }

  for (size_t i = 0; i < (size_t)MAX_FRAMES_IN_FLIGHT; i++) {
    VkDescriptorBufferInfo bufferInfo = {.buffer = pApp->uniformBuffers[i],
                                         .offset = 0,
                                         .range = sizeof(struct UniformBuffer)};

    VkWriteDescriptorSet descriptorWrite = {
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = pApp->descriptorSets[i],
        .dstBinding = 0,
        .dstArrayElement = 0,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
        .pBufferInfo = &bufferInfo};

    vkUpdateDescriptorSets(pApp->device, 1, &descriptorWrite, 0, NULL);
  }
}

void updateUniformBuffer(App *pApp) {
  static int started = 0;
  static struct timespec startTime;

  if (!started) {
    clock_gettime(CLOCK_MONOTONIC, &startTime);
    started = 1;
  }

  struct timespec currentTime;
  clock_gettime(CLOCK_MONOTONIC, &currentTime);
  float time = (float)((currentTime.tv_sec - startTime.tv_sec) +
                       (currentTime.tv_nsec - startTime.tv_nsec) / 1e9);

  struct UniformBuffer ubo = {0};

  glm_mat4_identity(ubo.model);
  glm_rotate(ubo.model, time * glm_rad(10.0f), (vec3){0.0f, 1.0f, 0.0f});

  vec3 center;
  glm_vec3_add(pApp->cameraPos, pApp->cameraFront, center);
  glm_lookat(pApp->cameraPos, center, pApp->cameraUp, ubo.view);

  float aspect =
      (float)pApp->swapChainExtent.width / (float)pApp->swapChainExtent.height;
  glm_perspective(glm_rad(45.0f), aspect, 0.1f, 10.0f, ubo.proj);

  ubo.proj[1][1] *= -1.0f;

  memcpy(pApp->uniformBuffersMapped[pApp->currentFrame], &ubo, sizeof(ubo));
}

void createImage(App *pApp, uint32_t width, uint32_t height, VkFormat format,
                 VkImageTiling tiling, VkImageUsageFlags usage,
                 VkMemoryPropertyFlags properties, VkImage *image,
                 VkDeviceMemory *imageMemory) {
  VkImageCreateInfo imageInfo = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
                                 .imageType = VK_IMAGE_TYPE_2D,
                                 .extent.width = width,
                                 .extent.height = height,
                                 .extent.depth = 1,
                                 .mipLevels = 1,
                                 .arrayLayers = 1,
                                 .format = format,
                                 .tiling = tiling,
                                 .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                                 .usage = usage,
                                 .samples = VK_SAMPLE_COUNT_1_BIT,
                                 .sharingMode = VK_SHARING_MODE_EXCLUSIVE};

  if (vkCreateImage(pApp->device, &imageInfo, NULL, image) != VK_SUCCESS) {
    printf("failed to create image!\n");
    exit(25);
  }

  VkMemoryRequirements memRequirements;
  vkGetImageMemoryRequirements(pApp->device, *image, &memRequirements);

  VkMemoryAllocateInfo allocInfo = {
      .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
      .allocationSize = memRequirements.size,
      .memoryTypeIndex =
          findMemoryType(pApp, memRequirements.memoryTypeBits, properties)};

  if (vkAllocateMemory(pApp->device, &allocInfo, NULL, imageMemory) !=
      VK_SUCCESS) {
    printf("failed to allocate image memory!\n");
    exit(26);
  }

  vkBindImageMemory(pApp->device, *image, *imageMemory, 0);
}

VkImageView createImageView(App *pApp, VkImage image, VkFormat format,
                            VkImageAspectFlags aspectFlags) {
  VkImageViewCreateInfo viewInfo = {
      .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
      .image = image,
      .viewType = VK_IMAGE_VIEW_TYPE_2D,
      .format = format,
      .subresourceRange.aspectMask = aspectFlags,
      .subresourceRange.baseMipLevel = 0,
      .subresourceRange.levelCount = 1,
      .subresourceRange.baseArrayLayer = 0,
      .subresourceRange.layerCount = 1};

  VkImageView imageView;
  if (vkCreateImageView(pApp->device, &viewInfo, NULL, &imageView) !=
      VK_SUCCESS) {
    printf("failed to create image view!\n");
    exit(27);
  }
  return imageView;
}

VkFormat findSupportedFormat(App *pApp, VkFormat *candidates,
                             uint32_t candidatesCount, VkImageTiling tiling,
                             VkFormatFeatureFlags features) {
  for (uint32_t i = 0; i < candidatesCount; i++) {
    VkFormatProperties props;
    vkGetPhysicalDeviceFormatProperties(pApp->physicalDevice, candidates[i],
                                        &props);
    if (tiling == VK_IMAGE_TILING_LINEAR &&
        (props.linearTilingFeatures & features) == features) {
      return candidates[i];
    }
    if (tiling == VK_IMAGE_TILING_OPTIMAL &&
        (props.optimalTilingFeatures & features) == features) {
      return candidates[i];
    }
  }
  printf("failed to find supported format!\n");
  exit(28);
  return VK_FORMAT_UNDEFINED;
}

VkFormat findDepthFormat(App *pApp) {
  VkFormat candidates[] = {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT,
                           VK_FORMAT_D24_UNORM_S8_UINT};
  return findSupportedFormat(pApp, candidates, 3, VK_IMAGE_TILING_OPTIMAL,
                             VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
}

bool hasStencilComponent(VkFormat format) {
  return format == VK_FORMAT_D32_SFLOAT_S8_UINT ||
         format == VK_FORMAT_D24_UNORM_S8_UINT;
}

void createDepthResources(App *pApp) {
  VkFormat depthFormat = findDepthFormat(pApp);
  createImage(pApp, pApp->swapChainExtent.width, pApp->swapChainExtent.height,
              depthFormat, VK_IMAGE_TILING_OPTIMAL,
              VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
              VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &pApp->depthImage,
              &pApp->depthImageMemory);
  pApp->depthImageView = createImageView(pApp, pApp->depthImage, depthFormat,
                                         VK_IMAGE_ASPECT_DEPTH_BIT);
}
