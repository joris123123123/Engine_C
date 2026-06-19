#include "device.h"
#include "app.h"
#include "swapchain.h"
#include <inttypes.h> // only for printing uint32_t l ~9
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void pickPhysicalDevice(App *pApp) {
  uint32_t deviceCount = 0;
  vkEnumeratePhysicalDevices(pApp->instance, &deviceCount, NULL);

  if (deviceCount == 0) {
    printf("Failed to find a GPU with Vulkan support!\n");
    exit(3);
  }

  VkPhysicalDevice devices[deviceCount];
  vkEnumeratePhysicalDevices(pApp->instance, &deviceCount, devices);

  VkPhysicalDevice device = VK_NULL_HANDLE;
  uint32_t deviceScore = 0;
  for (uint32_t i = 0; i < deviceCount; i++) {
    uint32_t score = rateDeviceSuitability(devices[i], pApp->surface);
    if (score > deviceScore) {
      deviceScore = score;
      device = devices[i];
    }
  }

  if (device == VK_NULL_HANDLE) {
    printf("Failed to find a suitable GPU!\n");
    exit(3);
  }
  pApp->physicalDevice = device;
  printf("GPU selected\n");

  vkGetPhysicalDeviceMemoryProperties(device, &pApp->memProperties);
  pApp->queueFamilyIndices = findQueueFamilies(device, pApp->surface);
}

uint32_t rateDeviceSuitability(VkPhysicalDevice device, VkSurfaceKHR surface) {
  VkPhysicalDeviceProperties deviceProperties;
  VkPhysicalDeviceFeatures deviceFeatures;
  vkGetPhysicalDeviceProperties(device, &deviceProperties);
  vkGetPhysicalDeviceFeatures(device, &deviceFeatures);

  uint32_t score = 0;

  if (deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
    score += 1000;
  }

  score += deviceProperties.limits.maxImageDimension2D;

  if (!deviceFeatures.geometryShader) {
    return 0;
  }

  QueueFamilyIndices indices = findQueueFamilies(device, surface);
  if (!indices.isGraphicsFamilySet) {
    printf("Queue Family not supported!\n");
    return 0;
  }

  bool extensionsSupported = checkDeviceExtensionSupport(device);
  if (!extensionsSupported) {
    printf("Required device extensions not supported!\n");
    return 0;
  }

  SwapChainSupportDetails swapChainSupport =
      querySwapChainSupport(device, surface);
  bool swapChainOk =
      swapChainSupport.formatCount > 0 && swapChainSupport.presentModeCount > 0;
  freeSwapChainSupport(&swapChainSupport);
  if (!swapChainOk) {
    printf("Swap chain not adequately supported!\n");
    return 0;
  }

  return score;
}

QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device,
                                     VkSurfaceKHR surface) {
  QueueFamilyIndices indices = {0};

  uint32_t queueFamilyCount = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, NULL);

  VkQueueFamilyProperties queueFamilyProperties[queueFamilyCount];
  vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount,
                                           queueFamilyProperties);

  for (uint32_t i = 0; i < queueFamilyCount; i++) {
    if (queueFamilyProperties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
      indices.graphicsFamily = i;
      indices.isGraphicsFamilySet = true;
    }

    VkBool32 presentSupport = false;
    vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentSupport);
    if (presentSupport) {
      indices.presentFamily = i;
      indices.isPresentFamilySet = true;
    }

    if (indices.isGraphicsFamilySet && indices.isPresentFamilySet) {
      break;
    }
  }

  return indices;
}

uint32_t getFamilyDeviceQueues(VkDeviceQueueCreateInfo *queues,
                               QueueFamilyIndices indices) {
  uint32_t count = 0;

  VkDeviceQueueCreateInfo graphicsQueueCreateInfo = {
      .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
      .queueFamilyIndex = indices.graphicsFamily,
      .queueCount = 1};

  float graphicsQueuePriority = 1.0f;
  graphicsQueueCreateInfo.pQueuePriorities = &graphicsQueuePriority;
  queues[count++] = graphicsQueueCreateInfo;

  if (indices.graphicsFamily != indices.presentFamily) {
    VkDeviceQueueCreateInfo presentQueueCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = indices.presentFamily,
        .queueCount = 1};

    float presentQueuePriority = 1.0f;
    presentQueueCreateInfo.pQueuePriorities = &presentQueuePriority;
    queues[count++] = presentQueueCreateInfo;
  }

  return count;
}

void createLogicalDevice(App *pApp) {
  QueueFamilyIndices indices =
      findQueueFamilies(pApp->physicalDevice, pApp->surface);

  VkPhysicalDeviceFeatures deviceFeatures;
  vkGetPhysicalDeviceFeatures(pApp->physicalDevice, &deviceFeatures);

  VkDeviceQueueCreateInfo queues[2];
  uint32_t queueCount = getFamilyDeviceQueues(queues, indices);

  VkDeviceCreateInfo createInfo = {
      .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
      .pQueueCreateInfos = queues,
      .queueCreateInfoCount = queueCount,
      .pEnabledFeatures = &deviceFeatures,
      .enabledExtensionCount = deviceExtensionCount,
      .ppEnabledExtensionNames = deviceExtensions};

  if (enableValidationLayers) {
    createInfo.enabledLayerCount = validationLayerCount;
    createInfo.ppEnabledLayerNames = validationLayers;
  } else {
    createInfo.enabledLayerCount = 0;
  }

  if (vkCreateDevice(pApp->physicalDevice, &createInfo, NULL, &pApp->device) !=
      VK_SUCCESS) {
    printf("Failed to create logical device!\n");
    exit(4);
  }

  vkGetDeviceQueue(pApp->device, pApp->queueFamilyIndices.graphicsFamily, 0,
                   &pApp->graphicsQueue);
  vkGetDeviceQueue(pApp->device, pApp->queueFamilyIndices.presentFamily, 0,
                   &pApp->presentQueue);
}

bool checkDeviceExtensionSupport(VkPhysicalDevice device) {
  uint32_t extensionCount;
  vkEnumerateDeviceExtensionProperties(device, NULL, &extensionCount, NULL);
  VkExtensionProperties availableExtensions[extensionCount];
  vkEnumerateDeviceExtensionProperties(device, NULL, &extensionCount,
                                       availableExtensions);

  for (uint32_t i = 0; i < deviceExtensionCount; i++) {
    bool extensionFound = false;
    for (uint32_t j = 0; j < extensionCount; j++) {
      if (strcmp(deviceExtensions[i], availableExtensions[j].extensionName) ==
          0) {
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
