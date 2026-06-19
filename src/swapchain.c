#include "swapchain.h"
#include "app.h"
#include "device.h"
#include "pipeline.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

void createSwapChain(App *pApp) {
  SwapChainSupportDetails swapChainSupport =
      querySwapChainSupport(pApp->physicalDevice, pApp->surface);

  VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(
      swapChainSupport.formatCount, swapChainSupport.formats);
  VkPresentModeKHR presentMode = chooseSwapPresentMode(
      swapChainSupport.presentModeCount, swapChainSupport.presentModes);
  VkExtent2D extent =
      chooseSwapExtent(pApp->window, swapChainSupport.capabilities);

  uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1;
  if (swapChainSupport.capabilities.maxImageCount > 0 &&
      imageCount > swapChainSupport.capabilities.maxImageCount) {
    imageCount = swapChainSupport.capabilities.maxImageCount;
  }

  VkSwapchainCreateInfoKHR createInfo = {
      .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
      .surface = pApp->surface,
      .minImageCount = imageCount,
      .imageFormat = surfaceFormat.format,
      .imageColorSpace = surfaceFormat.colorSpace,
      .imageExtent = extent,
      .imageArrayLayers = 1,
      .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT};

  QueueFamilyIndices indices =
      findQueueFamilies(pApp->physicalDevice, pApp->surface);
  uint32_t queueFamilyIndices[] = {indices.graphicsFamily,
                                   indices.presentFamily};

  if (indices.graphicsFamily != indices.presentFamily) {
    createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
    createInfo.queueFamilyIndexCount = 2;
    createInfo.pQueueFamilyIndices = queueFamilyIndices;
  } else {
    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.queueFamilyIndexCount = 0;
    createInfo.pQueueFamilyIndices = NULL;
  }

  createInfo.preTransform = swapChainSupport.capabilities.currentTransform;
  createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  createInfo.presentMode = presentMode;
  createInfo.clipped = VK_TRUE;
  createInfo.oldSwapchain = VK_NULL_HANDLE;

  if (vkCreateSwapchainKHR(pApp->device, &createInfo, NULL, &pApp->swapChain) !=
      VK_SUCCESS) {
    printf("Failed to create Swap Chain!\n");
    exit(5);
  }

  vkGetSwapchainImagesKHR(pApp->device, pApp->swapChain, &imageCount, NULL);
  pApp->swapChainImages = (VkImage *)malloc(sizeof(VkImage) * imageCount);

  vkGetSwapchainImagesKHR(pApp->device, pApp->swapChain, &imageCount,
                          pApp->swapChainImages);
  pApp->swapChainImageCount = imageCount;

  pApp->swapChainImageFormat = surfaceFormat.format;
  pApp->swapChainExtent = extent;

  freeSwapChainSupport(&swapChainSupport);
}

void cleanupSwapChain(App *pApp) {
  for (uint32_t i = 0; i < pApp->swapChainImageCount; i++) {
    vkDestroyFramebuffer(pApp->device, pApp->swapChainFramebuffers[i], NULL);
  }
  free(pApp->swapChainFramebuffers);
  pApp->swapChainFramebuffers = NULL;

  vkDestroyImageView(pApp->device, pApp->depthImageView, NULL);
  vkDestroyImage(pApp->device, pApp->depthImage, NULL);
  vkFreeMemory(pApp->device, pApp->depthImageMemory, NULL);

  for (uint32_t i = 0; i < pApp->swapChainImageCount; i++) {
    vkDestroyImageView(pApp->device, pApp->swapChainImageViews[i], NULL);
  }
  free(pApp->swapChainImageViews);
  pApp->swapChainImageViews = NULL;

  free(pApp->swapChainImages);
  pApp->swapChainImages = NULL;

  vkDestroySwapchainKHR(pApp->device, pApp->swapChain, NULL);
}

