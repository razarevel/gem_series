#include "skyboxs.h"
#include "stbi_image.h"
#include <Bitmap.h>
#include <UtilsCubemap.h>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <ktx.h>
#include <mutex>
#include <thread>

namespace fs = std::filesystem;

namespace {
uint32_t count = 0;
std::mutex mtx;
}; // namespace

std::string path = RESOURCES_PATH "skybox";

void loadCubemap(MAI::Renderer *ren, std::string name,
                 std::vector<Skybox> &skyboxs) {
  int w, h;
  std::string dir = path + "/" + name;
  const float *img = stbi_loadf(dir.c_str(), &w, &h, nullptr, 4);
  assert(img);
  Bitmap in(w, h, 4, eBitmapFormat_Float, img);
  Bitmap out = convertEquirectangularMapToVerticalCross(in);
  stbi_image_free((void *)img);

  Bitmap cubemap = convertVerticalCrossToCubeMapFaces(out);

  MAI::Texture *cube = ren->createImage({
      .type = MAI::TextureType_Cube,
      .format = MAI::Format_RGBA_F32,
      .dimensions = {(uint32_t)cubemap.w_, (uint32_t)cubemap.h_},
      .data = cubemap.data_.data(),
      .usage = MAI::Sampled_Bit,
  });

  std::lock_guard<std::mutex> lock(mtx);
  skyboxs.emplace_back(Skybox{
      .id = count,
      .name = name,
      .tex = cube,
  });
  count++;
}

Skyboxs::Skyboxs(MAI::Renderer *ren, VkFormat format)
    : ren(ren), format(format) {
  preparePipeline();

  std::vector<std::jthread> threads;
  for (const auto &entry : fs::directory_iterator(path)) {
    std::string str = entry.path();
    std::replace(str.begin(), str.end(), '\\', '/');
    std::string name = str;
    name = name.substr(str.find_last_of('/') + 1);
    threads.emplace_back(loadCubemap, ren, name, std::ref(skyboxs));
  }
}

void Skyboxs::preparePipeline() {
  MAI::Shader *vert = ren->createShader(SHADERS_PATH "skybox.vert");
  MAI::Shader *frag = ren->createShader(SHADERS_PATH "skybox.frag");

  pipeline_ = ren->createPipeline({
      .vert = vert,
      .frag = frag,
      .depthFormat = format,
  });
  delete vert;
  delete frag;
}

void Skyboxs::draw(const SkyboxDrawInfo &info) {
  if (info.skyboxId == -1)
    return;

  struct PushConstant {
    glm::mat4 view;
    glm::mat4 proj;
    glm::vec4 cameraPos;
    uint32_t textureId;
  } pc = {
      .view = info.view,
      .proj = info.proj,
      .cameraPos = glm::vec4(info.cameraPos, 1.0),
      .textureId = skyboxs[info.skyboxId].tex->getIndex(),
  };
  info.buff->bindPipeline(pipeline_);
  info.buff->cmdPushConstant(&pc);
  info.buff->cmdDraw(36);
}

Skyboxs::~Skyboxs() {
  delete pipeline_;
  for (auto skybox : skyboxs)
    delete skybox.tex;
}
