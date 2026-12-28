#pragma once
#include "ButtonAction.h"
#include <BleKeyboard.h>   // for KEY_LEFT_* / KEY_* constants

// Built-in fallback profiles used when the SD card is missing or its
// JSON files can't be parsed.
//
// Page 1 layout (Lock/Mute swapped per request):
//   Row 1: Prev | Play/Pause | Next | Lock
//   Row 2: Vol- | Vol+ | Mute | Screenshot (custom Cmd/Win+Shift+S)
//   Row 3: Mission Ctrl/Task View | Spotlight/Search | App switch | To page 2
//
// Page 2 layout (browser + window management):
//   Row 1: New Tab | Close Tab | Reopen Tab | Copy
//   Row 2: Prev Desktop | Next Desktop | Snap Left | Snap Right
//   Row 3: Paste | (empty) | Switch profile | To page 1

inline void loadDefaultMacProfile(Profile &p) {
  p.name = "macOS";
  p.id = "macos";
  p.pageCount = 2;

  ButtonDef *b = p.buttons[0];
  b[0] = makeMediaButton("Prev", MediaKey::PREV_TRACK, IconId::PREV);
  b[1] = makeMediaButton("Play", MediaKey::PLAY_PAUSE, IconId::PLAY_PAUSE);
  b[2] = makeMediaButton("Next", MediaKey::NEXT_TRACK, IconId::NEXT);
  // Lock (moved to top-right): Cmd+Ctrl+Q
  b[3] = makeKeyButton("Lock", IconId::LOCK, KEY_LEFT_GUI, KEY_LEFT_CTRL, 0, 2, 'q', true);

  b[4] = makeMediaButton("Vol -", MediaKey::VOLUME_DOWN, IconId::VOL_DOWN);
  b[5] = makeMediaButton("Vol +", MediaKey::VOLUME_UP, IconId::VOL_UP);
  // Mute (moved to middle row): media mute
  b[6] = makeMediaButton("Mute", MediaKey::VOLUME_MUTE, IconId::MUTE);
  // Screenshot: custom Cmd+Shift+S
  b[7] = makeKeyButton("Shot", IconId::SCREENSHOT, KEY_LEFT_GUI, KEY_LEFT_SHIFT, 0, 2, 's', true);

  b[8] = makeKeyButton("Mission", IconId::MISSION_CONTROL, KEY_LEFT_CTRL, 0, 0, 1, KEY_UP_ARROW, false);
  b[9] = makeKeyButton("Search", IconId::SEARCH, KEY_LEFT_GUI, 0, 0, 1, ' ', true);
  b[10] = makeKeyButton("Apps", IconId::APP_SWITCH, KEY_LEFT_GUI, 0, 0, 1, KEY_TAB, false);
  b[11] = makePageButton("Page 2", 1, IconId::PAGE_NEXT);

  ButtonDef *b2 = p.buttons[1];
  b2[0] = makeKeyButton("New Tab", IconId::NEW_TAB, KEY_LEFT_GUI, 0, 0, 1, 't', true);
  b2[1] = makeKeyButton("Close", IconId::CLOSE_TAB, KEY_LEFT_GUI, 0, 0, 1, 'w', true);
  b2[2] = makeKeyButton("Reopen", IconId::REOPEN_TAB, KEY_LEFT_GUI, KEY_LEFT_SHIFT, 0, 2, 't', true);
  b2[3] = makeKeyButton("Copy", IconId::COPY, KEY_LEFT_GUI, 0, 0, 1, 'c', true);

  // Mission Control spaces: Ctrl+Left / Ctrl+Right
  b2[4] = makeKeyButton("Desk <", IconId::DESKTOP_LEFT, KEY_LEFT_CTRL, 0, 0, 1, KEY_LEFT_ARROW, false);
  b2[5] = makeKeyButton("Desk >", IconId::DESKTOP_RIGHT, KEY_LEFT_CTRL, 0, 0, 1, KEY_RIGHT_ARROW, false);
  // Window tiling (macOS 15+): Ctrl+Fn+Left / Right is complex; use
  // Rectangle-style defaults Ctrl+Alt+Left/Right which many setups bind.
  b2[6] = makeKeyButton("Snap <", IconId::WINDOW_LEFT, KEY_LEFT_CTRL, KEY_LEFT_ALT, 0, 2, KEY_LEFT_ARROW, false);
  b2[7] = makeKeyButton("Snap >", IconId::WINDOW_RIGHT, KEY_LEFT_CTRL, KEY_LEFT_ALT, 0, 2, KEY_RIGHT_ARROW, false);

  b2[8] = makeKeyButton("Paste", IconId::PASTE, KEY_LEFT_GUI, 0, 0, 1, 'v', true);
  b2[9] = ButtonDef(); // empty slot
  b2[10] = makeProfileButton("To Win", "windows");
  b2[11] = makePageButton("Page 1", 0, IconId::PAGE_PREV);
}

