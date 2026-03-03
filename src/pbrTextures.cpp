#include "pbrTextures.h"
#include "stbi_image.h"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <mutex>
#include <thread>

namespace fs = std::filesystem;

namespace PBR {
uint32_t count = 0;
std::mutex mtx;
}; // namespace PBR

std::string texturePath = RESOURCES_PATH "textures/";

void loadTexture(MAI::Renderer *ren, std::string name,
                 std::vector<PbrTextureInfo> &textureInfo);

PbrTextures::PbrTextures(MAI::Renderer *ren) {

  std::vector<std::jthread> threads;
  for (const auto &entry : fs::directory_iterator(texturePath)) {
    std::string str = entry.path();
    std::replace(str.begin(), str.end(), '\\', '/');
    std::string name = str;
    name = name.substr(str.find_last_of('/') + 1);
    threads.emplace_back(loadTexture, ren, name, std::ref(textures));
  }
}

void loadTexture(MAI::Renderer *ren, std::string name,
                 std::vector<PbrTextureInfo> &textureInfo) {
  PbrTextureInfo info;
  info.name = name;
  std::string dir = texturePath + name;
  for (const auto &entry : fs::directory_iterator(dir)) {
    std::string str = entry.path();
    int w, h;
    const stbi_uc *img = stbi_load(str.c_str(), &w, &h, nullptr, 4);
    assert(img);

    MAI::Texture *tex = ren->createImage({
        .type = MAI::TextureType_2D,
        .format = MAI::Format_RGBA_S8,
        .dimensions = {(uint32_t)w, (uint32_t)h},
        .data = img,
        .usage = MAI::Sampled_Bit,
    });

    if (str.find("diff") != std::string::npos)
      info.albedo = tex;
    else if (str.find("nor") != std::string::npos)
      info.normal = tex;
    else if (str.find("arm") != std::string::npos)
      info.arm = tex;
    else
      delete tex;

    stbi_image_free((void *)img);
  }

  std::lock_guard<std::mutex> lock(PBR::mtx);
  info.id = PBR::count;
  textureInfo.emplace_back(info);
  PBR::count++;
}

PbrTextures::~PbrTextures() {
  for (auto tex : textures) {
    if (tex.albedo)
      delete tex.albedo;
    if (tex.normal)
      delete tex.normal;
    if (tex.arm)
      delete tex.arm;
  }
}
