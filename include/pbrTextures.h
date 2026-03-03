#pragma once

#include "mai_config.h"
#include "mai_vk.h"
#include <cassert>
#include <string>

struct PbrTextureInfo {
  uint32_t id;
  std::string name;
  MAI::Texture *albedo = nullptr;
  MAI::Texture *normal = nullptr;
  MAI::Texture *arm = nullptr;
};

struct PbrTextures {
  PbrTextures(MAI::Renderer *ren);
  ~PbrTextures();

  PbrTextureInfo getTexture(uint32_t id) {
    for (auto texture : textures)
      if (texture.id == id)
        return texture;

    assert(false);
  };

  const std::vector<PbrTextureInfo> &getAllTexturs() const { return textures; }

private:
  std::vector<PbrTextureInfo> textures;
};