void createImageViews(App *pApp) {
  pApp->swapChainImageViews =
      (VkImageView *)malloc(sizeof(VkImageView) * pApp->swapChainImageCount);

  for (uint32_t i = 0; i < pApp->swapChainImageCount; i++) {
    VkImageViewCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = pApp->swapChainImages[i],
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = pApp->swapChainImageFormat,
        .components.r = VK_COMPONENT_SWIZZLE_IDENTITY,
        .components.g = VK_COMPONENT_SWIZZLE_IDENTITY,
        .components.b = VK_COMPONENT_SWIZZLE_IDENTITY,
        .components.a = VK_COMPONENT_SWIZZLE_IDENTITY,
        .subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
        .subresourceRange.baseMipLevel = 0,
        .subresourceRange.levelCount = 1,
        .subresourceRange.baseArrayLayer = 0,
        .subresourceRange.layerCount = 1};

    if (vkCreateImageView(pApp->device, &createInfo, NULL,
                          &pApp->swapChainImageViews[i]) != VK_SUCCESS) {
      printf("Failed to create image views!\n");
      exit(6);
    }
  }
}

void recreateSwapChain(App *pApp) {
  int width = 0, height = 0;
  glfwGetFramebufferSize(pApp->window, &width, &height);
  while (width == 0 || height == 0) {
    glfwGetFramebufferSize(pApp->window, &width, &height);
    glfwWaitEvents();
  }

  vkDeviceWaitIdle(pApp->device);

  cleanupSwapChain(pApp);

  createSwapChain(pApp);
  createImageViews(pApp);
  createDepthResources(pApp);
  createFramebuffers(pApp);
}

SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device,
                                              VkSurfaceKHR surface) {
  SwapChainSupportDetails details = {0};

  vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface,
                                            &details.capabilities);

  uint32_t formatCount;
  vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, NULL);
  details.formatCount = formatCount;
  if (formatCount != 0) {
    details.formats =
        (VkSurfaceFormatKHR *)malloc(sizeof(VkSurfaceFormatKHR) * formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount,
                                         details.formats);
  } else {
    details.formats = NULL;
  }

  uint32_t presentCount;
  vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentCount,
                                            NULL);
  details.presentModeCount = presentCount;
  if (presentCount != 0) {
    details.presentModes =
        (VkPresentModeKHR *)malloc(sizeof(VkPresentModeKHR) * presentCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentCount,
                                              details.presentModes);
  } else {
    details.presentModes = NULL;
  }

  return details;
}

void freeSwapChainSupport(SwapChainSupportDetails *details) {
  free(details->formats);
  free(details->presentModes);
  details->formats = NULL;
  details->presentModes = NULL;
}

VkSurfaceFormatKHR
chooseSwapSurfaceFormat(uint32_t formatCount,
                        VkSurfaceFormatKHR *availableFormats) {
  for (uint32_t i = 0; i < formatCount; i++) {
    if (availableFormats[i].format == VK_FORMAT_B8G8R8A8_SRGB &&
        availableFormats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
      return availableFormats[i];
    }
  }
  return availableFormats[0];
}

VkPresentModeKHR
chooseSwapPresentMode(uint32_t presentModeCount,
                      VkPresentModeKHR *availablePresentModes) {
  for (uint32_t i = 0; i < presentModeCount; i++) {
    if (availablePresentModes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
      return availablePresentModes[i];
    }
  }
  return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D chooseSwapExtent(GLFWwindow *window,
                            VkSurfaceCapabilitiesKHR capabilities) {
  if (capabilities.currentExtent.width != UINT_MAX) {
    return capabilities.currentExtent;
  } else {
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);

    VkExtent2D actualExtent = {(uint32_t)width, (uint32_t)height};

    actualExtent.width =
        clamp_u32(actualExtent.width, capabilities.minImageExtent.width,
                  capabilities.maxImageExtent.width);
    actualExtent.height =
        clamp_u32(actualExtent.height, capabilities.minImageExtent.height,
                  capabilities.maxImageExtent.height);

    return actualExtent;
  }
}