inline void loadDefaultWindowsProfile(Profile &p) {
  p.name = "Windows";
  p.id = "windows";
  p.pageCount = 2;

  ButtonDef *b = p.buttons[0];
  b[0] = makeMediaButton("Prev", MediaKey::PREV_TRACK, IconId::PREV);
  b[1] = makeMediaButton("Play", MediaKey::PLAY_PAUSE, IconId::PLAY_PAUSE);
  b[2] = makeMediaButton("Next", MediaKey::NEXT_TRACK, IconId::NEXT);
  // Lock: Win+L
  b[3] = makeKeyButton("Lock", IconId::LOCK, KEY_LEFT_GUI, 0, 0, 1, 'l', true);

  b[4] = makeMediaButton("Vol -", MediaKey::VOLUME_DOWN, IconId::VOL_DOWN);
  b[5] = makeMediaButton("Vol +", MediaKey::VOLUME_UP, IconId::VOL_UP);
  b[6] = makeMediaButton("Mute", MediaKey::VOLUME_MUTE, IconId::MUTE);
  // Screenshot (snip): Win+Shift+S
  b[7] = makeKeyButton("Shot", IconId::SCREENSHOT, KEY_LEFT_GUI, KEY_LEFT_SHIFT, 0, 2, 's', true);

  b[8] = makeKeyButton("Task", IconId::MISSION_CONTROL, KEY_LEFT_GUI, 0, 0, 1, KEY_TAB, false);
  b[9] = makeKeyButton("Search", IconId::SEARCH, KEY_LEFT_GUI, 0, 0, 1, 's', true);
  b[10] = makeKeyButton("Apps", IconId::APP_SWITCH, KEY_LEFT_ALT, 0, 0, 1, KEY_TAB, false);
  b[11] = makePageButton("Page 2", 1, IconId::PAGE_NEXT);

  ButtonDef *b2 = p.buttons[1];
  b2[0] = makeKeyButton("New Tab", IconId::NEW_TAB, KEY_LEFT_CTRL, 0, 0, 1, 't', true);
  b2[1] = makeKeyButton("Close", IconId::CLOSE_TAB, KEY_LEFT_CTRL, 0, 0, 1, 'w', true);
  b2[2] = makeKeyButton("Reopen", IconId::REOPEN_TAB, KEY_LEFT_CTRL, KEY_LEFT_SHIFT, 0, 2, 't', true);
  b2[3] = makeKeyButton("Copy", IconId::COPY, KEY_LEFT_CTRL, 0, 0, 1, 'c', true);

  // Virtual desktops: Win+Ctrl+Left / Right
  b2[4] = makeKeyButton("Desk <", IconId::DESKTOP_LEFT, KEY_LEFT_GUI, KEY_LEFT_CTRL, 0, 2, KEY_LEFT_ARROW, false);
  b2[5] = makeKeyButton("Desk >", IconId::DESKTOP_RIGHT, KEY_LEFT_GUI, KEY_LEFT_CTRL, 0, 2, KEY_RIGHT_ARROW, false);
  // Snap window: Win+Left / Win+Right
  b2[6] = makeKeyButton("Snap <", IconId::WINDOW_LEFT, KEY_LEFT_GUI, 0, 0, 1, KEY_LEFT_ARROW, false);
  b2[7] = makeKeyButton("Snap >", IconId::WINDOW_RIGHT, KEY_LEFT_GUI, 0, 0, 1, KEY_RIGHT_ARROW, false);

  b2[8] = makeKeyButton("Paste", IconId::PASTE, KEY_LEFT_CTRL, 0, 0, 1, 'v', true);
  b2[9] = ButtonDef(); // empty slot
  b2[10] = makeProfileButton("To Mac", "macos");
  b2[11] = makePageButton("Page 1", 0, IconId::PAGE_PREV);
}
