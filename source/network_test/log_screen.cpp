#include "log_screen.h"

#include <cstdio>
#include <sys/stat.h>

namespace network_test {

namespace {

constexpr int kScreenWidth = 960;
constexpr int kScreenHeight = 544;
constexpr int kMargin = 12;
constexpr int kLineHeight = 22;
constexpr int kLineCount = (kScreenHeight - kMargin * 2) / kLineHeight;
constexpr int kFontPixelSize = 15;
constexpr const char *kFontFile = "app0:font.ttf";
constexpr const char *kLogFolder = "ux0:data/poochydex";
constexpr const char *kLogFile = "ux0:data/poochydex/network_test.log";
constexpr mode_t kFolderPermissions = 0777;
constexpr SDL_Color kTextColor = {255, 255, 255, 255};
constexpr SDL_Color kBackgroundColor = {33, 37, 41, 255};

} // namespace

LogScreen::~LogScreen()
{
   discardTextures();
   if (font) TTF_CloseFont(font);
   if (renderer) SDL_DestroyRenderer(renderer);
   if (window) SDL_DestroyWindow(window);
   TTF_Quit();
   SDL_Quit();
}

bool LogScreen::initialize()
{
   mkdir(kLogFolder, kFolderPermissions);
   std::remove(kLogFile);
   if (SDL_Init(SDL_INIT_VIDEO) != 0 || TTF_Init() != 0) return false;
   window = SDL_CreateWindow("Poochydex Vita", 0, 0, kScreenWidth, kScreenHeight, SDL_WINDOW_SHOWN);
   if (!window) return false;
   renderer =
      SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
   if (!renderer) return false;
   font = TTF_OpenFont(kFontFile, kFontPixelSize);
   return font != nullptr;
}

void LogScreen::add(const std::string &line)
{
   std::lock_guard<std::mutex> lock(mutex);
   lines.push_back(line);
   if (lines.size() > (size_t)kLineCount) lines.pop_front();
   hasNewLines = true;

   FILE *file = std::fopen(kLogFile, "ab");
   if (!file) return;
   std::fprintf(file, "%s\n", line.c_str());
   std::fclose(file);
}

void LogScreen::draw()
{
   createTextures();
   SDL_SetRenderDrawColor(renderer, kBackgroundColor.r, kBackgroundColor.g, kBackgroundColor.b,
                          kBackgroundColor.a);
   SDL_RenderClear(renderer);
   int top = kMargin;
   for (SDL_Texture *texture : textures) {
      SDL_Rect area = {kMargin, top, 0, 0};
      SDL_QueryTexture(texture, nullptr, nullptr, &area.w, &area.h);
      SDL_RenderCopy(renderer, texture, nullptr, &area);
      top += kLineHeight;
   }
   SDL_RenderPresent(renderer);
}

void LogScreen::discardTextures()
{
   for (SDL_Texture *texture : textures) SDL_DestroyTexture(texture);
   textures.clear();
}

void LogScreen::createTextures()
{
   std::deque<std::string> newLines;
   {
      std::lock_guard<std::mutex> lock(mutex);
      if (!hasNewLines) return;
      hasNewLines = false;
      newLines = lines;
   }
   discardTextures();
   for (const std::string &line : newLines) {
      SDL_Surface *surface = TTF_RenderUTF8_Blended(font, line.empty() ? " " : line.c_str(),
                                                    kTextColor);
      textures.push_back(SDL_CreateTextureFromSurface(renderer, surface));
      SDL_FreeSurface(surface);
   }
}

} // namespace network_test
