#include "maiApp.h"
#include <cstdio>
#include <glm/ext.hpp>
#include <glm/glm.hpp>
#include <iostream>
#include <random>

struct Vertex {
  glm::vec3 pos;
};

struct Wave {
  glm::vec2 direction;
  float amplitude;
  float wavelength;
  float speed;
  float padding;
} wav;

void GenerateMesh(int resolution, float size, std::vector<Vertex> &vertices,
                  std::vector<uint16_t> &indices);
std::vector<Wave> GenerateWaves(int cout);

int main() {
  MAI::WindowInfo info{
      .width = 1200,
      .height = 800,
      .appName = "Effective  Water Simulation",
  };

  MaiApp *app = new MaiApp(info);
  MAI::Renderer *ren = app->ren;

  MAI::Shader *vert = ren->createShader(
      CURRENT_DIR
      "gpugems/natural_effects/effective_water_simulation/main.vert");
  MAI::Shader *frag = ren->createShader(
      CURRENT_DIR
      "gpugems/natural_effects/effective_water_simulation/main.frag");

  MAI::Pipeline *pipeline = ren->createPipeline({
      .vert = vert,
      .frag = frag,
      .depthFormat = app->depthTexture->getDeptFormat(),
  });

  MAI::Pipeline *pipelineWired = ren->createPipeline({
      .vert = vert,
      .frag = frag,
      .depthFormat = app->depthTexture->getDeptFormat(),
      .polygon = MAI::PolygonMode::Line,
  });
  delete vert;
  delete frag;

  std::vector<Vertex> vertices;
  std::vector<uint16_t> indices;
  GenerateMesh(75, 100.0f, vertices, indices);

  MAI::Buffer *vertBuff = ren->createBuffer({
      .usage = MAI::Storage_Buffer,
      .storage = MAI::StorageType_Device,
      .size = vertices.size() * sizeof(Vertex),
      .data = vertices.data(),
  });
  MAI::Buffer *indexBuffer = ren->createBuffer({
      .usage = MAI::IndexBuffer,
      .storage = MAI::StorageType_Device,
      .size = sizeof(uint16_t) * indices.size(),
      .data = indices.data(),
  });

  std::vector<Wave> waves = GenerateWaves(8);

  MAI::Buffer *waveBuffer = ren->createBuffer({
      .usage = MAI::Storage_Buffer,
      .storage = MAI::StorageType_Device,
      .size = sizeof(Wave) * waves.size(),
      .data = waves.data(),
  });

  glm::vec3 pos = glm::vec3(0.0f, -1.200, -50.000);
  glm::vec3 rotate = glm::vec3(0.0f);
  glm::vec3 scale = glm::vec3(1.0f);
  glm::vec3 color = glm::vec3(0.0f, 1.0f, 1.0f);

  bool barryMode = false;

  wav = {
      .direction = glm::vec2(0.0, 1.0f),
      .amplitude = 0.3,
      .wavelength = 5.0,
      .speed = 20,
  };

  DrawFrameFunc beforeDraw = [&](MAI::CommandBuffer *buff, uint32_t width,
                                 uint32_t height, float ratio,
                                 float deltaSecond) {
    // buff->update(waveBuffer, waves.data(), waves.size());
  };

  DrawFrameFunc draw = [&](MAI::CommandBuffer *buff, uint32_t width,
                           uint32_t height, float ratio, float deltaSecond) {
    glm::mat4 p = glm::perspective(45.0f, ratio, 0.1f, 1000.0f);
    p[1][1] *= -1;
    glm::mat4 view = app->camera->GetViewMatrix();

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, pos);
    model = glm::scale(model, scale);

    struct PushConstant {
      glm::mat4 proj;
      glm::mat4 view;
      glm::mat4 model;
      glm::vec3 color;
      float time;
      uint64_t vertices;
      uint64_t wave;
    } pc{
        .proj = p,
        .view = view,
        .model = model,
        .color = color,
        .time = (float)glfwGetTime(),
        .vertices = ren->gpuAddress(vertBuff),
        .wave = ren->gpuAddress(waveBuffer),
    };
    if (barryMode)
      buff->bindPipeline(pipelineWired);
    else
      buff->bindPipeline(pipeline);
    buff->cmdPushConstant(&pc);
    buff->bindIndexBuffer(indexBuffer, 0, MAI::Uint16);
    buff->cmdDrawIndex(indices.size());

    if (const ImGuiViewport *v = ImGui::GetMainViewport()) {
      ImGui::SetNextWindowPos({v->WorkPos.x, v->WorkPos.y}, ImGuiCond_Always,
                              {0.0f, 0.0f});
      ImGui::SetNextWindowSize({v->WorkSize.x * 0.3f, v->WorkSize.y},
                               ImGuiCond_Always);
      ImGui::SetNextWindowBgAlpha(0.50f);
    }

    ImGui::Begin("Viewport");
    app->camera->camerGui();
    ImGui::InputFloat3("Pos", glm::value_ptr(pos));
    ImGui::InputFloat3("rotate", glm::value_ptr(rotate));
    ImGui::InputFloat3("scale", glm::value_ptr(scale));
    ImGui::InputFloat3("color", glm::value_ptr(color));
    ImGui::NewLine();
    {
      ImGui::Checkbox("Show Grid", &barryMode);
    }
    ImGui::NewLine();
    ImGui::InputFloat2("Wave Direction", glm::value_ptr(wav.direction));
    ImGui::InputFloat("Amplitude", &wav.amplitude);
    ImGui::InputFloat("WaveLength", &wav.wavelength);
    ImGui::InputFloat("Speed", &wav.speed);
    ImGui::End();
  };

  app->run(draw, beforeDraw);

  delete waveBuffer;
  delete pipelineWired;
  delete vertBuff;
  delete indexBuffer;
  delete pipeline;
  delete app;
}

