#pragma once
#include <TFT_eSPI.h>
#include "ButtonAction.h"
#include "IconData.h"   // AUTO-GENERATED glyph bitmaps (tools/gen_icons.py)

// Blends the anti-aliased 4-bit alpha glyph for `icon` over the button
// background `bg`, drawn centered at (cx, cy) in color `fg`. Each byte of
// the glyph holds two 4-bit alpha samples (hi nibble first); 0 is fully
// background, 15 is fully `fg`, values between are blended for smooth
// edges.
inline void drawIcon(TFT_eSPI &tft, IconId icon, int cx, int cy, int /*size*/,
                     uint16_t fg, uint16_t bg = TFT_BLACK) {
  int idx = (int)icon;
  if (idx <= 0 || idx >= (int)(sizeof(ICON_TABLE) / sizeof(ICON_TABLE[0])))
    return;
  const uint8_t *glyph = ICON_TABLE[idx];
  if (!glyph) return;

  const int sz = ICON_SIZE;
  int x0 = cx - sz / 2;
  int y0 = cy - sz / 2;

  // Pre-split fg/bg into channels for fast blending.
  uint8_t fr = (fg >> 11) & 0x1F, fgc = (fg >> 5) & 0x3F, fb = fg & 0x1F;
  uint8_t br = (bg >> 11) & 0x1F, bgc = (bg >> 5) & 0x3F, bb = bg & 0x1F;

  tft.startWrite();
  int total = sz * sz;
  for (int i = 0; i < total; i++) {
    uint8_t packed = pgm_read_byte(&glyph[i >> 1]);
    uint8_t a = (i & 1) ? (packed & 0x0F) : (packed >> 4);  // 0..15
    if (a == 0) continue;  // transparent -> leave button bg

    int px = x0 + (i % sz);
    int py = y0 + (i / sz);

    uint16_t color;
    if (a >= 15) {
      color = fg;
    } else {
      // linear blend fg over bg by alpha/15
      uint8_t r = (fr * a + br * (15 - a)) / 15;
      uint8_t g = (fgc * a + bgc * (15 - a)) / 15;
      uint8_t b = (fb * a + bb * (15 - a)) / 15;
      color = (r << 11) | (g << 5) | b;
    }
    tft.drawPixel(px, py, color);
  }
  tft.endWrite();
}
