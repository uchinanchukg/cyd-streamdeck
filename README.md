# CYD StreamDeck (BLE)

A BLE HID "stream deck" firmware for the ESP32-2432S028 ("Cheap Yellow
Display", ILI9341 + XPT2046 resistive touch). No companion app on the
computer: it pairs as a standard Bluetooth keyboard on macOS and Windows,
and every button press is a normal keypress or media key the OS already
understands.

## Features

- 4x3 touch grid (12 buttons per page), landscape.
- Two built-in profiles: **macOS** (primary) and **Windows** (secondary),
  switchable from an on-screen button.
- Button layout is loaded from `/macos.json` and `/windows.json` on the
  SD card at boot, so you can relabel buttons or change shortcuts without
  reflashing. If the SD card or a file is missing, the firmware falls
  back to the same layout built into the code.
- Status bar shows the active profile and a BLE connection indicator.
- Screenshot is bound to a custom `Cmd+Shift+S` / `Win+Shift+S` combo
  (not the OS default) per project preference.

## Hardware

- Board: ESP32-2432S028 CYD (plain ESP32-WROOM, no native USB HID — this
  is why the device talks BLE HID instead of wired USB HID).
- Display: ILI9341, 240x320, used in landscape (rotation 1 -> 320x240).
- Touch: XPT2046, resistive, shares the VSPI bus with the SD card (each
  has its own CS pin).

## Project layout

```
platformio.ini       Build config, pin mapping (via build_flags), libs
partitions_cyd.csv    Custom partition table: one large (~3MB) app slot
src/
  main.cpp            Setup/loop, touch handling, drawing, BLE dispatch
  ButtonAction.h       ButtonDef/Profile data model + builder helpers
  DefaultProfiles.h    Built-in fallback macOS/Windows layouts
  ProfileLoader.h      SD card JSON parsing into Profile/ButtonDef
  config.h             Grid size, pins-derived constants, misc tuning
sdcard/
  macos.json            Starter macOS profile (copy to SD card root)
  windows.json           Starter Windows profile (copy to SD card root)
dist/
  cyd-streamdeck-firmware.bin   Last compiled firmware (see Build)
```

## Building

```
python3 -m venv ~/.cyd-deck-venv   # once, if you don't have PlatformIO
~/.cyd-deck-venv/bin/pip install platformio

source ~/.cyd-deck-venv/bin/activate
cd cyd-streamdeck
pio run
```

Output: `.pio/build/cyd/firmware.bin`.

## Flashing

**Option A — direct, bypassing Launcher (recommended for the first flash):**

Use the bundled script with your serial port:

```
cd dist
./flash.sh /dev/cu.usbserial-XXXX
```

It writes the four images at the standard ESP32 offsets:

| Offset   | File                          |
|----------|-------------------------------|
| `0x1000` | `bootloader.bin`              |
| `0x8000` | `partitions.bin`              |
| `0xe000` | `boot_app0.bin`               |
| `0x10000`| `cyd-streamdeck-firmware.bin` |

(These offsets come directly from the build log and the generated
partition table in `partitions_cyd.csv`.)

**Option B — via bmorcelli/Launcher:**

Copy `dist/cyd-streamdeck-firmware.bin` to the SD card, then in
Launcher: SD -> pick the file -> Install. This firmware declares its own
partition table, so Launcher may need to resize/repartition; read its
prompts before confirming.

## SD card setup

Copy `sdcard/macos.json` and `sdcard/windows.json` to the **root** of a
FAT32 SD card. Edit them in any text editor to change labels, colors, or
key combos — see the `combo` syntax below.

### JSON button format

```json
{ "label": "Screenshot", "type": "key", "combo": "cmd+shift+s" }
{ "label": "Mute",       "type": "media", "media": "mute" }
{ "label": "To: Win",    "type": "profile", "target": "windows" }
```

- `combo`: modifiers joined with `+` (`cmd`/`gui`/`win`/`super`, `ctrl`,
  `alt`/`option`, `shift`), ending in the key. The key can be a single
  character or a name: `TAB`, `ENTER`, `ESC`, `SPACE`, `UP`/`DOWN`/`LEFT`/
  `RIGHT`, `BACKSPACE`, `DELETE`, `HOME`, `END`, `PAGEUP`, `PAGEDOWN`,
  `F1`-`F12`.
- `media`: one of `play_pause`, `next`, `prev`, `vol_up`, `vol_down`,
  `mute`.
- `bg` / `fg`: optional hex colors, e.g. `"#00CC00"`.

## Known limitations

- BLE HID only: the board has no native USB HID, so there is no wired
  mode without a PC-side helper app (deliberately not built, per
  project preference for zero PC software).
- The device can't detect which OS it's paired to; switch profiles
  manually with the on-screen button.
- Pairing is standard OS Bluetooth pairing — no custom pairing UI.
