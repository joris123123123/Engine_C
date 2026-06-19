#include "app.h"
#include "device.h"
#include "input.h"
#include "pipeline.h"
#include "swapchain.h"
#include "window.h"
#include <GLFW/glfw3.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const int MAX_FRAMES_IN_FLIGHT = 2;

const uint32_t validationLayerCount = 1;
const char *validationLayers[] = {"VK_LAYER_KHRONOS_validation"};
const uint32_t deviceExtensionCount = 1;
const char *deviceExtensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

#ifdef NDEBUG
const bool enableValidationLayers = false;
#else
const bool enableValidationLayers = true;
#endif

void initVulkan(App *pApp) {
  createInstance(pApp);
  setupDebugMessenger(pApp);
  createSurface(pApp);
  pickPhysicalDevice(pApp);
  createLogicalDevice(pApp);
  createSwapChain(pApp);
  createImageViews(pApp);
  createRenderPass(pApp);
  createDescriptorSetLayout(pApp);
  createGraphicsPipeline(pApp);
  createDepthResources(pApp);
  createFramebuffers(pApp);
  createCommandPool(pApp);
  createSyncObjects(pApp);
  createVertexBuffer(pApp);
  createIndexBuffer(pApp);
  createUniformBuffers(pApp);
  createDescriptorPool(pApp);
  createDescriptorSets(pApp);
  createCommandBuffers(pApp);
}

void mainLoop(App *pApp) {
  double lastFrame = glfwGetTime();

  while (!glfwWindowShouldClose(pApp->window)) {
    double currentFrame = glfwGetTime();
    pApp->deltaTime = (float)(currentFrame - lastFrame);
    lastFrame = currentFrame;

    glfwPollEvents();
    updateInput(pApp);
    processInput(pApp);

    drawFrame(pApp);
  }

  vkDeviceWaitIdle(pApp->device);
}

void cleanup(App *pApp) {
  cleanupSwapChain(pApp);

  for (size_t i = 0; i < (size_t)MAX_FRAMES_IN_FLIGHT; i++) {
    vkDestroyBuffer(pApp->device, pApp->uniformBuffers[i], NULL);
    vkFreeMemory(pApp->device, pApp->uniformBuffersMemory[i], NULL);
  }
  free(pApp->uniformBuffers);
  free(pApp->uniformBuffersMemory);
  free(pApp->uniformBuffersMapped);

  vkDestroyDescriptorPool(pApp->device, pApp->descriptorPool, NULL);
  free(pApp->descriptorSets);

  vkDestroyDescriptorSetLayout(pApp->device, pApp->descriptorSetLayout, NULL);

  vkDestroyBuffer(pApp->device, pApp->indexBuffer, NULL);
  vkFreeMemory(pApp->device, pApp->indexBufferMemory, NULL);

  vkDestroyBuffer(pApp->device, pApp->vertexBuffer, NULL);
  vkFreeMemory(pApp->device, pApp->vertexBufferMemory, NULL);

  {
    size_t dataSize;
    vkGetPipelineCacheData(pApp->device, pApp->pipelineCache, &dataSize, NULL);
    void *data = malloc(dataSize);
    vkGetPipelineCacheData(pApp->device, pApp->pipelineCache, &dataSize, data);
    FILE *f = fopen("pipeline_cache.bin", "wb");
    if (f) {
      fwrite(data, 1, dataSize, f);
      fclose(f);
    }
    free(data);
  }

  destroySemaphores(pApp);
  destroyFences(pApp);

  vkDestroyCommandPool(pApp->device, pApp->copyCommandPool, NULL);

  vkDestroyCommandPool(pApp->device, pApp->commandPool, NULL);

  vkDestroyPipelineCache(pApp->device, pApp->pipelineCache, NULL);
  vkDestroyPipeline(pApp->device, pApp->graphicsPipeline, NULL);
  vkDestroyPipelineLayout(pApp->device, pApp->pipelineLayout, NULL);
  vkDestroyRenderPass(pApp->device, pApp->renderPass, NULL);

  free(pApp->commandBuffers);
  if (enableValidationLayers) {
    DestroyDebugUtilsMessengerEXT(pApp->instance, pApp->debugMessenger, NULL);
  }
  vkDestroyDevice(pApp->device, NULL);

  vkDestroySurfaceKHR(pApp->instance, pApp->surface, NULL);
  vkDestroyInstance(pApp->instance, NULL);

  glfwDestroyWindow(pApp->window);

  glfwTerminate();
}

