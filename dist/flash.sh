#!/usr/bin/env bash
# Flash CYD StreamDeck directly with esptool (bypasses Launcher).
#
# Usage:
#   ./flash.sh /dev/cu.usbserial-XXXX
#
# Find your port with:  ls /dev/cu.*
# The CYD's USB-C port on many boards is power-only over C-to-C; use an
# A-to-C cable if the port doesn't enumerate.

set -euo pipefail

PORT="${1:-}"
if [[ -z "$PORT" ]]; then
  echo "Usage: $0 /dev/cu.usbserial-XXXX" >&2
  echo "Available ports:" >&2
  ls /dev/cu.* 2>/dev/null >&2 || true
  exit 1
fi

DIR="$(cd "$(dirname "$0")" && pwd)"

esptool --port "$PORT" --baud 115200 \
  --before default-reset --after hard-reset \
  write-flash -z \
  0x1000  "$DIR/bootloader.bin" \
  0x8000  "$DIR/partitions.bin" \
  0xe000  "$DIR/boot_app0.bin" \
  0x10000 "$DIR/cyd-streamdeck-firmware.bin"

echo
echo "Done. The board should reboot into the StreamDeck UI."
echo "Pair it from your computer's Bluetooth settings as 'CYD StreamDeck'."
