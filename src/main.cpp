// CYD StreamDeck (BLE) — main firmware
// Board: ESP32-2432S028 (ILI9341 240x320, XPT2046 resistive touch)
// No PC software required: pairs as a standard Bluetooth (BLE HID) keyboard.

#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <SD.h>
#include <BleKeyboard.h>
#include <Preferences.h>

#include "config.h"
#include "ButtonAction.h"
#include "Icons.h"
#include "ProfileLoader.h"

TFT_eSPI tft = TFT_eSPI();

// The XPT2046 touch controller on the CYD is wired to its own set of
// SPI pins (GPIO 25/32/33/39), separate from both the display and the
// SD card. It needs a dedicated SPIClass instance; sharing the global
// SPI bus makes it read saturated/garbage values. We use the VSPI
// peripheral for touch and HSPI for the SD card.
XPT2046_Touchscreen ts(XPT2046_CS, XPT2046_IRQ);
SPIClass touchSPI(VSPI);
SPIClass sdSPI(HSPI);
BleKeyboard bleKeyboard(BLE_DEVICE_NAME, "CYD", 100);

Profile currentProfile;
int currentPage = 0;
bool sdAvailable = false;

// Screen rotation: 1 = landscape (USB on one side), 3 = landscape flipped
// 180 (USB on the other side). Persisted in flash across reboots.
Preferences prefs;
uint8_t screenRotation = 1;

// Status-bar rotate button hit area (set in drawStatusBar()).
int rotateBtnX = 0, rotateBtnW = 0;

// Raw touch calibration (adjust if taps land offset; see docs/CALIBRATION.md)
#define TS_MINX 300
#define TS_MAXX 3800
#define TS_MINY 300
#define TS_MAXY 3800

uint32_t lastTouchMs = 0;
int lastTouchIndex = -1;

// ---------- Drawing ----------

// Color-by-function: group buttons by what they do so they're findable
// at a glance. Used only when a button has no explicit "bg" in its JSON.
uint16_t functionColorFor(const ButtonDef &b) {
  switch (b.icon) {
    // Media transport - teal
    case IconId::PLAY_PAUSE:
    case IconId::NEXT:
    case IconId::PREV:
      return tft.color565(0, 90, 95);
    // Volume - blue
    case IconId::VOL_UP:
    case IconId::VOL_DOWN:
    case IconId::MUTE:
      return tft.color565(30, 60, 120);
    // System - amber/orange
    case IconId::LOCK:
    case IconId::SCREENSHOT:
      return tft.color565(130, 80, 20);
    // Navigation / window management - purple
    case IconId::MISSION_CONTROL:
    case IconId::SEARCH:
    case IconId::APP_SWITCH:
    case IconId::DESKTOP_LEFT:
    case IconId::DESKTOP_RIGHT:
    case IconId::WINDOW_LEFT:
    case IconId::WINDOW_RIGHT:
      return tft.color565(80, 45, 110);
    // Browser / tabs - slate
    case IconId::NEW_TAB:
    case IconId::CLOSE_TAB:
    case IconId::REOPEN_TAB:
    case IconId::COPY:
    case IconId::PASTE:
      return tft.color565(55, 65, 75);
    // Page switch - dark green
    case IconId::PAGE_NEXT:
    case IconId::PAGE_PREV:
      return tft.color565(20, 80, 40);
    // Profile switch - green (kept distinct)
    case IconId::PROFILE_SWITCH:
      return tft.color565(0, 150, 60);
    default:
      return tft.color565(55, 55, 65);
  }
}

