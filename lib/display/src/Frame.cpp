#if FEATURE_DISPLAY
#include "Frame.h"

#include <TFT_eSPI.h>

#include "Log.h"

bool Frame::begin(void* tft) {
  if (sprite_) return true;
  LOG_I("heap free=%u max block=%u", (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
  auto* spr = new TFT_eSprite(static_cast<TFT_eSPI*>(tft));
  spr->setColorDepth(16);
  if (!spr->createSprite(gfx::W, STRIP_H)) {
    LOG_E("frame sprite alloc failed (%d bytes)", gfx::W * STRIP_H * 2);
    delete spr;
    return false;
  }
  sprite_ = spr;
  canvas_ = gfx::Canvas(sprite_);
  return true;
}

void Frame::push(int16_t top) {
  if (sprite_) static_cast<TFT_eSprite*>(sprite_)->pushSprite(0, top);
}
#endif  // FEATURE_DISPLAY
