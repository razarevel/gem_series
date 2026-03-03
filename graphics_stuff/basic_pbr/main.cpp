#include "Shapes.h"
#include "maiApp.h"
#include "pbrTextures.h"
#include "skyboxs.h"
#include <iostream>

int main() {
  MAI::WindowInfo info{
      .width = 1200,
      .height = 800,
      .appName = "Lighting models",
  };

  MAI::MSAASample sampleLevel = MAI::Count_8_Bit;
  MaiApp *app = new MaiApp(info, sampleLevel);
  MAI::Renderer *ren = app->ren;

  Skyboxs *skyboxs = new Skyboxs(ren, app->depthTexture->getDeptFormat());

  MAI::Shader *vert =
      ren->createShader(CURRENT_DIR "graphics_stuff/basic_pbr/main.vert");
  MAI::Shader *frag =
      ren->createShader(CURRENT_DIR "graphics_stuff/basic_pbr/main.frag");
  MAI::Pipeline *pipeline = ren->createPipeline({
      .vert = vert,
      .frag = frag,
      .depthFormat = app->depthTexture->getDeptFormat(),
      .sampleCount = sampleLevel,
  });
  delete vert;
  delete frag;

  struct BufferPerFrame {
    glm::vec4 color;
    glm::vec4 lightPos;
    glm::vec4 lightColor;
    glm::vec4 cameraPos;
    float metallic;
    float roughness;
    float ao;
    uint32_t albedoTex;
    uint32_t normTex;
    uint32_t armTex;
  };

  MAI::Buffer *bufferPerFrame = ren->createBuffer({
      .usage = MAI::Storage_Buffer,
      .storage = MAI::StorageType_Device,
      .size = sizeof(BufferPerFrame),
  });

  Shape cube = Shapes::getCube(ren);
  Shape ball = Shapes::getSphere(ren);
  PbrTextures *pbrTextures = new PbrTextures(ren);

  glm::vec3 color = glm::vec3(1.0f, 0.0f, 0.0);
  glm::vec3 lightPos = glm::vec3(-10.0f, 10.0f, 10.0f);
  glm::vec3 lightColor = glm::vec3(300.0f, 300.0f, 300.0f);
  float metallic = 0.0f;
  float roughness = 0.20;
  float ao = 1.0f;

  uint32_t texId = 0;
  int syboxId = -1;

  DrawFrameFunc beforeDraw = [&](MAI::CommandBuffer *buff, uint32_t width,
                                 uint32_t height, float ratio,
                                 float deltaSecond) {
    PbrTextureInfo info = pbrTextures->getTexture(texId);
    BufferPerFrame buffData = {
        .color = glm::vec4(color, 1.0f),
        .lightPos = glm::vec4(lightPos, 1.0),
        .lightColor = glm::vec4(lightColor, 1.0),
        .cameraPos = glm::vec4(app->camera->Position, 1.0),
        .metallic = metallic,
        .roughness = roughness,
        .ao = ao,
        .albedoTex = info.albedo->getIndex(),
        .normTex = info.normal->getIndex(),
        .armTex = info.arm->getIndex(),
    };

    buff->update(bufferPerFrame, &buffData, sizeof(buffData));
  };

  DrawFrameFunc draw = [&](MAI::CommandBuffer *buff, uint32_t width,
                           uint32_t height, float ratio, float deltaSecond) {
    glm::mat4 proj = glm::perspective(45.0f, ratio, 0.1f, 1000.f);
    proj[1][1] *= -1;
    glm::mat4 view = app->camera->GetViewMatrix();

    skyboxs->draw({
        .buff = buff,
        .proj = proj,
        .view = view,
        .cameraPos = app->camera->Position,
        .skyboxId = syboxId,
    });

    struct PushConstant {
      glm::mat4 proj;
      glm::mat4 view;
      glm::mat4 model;
      uint64_t vertices;
      uint64_t buffData;
    } pc{
        .proj = proj,
        .view = view,
        .model = glm::mat4(1.0f),
        .vertices = ren->gpuAddress(ball.vertBuffer),
        .buffData = ren->gpuAddress(bufferPerFrame),
    };

    buff->cmdBindDepthState({
        .depthWriteEnable = true,
        .compareOp = MAI::Less,
    });

    buff->bindPipeline(pipeline);
    buff->cmdPushConstant(&pc);
    buff->bindIndexBuffer(ball.indexBuffer, 0, MAI::Uint16);
    buff->cmdDrawIndex(ball.indicesSize);

    if (const ImGuiViewport *v = ImGui::GetMainViewport()) {
      ImGui::SetNextWindowPos({v->WorkPos.x, v->WorkPos.y}, ImGuiCond_Always,
                              {0.0f, 0.0f});
      ImGui::SetNextWindowSize({v->WorkSize.x * 0.3f, v->WorkSize.y},
                               ImGuiCond_Always);
      ImGui::SetNextWindowBgAlpha(0.50f);
    }

    ImGui::Begin("Viewport");

    {
      if (ImGui::TreeNode("Colors")) {
        ImGui::ColorPicker3("albedo", glm::value_ptr(color));
        ImGui::NewLine();
        ImGui::ColorPicker3("lightColor", glm::value_ptr(lightColor));
        ImGui::TreePop();
      }
      ImGui::NewLine();
    }

    ImGui::SliderFloat("Metallic", &metallic, 0.0, 1);
    ImGui::SliderFloat("Roughness", &roughness, 0.0, 1);
    ImGui::SliderFloat("AO", &ao, 0.0, 1);
    ImGui::NewLine();
    ImGui::SliderFloat3("lightPos", glm::value_ptr(lightPos), -20.0f, 20.0f);
    ImGui::NewLine();

    ImGui::RadioButton("no skybox", &syboxId, -1);

    for (auto sky : skyboxs->getSkyboxs())
      ImGui::RadioButton(sky.name.c_str(), &syboxId, sky.id);

    ImGui::NewLine();
    {
      ImGui::Text("PBR Textures");
      ImVec2 size = ImVec2(100, 100);

      ImGui::BeginTable("Textures", 3);
      auto drawTex = [&](auto tex, uint32_t id) {
        if (tex) {
          ImGui::TableNextColumn();
          if (ImGui::ImageButton(std::to_string(id).c_str(), tex->getIndex(),
                                 size))
            texId = id;
        }
      };

      for (auto tex : pbrTextures->getAllTexturs())
        drawTex(tex.albedo, tex.id);

      ImGui::EndTable();
    }

    ImGui::End();
  };
  app->run(draw, beforeDraw);

  delete pbrTextures;
  delete bufferPerFrame;
  delete pipeline;
  Shapes::deleteShape(cube);
  Shapes::deleteShape(ball);
  delete skyboxs;
  delete app;
}