bool verifyExtensionSupport(uint32_t extensionCount,
                            VkExtensionProperties *extensions,
                            uint32_t glfwExtensionCount,
                            const char **glfwExtensions) {

  for (uint32_t i = 0; i < glfwExtensionCount; i++) {
    bool extensionFound = false;
    for (uint32_t j = 0; j < extensionCount; j++) {
      if (strcmp(extensions[j].extensionName, glfwExtensions[i]) == 0) {
        extensionFound = true;
        break;
      }
    }
    if (!extensionFound) {
      return false;
    }
  }

  return true;
}

void createInstance(App *pApp) {
  if (enableValidationLayers && !checkValidationLayerSupport()) {
    printf("Validation layers requested but not available!\n");
    exit(1);
  }

  VkApplicationInfo appInfo = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                               .pApplicationName = WIN_TITLE,
                               .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
                               .pEngineName = "Engine_C",
                               .engineVersion = VK_MAKE_VERSION(1, 0, 0),
                               .apiVersion = VK_API_VERSION_1_0,
                               .pNext = NULL};

  uint32_t glfwExtensionCount = 0;
  const char **glfwExtensions;

  glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

  const char *glfwExtensionsWithDebug[glfwExtensionCount + 1];

  for (uint32_t i = 0; i < glfwExtensionCount; i++) {
    glfwExtensionsWithDebug[i] = glfwExtensions[i];
  }
  if (enableValidationLayers) {
    glfwExtensionsWithDebug[glfwExtensionCount] =
        VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
  }

  VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo = {0};
  VkInstanceCreateInfo createInfo = {.sType =
                                         VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
                                     .pApplicationInfo = &appInfo};
  if (enableValidationLayers) {
    createInfo.enabledLayerCount = validationLayerCount;
    createInfo.ppEnabledLayerNames = validationLayers;
    createInfo.enabledExtensionCount = glfwExtensionCount + 1;
    createInfo.ppEnabledExtensionNames = glfwExtensionsWithDebug;

    populateDebugMessengerCreateInfo(&debugCreateInfo);
    createInfo.pNext = (VkDebugUtilsMessengerCreateInfoEXT *)&debugCreateInfo;
  } else {
    createInfo.enabledLayerCount = 0;
    createInfo.enabledExtensionCount = glfwExtensionCount;
    createInfo.ppEnabledExtensionNames = glfwExtensions;
    createInfo.pNext = NULL;
  }

  if (vkCreateInstance(&createInfo, NULL, &pApp->instance) != VK_SUCCESS) {
    printf("Failed to create Vulkan Instance\n");
    exit(1);
  }

  uint32_t extensionCount = 0;
  vkEnumerateInstanceExtensionProperties(NULL, &extensionCount, NULL);

  VkExtensionProperties extensions[extensionCount];
  vkEnumerateInstanceExtensionProperties(NULL, &extensionCount, extensions);

  if (!verifyExtensionSupport(extensionCount, extensions, glfwExtensionCount,
                              glfwExtensions)) {
    printf("Missing extension support!\n");
    exit(1);
  }
}

void createSurface(App *pApp) {
  if (glfwCreateWindowSurface(pApp->instance, pApp->window, NULL,
                              &pApp->surface) != VK_SUCCESS) {
    printf("Failed to create window surface!\n");
    exit(5);
  }
}

void setupDebugMessenger(App *pApp) {
  if (!enableValidationLayers)
    return;

  VkDebugUtilsMessengerCreateInfoEXT createInfo = {0};
  populateDebugMessengerCreateInfo(&createInfo);

  if (CreateDebugUtilsMessengerEXT(pApp->instance, &createInfo, NULL,
                                   &pApp->debugMessenger) != VK_SUCCESS) {
    printf("Failed to setup debug messenger!\n");
    exit(2);
  }
}

