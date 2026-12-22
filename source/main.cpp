#include <algorithm>
#include <atomic>
#include <thread>

#include <SDL.h>
#include <SDL_image.h>
#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>

#include "net/http.h"
#include "net/network.h"
#include "network_test/log_screen.h"
#include "network_test/network_test.h"

namespace {

constexpr int kFastestCpuMegahertz = 444;

void discardSdlEvents()
{
   SDL_Event event;
   while (SDL_PollEvent(&event)) {}
}

// Runs the network test on its own thread, one at a time.
class TestRunner {
public:
   explicit TestRunner(network_test::LogScreen &targetScreen)
      : screen(targetScreen)
   {
   }

   ~TestRunner()
   {
      if (thread.joinable()) thread.join();
   }

   bool isRunning() const
   {
      return running;
   }

   void start()
   {
      if (thread.joinable()) thread.join();
      running = true;
      thread = std::thread([this] {
         network_test::run([this](const std::string &line) { screen.add(line); });
         running = false;
      });
   }

private:
   network_test::LogScreen &screen;
   std::thread thread;
   std::atomic<bool> running{false};
};

// It never ends: the PS button closes the app.
[[noreturn]] void runMainLoop(network_test::LogScreen &screen)
{
   TestRunner runner(screen);
   runner.start();

   uint32_t previousButtons = 0;
   uint64_t previousMilliseconds = SDL_GetTicks64();
   while (true) {
      discardSdlEvents();
      SceCtrlData controls = {};
      sceCtrlPeekBufferPositive(0, &controls, 1);
      const uint32_t pressedButtons = controls.buttons & ~previousButtons;
      previousButtons = controls.buttons;
      if (!runner.isRunning() && (pressedButtons & (SCE_CTRL_CROSS | SCE_CTRL_TRIANGLE))) {
         if (pressedButtons & SCE_CTRL_TRIANGLE) scePowerSetArmClockFrequency(kFastestCpuMegahertz);
         runner.start();
      }

      screen.draw();
      sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
      const uint64_t currentMilliseconds = SDL_GetTicks64();
      network_test::longestFrameMilliseconds =
         std::max<int>(network_test::longestFrameMilliseconds,
                       (int)(currentMilliseconds - previousMilliseconds));
      previousMilliseconds = currentMilliseconds;
   }
}

} // namespace

int main()
{
   network_test::LogScreen screen;
   if (!screen.initialize()) {
      screen.add(std::string("The screen could not start: ") + SDL_GetError());
      return 1;
   }
   network::initialize();
   if (!http::initialize()) screen.add("curl could not start");

   // IMG_Init is not thread-safe: it has to finish before any thread starts decoding.
   IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
   runMainLoop(screen);
}
