#include "imgui.h"
#include "model.h"
#include "stbi_image.h"
#include <iostream>
#include <maiApp.h>

struct Vertex {
  glm::vec3 pos;
  glm::vec3 norm;
  glm::vec2 uv;
};

std::vector<Vertex> vertices = {
    {{10.0f, -0.5f, 10.0f}, {0.0f, 1.0f, 0.0f}, {10.0f, 0.0f}},
    {{-10.0f, -0.5f, 10.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}},
    {{-10.0f, -0.5f, -10.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 10.0f}},
    {{10.0f, -0.5f, 10.0f}, {0.0f, 1.0f, 0.0f}, {10.0f, 0.0f}},
    {{-10.0f, -0.5f, -10.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 10.0f}},
    {{10.0f, -0.5f, -10.0f}, {0.0f, 1.0f, 0.0f}, {10.0f, 10.0f}},
};

int main() {
  MAI::WindowInfo info{
      .width = 1200,
      .height = 800,
      .appName = "Lighting models",
  };

  MaiApp *app = new MaiApp(info);
  MAI::Renderer *ren = app->ren;

  Model *model = new Model(ren, RESOURCES_PATH
                           "assets/wine_barrel/wine_barrel_01_1k.gltf");

  struct BufferPerFrame {
    glm::vec4 lightPos;
    glm::vec4 lightColor;
    glm::vec4 viewPos;
    glm::vec4 specularColor;
    float ambientStrenght;
    float specularStrenght;
    uint32_t tbn = 1;
  } buffPerData;

  MAI::Buffer *buffPerFrame = ren->createBuffer({
      .usage = MAI::Uniform_Buffer,
      .storage = MAI::HostVisible,
      .size = sizeof(BufferPerFrame),
  });

  glm::vec3 lightPos = glm::vec3(1.2f, 1.0f, 2.0f);
  glm::vec3 lightColor = glm::vec3(1.0f);
  glm::vec3 specularColor = glm::vec3(1.0f);
  float ambientStrenght = 0.1;
  float specularStrenght = 32.0f;
  bool tbn = true;

  DrawFrameFunc beforeDraw = [&](MAI::CommandBuffer *buff, uint32_t width,
                                 uint32_t height, float ratio,
                                 float deltaSecond) {
    buffPerData = {
        .lightPos = glm::vec4(lightPos, 1.0f),
        .lightColor = glm::vec4(lightColor, 1.0f),
        .viewPos = glm::vec4(app->camera->Position, 1.0),
        .specularColor = glm::vec4(specularColor, 1.0f),
        .ambientStrenght = ambientStrenght,
        .specularStrenght = specularStrenght,
        .tbn = 0,
    };
    if (tbn)
      buffPerData.tbn = 1;

    buff->update(buffPerFrame, &buffPerData, sizeof(buffPerData));

    model->modelBeforeDraw(buff);
  };

  DrawFrameFunc draw = [&](MAI::CommandBuffer *buff, uint32_t width,
                           uint32_t height, float ratio, float deltaSecond) {
    glm::mat4 p = glm::perspective(45.0f, ratio, 0.1f, 1000.0f);
    p[1][1] *= -1;
    glm::mat4 view = app->camera->GetViewMatrix();

    buff->cmdBindDepthState({
        .depthWriteEnable = true,
        .compareOp = MAI::CompareOp::Less,
    });
    model->draw({
        .buff = buff,
        .proj = p,
        .view = view,
        .bufferPerData = ren->gpuAddress(buffPerFrame),
    });

    // imgui
    if (const ImGuiViewport *v = ImGui::GetMainViewport()) {
      ImGui::SetNextWindowPos({v->WorkPos.x, v->WorkPos.y}, ImGuiCond_Always,
                              {0.0f, 0.0f});
      ImGui::SetNextWindowSize({v->WorkSize.x * 0.3f, v->WorkSize.y},
                               ImGuiCond_Always);
      ImGui::SetNextWindowBgAlpha(0.50f);
    }

    ImGui::Begin("Viewport");
    ImGui::Text("Light Properties");
    ImGui::SliderFloat3("Light Pos", glm::value_ptr(lightPos), -20.0f, 20.0f);
    ImGui::InputFloat3("Light Color", glm::value_ptr(lightColor));
    ImGui::InputFloat3("Specular Color", glm::value_ptr(specularColor));
    ImGui::SliderFloat("Ambient Strenght", &ambientStrenght, 0.1, 1);
    ImGui::SliderFloat("Specular Strenght", &specularStrenght, 16.0, 128.0);
    ImGui::Checkbox("TBN", &tbn);
    ImGui::End();

    model->modelGui();
  };

  app->run(draw, beforeDraw);

  delete buffPerFrame;
  delete model;
  delete app;
}
