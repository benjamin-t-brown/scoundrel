#include "game/GameManager.h"
#include "game/state.h"
#include "lib/sdl2w/Draw.h"
#include "lib/sdl2w/EmscriptenHelpers.h"
#include "lib/sdl2w/Events.h"
#include "lib/sdl2w/Init.h"
#include "lib/sdl2w/L10n.h"
#include "lib/sdl2w/Logger.h"
#include "lib/sdl2w/Store.h"
#include "lib/sdl2w/Window.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <exception>
#ifdef __vita__
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <psp2/io/stat.h>
#endif

void runProgram(int argc, char* argv[]) {
  sdl2w::L10n::init(std::vector<std::string>({"en"}));
  sdl2w::L10n::setEnabled(false);

  sdl2w::Store store;
  sdl2w::Window window(store,
                       {
                           .mode = sdl2w::DrawMode::GPU,
                           .title = TRANSLATE("Scoundrel"),
                           .w = program::WINDOW_WIDTH,
                           .h = program::WINDOW_HEIGHT,
                           .x = 25,
                           .y = 50,
                           .renderW = program::WINDOW_WIDTH,
                           .renderH = program::WINDOW_HEIGHT,
                       });

  sdl2w::setupStartupArgs(argc, argv, window);
  window.getDraw().setBackgroundColor({0, 0, 0, 255});
  window.getStore().loadAndStoreFont("default", "assets/cabal.ttf");
  window.getStore().loadAndStoreFont("monofonto", "assets/monofonto.ttf");

  program::GameManager game(window);
  game.load();
  window.setSoundPct(33);

  auto& events = window.getEvents();
  events.setKeyboardEvent(sdl2w::ON_KEY_PRESS, [&](std::string_view key, int) {
    game.handleKeyPress(std::string(key));
  });
  events.setMouseEvent(sdl2w::ON_MOUSE_DOWN, [&](int x, int y, int button) {
    if (button == sdl2w::Events::MOUSE_BUTTON_LEFT) {
      game.handleMouseClick(x, y);
    }
  });
  events.setMouseEvent(sdl2w::ON_MOUSE_MOVE, [&](int x, int y, int) {
    game.handleMouseMove(x, y);
  });

#ifdef __vita__
  events.setEventHandler([&](SDL_Event e) {
    if (e.type == SDL_FINGERDOWN || e.type == SDL_FINGERMOTION) {
      const SDL_TouchID frontTouch = SDL_GetTouchDevice(0);
      if (SDL_GetNumTouchDevices() == 0 || e.tfinger.touchId == frontTouch) {
        const double sx = e.tfinger.x * 960.0;
        const double sy = e.tfinger.y * 544.0;
        if (sx >= 117.0 && sx <= 117.0 + 725.0) {
          const int gx = static_cast<int>(((sx - 117.0) / 725.0) *
                                          program::WINDOW_WIDTH);
          const int gy =
              static_cast<int>((sy / 544.0) * program::WINDOW_HEIGHT);
          game.handleMouseMove(gx, gy);
          if (e.type == SDL_FINGERDOWN) {
            game.handleMouseClick(gx, gy);
          }
        }
      }
    }
  });
  SDL_Texture* bezelTex = nullptr;
#endif

  auto _initializeLoop = [&]() {
    sdl2w::renderSplash(window);
    return true;
  };

  auto _onInitialized = [&]() {
#ifdef __vita__
    bezelTex = IMG_LoadTexture(window.getDraw().getSdlRenderer(),
                               "app0:assets/vita_bezel.png");
    if (bezelTex) {
      window.getDraw().setBezelTexture(bezelTex);
    }
#endif
    game.start();
  };

  auto _mainLoop = [&]() {
    window.getDraw().setBackgroundColor({10, 10, 10, 255});

    if (!emshelpers::isEmscriptenEnv()) {
      if (events.isKeyPressed("Escape")) {
        return false;
      }
    }

    game.update(std::min(window.getDeltaTime(), 100));
    game.render();
    return true;
  };

  window.setInitTimeMax(500);
  window.startRenderLoop(_initializeLoop, _onInitialized, _mainLoop);

#ifdef __vita__
  if (bezelTex) {
    window.getDraw().setBezelTexture(nullptr);
    SDL_DestroyTexture(bezelTex);
  }
#endif
}

int main(int argc, char* argv[]) {
#ifdef __vita__
  sceIoMkdir("ux0:data/SCOUNDREL", 0777);
  sdl2w::Logger::setLogToFile(true, "ux0:data/SCOUNDREL/output.log");
#elif !defined(__EMSCRIPTEN__)
  sdl2w::Logger::setLogToFile(true);
#endif

  LOG(INFO) << "Start program" << LOG_ENDL;
  try {
#ifdef __vita__
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
#endif
    sdl2w::Window::init();
    srand(time(NULL));
    runProgram(argc, argv);
    sdl2w::Window::unInit();
  } catch (const std::string& e) {
    LOG(ERROR) << e << LOG_ENDL;
  } catch (const std::exception& e) {
    LOG(ERROR) << e.what() << LOG_ENDL;
  }
  LOG(INFO) << "End program" << LOG_ENDL;
  return 0;
}
