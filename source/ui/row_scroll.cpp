#include "row_scroll.h"

#include <algorithm>
#include <cmath>

namespace ui {

namespace {

constexpr float kFollowSpeed = 14;
constexpr float kSnapDistance = 0.5f;

// In pixels per second. The last samples of a touch can jump, which looks like a huge speed.
constexpr float kMaximumGlideSpeed = 8000;
// In pixels per second squared. A quick movement of the finger goes about ten rows further.
constexpr float kNormalDeceleration = 3000;

} // namespace

RowScroll::RowScroll(int rowPixels, int visibleRows)
   : rowHeight(rowPixels),
     visibleRowCount(visibleRows)
{
}

void RowScroll::setRowCount(int newRowCount)
{
   lastFirstRow = std::max(newRowCount - visibleRowCount, 0);
   targetRow = std::min(targetRow, lastFirstRow);
   currentOffset = std::min(currentOffset, maximumOffset());
}

void RowScroll::showRow(int row)
{
   targetRow = std::clamp(targetRow, row - visibleRowCount + 1, row);
   moveRows(0);
}

void RowScroll::moveRows(int distance)
{
   targetRow = std::clamp(targetRow + distance, 0, lastFirstRow);
   glideDeceleration = 0;
}

void RowScroll::finish()
{
   currentOffset = targetRow * rowHeight;
   glideDeceleration = 0;
}

void RowScroll::drag(float distance)
{
   currentOffset = std::clamp(currentOffset + distance, 0.0f, maximumOffset());
   targetRow = closestRow(currentOffset);
   glideDeceleration = 0;
}

void RowScroll::release(float speed)
{
   speed = std::clamp(speed, -kMaximumGlideSpeed, kMaximumGlideSpeed);
   const float normalDistance = speed * std::fabs(speed) / (2 * kNormalDeceleration);
   targetRow = closestRow(currentOffset + normalDistance);

   const float distance = std::fabs(targetRow * rowHeight - currentOffset);
   if (distance < kSnapDistance) {
      finish();
      return;
   }
   // The one that stops exactly at the row.
   glideDeceleration = std::max(speed * speed / (2 * distance), kNormalDeceleration);
}

void RowScroll::update(float elapsedSeconds)
{
   const float remainingDistance = targetRow * rowHeight - currentOffset;
   if (std::fabs(remainingDistance) < kSnapDistance) {
      finish();
   } else if (isGliding()) {
      currentOffset += glideStep(remainingDistance, elapsedSeconds);
   } else {
      currentOffset += remainingDistance * (1 - std::exp(-kFollowSpeed * elapsedSeconds));
   }
}

bool RowScroll::isGliding() const
{
   return glideDeceleration > 0;
}

int RowScroll::firstRow() const
{
   return closestRow(currentOffset);
}

float RowScroll::offset() const
{
   return currentOffset;
}

float RowScroll::maximumOffset() const
{
   return lastFirstRow * rowHeight;
}

int RowScroll::closestRow(float wantedOffset) const
{
   return std::clamp((int)std::lround(wantedOffset / rowHeight), 0, lastFirstRow);
}

float RowScroll::glideStep(float remainingDistance, float elapsedSeconds) const
{
   const float speed = std::sqrt(2 * glideDeceleration * std::fabs(remainingDistance));
   const float step = std::min(speed * elapsedSeconds, std::fabs(remainingDistance));
   return std::copysign(step, remainingDistance);
}

} // namespace ui
