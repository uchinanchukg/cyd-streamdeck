#pragma once

// ---- Debug ----
// Set to 1 to print raw/mapped touch coordinates and the resolved button
// index over serial, and draw a dot where touch is detected. Useful for
// recalibrating touch; leave at 0 for normal use.
#define DEBUG_TOUCH 0

// ---- Grid layout ----
#define GRID_COLS 4
#define GRID_ROWS 3
#define BUTTONS_PER_PAGE (GRID_COLS * GRID_ROWS)

// Screen is used in landscape (320x240)
#define SCREEN_W 320
#define SCREEN_H 240

#define STATUS_BAR_H 28
#define GRID_TOP (STATUS_BAR_H)
#define GRID_H (SCREEN_H - STATUS_BAR_H)
#define BUTTON_W (SCREEN_W / GRID_COLS)
#define BUTTON_H (GRID_H / GRID_ROWS)
#define BUTTON_MARGIN 4

// ---- BLE ----
#define BLE_DEVICE_NAME "CYD StreamDeck"

// ---- SD / config files ----
#define SD_PROFILE_MACOS   "/macos.json"
#define SD_PROFILE_WINDOWS "/windows.json"

// ---- Misc ----
#define TOUCH_DEBOUNCE_MS 180
#define DEFAULT_BRIGHTNESS 200   // 0-255, PWM duty on TFT_BL