std::vector<Wave> GenerateWaves(int count) {
  std::vector<Wave> waves;
  waves.reserve(count);

  std::mt19937 rng(1337);
  std::uniform_real_distribution<float> angleDist(0.0f, 2.0f * 3.1415926f);
  std::uniform_real_distribution<float> lengthDist(4.0f, 40.0f);

  const float gravity = 9.8f;

  for (int i = 0; i < count; i++) {
    float wavelength = lengthDist(rng);

    float amplitude = wavelength * 0.04f; // scaling factor

    float speed = std::sqrt(gravity * wavelength);

    float angle = angleDist(rng);
    glm::vec2 direction =
        glm::normalize(glm::vec2(std::cos(angle), std::sin(angle)));

    waves.push_back({direction, amplitude, wavelength, speed});
  }

  return waves;
}

void GenerateMesh(int resolution, float size, std::vector<Vertex> &vertices,
                  std::vector<uint16_t> &indices) {
  vertices.clear();
  indices.clear();

  int vertexCoutPerRow = resolution;
  float halfSize = size * 0.5f;

  // --- Generating vertices
  for (int z = 0; z < vertexCoutPerRow; z++)
    for (int x = 0; x < vertexCoutPerRow; x++) {
      float u = (float)x / (vertexCoutPerRow - 1);
      float v = (float)z / (vertexCoutPerRow - 1);
      float posX = u * size - halfSize;
      float posZ = v * size - halfSize;
      vertices.push_back({glm::vec3(posX, 0.0f, posZ)});
    }

  // --- indices vertices
  for (int z = 0; z < vertexCoutPerRow; z++)
    for (int x = 0; x < vertexCoutPerRow; x++) {
      int topLeft = z * vertexCoutPerRow + x;
      int topRight = topLeft + 1;
      int bottomLeft = (z + 1) * vertexCoutPerRow + x;
      int bottomRight = bottomLeft + 1;

      // triangle 1
      indices.push_back(topLeft);
      indices.push_back(bottomLeft);
      indices.push_back(topRight);

      // triangle 2
      indices.push_back(topRight);
      indices.push_back(bottomLeft);
      indices.push_back(bottomRight);
    }
}