void drawStatusBar() {
  tft.fillRect(0, 0, SCREEN_W, STATUS_BAR_H, TFT_BLACK);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(1);
  String label = currentProfile.name;
  if (currentProfile.pageCount > 1) {
    label += "  (" + String(currentPage + 1) + "/" + String(currentProfile.pageCount) + ")";
  }
  tft.drawString(label, 6, STATUS_BAR_H / 2);

  // BLE connection dot, top-right
  uint16_t dotColor = bleKeyboard.isConnected() ? TFT_GREEN : TFT_RED;
  tft.fillCircle(SCREEN_W - 12, STATUS_BAR_H / 2, 5, dotColor);

  tft.setTextDatum(MR_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  String connLabel = bleKeyboard.isConnected() ? "BLE" : "...";
  tft.drawString(connLabel, SCREEN_W - 24, STATUS_BAR_H / 2);

  // Rotate control: a small circular-arrow glyph to the left of the BLE
  // label. Tapping it flips the screen 180 (landscape both ways). Drawn
  // with primitives (the bitmap glyphs are 28px, too tall for this bar).
  rotateBtnW = 24;
  rotateBtnX = SCREEN_W - 24 - 28 - rotateBtnW;
  int rcx = rotateBtnX + rotateBtnW / 2;
  int rcy = STATUS_BAR_H / 2;
  tft.drawCircle(rcx, rcy, 7, TFT_WHITE);
  tft.drawCircle(rcx, rcy, 6, TFT_WHITE);
  tft.fillRect(rcx, rcy - 9, 9, 3, TFT_BLACK);         // gap in the ring
  tft.fillTriangle(rcx + 5, rcy - 10, rcx + 11, rcy - 7,
                   rcx + 5, rcy - 4, TFT_WHITE);         // arrowhead
}

void drawButton(int index, bool pressed) {
  int col = index % GRID_COLS;
  int row = index / GRID_COLS;
  int x = col * BUTTON_W + BUTTON_MARGIN;
  int y = GRID_TOP + row * BUTTON_H + BUTTON_MARGIN;
  int w = BUTTON_W - BUTTON_MARGIN * 2;
  int h = BUTTON_H - BUTTON_MARGIN * 2;

  ButtonDef &b = currentProfile.buttons[currentPage][index];

  uint16_t bg = b.bgColor != 0 ? b.bgColor : functionColorFor(b);
  if (pressed) {
    bg = TFT_WHITE;  // invert feedback on press
  }
  uint16_t fg = pressed ? TFT_BLACK : b.fgColor;

  tft.fillRoundRect(x, y, w, h, 8, bg);
  tft.drawRoundRect(x, y, w, h, 8, TFT_DARKGREY);

  // Icon above, label below. If no icon, center the label vertically.
  if (b.icon != IconId::NONE) {
    drawIcon(tft, b.icon, x + w / 2, y + h / 2 - 7, ICON_SIZE, fg, bg);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(fg, bg);
    tft.setTextSize(1);
    tft.drawString(b.label.length() ? b.label : "", x + w / 2, y + h - 11);
  } else {
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(fg, bg);
    tft.setTextSize(1);
    tft.drawString(b.label.length() ? b.label : "-", x + w / 2, y + h / 2);
  }
}

void drawGrid() {
  for (int i = 0; i < BUTTONS_PER_PAGE; i++) {
    drawButton(i, false);
  }
}

void redrawAll() {
  tft.fillScreen(TFT_BLACK);
  drawStatusBar();
  drawGrid();
}

// ---------- Action dispatch ----------

void sendMedia(MediaKey m) {
  switch (m) {
    case MediaKey::PLAY_PAUSE: bleKeyboard.write(KEY_MEDIA_PLAY_PAUSE); break;
    case MediaKey::NEXT_TRACK: bleKeyboard.write(KEY_MEDIA_NEXT_TRACK); break;
    case MediaKey::PREV_TRACK: bleKeyboard.write(KEY_MEDIA_PREVIOUS_TRACK); break;
    case MediaKey::VOLUME_UP: bleKeyboard.write(KEY_MEDIA_VOLUME_UP); break;
    case MediaKey::VOLUME_DOWN: bleKeyboard.write(KEY_MEDIA_VOLUME_DOWN); break;
    case MediaKey::VOLUME_MUTE: bleKeyboard.write(KEY_MEDIA_MUTE); break;
    default: break;
  }
}

void sendKeyCombo(ButtonDef &b) {
  for (int i = 0; i < b.modifierCount; i++) {
    bleKeyboard.press(b.modifiers[i]);
  }
  if (b.keyIsChar) {
    bleKeyboard.press((uint8_t)b.key);
  } else {
    bleKeyboard.press(b.key);
  }
  delay(15);
  bleKeyboard.releaseAll();
}

void switchProfile(const String &id) {
  loadProfile(id, currentProfile);
  currentPage = 0;
  redrawAll();
}

void handleButtonPress(int index) {
  ButtonDef &b = currentProfile.buttons[currentPage][index];

  if (!bleKeyboard.isConnected() &&
      (b.type == ActionType::KEY || b.type == ActionType::MEDIA)) {
    // No point sending HID reports with nobody listening; still give
    // visual feedback so the UI doesn't feel dead while unpaired.
    return;
  }

  switch (b.type) {
    case ActionType::KEY:
      sendKeyCombo(b);
      break;
    case ActionType::MEDIA:
      sendMedia(b.media);
      break;
    case ActionType::PROFILE:
      switchProfile(b.targetProfile);
      break;
    case ActionType::PAGE:
      if (b.targetPage >= 0 && b.targetPage < currentProfile.pageCount) {
        currentPage = b.targetPage;
        redrawAll();
      }
      break;
    default:
      break;
  }
}

// ---------- Rotation ----------

void applyRotation() {
  // Only the DISPLAY rotates here. Touch is kept at a fixed rotation (1)
  // and we apply the 180 flip ourselves in mapTouch(), so the flip is
  // handled in exactly one place (applying it in both the library and
  // our code double-transforms and breaks the mapping).
  tft.setRotation(screenRotation);
}

void toggleRotation() {
  // Cycle between landscape (1) and landscape-flipped-180 (3).
  screenRotation = (screenRotation == 1) ? 3 : 1;
  prefs.putUChar("rot", screenRotation);
  applyRotation();
}

// ---------- Touch handling ----------

// Maps a raw XPT2046 reading to screen pixel coordinates, accounting for
// the current rotation so taps line up with what's drawn.
void mapTouch(int rawX, int rawY, int &sx, int &sy) {
  int x = map(rawX, TS_MINX, TS_MAXX, 0, SCREEN_W);
  int y = map(rawY, TS_MINY, TS_MAXY, 0, SCREEN_H);
  x = constrain(x, 0, SCREEN_W - 1);
  y = constrain(y, 0, SCREEN_H - 1);
  if (screenRotation == 3) {
    // 180 flip: invert both axes
    x = SCREEN_W - 1 - x;
    y = SCREEN_H - 1 - y;
  }
  sx = x;
  sy = y;
}

int screenToButtonIndex(int x, int y) {
  if (y < GRID_TOP) return -1; // status bar, not a button
  int col = x / BUTTON_W;
  int row = (y - GRID_TOP) / BUTTON_H;
  if (col < 0 || col >= GRID_COLS || row < 0 || row >= GRID_ROWS) return -1;
  return row * GRID_COLS + col;
}

void pollTouch() {
  if (!ts.touched()) return;

  TS_Point p = ts.getPoint();

  // Ignore saturated/garbage reads (a floating or mis-wired XPT2046
  // returns near-max values). A real press has a moderate pressure (z)
  // and coordinates inside the ADC range.
  if (p.z < 200 || p.z > 4000) return;
  if (p.x >= 8000 || p.y >= 8000) return;

  int sx, sy;
  mapTouch(p.x, p.y, sx, sy);
  int index = screenToButtonIndex(sx, sy);

#if DEBUG_TOUCH
  Serial.printf("TOUCH raw(x=%d y=%d z=%d) -> screen(%d,%d) -> button=%d\n",
                p.x, p.y, p.z, sx, sy, index);
  tft.fillCircle(sx, sy, 3, TFT_GREEN);
#endif

  uint32_t now = millis();

  // Status-bar rotate button (only in the top bar area)
  if (sy < GRID_TOP && sx >= rotateBtnX && sx <= rotateBtnX + rotateBtnW) {
    if (now - lastTouchMs < TOUCH_DEBOUNCE_MS) return;
    lastTouchMs = now;
    toggleRotation();
    redrawAll();
    return;
  }

  if (index < 0) return;

  if (now - lastTouchMs < TOUCH_DEBOUNCE_MS && index == lastTouchIndex) {
    return; // debounce repeated touch of the same button
  }
  lastTouchMs = now;
  lastTouchIndex = index;

  drawButton(index, true);
  handleButtonPress(index);
  delay(80);
  drawButton(index, false);
}

// ---------- Setup / loop ----------

void initSD() {
  sdSPI.begin(SD_SCLK, SD_MISO, SD_MOSI, SD_CS);
  sdAvailable = SD.begin(SD_CS, sdSPI);
  Serial.printf("SD init: %s\n", sdAvailable ? "OK" : "FAILED");
}

void setup() {
  Serial.begin(115200);

  // Restore saved rotation (defaults to 1 = landscape).
  prefs.begin("cyddeck", false);
  screenRotation = prefs.getUChar("rot", 1);
  if (screenRotation != 1 && screenRotation != 3) screenRotation = 1;

  tft.init();
  tft.setRotation(screenRotation);
  tft.fillScreen(TFT_BLACK);

  pinMode(TFT_BL, OUTPUT);
  analogWrite(TFT_BL, DEFAULT_BRIGHTNESS);

  // Touch on its own dedicated VSPI instance (CYD touch pins).
  // Keep the touch library at a FIXED rotation (1); the 180 flip is
  // applied manually in mapTouch() so rotation is handled in one place.
  touchSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  ts.begin(touchSPI);
  ts.setRotation(1);

  initSD();

  // Load macOS profile first (per user preference: macOS primary).
  loadProfile("macos", currentProfile);

  bleKeyboard.begin();

  redrawAll();
}

uint32_t lastStatusRefresh = 0;

void loop() {
  pollTouch();

  // Refresh the connection dot every second without a full redraw
  uint32_t now = millis();
  if (now - lastStatusRefresh > 1000) {
    lastStatusRefresh = now;
    drawStatusBar();
  }
}
