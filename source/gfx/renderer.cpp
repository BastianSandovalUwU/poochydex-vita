#include "renderer.h"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "gfx/shapes.h"

namespace gfx {

namespace {

constexpr const char *kWindowTitle = "Poochydex Vita";
constexpr const char *kFontFile = "app0:font.ttf";
constexpr int kConsoleWidth = 960;
constexpr int kConsoleHeight = 544;
constexpr float kPixelsPerUnit = (float)kConsoleWidth / kScreenWidth;
constexpr float kTopBorder = (kConsoleHeight - kScreenHeight * kPixelsPerUnit) / 2;
constexpr const char *kEllipsis = "...";
constexpr int kFontSizes[] = {17, 20, 24, 36};
// Relative to the size of the font. Its own spacing, close to 1.5, takes too much room.
constexpr float kLineSpacing = 1.25f;
constexpr uint32_t kFramesToKeepUnusedText = 300;
// Preparing many new texts at once would make the scroll stutter.
constexpr uint64_t kTextMillisecondsPerFrame = 4;
constexpr uint64_t kMillisecondsPerSecond = 1000;

// In UTF-8 every byte of a character except the first one starts with the bits 10.
constexpr unsigned char kUtf8PrefixMask = 0xC0;
constexpr unsigned char kUtf8ContinuationPrefix = 0x80;

std::string firstCharacters(const std::string &text, int characterCount)
{
   size_t byteCount = 0;
   for (; byteCount < text.size(); ++byteCount) {
      const bool startsCharacter = (text[byteCount] & kUtf8PrefixMask) != kUtf8ContinuationPrefix;
      if (startsCharacter && characterCount-- == 0) break;
   }
   while (byteCount > 0 && text[byteCount - 1] == ' ') --byteCount;
   return text.substr(0, byteCount);
}

// The texts are prepared with the pixels of the console. They stay sharp as long as they are not
// scaled and begin in a whole pixel.
int pixelsOf(int units)
{
   return (int)std::lround(units * kPixelsPerUnit);
}

float roundToPixel(float position)
{
   return std::round(position * kPixelsPerUnit) / kPixelsPerUnit;
}

float leftOf(TextAlignment alignment, const SDL_FRect &area, float width)
{
   if (alignment == TextAlignment::Center) return area.x + (area.w - width) / 2;
   if (alignment == TextAlignment::Right) return area.x + area.w - width;
   return area.x;
}

int fontAlignmentOf(TextAlignment alignment)
{
   if (alignment == TextAlignment::Center) return TTF_WRAPPED_ALIGN_CENTER;
   if (alignment == TextAlignment::Right) return TTF_WRAPPED_ALIGN_RIGHT;
   return TTF_WRAPPED_ALIGN_LEFT;
}

} // namespace

SDL_FPoint positionOfPixel(float column, float row)
{
   return {std::clamp<float>(column / kPixelsPerUnit, 0, kScreenWidth - 1),
           std::clamp<float>((row - kTopBorder) / kPixelsPerUnit, 0, kScreenHeight - 1)};
}

Renderer::~Renderer()
{
   textCache.clear();
   for (TTF_Font *font : fonts) {
      if (font) TTF_CloseFont(font);
   }
   if (renderer) SDL_DestroyRenderer(renderer);
   if (window) SDL_DestroyWindow(window);
   TTF_Quit();
   SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

bool Renderer::initialize()
{
   SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
   // Without it, SDL keeps the console awake as long as the app is open.
   SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");
   if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) return false;

   window =
      SDL_CreateWindow(kWindowTitle, 0, 0, kConsoleWidth, kConsoleHeight, SDL_WINDOW_SHOWN);
   if (!window) return false;

   renderer =
      SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
   if (!renderer) return false;

   SDL_RenderSetLogicalSize(renderer, kScreenWidth, kScreenHeight);
   SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
   return openFonts();
}

bool Renderer::openFonts()
{
   if (TTF_Init() != 0) return false;

   for (int fontIndex = 0; fontIndex < kFontCount; ++fontIndex) {
      const int fontPixels = pixelsOf(kFontSizes[fontIndex]);
      fonts[fontIndex] = TTF_OpenFont(kFontFile, fontPixels);
      if (!fonts[fontIndex]) return false;
      TTF_SetFontHinting(fonts[fontIndex], TTF_HINTING_LIGHT);
      TTF_SetFontLineSkip(fonts[fontIndex], (int)std::lround(fontPixels * kLineSpacing));
   }
   return true;
}

void Renderer::beginFrame(SDL_Color backgroundColor)
{
   SDL_SetRenderDrawColor(renderer, backgroundColor.r, backgroundColor.g, backgroundColor.b,
                          backgroundColor.a);
   SDL_RenderClear(renderer);
   textPreparationTicks = 0;
}

void Renderer::endFrame()
{
   SDL_RenderPresent(renderer);
   discardUnusedTexts();
   ++currentFrame;
}

void Renderer::setClipArea(const SDL_Rect &area)
{
   SDL_RenderSetClipRect(renderer, &area);
}

void Renderer::clearClipArea()
{
   SDL_RenderSetClipRect(renderer, nullptr);
}

void Renderer::fillRect(const SDL_FRect &area, SDL_Color color)
{
   SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
   SDL_RenderFillRectF(renderer, &area);
}

void Renderer::drawTexture(SDL_Texture *texture, const SDL_FRect &area, SDL_Color tint)
{
   if (!texture) return;
   SDL_SetTextureColorMod(texture, tint.r, tint.g, tint.b);
   SDL_SetTextureAlphaMod(texture, tint.a);
   SDL_RenderCopyF(renderer, texture, nullptr, &area);
}

void Renderer::drawRotatedTexture(SDL_Texture *texture, const SDL_FRect &area, float degrees)
{
   if (!texture) return;
   SDL_RenderCopyExF(renderer, texture, nullptr, &area, degrees, nullptr, SDL_FLIP_NONE);
}

float Renderer::drawText(const std::string &text, const SDL_FRect &area, FontSize fontSize,
                         SDL_Color color, TextAlignment alignment)
{
   const CachedText *cachedText = findOrRenderText(text, {fontSize, (int)area.w, 0});
   if (!cachedText) return 0;

   const float left = leftOf(alignment, area, cachedText->width);
   const float top = area.y + (area.h - cachedText->height) / 2;

   const SDL_FRect textArea = {roundToPixel(left), roundToPixel(top), cachedText->width,
                               cachedText->height};
   drawTexture(cachedText->texture.get(), textArea, color);
   return textArea.w;
}

float Renderer::measureText(const std::string &text, FontSize fontSize)
{
   const CachedText *cachedText = findOrRenderText(text, {fontSize, kScreenWidth, 0});
   return cachedText ? cachedText->width : 0;
}

void Renderer::drawParagraph(const std::string &text, const SDL_FRect &area, FontSize fontSize,
                             SDL_Color color, TextAlignment alignment)
{
   const CachedText *cachedText =
      findOrRenderText(text, {fontSize, (int)area.w, (int)area.h, alignment});
   if (!cachedText) return;

   const float left = roundToPixel(leftOf(alignment, area, cachedText->width));
   const SDL_FRect textArea = {left, roundToPixel(area.y), cachedText->width, cachedText->height};
   drawTexture(cachedText->texture.get(), textArea, color);
}

TexturePointer Renderer::createTexture(SDL_Surface *surface)
{
   return TexturePointer(SDL_CreateTextureFromSurface(renderer, surface));
}

TexturePointer Renderer::createRoundedRect(int width, int height, float radius)
{
   const SurfacePointer canvas = createCanvas(width, height);
   // Where the texture is scaled, its corners mix with the pixels around them, which are black in
   // a new canvas and would leave a dark line.
   SDL_FillRect(canvas.get(), nullptr,
                SDL_MapRGBA(canvas->format, kWhite.r, kWhite.g, kWhite.b, SDL_ALPHA_TRANSPARENT));
   paintRoundedRect(canvas.get(), {{0, 0, (float)width, (float)height}, radius, kWhite});
   return createTexture(canvas.get());
}

TTF_Font *Renderer::fontFor(FontSize fontSize) const
{
   return fonts[static_cast<int>(fontSize)];
}

std::string Renderer::shortenToFit(TTF_Font *font, const std::string &text, int maximumWidth) const
{
   int ellipsisWidth = 0;
   TTF_SizeUTF8(font, kEllipsis, &ellipsisWidth, nullptr);
   int fittingCharacters = 0;
   TTF_MeasureUTF8(font, text.c_str(), maximumWidth - ellipsisWidth, nullptr, &fittingCharacters);
   return firstCharacters(text, fittingCharacters) + kEllipsis;
}

SurfacePointer Renderer::renderLine(const std::string &text, const TextLayout &layout) const
{
   TTF_Font *font = fontFor(layout.fontSize);
   SurfacePointer surface(TTF_RenderUTF8_Blended(font, text.c_str(), kWhite));
   const int maximumPixels = pixelsOf(layout.maximumWidth);
   if (surface && surface->w > maximumPixels) {
      const std::string shortenedText = shortenToFit(font, text, maximumPixels);
      surface.reset(TTF_RenderUTF8_Blended(font, shortenedText.c_str(), kWhite));
   }
   return surface;
}

SurfacePointer Renderer::renderParagraph(const std::string &text, const TextLayout &layout) const
{
   SurfacePointer surface;
   const int fontAlignment = fontAlignmentOf(layout.paragraphAlignment);
   for (int fontIndex = static_cast<int>(layout.fontSize); fontIndex >= 0; --fontIndex) {
      TTF_SetFontWrappedAlign(fonts[fontIndex], fontAlignment);
      surface.reset(TTF_RenderUTF8_Blended_Wrapped(fonts[fontIndex], text.c_str(), kWhite,
                                                   pixelsOf(layout.maximumWidth)));
      if (surface && surface->h <= pixelsOf(layout.paragraphHeight)) break;
   }
   return surface;
}

Renderer::CachedText Renderer::renderText(const std::string &text, const TextLayout &layout)
{
   // Rendered in white so that any color can be applied when drawing it.
   const SurfacePointer surface =
      layout.paragraphHeight > 0 ? renderParagraph(text, layout) : renderLine(text, layout);

   CachedText renderedText;
   if (surface) {
      renderedText.texture = createTexture(surface.get());
      renderedText.width = surface->w / kPixelsPerUnit;
      renderedText.height = surface->h / kPixelsPerUnit;
   }
   return renderedText;
}

const Renderer::CachedText *Renderer::findOrRenderText(const std::string &text,
                                                       const TextLayout &layout)
{
   if (text.empty()) return nullptr;
   const std::string cacheKey = std::to_string(static_cast<int>(layout.fontSize)) + "/" +
                                std::to_string(layout.maximumWidth) + "/" +
                                std::to_string(layout.paragraphHeight) + "/" +
                                std::to_string(static_cast<int>(layout.paragraphAlignment)) + "/" +
                                text;
   auto cacheEntry = textCache.find(cacheKey);
   if (cacheEntry == textCache.end()) {
      const uint64_t ticksPerFrame =
         SDL_GetPerformanceFrequency() * kTextMillisecondsPerFrame / kMillisecondsPerSecond;
      if (textPreparationTicks >= ticksPerFrame) return nullptr;
      const uint64_t startTicks = SDL_GetPerformanceCounter();
      cacheEntry = textCache.emplace(cacheKey, renderText(text, layout)).first;
      textPreparationTicks += SDL_GetPerformanceCounter() - startTicks;
   }
   cacheEntry->second.lastUsedFrame = currentFrame;
   return &cacheEntry->second;
}

void Renderer::discardUnusedTexts()
{
   for (auto cacheEntry = textCache.begin(); cacheEntry != textCache.end();) {
      const uint32_t unusedFrames = currentFrame - cacheEntry->second.lastUsedFrame;
      cacheEntry = unusedFrames > kFramesToKeepUnusedText ? textCache.erase(cacheEntry)
                                                          : std::next(cacheEntry);
   }
}

} // namespace gfx
