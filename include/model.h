#pragma once
#include "mai_config.h"
#include "mai_vk.h"

#include <glm/ext.hpp>
#include <glm/glm.hpp>

#include <assimp/scene.h>

struct MeshVertex {
  glm::vec3 pos;
  glm::vec3 norm;
  glm::vec2 uv;
  glm::vec3 tangent;
  glm::vec3 bitangent;
};

struct MeshTextures {
  std::string name;
  std::string type;
};

struct Mesh {
  std::vector<MeshVertex> vertices;
  std::vector<uint32_t> indices;
  std::vector<MeshTextures> textures;
};

struct ModelDrawInfo {
  MAI::CommandBuffer *buff;
  glm::mat4 proj;
  glm::mat4 view;
  glm::mat4 model = glm::mat4(1.0f);
  uint64_t bufferPerData;
};

struct ModelPerFrameData {
  glm::vec3 color = glm::vec3(1.0f);
  uint32_t albedo = 0;
  uint32_t normal = 0;
  uint32_t ao = 0;
  uint32_t metalRoughness = 0;
  uint32_t emissive = 0;
  uint32_t arm = 0;
};

struct MeshTextureInfo {
  std::string name;
  std::string type;
  MAI::Texture *tex;
};

struct Model {
  Model(MAI::Renderer *ren, const char *filename, const char *dir = nullptr);
  ~Model();

  void draw(const ModelDrawInfo &info);

  void modelBeforeDraw(MAI::CommandBuffer *buff);
  void modelGui();

private:
  MAI::Renderer *ren;
  MAI::Pipeline *pipeline;

  std::vector<Mesh> meshes;
  std::vector<std::string> loadTextures;
  std::vector<MeshTextureInfo> textures;

  MAI::Buffer *modelPerFrameBuffer;

  ModelPerFrameData modelPerFrameData;

  void preparePipeline();
  void processNode(const aiNode *node, aiScene *scene);
  std::vector<MeshTextures> prepareTextures(const char *dir,
                                            const aiMaterial *mat);
  MAI::Texture *loadTexture(const char *filename);
};