bool checkValidationLayerSupport(void) {
  uint32_t layerCount;
  vkEnumerateInstanceLayerProperties(&layerCount, NULL);

  VkLayerProperties availableLayers[layerCount];
  vkEnumerateInstanceLayerProperties(&layerCount, availableLayers);

  for (uint32_t i = 0; i < validationLayerCount; i++) {
    bool layerFound = false;
    for (uint32_t j = 0; j < layerCount; j++) {
      if (strcmp(availableLayers[j].layerName, validationLayers[i]) == 0) {
        layerFound = true;
        break;
      }
    }
    if (!layerFound) {
      return false;
    }
  }

  return true;
}

VKAPI_ATTR VkBool32 VKAPI_CALL
debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
              VkDebugUtilsMessageTypeFlagsEXT messageType,
              const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
              void *pUserData) {
  (void)messageSeverity;
  (void)messageType;
  (void)pUserData;

  printf("validation layer: %s\n", pCallbackData->pMessage);

  return VK_FALSE;
}

VkResult CreateDebugUtilsMessengerEXT(
    VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT *pCreateInfo,
    const VkAllocationCallbacks *pAllocator,
    VkDebugUtilsMessengerEXT *pDebugMessenger) {
  PFN_vkCreateDebugUtilsMessengerEXT func =
      (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
          instance, "vkCreateDebugUtilsMessengerEXT");

  if (func != NULL) {
    return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
  } else {
    return VK_ERROR_EXTENSION_NOT_PRESENT;
  }
}

void DestroyDebugUtilsMessengerEXT(VkInstance instance,
                                   VkDebugUtilsMessengerEXT debugMessenger,
                                   const VkAllocationCallbacks *pAllocator) {
  PFN_vkDestroyDebugUtilsMessengerEXT func =
      (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
          instance, "vkDestroyDebugUtilsMessengerEXT");
  if (func != NULL) {
    func(instance, debugMessenger, pAllocator);
  }
}

void populateDebugMessengerCreateInfo(
    VkDebugUtilsMessengerCreateInfoEXT *createInfo) {
  createInfo->sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
  createInfo->messageSeverity =
      VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
      VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
  createInfo->messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                            VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                            VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
  createInfo->pfnUserCallback = debugCallback;
}

void createSyncObjects(App *pApp) {
  pApp->imageAvailableSemaphores =
      (VkSemaphore *)malloc(sizeof(VkSemaphore) * MAX_FRAMES_IN_FLIGHT);
  pApp->renderFinishedSemaphores =
      (VkSemaphore *)malloc(sizeof(VkSemaphore) * MAX_FRAMES_IN_FLIGHT);
  pApp->inFlightFences =
      (VkFence *)malloc(sizeof(VkFence) * MAX_FRAMES_IN_FLIGHT);

  VkSemaphoreCreateInfo semaphoreInfo = {0};
  semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

  VkFenceCreateInfo fenceInfo = {0};
  fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

  for (uint32_t i = 0; i < (uint32_t)MAX_FRAMES_IN_FLIGHT; i++) {
    if (vkCreateSemaphore(pApp->device, &semaphoreInfo, NULL,
                          &pApp->imageAvailableSemaphores[i]) != VK_SUCCESS) {
      printf("Failed to create imageAvailableSemaphore!\n");
      exit(15);
    }
    if (vkCreateSemaphore(pApp->device, &semaphoreInfo, NULL,
                          &pApp->renderFinishedSemaphores[i]) != VK_SUCCESS) {
      printf("Failed to create renderFinishedSemaphore!\n");
      exit(15);
    }
    if (vkCreateFence(pApp->device, &fenceInfo, NULL,
                      &pApp->inFlightFences[i]) != VK_SUCCESS) {
      printf("Failed to create fence!\n");
      exit(15);
    }
  }

  pApp->currentFrame = 0;
}

