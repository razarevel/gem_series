#pragma once
#include "mai_config.h"
#include "mai_vk.h"

#include <glm/ext.hpp>
#include <glm/glm.hpp>
#include <string>

struct Skybox {
  uint32_t id;
  std::string name;
  MAI::Texture *tex;
};

struct SkyboxDrawInfo {
  MAI::CommandBuffer *buff;
  glm::mat4 proj;
  glm::mat4 view;
  glm::vec3 cameraPos;
  int skyboxId = 0;
};

struct Skyboxs {
  Skyboxs(MAI::Renderer *ren, VkFormat format = VK_FORMAT_UNDEFINED);
  ~Skyboxs();

  void draw(const SkyboxDrawInfo &info);

  const std::vector<Skybox> &getSkyboxs() const { return skyboxs; }

private:
  MAI::Renderer *ren;
  VkFormat format;

  MAI::Pipeline *pipeline_;
  std::vector<Skybox> skyboxs;

  void preparePipeline();
};
