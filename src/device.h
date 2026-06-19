#ifndef DEVICE_H
#define DEVICE_H

#include "app.h"

void pickPhysicalDevice(App *pApp);
uint32_t rateDeviceSuitability(VkPhysicalDevice device, VkSurfaceKHR surface);
QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface);
uint32_t getFamilyDeviceQueues(VkDeviceQueueCreateInfo *queues, QueueFamilyIndices indices);
void createLogicalDevice(App *pApp);
bool checkDeviceExtensionSupport(VkPhysicalDevice device);

#endif
