#include "stats_table.h"

#include <algorithm>
#include <iterator>
#include <numeric>

#include "localization/texts.h"
#include "ui/theme.h"

namespace ui {

namespace {

static_assert(std::size(texts::kStatNames) == api::kStatCount);

constexpr float kPaddingLeft = 20;
constexpr float kPaddingTop = 16;
constexpr float kRowHeight = 37;
constexpr float kLabelWidth = 110;
constexpr float kValueWidth = 50;
constexpr int kBarLeft = 200;
constexpr int kBarWidth = 540;
constexpr int kBarHeight = 14;
constexpr int kBarDrop = 12;

struct StatColor {
   int minimumValue;
   SDL_Color color;
};

// The same ranges and colors as the web app.
constexpr StatColor kStatColors[] = {
   {150, {0x38, 0xb2, 0xac, 0xff}},
   {99, {0x48, 0xbb, 0x78, 0xff}},
   {81, {0xec, 0xc9, 0x4b, 0xff}},
   {61, {0xed, 0x89, 0x36, 0xff}},
};
constexpr SDL_Color kLowStatColor = {0xf5, 0x65, 0x65, 0xff};

SDL_Color colorOf(int stat)
{
   for (const StatColor &entry : kStatColors) {
      if (stat >= entry.minimumValue) return entry.color;
   }
   return kLowStatColor;
}

} // namespace

StatsTable::StatsTable(gfx::Renderer &targetRenderer)
   : renderer(targetRenderer),
     bar(targetRenderer.createRoundedRect(kBarWidth, kBarHeight, kBarHeight / 2.0f))
{
}

void StatsTable::draw(const std::array<int, api::kStatCount> &stats,
                      localization::Language language, const SDL_FRect &area)
{
   const float left = area.x + kPaddingLeft;
   const int barLeft = (int)area.x + kBarLeft;
   const int highestStat = std::max(*std::max_element(stats.begin(), stats.end()), 1);

   float top = area.y + kPaddingTop;
   for (int statIndex = 0; statIndex < api::kStatCount; ++statIndex) {
      const int stat = stats[statIndex];
      drawRow(texts::kStatNames[statIndex].in(language), stat, left, top);
      drawBar(barLeft, (int)top + kBarDrop, kBarWidth, kTrackColor);
      drawBar(barLeft, (int)top + kBarDrop, kBarWidth * stat / highestStat, colorOf(stat));
      top += kRowHeight;
   }
   const int total = std::accumulate(stats.begin(), stats.end(), 0);
   drawRow(texts::kStatTotal.in(language), total, left, top);
}

void StatsTable::drawRow(const char *label, int value, float left, float top)
{
   renderer.drawText(label, {left, top, kLabelWidth, kRowHeight}, gfx::FontSize::Medium,
                     kSecondaryTextColor);
   renderer.drawText(std::to_string(value), {left + kLabelWidth, top, kValueWidth, kRowHeight},
                     gfx::FontSize::Medium, kTextColor, gfx::TextAlignment::Right);
}

// Stretching the bar would flatten its round ends. Instead, its left half shows the start of the
// full bar and its right half shows the end.
void StatsTable::drawBar(int left, int top, int width, SDL_Color color)
{
   const int visibleWidth = std::max(width, kBarHeight);
   const int leftHalf = visibleWidth / 2;
   const int rightHalf = visibleWidth - leftHalf;
   const float shiftedLeft = left + visibleWidth - kBarWidth;

   renderer.setClipArea({left, top, leftHalf, kBarHeight});
   renderer.drawTexture(bar.get(), {(float)left, (float)top, kBarWidth, kBarHeight}, color);
   renderer.setClipArea({left + leftHalf, top, rightHalf, kBarHeight});
   renderer.drawTexture(bar.get(), {shiftedLeft, (float)top, kBarWidth, kBarHeight}, color);
   renderer.clearClipArea();
}

} // namespace ui
