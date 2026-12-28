// CYD StreamDeck (BLE) — main firmware
// Board: ESP32-2432S028 (ILI9341 240x320, XPT2046 resistive touch)
// No PC software required: pairs as a standard Bluetooth (BLE HID) keyboard.

#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <SD.h>
#include <BleKeyboard.h>

#include "config.h"
#include "ButtonAction.h"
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

// Raw touch calibration (adjust if taps land offset; see docs/CALIBRATION.md)
#define TS_MINX 300
#define TS_MAXX 3800
#define TS_MINY 300
#define TS_MAXY 3800

uint32_t lastTouchMs = 0;
int lastTouchIndex = -1;

// ---------- Drawing ----------

uint16_t themeColorFor(int index) {
  // Subtle alternating theme so an unconfigured grid isn't all one color
  static bool built = false;
  static uint16_t palette[4];
  if (!built) {
    palette[0] = tft.color565(40, 60, 90);
    palette[1] = tft.color565(50, 50, 70);
    palette[2] = tft.color565(45, 70, 60);
    palette[3] = tft.color565(70, 50, 60);
    built = true;
  }
  return palette[index % 4];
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
}

void drawButton(int index, bool pressed) {
  int col = index % GRID_COLS;
  int row = index / GRID_COLS;
  int x = col * BUTTON_W + BUTTON_MARGIN;
  int y = GRID_TOP + row * BUTTON_H + BUTTON_MARGIN;
  int w = BUTTON_W - BUTTON_MARGIN * 2;
  int h = BUTTON_H - BUTTON_MARGIN * 2;

  ButtonDef &b = currentProfile.buttons[currentPage][index];

  uint16_t bg = b.bgColor != 0 ? b.bgColor : themeColorFor(index);
  if (pressed) {
    // lighten/invert feedback on press
    bg = TFT_WHITE;
  }
  uint16_t fg = pressed ? TFT_BLACK : b.fgColor;

  tft.fillRoundRect(x, y, w, h, 8, bg);
  tft.drawRoundRect(x, y, w, h, 8, TFT_DARKGREY);

  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(fg, bg);
  tft.setTextSize(1);
  tft.drawString(b.label.length() ? b.label : "-", x + w / 2, y + h / 2);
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

// ---------- Touch handling ----------

int touchToButtonIndex(int rawX, int rawY) {
  // Map raw touch to screen coords. Rotation/axis mapping may need
  // adjustment depending on physical mounting; see docs/CALIBRATION.md.
  int x = map(rawX, TS_MINX, TS_MAXX, 0, SCREEN_W);
  int y = map(rawY, TS_MINY, TS_MAXY, 0, SCREEN_H);
  x = constrain(x, 0, SCREEN_W - 1);
  y = constrain(y, 0, SCREEN_H - 1);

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

  int index = touchToButtonIndex(p.x, p.y);

#if DEBUG_TOUCH
  int mx = map(p.x, TS_MINX, TS_MAXX, 0, SCREEN_W);
  int my = map(p.y, TS_MINY, TS_MAXY, 0, SCREEN_H);
  Serial.printf("TOUCH raw(x=%d y=%d z=%d) -> mapped(%d,%d) -> button=%d\n",
                p.x, p.y, p.z, mx, my, index);
  int cx = constrain(mx, 0, SCREEN_W - 1);
  int cy = constrain(my, 0, SCREEN_H - 1);
  tft.fillCircle(cx, cy, 3, TFT_GREEN);
#endif

  if (index < 0) return;

  uint32_t now = millis();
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

  tft.init();
  tft.setRotation(1); // landscape, 320x240
  tft.fillScreen(TFT_BLACK);

  pinMode(TFT_BL, OUTPUT);
  analogWrite(TFT_BL, DEFAULT_BRIGHTNESS);

  // Touch on its own dedicated VSPI instance (CYD touch pins).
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
