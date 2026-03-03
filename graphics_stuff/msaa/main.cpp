#include <maiApp.h>

int main() {
  MAI::WindowInfo info = {
      .width = 1200,
      .height = 800,
      .appName = "MSAA",
  };

  MaiApp *app = new MaiApp(info);
  MAI::Renderer *ren = app->ren;

  app->run([&](MAI::CommandBuffer *buff, uint32_t width, uint32_t height,
               float ratio, float deltaSecond) {});

  delete app;
  return 0;
}
