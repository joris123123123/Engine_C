#ifndef SWAPCHAIN_H
#define SWAPCHAIN_H

#include "app.h"

typedef struct SwapChainSupportDetails {
  VkSurfaceCapabilitiesKHR capabilities;
  uint32_t formatCount;
  VkSurfaceFormatKHR *formats;
  uint32_t presentModeCount;
  VkPresentModeKHR *presentModes;
} SwapChainSupportDetails;

SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device, VkSurfaceKHR surface);
void freeSwapChainSupport(SwapChainSupportDetails *details);
VkSurfaceFormatKHR chooseSwapSurfaceFormat(uint32_t formatCount, VkSurfaceFormatKHR *availableFormats);
VkPresentModeKHR chooseSwapPresentMode(uint32_t presentModeCount, VkPresentModeKHR *availablePresentModes);
VkExtent2D chooseSwapExtent(GLFWwindow *window, VkSurfaceCapabilitiesKHR capabilities);

void createSwapChain(App *pApp);
void cleanupSwapChain(App *pApp);
void createImageViews(App *pApp);
void recreateSwapChain(App *pApp);

#endif
