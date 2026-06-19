#ifndef WINDOW_H
#define WINDOW_H

#include "app.h"

extern const char *WIN_TITLE;
extern const uint32_t WIN_WIDTH;
extern const uint32_t WIN_HEIGHT;

void initWindow(App *pApp);
void framebufferResizeCallback(GLFWwindow *window, int width, int height);

#endif
