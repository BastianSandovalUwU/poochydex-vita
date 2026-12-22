#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

#include <SDL.h>
#include <SDL_ttf.h>

#include "gfx/pointers.h"

namespace gfx {

// The screens are drawn as if they had this size, the one of the Wii U version. The picture is
// reduced to 960x540, which leaves two empty rows at the top of the console and two at the bottom.
constexpr int kScreenWidth = 1280;
constexpr int kScreenHeight = 720;

constexpr SDL_Color kWhite = {255, 255, 255, 255};
constexpr SDL_Color kBlack = {0, 0, 0, 255};

enum class FontSize {
   Tiny,
   Small,
   Medium,
   Large,
};

enum class TextAlignment {
   Left,
   Center,
   Right,
};

// Where a pixel of the console is in the size of the screens. What is outside of them is moved to
// the nearest border.
SDL_FPoint positionOfPixel(float column, float row);

// Owns the window and draws on it. Only the main thread may use it.
class Renderer {
public:
   Renderer() = default;
   ~Renderer();
   Renderer(const Renderer &) = delete;
   Renderer &operator=(const Renderer &) = delete;

   // On failure, SDL_GetError() has the reason.
   bool initialize();

   void beginFrame(SDL_Color backgroundColor);
   void endFrame();

   // Keeps what is drawn from now on inside the area.
   void setClipArea(const SDL_Rect &area);
   void clearClipArea();

   void fillRect(const SDL_FRect &area, SDL_Color color);
   void drawTexture(SDL_Texture *texture, const SDL_FRect &area, SDL_Color tint = kWhite);
   void drawRotatedTexture(SDL_Texture *texture, const SDL_FRect &area, float degrees);

   // Centered vertically in the area. Text that does not fit is shortened with "...". When a frame
   // has too many new texts, the last ones are left for the next frames. Returns the drawn width.
   float drawText(const std::string &text, const SDL_FRect &area, FontSize fontSize,
                  SDL_Color color, TextAlignment alignment = TextAlignment::Left);

   // The width of the text when it is drawn in an area as wide as the screen, or zero when it was
   // left for the next frames.
   float measureText(const std::string &text, FontSize fontSize);

   // Starts at the top of the area and takes as many lines as it needs. When it does
   // not fit in the area, it is drawn with a smaller font.
   void drawParagraph(const std::string &text, const SDL_FRect &area, FontSize fontSize,
                      SDL_Color color, TextAlignment alignment = TextAlignment::Left);

   TexturePointer createTexture(SDL_Surface *surface);

   // White, so that it can be drawn with any tint.
   TexturePointer createRoundedRect(int width, int height, float radius);

private:
   struct TextLayout {
      FontSize fontSize;
      int maximumWidth;
      // Zero for texts of a single line.
      int paragraphHeight;
      TextAlignment paragraphAlignment = TextAlignment::Left;
   };

   struct CachedText {
      TexturePointer texture;
      float width = 0;
      float height = 0;
      uint32_t lastUsedFrame = 0;
   };

   bool openFonts();
   TTF_Font *fontFor(FontSize fontSize) const;
   std::string shortenToFit(TTF_Font *font, const std::string &text, int maximumWidth) const;
   SurfacePointer renderLine(const std::string &text, const TextLayout &layout) const;
   SurfacePointer renderParagraph(const std::string &text, const TextLayout &layout) const;
   CachedText renderText(const std::string &text, const TextLayout &layout);
   const CachedText *findOrRenderText(const std::string &text, const TextLayout &layout);
   void discardUnusedTexts();

   static constexpr int kFontCount = 4;

   SDL_Window *window = nullptr;
   SDL_Renderer *renderer = nullptr;
   TTF_Font *fonts[kFontCount] = {};
   std::unordered_map<std::string, CachedText> textCache;
   uint64_t textPreparationTicks = 0;
   uint32_t currentFrame = 0;
};

} // namespace gfx
