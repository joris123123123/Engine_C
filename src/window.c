#include "window.h"
#include "app.h"

const char *WIN_TITLE = "Engine_C";
const uint32_t WIN_WIDTH = 800;
const uint32_t WIN_HEIGHT = 600;

void framebufferResizeCallback(GLFWwindow *window, int width, int height) {
  (void)width;
  (void)height;
  App *pApp = (App *)glfwGetWindowUserPointer(window);
  if (pApp) {
    pApp->framebufferResized = true;
  }
}

void initWindow(App *pApp) {
  glfwInit();

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

  pApp->window = glfwCreateWindow(WIN_WIDTH, WIN_HEIGHT, WIN_TITLE, NULL, NULL);
  glfwSetWindowUserPointer(pApp->window, pApp);
  glfwSetFramebufferSizeCallback(pApp->window, framebufferResizeCallback);
}