void destroySemaphores(App *pApp) {
  for (uint32_t i = 0; i < (uint32_t)MAX_FRAMES_IN_FLIGHT; i++) {
    vkDestroySemaphore(pApp->device, pApp->imageAvailableSemaphores[i], NULL);
    vkDestroySemaphore(pApp->device, pApp->renderFinishedSemaphores[i], NULL);
  }
  free(pApp->imageAvailableSemaphores);
  free(pApp->renderFinishedSemaphores);
  pApp->imageAvailableSemaphores = NULL;
  pApp->renderFinishedSemaphores = NULL;
}

void destroyFences(App *pApp) {
  for (uint32_t i = 0; i < (uint32_t)MAX_FRAMES_IN_FLIGHT; i++) {
    vkDestroyFence(pApp->device, pApp->inFlightFences[i], NULL);
  }
  free(pApp->inFlightFences);
  pApp->inFlightFences = NULL;
}

void drawFrame(App *pApp) {
  uint32_t frame = pApp->currentFrame;

  vkWaitForFences(pApp->device, 1, &pApp->inFlightFences[frame], VK_TRUE,
                  UINT64_MAX);

  uint32_t imageIndex;
  VkResult result = vkAcquireNextImageKHR(
      pApp->device, pApp->swapChain, UINT64_MAX,
      pApp->imageAvailableSemaphores[frame], VK_NULL_HANDLE, &imageIndex);

  if (result == VK_ERROR_OUT_OF_DATE_KHR) {
    recreateSwapChain(pApp);
    return;
  } else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
    printf("Failed to acquire swap chain image!\n");
    exit(17);
  }

  updateUniformBuffer(pApp);

  vkResetFences(pApp->device, 1, &pApp->inFlightFences[frame]);

  vkResetCommandBuffer(pApp->commandBuffers[frame], 0);
  recordCommandBuffer(pApp, pApp->commandBuffers[frame], imageIndex);

  VkSubmitInfo submitInfo = {0};
  submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

  VkSemaphore waitSemaphores[] = {pApp->imageAvailableSemaphores[frame]};
  VkPipelineStageFlags waitStages[] = {
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
  submitInfo.waitSemaphoreCount = 1;
  submitInfo.pWaitSemaphores = waitSemaphores;
  submitInfo.pWaitDstStageMask = waitStages;

  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &pApp->commandBuffers[frame];

  VkSemaphore signalSemaphores[] = {pApp->renderFinishedSemaphores[frame]};
  submitInfo.signalSemaphoreCount = 1;
  submitInfo.pSignalSemaphores = signalSemaphores;

  if (vkQueueSubmit(pApp->graphicsQueue, 1, &submitInfo,
                    pApp->inFlightFences[frame]) != VK_SUCCESS) {
    printf("Failed to submit draw command buffer!\n");
    exit(16);
  }

  VkPresentInfoKHR presentInfo = {0};
  presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;

  presentInfo.waitSemaphoreCount = 1;
  presentInfo.pWaitSemaphores = signalSemaphores;

  VkSwapchainKHR swapChains[] = {pApp->swapChain};
  presentInfo.swapchainCount = 1;
  presentInfo.pSwapchains = swapChains;
  presentInfo.pImageIndices = &imageIndex;

  presentInfo.pResults = NULL;

  VkResult queueResult = vkQueuePresentKHR(pApp->presentQueue, &presentInfo);

  if (queueResult == VK_ERROR_OUT_OF_DATE_KHR ||
      queueResult == VK_SUBOPTIMAL_KHR || pApp->framebufferResized) {
    pApp->framebufferResized = false;
    recreateSwapChain(pApp);
  } else if (queueResult != VK_SUCCESS) {
    printf("Failed to present swap chain image!\n");
    exit(17);
  }

  pApp->currentFrame = (pApp->currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

uint32_t clamp_u32(uint32_t n, uint32_t min, uint32_t max) {
  if (n < min)
    return min;
  if (n > max)
    return max;
  return n;
}
