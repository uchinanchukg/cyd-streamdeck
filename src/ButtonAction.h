#pragma once
#include <Arduino.h>

// What kind of HID event a button sends
enum class ActionType {
  NONE,
  KEY,        // regular keyboard combo, e.g. modifiers + key
  MEDIA,      // consumer control key, e.g. play/pause, volume
  PROFILE,    // switch to another profile by name
  PAGE        // switch to another page within the current profile
};

// Media/consumer keys we support by name in JSON ("media": "...")
enum class MediaKey {
  NONE,
  PLAY_PAUSE,
  NEXT_TRACK,
  PREV_TRACK,
  VOLUME_UP,
  VOLUME_DOWN,
  VOLUME_MUTE
};

// Which icon to draw above a button's label. Drawn in code (no image
// files). Chosen per button in JSON via "icon": "name".
enum class IconId {
  NONE,
  PLAY_PAUSE,
  NEXT,
  PREV,
  VOL_UP,
  VOL_DOWN,
  MUTE,
  LOCK,
  SCREENSHOT,
  MISSION_CONTROL,
  SEARCH,
  APP_SWITCH,
  PROFILE_SWITCH,
  PAGE_NEXT,
  PAGE_PREV,
  NEW_TAB,
  CLOSE_TAB,
  REOPEN_TAB,
  DESKTOP_LEFT,
  DESKTOP_RIGHT,
  WINDOW_LEFT,
  WINDOW_RIGHT,
  COPY,
  PASTE
};

// A single button definition
struct ButtonDef {
  String label;
  uint16_t bgColor = 0x0000;   // RGB565, 0 = use default theme color
  uint16_t fgColor = 0xFFFF;
  IconId icon = IconId::NONE;

  ActionType type = ActionType::NONE;

  // For KEY: up to 3 modifiers + 1 main key
  uint8_t modifiers[3] = {0, 0, 0}; // raw HID modifier codes (see Keys.h)
  uint8_t modifierCount = 0;
  uint8_t key = 0;                 // raw HID keycode, or ASCII char fallback
  bool keyIsChar = false;          // true if `key` is a plain ASCII char to send as-is

  MediaKey media = MediaKey::NONE;

  String targetProfile;   // for PROFILE actions ("macos" / "windows")
  int targetPage = -1;    // for PAGE actions
};

struct Profile {
  String name;               // "macOS" / "Windows"
  String id;                 // "macos" / "windows" (matches filename base)
  ButtonDef buttons[2][12];  // up to 2 pages x 12 buttons; extend if needed
  int pageCount = 1;
};

// ---- Helpers to build a ButtonDef without relying on aggregate init ----
// (ButtonDef has default member initializers + a String member, which
// does not play well with brace-init across all toolchains, so we build
// buttons explicitly via these small helpers instead.)

inline ButtonDef makeMediaButton(const char *label, MediaKey mk, IconId icon,
                                  uint16_t bg = 0, uint16_t fg = 0xFFFF) {
  ButtonDef b;
  b.label = label;
  b.bgColor = bg;
  b.fgColor = fg;
  b.icon = icon;
  b.type = ActionType::MEDIA;
  b.media = mk;
  return b;
}

inline ButtonDef makeKeyButton(const char *label, IconId icon,
                                uint8_t mod0, uint8_t mod1, uint8_t mod2,
                                uint8_t modCount, uint8_t key, bool keyIsChar,
                                uint16_t bg = 0, uint16_t fg = 0xFFFF) {
  ButtonDef b;
  b.label = label;
  b.bgColor = bg;
  b.fgColor = fg;
  b.icon = icon;
  b.type = ActionType::KEY;
  b.modifiers[0] = mod0;
  b.modifiers[1] = mod1;
  b.modifiers[2] = mod2;
  b.modifierCount = modCount;
  b.key = key;
  b.keyIsChar = keyIsChar;
  return b;
}

inline ButtonDef makeProfileButton(const char *label, const char *targetId,
                                    IconId icon = IconId::PROFILE_SWITCH,
                                    uint16_t bg = 0, uint16_t fg = 0xFFFF) {
  ButtonDef b;
  b.label = label;
  b.bgColor = bg;
  b.fgColor = fg;
  b.icon = icon;
  b.type = ActionType::PROFILE;
  b.targetProfile = targetId;
  return b;
}

inline ButtonDef makePageButton(const char *label, int targetPage, IconId icon,
                                 uint16_t bg = 0, uint16_t fg = 0xFFFF) {
  ButtonDef b;
  b.label = label;
  b.bgColor = bg;
  b.fgColor = fg;
  b.icon = icon;
  b.type = ActionType::PAGE;
  b.targetPage = targetPage;
  return b;
}
