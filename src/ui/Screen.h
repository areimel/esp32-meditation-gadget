#pragma once
#include <Canvas.h>

// One full-screen UI state. App owns one instance of each and routes between them.
class Screen {
 public:
  virtual ~Screen() = default;
  virtual void enter(uint32_t nowMs) { (void)nowMs; }
  virtual void onTap(int16_t x, int16_t y, uint32_t nowMs) = 0;
  virtual void onLongPress(int16_t x, int16_t y, uint32_t nowMs) { (void)x; (void)y; (void)nowMs; }
  virtual void tick(uint32_t nowMs) { (void)nowMs; }
  // Draw the whole screen in absolute coordinates; called once per strip.
  virtual void draw(gfx::Canvas& c, uint32_t nowMs) = 0;
  // True while the screen needs continuous frames (animation); otherwise App
  // redraws only after input or a screen change (markDirty()).
  virtual bool animating() const { return false; }
  bool dirty() const { return dirty_; }
  void markDirty() { dirty_ = true; }
  void clearDirty() { dirty_ = false; }

 private:
  bool dirty_ = true;
};
