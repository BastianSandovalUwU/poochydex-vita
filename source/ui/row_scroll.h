#pragma once

namespace ui {

// Position of a list of rows, in pixels. It goes to a row or follows the finger, and it always
// stops at a whole row.
class RowScroll {
public:
   RowScroll(int rowPixels, int visibleRows);

   // Stays inside the list when it becomes shorter.
   void setRowCount(int newRowCount);

   // Moves as little as possible until the row can be seen.
   void showRow(int row);
   void moveRows(int distance);

   // Reaches the row at once, without the animation.
   void finish();

   // Moves with the finger. Between two calls, update() must not be called.
   void drag(float distance);

   // The finger lifts: the list goes on with that speed until it stops.
   void release(float speed);

   // Goes on with the animation.
   void update(float elapsedSeconds);

   // True from release() until it stops.
   bool isGliding() const;

   // The first row on the screen, or the closest one while it moves.
   int firstRow() const;

   float offset() const;
   float maximumOffset() const;

private:
   int closestRow(float wantedOffset) const;
   float glideStep(float remainingDistance, float elapsedSeconds) const;

   int rowHeight;
   int visibleRowCount;
   int lastFirstRow = 0;
   int targetRow = 0;
   float currentOffset = 0;
   // Zero when it is not gliding.
   float glideDeceleration = 0;
};

} // namespace ui
