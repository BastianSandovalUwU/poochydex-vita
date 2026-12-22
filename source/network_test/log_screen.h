#pragma once

#include <deque>
#include <mutex>
#include <string>
#include <vector>

#include <SDL.h>
#include <SDL_ttf.h>

namespace network_test {

// The last lines of a log, on the screen and in a file. Any thread can add lines, but only the main
// one can draw them.
class LogScreen {
public:
   LogScreen() = default;
   ~LogScreen();
   LogScreen(const LogScreen &) = delete;
   LogScreen &operator=(const LogScreen &) = delete;

   // On failure, SDL_GetError() has the reason. The file has it too.
   bool initialize();

   void add(const std::string &line);
   void draw();

private:
   void discardTextures();
   void createTextures();

   SDL_Window *window = nullptr;
   SDL_Renderer *renderer = nullptr;
   TTF_Font *font = nullptr;
   std::vector<SDL_Texture *> textures;

   std::mutex mutex;
   std::deque<std::string> lines;
   bool hasNewLines = false;
};

} // namespace network_test
