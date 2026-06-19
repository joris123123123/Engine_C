#include "input.h"
#include <GLFW/glfw3.h>
#include <cglm/cglm.h>
#include <string.h>

void keyCallback(GLFWwindow *window, int key, int scancode, int action, int mods) {
  (void)scancode;
  (void)mods;
  App *pApp = (App *)glfwGetWindowUserPointer(window);
  if (!pApp) return;

  if (key >= 0 && key < MAX_KEYS) {
    if (action == GLFW_PRESS) {
      pApp->inputState.keys[key] = true;
      pApp->inputState.keysPressed[key] = true;
    } else if (action == GLFW_RELEASE) {
      pApp->inputState.keys[key] = false;
      pApp->inputState.keysReleased[key] = true;
    }
  }

  if (key == GLFW_KEY_TAB && action == GLFW_PRESS) {
    pApp->inputState.cursorLocked = !pApp->inputState.cursorLocked;
    if (pApp->inputState.cursorLocked) {
      glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
      glfwGetCursorPos(window, &pApp->inputState.mouseX,
                       &pApp->inputState.mouseY);
    } else {
      glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }
  }
}

void mouseButtonCallback(GLFWwindow *window, int button, int action, int mods) {
  (void)mods;
  App *pApp = (App *)glfwGetWindowUserPointer(window);
  if (!pApp) return;

  if (button >= 0 && button < MAX_MOUSE_BUTTONS) {
    if (action == GLFW_PRESS) {
      pApp->inputState.mouseButtons[button] = true;
      pApp->inputState.mouseButtonsPressed[button] = true;
    } else if (action == GLFW_RELEASE) {
      pApp->inputState.mouseButtons[button] = false;
      pApp->inputState.mouseButtonsReleased[button] = true;
    }
  }
}

void cursorPosCallback(GLFWwindow *window, double xpos, double ypos) {
  App *pApp = (App *)glfwGetWindowUserPointer(window);
  if (!pApp) return;

  pApp->inputState.mouseDeltaX = xpos - pApp->inputState.mouseX;
  pApp->inputState.mouseDeltaY = ypos - pApp->inputState.mouseY;
  pApp->inputState.mouseX = xpos;
  pApp->inputState.mouseY = ypos;
}

void scrollCallback(GLFWwindow *window, double xoffset, double yoffset) {
  (void)window;
  (void)xoffset;
  (void)yoffset;
}

void initInput(App *pApp) {
  glfwSetKeyCallback(pApp->window, keyCallback);
  glfwSetMouseButtonCallback(pApp->window, mouseButtonCallback);
  glfwSetCursorPosCallback(pApp->window, cursorPosCallback);
  glfwSetScrollCallback(pApp->window, scrollCallback);

  glfwGetCursorPos(pApp->window, &pApp->inputState.mouseX,
                   &pApp->inputState.mouseY);

  glm_vec3_copy((vec3){2.0f, 2.0f, 2.0f}, pApp->cameraPos);
  glm_vec3_copy((vec3){0.0f, 0.0f, 1.0f}, pApp->cameraUp);
  pApp->yaw = -135.0f;
  pApp->pitch = -35.264f;

  pApp->cameraFront[0] =
      cos(glm_rad(pApp->yaw)) * cos(glm_rad(pApp->pitch));
  pApp->cameraFront[1] = sin(glm_rad(pApp->pitch));
  pApp->cameraFront[2] =
      sin(glm_rad(pApp->yaw)) * cos(glm_rad(pApp->pitch));
  glm_vec3_normalize(pApp->cameraFront);
}

void updateInput(App *pApp) {
  memset(pApp->inputState.keysPressed, 0, sizeof(pApp->inputState.keysPressed));
  memset(pApp->inputState.keysReleased, 0,
         sizeof(pApp->inputState.keysReleased));
  memset(pApp->inputState.mouseButtonsPressed, 0,
         sizeof(pApp->inputState.mouseButtonsPressed));
  memset(pApp->inputState.mouseButtonsReleased, 0,
         sizeof(pApp->inputState.mouseButtonsReleased));
  pApp->inputState.mouseDeltaX = 0;
  pApp->inputState.mouseDeltaY = 0;
}

void processInput(App *pApp) {
  if (!pApp->inputState.cursorLocked) return;

  float speed = 2.5f * pApp->deltaTime;
  float sensitivity = 0.1f;

  pApp->yaw += pApp->inputState.mouseDeltaX * sensitivity;
  pApp->pitch -= pApp->inputState.mouseDeltaY * sensitivity;
  if (pApp->pitch > 89.0f) pApp->pitch = 89.0f;
  if (pApp->pitch < -89.0f) pApp->pitch = -89.0f;

  vec3 front;
  front[0] = cos(glm_rad(pApp->yaw)) * cos(glm_rad(pApp->pitch));
  front[1] = sin(glm_rad(pApp->pitch));
  front[2] = sin(glm_rad(pApp->yaw)) * cos(glm_rad(pApp->pitch));
  glm_vec3_normalize(front);
  glm_vec3_copy(front, pApp->cameraFront);

  vec3 right;
  glm_vec3_cross(pApp->cameraFront, pApp->cameraUp, right);
  glm_vec3_normalize(right);

  if (pApp->inputState.keys[GLFW_KEY_W]) {
    pApp->cameraPos[0] += pApp->cameraFront[0] * speed;
    pApp->cameraPos[1] += pApp->cameraFront[1] * speed;
    pApp->cameraPos[2] += pApp->cameraFront[2] * speed;
  }
  if (pApp->inputState.keys[GLFW_KEY_S]) {
    pApp->cameraPos[0] -= pApp->cameraFront[0] * speed;
    pApp->cameraPos[1] -= pApp->cameraFront[1] * speed;
    pApp->cameraPos[2] -= pApp->cameraFront[2] * speed;
  }
  if (pApp->inputState.keys[GLFW_KEY_A]) {
    pApp->cameraPos[0] -= right[0] * speed;
    pApp->cameraPos[1] -= right[1] * speed;
    pApp->cameraPos[2] -= right[2] * speed;
  }
  if (pApp->inputState.keys[GLFW_KEY_D]) {
    pApp->cameraPos[0] += right[0] * speed;
    pApp->cameraPos[1] += right[1] * speed;
    pApp->cameraPos[2] += right[2] * speed;
  }
  if (pApp->inputState.keys[GLFW_KEY_SPACE]) {
    pApp->cameraPos[1] += speed;
  }
  if (pApp->inputState.keys[GLFW_KEY_LEFT_SHIFT]) {
    pApp->cameraPos[1] -= speed;
  }
}
