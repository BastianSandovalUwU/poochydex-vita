#include "shapes.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace gfx {

namespace {

constexpr int kBitsPerPixel = 32;
constexpr int kBytesPerPixel = 4;
constexpr int kAlphaChannel = 3;
constexpr float kMaximumChannel = 255.0f;
constexpr float kPixelCenter = 0.5f;
// How many points of each pixel are looked at in each axis, to smooth the border of a figure.
constexpr int kPointsPerPixel = 4;

// Negative inside the shape, zero at the border and positive outside.
float distanceToBorder(const RoundedRect &shape, float pointLeft, float pointTop)
{
   const float halfWidth = shape.area.w / 2;
   const float halfHeight = shape.area.h / 2;
   const float horizontalDistance =
      std::fabs(pointLeft - shape.area.x - halfWidth) - halfWidth + shape.radius;
   const float verticalDistance =
      std::fabs(pointTop - shape.area.y - halfHeight) - halfHeight + shape.radius;

   const bool isInCorner = horizontalDistance > 0 && verticalDistance > 0;
   const float distanceToCenters =
      isInCorner ? std::sqrt(horizontalDistance * horizontalDistance +
                             verticalDistance * verticalDistance)
                 : std::max(horizontalDistance, verticalDistance);
   return distanceToCenters - shape.radius;
}

void blendPixel(Uint8 *pixel, SDL_Color color, float coverage)
{
   const Uint8 sourceChannels[] = {color.r, color.g, color.b, color.a};
   const float sourceAlpha = coverage * color.a / kMaximumChannel;
   if (sourceAlpha >= 1) {
      std::copy(std::begin(sourceChannels), std::end(sourceChannels), pixel);
      return;
   }

   const float remainingAlpha = pixel[kAlphaChannel] / kMaximumChannel * (1 - sourceAlpha);
   const float resultAlpha = sourceAlpha + remainingAlpha;
   if (resultAlpha <= 0) return;

   for (int channel = 0; channel < kAlphaChannel; ++channel) {
      const float blended =
         (sourceChannels[channel] * sourceAlpha + pixel[channel] * remainingAlpha) / resultAlpha;
      pixel[channel] = (Uint8)std::lround(blended);
   }
   pixel[kAlphaChannel] = (Uint8)std::lround(resultAlpha * kMaximumChannel);
}

// Pixels that the shape touches, with the fade of its border.
SDL_Rect boundsOf(const RoundedRect &shape)
{
   const float fadeWidth = shape.softness / 2;
   const int left = (int)std::floor(shape.area.x - fadeWidth);
   const int top = (int)std::floor(shape.area.y - fadeWidth);
   const int right = (int)std::ceil(shape.area.x + shape.area.w + fadeWidth);
   const int bottom = (int)std::ceil(shape.area.y + shape.area.h + fadeWidth);
   return {left, top, right - left, bottom - top};
}

// The inside of the shape, without its corners and the fade of its border. Empty in a circle.
SDL_Rect solidAreaOf(const RoundedRect &shape)
{
   const float fadeWidth = shape.softness / 2;
   const float cornerWidth = std::max(shape.radius, fadeWidth);
   const int left = (int)std::ceil(shape.area.x + cornerWidth);
   const int top = (int)std::ceil(shape.area.y + fadeWidth);
   const int right = (int)std::floor(shape.area.x + shape.area.w - cornerWidth);
   const int bottom = (int)std::floor(shape.area.y + shape.area.h - fadeWidth);
   return {left, top, std::max(right - left, 0), std::max(bottom - top, 0)};
}

// Blending each pixel of the big panels would delay the start of the app, so their inside is
// filled at once. Returns the filled area, which is empty when the shape is translucent.
SDL_Rect fillSolidArea(SDL_Surface *canvas, const RoundedRect &shape, const SDL_Rect &clipArea)
{
   if (shape.color.a != SDL_ALPHA_OPAQUE) return {};
   const SDL_Rect solidArea = solidAreaOf(shape);
   SDL_Rect filledArea;
   if (!SDL_IntersectRect(&solidArea, &clipArea, &filledArea)) return {};

   const auto [red, green, blue, alpha] = shape.color;
   SDL_FillRect(canvas, &filledArea, SDL_MapRGBA(canvas->format, red, green, blue, alpha));
   return filledArea;
}

// Which part of a pixel belongs to the figure, from 0 to 1.
float figureCoverage(int size, int column, int row, bool (*isInside)(float left, float top))
{
   const auto positionOf = [size](int pixel, int point) {
      return (pixel + (point + kPixelCenter) / kPointsPerPixel) * 2 / size - 1;
   };
   int insideCount = 0;
   for (int pointRow = 0; pointRow < kPointsPerPixel; ++pointRow) {
      for (int pointColumn = 0; pointColumn < kPointsPerPixel; ++pointColumn) {
         insideCount += isInside(positionOf(column, pointColumn), positionOf(row, pointRow));
      }
   }
   return (float)insideCount / (kPointsPerPixel * kPointsPerPixel);
}

} // namespace

RoundedRect makeCircle(float centerLeft, float centerTop, float radius, SDL_Color color)
{
   return {{centerLeft - radius, centerTop - radius, radius * 2, radius * 2}, radius, color};
}

SurfacePointer createCanvas(int width, int height)
{
   // RGBA32 keeps the bytes in R, G, B, A order on both big and little endian machines.
   return SurfacePointer(
      SDL_CreateRGBSurfaceWithFormat(0, width, height, kBitsPerPixel, SDL_PIXELFORMAT_RGBA32));
}

void paintRoundedRect(SDL_Surface *canvas, const RoundedRect &shape)
{
   paintRoundedRect(canvas, shape, SDL_Rect{0, 0, canvas->w, canvas->h});
}

void paintRoundedRect(SDL_Surface *canvas, const RoundedRect &shape, const SDL_Rect &clipArea)
{
   const SDL_Rect bounds = boundsOf(shape);
   SDL_Rect paintedArea;
   SDL_IntersectRect(&bounds, &clipArea, &paintedArea);
   const SDL_Rect filledArea = fillSolidArea(canvas, shape, clipArea);

   for (int row = paintedArea.y; row < paintedArea.y + paintedArea.h; ++row) {
      Uint8 *rowPixels = static_cast<Uint8 *>(canvas->pixels) + row * canvas->pitch;
      for (int column = paintedArea.x; column < paintedArea.x + paintedArea.w; ++column) {
         const SDL_Point pixel = {column, row};
         if (SDL_PointInRect(&pixel, &filledArea)) continue;
         const float distance =
            distanceToBorder(shape, column + kPixelCenter, row + kPixelCenter);
         const float coverage = std::clamp(0.5f - distance / shape.softness, 0.0f, 1.0f);
         if (coverage > 0) blendPixel(rowPixels + column * kBytesPerPixel, shape.color, coverage);
      }
   }
}

SurfacePointer paintFigure(int size, bool (*isInside)(float left, float top))
{
   constexpr SDL_Color kFigureColor = {0xff, 0xff, 0xff, 0xff};
   SurfacePointer canvas = createCanvas(size, size);
   for (int row = 0; row < size; ++row) {
      Uint8 *rowPixels = static_cast<Uint8 *>(canvas->pixels) + row * canvas->pitch;
      for (int column = 0; column < size; ++column) {
         blendPixel(rowPixels + column * kBytesPerPixel, kFigureColor,
                    figureCoverage(size, column, row, isInside));
      }
   }
   return canvas;
}

} // namespace gfx
