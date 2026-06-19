#include "loadObjects.h"

const struct Vertex vertices[8] = {
    {{-0.5f, -0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}}, // 0: red
    {{0.5f, -0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}},  // 1: green
    {{0.5f, 0.5f, -0.5f}, {0.0f, 0.0f, 1.0f}},   // 2: blue
    {{-0.5f, 0.5f, -0.5f}, {1.0f, 1.0f, 0.0f}},  // 3: yellow
    {{-0.5f, -0.5f, 0.5f}, {0.0f, 1.0f, 1.0f}},  // 4: cyan
    {{0.5f, -0.5f, 0.5f}, {1.0f, 0.0f, 1.0f}},   // 5: magenta
    {{0.5f, 0.5f, 0.5f}, {1.0f, 1.0f, 1.0f}},    // 6: white
    {{-0.5f, 0.5f, 0.5f}, {0.5f, 0.5f, 0.5f}},   // 7: gray
};

const uint32_t VERTEX_COUNT = 8;

// CW from outside (normal points inward, opposite outward face normal)
const uint16_t indices[36] = {
    0, 1, 2, 0, 2, 3,    // front  (-z): N=(0,0,1)
    4, 6, 5, 4, 7, 6,    // back   (+z): N=(0,0,-1)
    0, 3, 7, 0, 7, 4,    // left   (-x): N=(1,0,0)
    5, 6, 2, 5, 2, 1,    // right  (+x): N=(-1,0,0)
    3, 2, 6, 3, 6, 7,    // top    (+y): N=(0,-1,0)
    0, 5, 1, 0, 4, 5,    // bottom (-y): N=(0,1,0)
};

const uint32_t INDICES_COUNT = 36;

VkVertexInputBindingDescription Vertex_getBindingDescription(void) {
  VkVertexInputBindingDescription bindingDescription = {0};
  bindingDescription.binding = 0;
  bindingDescription.stride = sizeof(struct Vertex);
  bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
  return bindingDescription;
}

void Vertex_getAttributeDescriptions(
    VkVertexInputAttributeDescription descriptions[2]) {
  descriptions[0].binding = 0;
  descriptions[0].location = 0;
  descriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT;
  descriptions[0].offset = offsetof(struct Vertex, pos);

  descriptions[1].binding = 0;
  descriptions[1].location = 1;
  descriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
  descriptions[1].offset = offsetof(struct Vertex, color);
}
