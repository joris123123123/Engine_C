#ifndef APP_H
#define APP_H

#include <cglm/cglm.h>
#include <stdbool.h>
#include <stdint.h>
#include <threads.h>
#include <vulkan/vulkan_core.h>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#define MAX_KEYS 512
#define MAX_MOUSE_BUTTONS 8

typedef struct {
  bool keys[MAX_KEYS];
  bool keysPressed[MAX_KEYS];
  bool keysReleased[MAX_KEYS];
  bool mouseButtons[MAX_MOUSE_BUTTONS];
  bool mouseButtonsPressed[MAX_MOUSE_BUTTONS];
  bool mouseButtonsReleased[MAX_MOUSE_BUTTONS];
  double mouseX, mouseY;
  double mouseDeltaX, mouseDeltaY;
  bool cursorLocked;
} InputState;

typedef struct QueueFamilyIndices {
  uint32_t graphicsFamily;
  bool isGraphicsFamilySet;
  uint32_t presentFamily;
  bool isPresentFamilySet;
} QueueFamilyIndices;

typedef struct App {
  GLFWwindow *window;
  VkInstance instance;
  VkDebugUtilsMessengerEXT debugMessenger;
  VkSurfaceKHR surface;
  VkPhysicalDevice physicalDevice;
  VkPhysicalDeviceMemoryProperties memProperties;
  QueueFamilyIndices queueFamilyIndices;
  VkDevice device;
  VkQueue graphicsQueue;
  VkQueue presentQueue;
  VkSwapchainKHR swapChain;
  uint32_t swapChainImageCount;
  VkImage *swapChainImages;
  VkFormat swapChainImageFormat;
  VkExtent2D swapChainExtent;
  VkImageView *swapChainImageViews;
  VkImage depthImage;
  VkDeviceMemory depthImageMemory;
  VkImageView depthImageView;
  VkRenderPass renderPass;
  VkDescriptorSetLayout descriptorSetLayout;
  VkPipelineLayout pipelineLayout;
  VkPipelineCache pipelineCache;
  VkPipeline graphicsPipeline;
  VkDescriptorPool descriptorPool;
  VkDescriptorSet *descriptorSets;
  VkBuffer *uniformBuffers;
  VkDeviceMemory *uniformBuffersMemory;
  void **uniformBuffersMapped;
  VkFramebuffer *swapChainFramebuffers;
  VkBuffer vertexBuffer;
  VkDeviceMemory vertexBufferMemory;
  VkBuffer indexBuffer;
  VkDeviceMemory indexBufferMemory;
  VkCommandPool commandPool;
  VkCommandPool copyCommandPool;
  VkCommandBuffer *commandBuffers;
  VkSemaphore *imageAvailableSemaphores;
  VkSemaphore *renderFinishedSemaphores;
  VkFence *inFlightFences;
  bool framebufferResized;
  uint32_t currentFrame;

  InputState inputState;
  float yaw, pitch;
  vec3 cameraPos;
  vec3 cameraFront;
  vec3 cameraUp;
  float deltaTime;
} App;

extern const int MAX_FRAMES_IN_FLIGHT;
extern const uint32_t validationLayerCount;
extern const char *validationLayers[];
extern const uint32_t deviceExtensionCount;
extern const char *deviceExtensions[];
extern const bool enableValidationLayers;

void initVulkan(App *pApp);
void mainLoop(App *pApp);
void cleanup(App *pApp);

bool verifyExtensionSupport(uint32_t extensionCount,
                            VkExtensionProperties *extensions,
                            uint32_t glfwExtensionCount,
                            const char **glfwExtensions);
void createInstance(App *pApp);
void createSurface(App *pApp);
void setupDebugMessenger(App *pApp);
bool checkValidationLayerSupport(void);

VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData, void *pUserData);

VkResult CreateDebugUtilsMessengerEXT(
    VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT *pCreateInfo,
    const VkAllocationCallbacks *pAllocator,
    VkDebugUtilsMessengerEXT *pDebugMessenger);
void DestroyDebugUtilsMessengerEXT(VkInstance instance,
                                   VkDebugUtilsMessengerEXT debugMessenger,
                                   const VkAllocationCallbacks *pAllocator);
void populateDebugMessengerCreateInfo(
    VkDebugUtilsMessengerCreateInfoEXT *createInfo);

void createSyncObjects(App *pApp);
void destroySemaphores(App *pApp);
void destroyFences(App *pApp);
void drawFrame(App *pApp);

uint32_t clamp_u32(uint32_t n, uint32_t min, uint32_t max);

#endif
