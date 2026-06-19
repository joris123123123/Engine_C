#ifndef LOADOBJECTS_H
#define LOADOBJECTS_H

#include <cglm/cglm.h>
#include <cglm/types.h>
#include <stddef.h>
#include <stdint.h>
#include <vulkan/vulkan.h>

struct Vertex {
  vec3 pos;
  vec3 color;
};

struct UniformBuffer {
  mat4 model;
  mat4 view;
  mat4 proj;
};

VkVertexInputBindingDescription Vertex_getBindingDescription(void);
void Vertex_getAttributeDescriptions(
    VkVertexInputAttributeDescription descriptions[2]);

extern const struct Vertex vertices[8];
extern const uint32_t VERTEX_COUNT;

extern const uint16_t indices[36];
extern const uint32_t INDICES_COUNT;

#endif
