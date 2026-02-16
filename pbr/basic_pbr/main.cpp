#include "model.h"
#include "stbi_image.h"
#include <iostream>
#include <ktx.h>
#include <maiApp.h>

const uint32_t KBrdfW = 256;
const uint32_t kBrdfH = 256;
const uint32_t KNumSamples = 1024;
const uint32_t kBufferSize = 4u * sizeof(uint16_t) * KBrdfW * kBrdfH;
void calculateLUT(MAI::Renderer *ren, void *output, uint32_t size);

int main() {
  MAI::WindowInfo info{
      .width = 1200,
      .height = 800,
      .appName = "Basic Physics Base Rendering",
  };

  MaiApp *app = new MaiApp(info);
  MAI::Renderer *ren = app->ren;

  MAI::Shader *vert = ren->createShader(CURRENT_DIR "spvs/skybox.vspv");
  MAI::Shader *frag = ren->createShader(CURRENT_DIR "spvs/skybox.fspv");
  MAI::Pipeline *pipeline = ren->createPipeline({
      .vert = vert,
      .frag = frag,
      .depthFormat = app->depthTexture->getDeptFormat(),
  });
  delete vert;
  delete frag;

  DrawFrameFunc beforeDraw = [&](MAI::CommandBuffer *buff, uint32_t width,
                                 uint32_t height, float ratio,
                                 float deltaSecond) {
    // model->modelBeforeDraw(buff);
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

    // model->draw({
    //     .buff = buff,
    //     .proj = p,
    //     .view = view,
    // });
    //
    // model->modelGui();

    const glm::mat4 m = glm::rotate(glm::mat4(1.0f), (float)glfwGetTime(),
                                    glm::vec3(0.0f, 0.0f, 1.0f));

    struct PushConstant {
      glm::mat4 view;
      glm::mat4 proj;
      glm::vec3 cameraPOs;
    } pc{};

    buff->bindPipeline(pipeline);
    buff->cmdPushConstant(&pc);
    buff->cmdDraw(4);
  };

  app->run(draw, beforeDraw);

  delete pipeline;
  ktxTexture_Destroy(ktxTexture(lutTexture));
  delete tex;
  delete model;
  delete app;
  return 0;
}

void calculateLUT(MAI::Renderer *ren, void *output, uint32_t size) {
  MAI::Shader *comp = ren->createShader(SHADERS_PATH "spvs/pbr.cspv");

  MAI::Pipeline *pipeline = ren->createComputePipeline({
      .comp = comp,
      .specInfo =
          {
              .enteries = {{.constantID = 0, .size = sizeof(KNumSamples)}},
              .data = &KNumSamples,
              .dataSize = sizeof(KNumSamples),
          },
  });

  MAI::Buffer *dstBuffer = ren->createBuffer({
      .usage = MAI::Storage_Buffer,
      .storage = MAI::HostVisible,
      .size = size,
  });

  MAI::CommandBuffer *buff = ren->acquireCommandBuffer();
  buff->bindComputePipeline(pipeline);
  struct {
    uint32_t w = KBrdfW;
    uint32_t h = kBrdfH;
    uint64_t addr = addr;
  } pc{
      .addr = ren->gpuAddress(dstBuffer),
  };

  buff->cmdPushConstant(&pc);
  buff->cmdDispatchThreadGroups({KBrdfW / 16, kBrdfH / 16, 1});

  buff->cmdBeginRendering({});
  buff->cmdEndRendering();
  ren->submit();

  ren->waitDeviceIdle();

  memcpy(output, ren->getMappedPtr(dstBuffer), kBufferSize);

  delete buff;
  delete comp;
  delete pipeline;
  delete dstBuffer;
}
