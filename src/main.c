#include "app.h"
#include "input.h"
#include "window.h"

int main(void) {
  App app = {0};

  initWindow(&app);
  initInput(&app);
  initVulkan(&app);
  mainLoop(&app);
  cleanup(&app);

  return 0;
}
