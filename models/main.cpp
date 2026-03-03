#include "maiApp.h"
#include <model.h>

int main() {
  MAI::WindowInfo info{
      .width = 1200,
      .height = 800,
      .appName = "Model Testing",
  };

  MaiApp *app = new MaiApp(info);
  MAI::Renderer *ren = app->ren;

  Model *model = new Model(ren, RESOURCES_PATH "assets/bmd2/bmd2.FBX",
                           RESOURCES_PATH "assets/bmd2/");

  DrawFrameFunc beforeDraw =
      [&](MAI::CommandBuffer *buff, uint32_t width, uint32_t height,
          float ratio, float deltaSecond) { model->modelBeforeDraw(buff); };

  DrawFrameFunc draw = [&](MAI::CommandBuffer *buff, uint32_t width,
                           uint32_t height, float ratio, float deltaSecond) {
    glm::mat4 p = glm::perspective(45.0f, ratio, 0.1f, 1000.0f);
    p[1][1] *= -1;
    glm::mat4 view = app->camera->GetViewMatrix();

    model->draw({
        .buff = buff,
        .proj = p,
        .view = view,
        .model = glm::mat4(1.0f),
    });

    model->modelGui();
  };

  app->run(draw);

  delete model;
  delete app;
}
