#pragma once
#include <Arduino.h>
#include <SD.h>
#include <ArduinoJson.h>
#include <BleKeyboard.h>
#include "ButtonAction.h"
#include "DefaultProfiles.h"

// Parses a single-char or named key into a raw keycode.
// Accepts: "a".."z", "0".."9", or names like "TAB","ENTER","ESC","SPACE",
// "UP","DOWN","LEFT","RIGHT","F1".."F12".
inline void parseKeyToken(const char *tok, ButtonDef &b) {
  String t = String(tok);
  String tu = t; tu.toUpperCase();

  if (t.length() == 1) {
    b.key = t[0];
    b.keyIsChar = true;
    return;
  }

  struct NamedKey { const char *name; uint8_t code; };
  static const NamedKey table[] = {
    {"TAB", KEY_TAB}, {"ENTER", KEY_RETURN}, {"RETURN", KEY_RETURN},
    {"ESC", KEY_ESC}, {"ESCAPE", KEY_ESC}, {"SPACE", ' '},
    {"UP", KEY_UP_ARROW}, {"DOWN", KEY_DOWN_ARROW},
    {"LEFT", KEY_LEFT_ARROW}, {"RIGHT", KEY_RIGHT_ARROW},
    {"BACKSPACE", KEY_BACKSPACE}, {"DELETE", KEY_DELETE},
    {"HOME", KEY_HOME}, {"END", KEY_END},
    {"PAGEUP", KEY_PAGE_UP}, {"PAGEDOWN", KEY_PAGE_DOWN},
    {"F1", KEY_F1}, {"F2", KEY_F2}, {"F3", KEY_F3}, {"F4", KEY_F4},
    {"F5", KEY_F5}, {"F6", KEY_F6}, {"F7", KEY_F7}, {"F8", KEY_F8},
    {"F9", KEY_F9}, {"F10", KEY_F10}, {"F11", KEY_F11}, {"F12", KEY_F12},
  };
  for (auto &nk : table) {
    if (tu == nk.name) {
      b.key = nk.code;
      b.keyIsChar = (nk.code == ' ');
      return;
    }
  }
  // Fallback: treat as ASCII first char
  if (t.length() > 0) {
    b.key = t[0];
    b.keyIsChar = true;
  }
}

inline uint8_t parseModifierToken(const char *tok) {
  String t = String(tok); t.toUpperCase();
  if (t == "CMD" || t == "GUI" || t == "WIN" || t == "SUPER") return KEY_LEFT_GUI;
  if (t == "CTRL" || t == "CONTROL") return KEY_LEFT_CTRL;
  if (t == "ALT" || t == "OPTION") return KEY_LEFT_ALT;
  if (t == "SHIFT") return KEY_LEFT_SHIFT;
  return 0;
}

inline IconId parseIconToken(const char *tok) {
  String t = String(tok); t.toLowerCase();
  if (t == "play" || t == "play_pause") return IconId::PLAY_PAUSE;
  if (t == "next") return IconId::NEXT;
  if (t == "prev" || t == "previous") return IconId::PREV;
  if (t == "vol_up" || t == "volume_up") return IconId::VOL_UP;
  if (t == "vol_down" || t == "volume_down") return IconId::VOL_DOWN;
  if (t == "mute") return IconId::MUTE;
  if (t == "lock") return IconId::LOCK;
  if (t == "screenshot" || t == "camera") return IconId::SCREENSHOT;
  if (t == "mission" || t == "mission_control" || t == "windows") return IconId::MISSION_CONTROL;
  if (t == "search" || t == "spotlight") return IconId::SEARCH;
  if (t == "apps" || t == "app_switch") return IconId::APP_SWITCH;
  if (t == "profile" || t == "profile_switch") return IconId::PROFILE_SWITCH;
  if (t == "page_next") return IconId::PAGE_NEXT;
  if (t == "page_prev") return IconId::PAGE_PREV;
  if (t == "new_tab") return IconId::NEW_TAB;
  if (t == "close_tab") return IconId::CLOSE_TAB;
  if (t == "reopen_tab") return IconId::REOPEN_TAB;
  if (t == "desktop_left") return IconId::DESKTOP_LEFT;
  if (t == "desktop_right") return IconId::DESKTOP_RIGHT;
  if (t == "window_left" || t == "snap_left") return IconId::WINDOW_LEFT;
  if (t == "window_right" || t == "snap_right") return IconId::WINDOW_RIGHT;
  if (t == "copy") return IconId::COPY;
  if (t == "paste") return IconId::PASTE;
  return IconId::NONE;
}

