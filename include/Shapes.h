#pragma once
#include "mai_config.h"
#include "mai_vk.h"

#include <glm/ext.hpp>
#include <glm/glm.hpp>

struct Shape {
  MAI::Buffer *vertBuffer;
  MAI::Buffer *indexBuffer;
  uint32_t indicesSize;
};

struct Shapes {
  static Shape getCube(MAI::Renderer *ren);
  static Shape getSphere(MAI::Renderer *ren);

  static void deleteShape(Shape &shape);
};
