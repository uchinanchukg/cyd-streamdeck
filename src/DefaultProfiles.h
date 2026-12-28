#pragma once
#include "ButtonAction.h"
#include <BleKeyboard.h>   // for KEY_LEFT_* / KEY_* constants

// Built-in fallback profiles used when the SD card is missing or its
// JSON files can't be parsed. These mirror the starter layout agreed on:
//
// Row 1: Prev track | Play/Pause | Next track | Mute
// Row 2: Vol down   | Vol up     | Lock screen | Screenshot (custom combo)
// Row 3: Mission Ctrl/Task View | Spotlight/Search | App switcher | Switch profile

inline void loadDefaultMacProfile(Profile &p) {
  p.name = "macOS";
  p.id = "macos";
  p.pageCount = 1;
  ButtonDef *b = p.buttons[0];

  b[0] = makeMediaButton("Prev", MediaKey::PREV_TRACK);
  b[1] = makeMediaButton("Play/Pause", MediaKey::PLAY_PAUSE);
  b[2] = makeMediaButton("Next", MediaKey::NEXT_TRACK);
  b[3] = makeMediaButton("Mute", MediaKey::VOLUME_MUTE);

  b[4] = makeMediaButton("Vol -", MediaKey::VOLUME_DOWN);
  b[5] = makeMediaButton("Vol +", MediaKey::VOLUME_UP);

  // Lock screen: Cmd+Ctrl+Q
  b[6] = makeKeyButton("Lock", KEY_LEFT_GUI, KEY_LEFT_CTRL, 0, 2, 'q', true);

  // Screenshot: custom Cmd+Shift+S (per user request, not the macOS
  // default Cmd+Shift+4)
  b[7] = makeKeyButton("Screenshot", KEY_LEFT_GUI, KEY_LEFT_SHIFT, 0, 2, 's', true);

  // Mission Control: Ctrl+Up
  b[8] = makeKeyButton("Mission Ctrl", KEY_LEFT_CTRL, 0, 0, 1, KEY_UP_ARROW, false);

  // Spotlight: Cmd+Space
  b[9] = makeKeyButton("Spotlight", KEY_LEFT_GUI, 0, 0, 1, ' ', true);

  // App switcher: Cmd+Tab
  b[10] = makeKeyButton("App Switch", KEY_LEFT_GUI, 0, 0, 1, KEY_TAB, false);

  // Switch profile -> windows
  b[11] = makeProfileButton("To: Win", "windows", 0x07E0, 0x0000);
}

inline void loadDefaultWindowsProfile(Profile &p) {
  p.name = "Windows";
  p.id = "windows";
  p.pageCount = 1;
  ButtonDef *b = p.buttons[0];

  b[0] = makeMediaButton("Prev", MediaKey::PREV_TRACK);
  b[1] = makeMediaButton("Play/Pause", MediaKey::PLAY_PAUSE);
  b[2] = makeMediaButton("Next", MediaKey::NEXT_TRACK);
  b[3] = makeMediaButton("Mute", MediaKey::VOLUME_MUTE);

  b[4] = makeMediaButton("Vol -", MediaKey::VOLUME_DOWN);
  b[5] = makeMediaButton("Vol +", MediaKey::VOLUME_UP);

  // Lock screen: Win+L
  b[6] = makeKeyButton("Lock", KEY_LEFT_GUI, 0, 0, 1, 'l', true);

  // Screenshot (snipping tool): Win+Shift+S
  b[7] = makeKeyButton("Screenshot", KEY_LEFT_GUI, KEY_LEFT_SHIFT, 0, 2, 's', true);

  // Task View: Win+Tab
  b[8] = makeKeyButton("Task View", KEY_LEFT_GUI, 0, 0, 1, KEY_TAB, false);

  // Search: Win+S
  b[9] = makeKeyButton("Search", KEY_LEFT_GUI, 0, 0, 1, 's', true);

  // App switcher: Alt+Tab
  b[10] = makeKeyButton("App Switch", KEY_LEFT_ALT, 0, 0, 1, KEY_TAB, false);

  // Switch profile -> macos
  b[11] = makeProfileButton("To: Mac", "macos", 0x07E0, 0x0000);
}