inline MediaKey parseMediaToken(const char *tok) {
  String t = String(tok); t.toUpperCase();
  if (t == "PLAY_PAUSE" || t == "PLAYPAUSE") return MediaKey::PLAY_PAUSE;
  if (t == "NEXT_TRACK" || t == "NEXT") return MediaKey::NEXT_TRACK;
  if (t == "PREV_TRACK" || t == "PREV" || t == "PREVIOUS") return MediaKey::PREV_TRACK;
  if (t == "VOLUME_UP" || t == "VOL_UP") return MediaKey::VOLUME_UP;
  if (t == "VOLUME_DOWN" || t == "VOL_DOWN") return MediaKey::VOLUME_DOWN;
  if (t == "VOLUME_MUTE" || t == "MUTE") return MediaKey::VOLUME_MUTE;
  return MediaKey::NONE;
}

// Parses "combo": "cmd+shift+s" into modifiers[] + key
inline void parseCombo(const String &combo, ButtonDef &b) {
  b.modifierCount = 0;
  int start = 0;
  int plus;
  String parts[4];
  int n = 0;
  String rest = combo;
  while ((plus = rest.indexOf('+')) != -1 && n < 3) {
    parts[n++] = rest.substring(0, plus);
    rest = rest.substring(plus + 1);
  }
  parts[n] = rest; // last token (the actual key)

  for (int i = 0; i < n; i++) {
    uint8_t m = parseModifierToken(parts[i].c_str());
    if (m != 0 && b.modifierCount < 3) {
      b.modifiers[b.modifierCount++] = m;
    }
  }
  parseKeyToken(parts[n].c_str(), b);
}

inline uint16_t parseColor(JsonVariant v, uint16_t fallback) {
  if (v.isNull()) return fallback;
  if (v.is<const char*>()) {
    String s = v.as<const char*>();
    s.trim();
    if (s.startsWith("#")) s = s.substring(1);
    long val = strtol(s.c_str(), nullptr, 16);
    // Expect "#RRGGBB" -> convert to RGB565
    uint8_t r = (val >> 16) & 0xFF;
    uint8_t g = (val >> 8) & 0xFF;
    uint8_t bl = val & 0xFF;
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (bl >> 3);
  }
  return fallback;
}

// Loads one profile from SD. Returns true on success.
// JSON shape:
// {
//   "name": "macOS",
//   "id": "macos",
//   "pages": [
//     [ {"label":"Prev","type":"media","media":"prev"}, ... 12 entries ... ],
//     [ ... optional second page ... ]
//   ]
// }
inline bool loadProfileFromSD(const char *path, Profile &p) {
  if (!SD.exists(path)) return false;
  File f = SD.open(path, FILE_READ);
  if (!f) return false;

  DynamicJsonDocument doc(16384);
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) return false;

  p.name = doc["name"] | "Profile";
  p.id = doc["id"] | "profile";

  JsonArray pages = doc["pages"].as<JsonArray>();
  if (pages.isNull() || pages.size() == 0) return false;

  p.pageCount = min((int)pages.size(), 2);

  for (int pg = 0; pg < p.pageCount; pg++) {
    JsonArray buttons = pages[pg].as<JsonArray>();
    for (int i = 0; i < 12; i++) {
      ButtonDef &b = p.buttons[pg][i];
      b = ButtonDef(); // reset to defaults
      if (i >= (int)buttons.size()) continue;

      JsonObject bj = buttons[i];
      b.label = (const char*)(bj["label"] | "");
      b.bgColor = parseColor(bj["bg"], 0x0000);
      b.fgColor = parseColor(bj["fg"], 0xFFFF);
      b.icon = parseIconToken((const char*)(bj["icon"] | ""));

      String type = bj["type"] | "none";
      if (type == "key") {
        b.type = ActionType::KEY;
        String combo = bj["combo"] | "";
        parseCombo(combo, b);
      } else if (type == "media") {
        b.type = ActionType::MEDIA;
        b.media = parseMediaToken((const char*)(bj["media"] | ""));
      } else if (type == "profile") {
        b.type = ActionType::PROFILE;
        b.targetProfile = (const char*)(bj["target"] | "");
      } else if (type == "page") {
        b.type = ActionType::PAGE;
        b.targetPage = bj["target"] | 0;
      }
    }
  }
  return true;
}

// Loads a named profile ("macos" / "windows") from SD, falling back to
// the compiled-in default if the SD card or file is missing/invalid.
inline void loadProfile(const String &id, Profile &p) {
  bool ok = false;
  if (id == "macos") {
    ok = loadProfileFromSD(SD_PROFILE_MACOS, p);
    if (!ok) loadDefaultMacProfile(p);
  } else if (id == "windows") {
    ok = loadProfileFromSD(SD_PROFILE_WINDOWS, p);
    if (!ok) loadDefaultWindowsProfile(p);
  } else {
    loadDefaultMacProfile(p);
  }
}
