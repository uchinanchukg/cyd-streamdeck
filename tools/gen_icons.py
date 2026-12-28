#!/usr/bin/env python3
"""
Generate anti-aliased monochrome icon glyphs for the CYD StreamDeck and
emit them as a C header (src/IconData.h). Each icon is drawn at high
resolution with Pillow, supersampled for smooth edges, downscaled to the
target size, and stored as a 4-bit grayscale alpha map (0 = transparent,
15 = full icon color). The firmware blends this over each button's
background color.

Run:  python tools/gen_icons.py
"""

from PIL import Image, ImageDraw
import math
import os

SIZE = 28          # target glyph size in px (square)
SS = 8             # supersample factor for anti-aliasing
S = SIZE * SS      # working canvas size

# ---- drawing helpers (work in supersampled space) ----

def line(d, x1, y1, x2, y2, w):
    d.line([(x1 * SS, y1 * SS), (x2 * SS, y2 * SS)], fill=255, width=int(w * SS))

def rrect(d, x1, y1, x2, y2, w, radius=0):
    box = [x1 * SS, y1 * SS, x2 * SS, y2 * SS]
    if radius > 0:
        d.rounded_rectangle(box, radius=radius * SS, outline=255, width=int(w * SS))
    else:
        d.rectangle(box, outline=255, width=int(w * SS))

def frrect(d, x1, y1, x2, y2, radius=0):
    box = [x1 * SS, y1 * SS, x2 * SS, y2 * SS]
    if radius > 0:
        d.rounded_rectangle(box, radius=radius * SS, fill=255)
    else:
        d.rectangle(box, fill=255)

def poly(d, pts):
    d.polygon([(x * SS, y * SS) for x, y in pts], fill=255)

def arc(d, cx, cy, r, a0, a1, w):
    box = [(cx - r) * SS, (cy - r) * SS, (cx + r) * SS, (cy + r) * SS]
    d.arc(box, a0, a1, fill=255, width=int(w * SS))

def circle_outline(d, cx, cy, r, w):
    box = [(cx - r) * SS, (cy - r) * SS, (cx + r) * SS, (cy + r) * SS]
    d.ellipse(box, outline=255, width=int(w * SS))

def fcircle(d, cx, cy, r):
    box = [(cx - r) * SS, (cy - r) * SS, (cx + r) * SS, (cy + r) * SS]
    d.ellipse(box, fill=255)

# ---- icon definitions (coordinates in 0..SIZE space) ----
# Stream-Deck style: thin line glyphs, one idea each, generous whitespace.

C = SIZE / 2  # center
LW = 2.2      # standard line weight

def speaker_body(d):
    # Box back + cone, as a filled polygon (classic speaker silhouette)
    poly(d, [
        (5, 11), (9, 11), (14, 6), (14, 22), (9, 17), (5, 17)
    ])

def ic_vol_down(d):
    speaker_body(d)
    # one short wave
    arc(d, 14, C, 4.5, -55, 55, LW)

def ic_vol_up(d):
    speaker_body(d)
    arc(d, 14, C, 4.5, -55, 55, LW)
    arc(d, 14, C, 8.5, -55, 55, LW)

def ic_mute(d):
    speaker_body(d)
    # X to the right of the speaker (sound off)
    x0, y0, x1, y1 = 16.5, 10, 23.5, 18
    line(d, x0, y0, x1, y1, LW)
    line(d, x1, y0, x0, y1, LW)

def ic_play_pause(d):
    poly(d, [(6, 8), (6, 20), (13, 14)])      # play triangle
    frrect(d, 16, 8, 18.5, 20)                # pause bars
    frrect(d, 20, 8, 22.5, 20)

def ic_next(d):
    poly(d, [(6, 8), (6, 20), (14, 14)])
    poly(d, [(13, 8), (13, 20), (20, 14)])
    frrect(d, 20, 8, 22, 20)

def ic_prev(d):
    poly(d, [(22, 8), (22, 20), (14, 14)])
    poly(d, [(15, 8), (15, 20), (8, 14)])
    frrect(d, 6, 8, 8, 20)

def ic_lock(d):
    # shackle
    arc(d, C, 12, 5, 180, 360, LW)
    line(d, C - 5, 12, C - 5, 15, LW)
    line(d, C + 5, 12, C + 5, 15, LW)
    # body
    rrect(d, C - 7, 14, C + 7, 23, LW, radius=2)
    fcircle(d, C, 18.5, 1.6)                 # keyhole

def ic_screenshot(d):
    rrect(d, 5, 10, 23, 22, LW, radius=2)
    poly(d, [(10, 10), (12, 7), (16, 7), (18, 10)])  # viewfinder bump
    circle_outline(d, C, 16, 4, LW)

def ic_mission(d):
    for ox in (6, 16):
        for oy in (6, 16):
            rrect(d, ox, oy, ox + 6, oy + 6, LW, radius=1.5)

def ic_search(d):
    circle_outline(d, 12, 12, 6, LW)
    line(d, 16.5, 16.5, 22, 22, LW + 0.4)

def ic_apps(d):
    rrect(d, 5, 9, 17, 21, LW, radius=2)
    rrect(d, 11, 5, 23, 17, LW, radius=2)

def ic_profile(d):
    arc(d, C, C, 8, 40, 300, LW)
    poly(d, [(C + 7, 4), (C + 12, 8), (C + 5, 10)])  # arrowhead

def ic_page_next(d):
    poly(d, [(10, 6), (10, 22), (20, 14)])

def ic_page_prev(d):
    poly(d, [(18, 6), (18, 22), (8, 14)])

def ic_new_tab(d):
    rrect(d, 5, 8, 23, 22, LW, radius=2)
    line(d, C, 12, C, 18, LW)
    line(d, C - 3, 15, C + 3, 15, LW)

def ic_close_tab(d):
    rrect(d, 5, 8, 23, 22, LW, radius=2)
    line(d, 11, 12, 17, 18, LW)
    line(d, 17, 12, 11, 18, LW)

def ic_reopen_tab(d):
    arc(d, C, C, 7, 300, 210, LW)
    poly(d, [(C - 7, 7), (C - 2, 5), (C - 3, 11)])  # arrowhead

def ic_desktop_left(d):
    rrect(d, 11, 9, 22, 19, LW, radius=1.5)
    poly(d, [(4, 14), (9, 10), (9, 18)])

def ic_desktop_right(d):
    rrect(d, 6, 9, 17, 19, LW, radius=1.5)
    poly(d, [(24, 14), (19, 10), (19, 18)])

def ic_window_left(d):
    rrect(d, 5, 7, 23, 21, LW, radius=2)
    frrect(d, 6, 8, 13, 20)

def ic_window_right(d):
    rrect(d, 5, 7, 23, 21, LW, radius=2)
    frrect(d, 15, 8, 22, 20)

def ic_copy(d):
    rrect(d, 6, 6, 17, 17, LW, radius=2)
    rrect(d, 11, 11, 22, 22, LW, radius=2)

def ic_paste(d):
    rrect(d, 6, 8, 22, 23, LW, radius=2)
    frrect(d, 10, 5, 18, 9, )                # clip top
    rrect(d, 10, 5, 18, 9, LW, radius=1)

# name -> (enum IconId symbol, draw function)
ICONS = [
    ("PLAY_PAUSE", ic_play_pause),
    ("NEXT", ic_next),
    ("PREV", ic_prev),
    ("VOL_UP", ic_vol_up),
    ("VOL_DOWN", ic_vol_down),
    ("MUTE", ic_mute),
    ("LOCK", ic_lock),
    ("SCREENSHOT", ic_screenshot),
    ("MISSION_CONTROL", ic_mission),
    ("SEARCH", ic_search),
    ("APP_SWITCH", ic_apps),
    ("PROFILE_SWITCH", ic_profile),
    ("PAGE_NEXT", ic_page_next),
    ("PAGE_PREV", ic_page_prev),
    ("NEW_TAB", ic_new_tab),
    ("CLOSE_TAB", ic_close_tab),
    ("REOPEN_TAB", ic_reopen_tab),
    ("DESKTOP_LEFT", ic_desktop_left),
    ("DESKTOP_RIGHT", ic_desktop_right),
    ("WINDOW_LEFT", ic_window_left),
    ("WINDOW_RIGHT", ic_window_right),
    ("COPY", ic_copy),
    ("PASTE", ic_paste),
]


def render(fn):
    img = Image.new("L", (S, S), 0)
    d = ImageDraw.Draw(img)
    fn(d)
    img = img.resize((SIZE, SIZE), Image.LANCZOS)
    return img


def to_4bit(img):
    # pack two 4-bit alpha samples per byte
    px = list(img.getdata())
    nyb = [p >> 4 for p in px]  # 0..15
    out = bytearray()
    for i in range(0, len(nyb), 2):
        hi = nyb[i]
        lo = nyb[i + 1] if i + 1 < len(nyb) else 0
        out.append((hi << 4) | lo)
    return out


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    out_path = os.path.join(here, "..", "src", "IconData.h")
    lines = []
    lines.append("#pragma once")
    lines.append("// AUTO-GENERATED by tools/gen_icons.py -- do not edit by hand.")
    lines.append("// 4-bit grayscale alpha glyphs, two samples per byte (hi nibble")
    lines.append("// first). 0 = transparent, 15 = full icon color.")
    lines.append("#include <Arduino.h>")
    lines.append("")
    lines.append(f"#define ICON_SIZE {SIZE}")
    lines.append("")

    for name, fn in ICONS:
        img = render(fn)
        data = to_4bit(img)
        arr = ", ".join(str(b) for b in data)
        lines.append(f"static const uint8_t ICON_{name}[] PROGMEM = {{{arr}}};")

    # lookup table indexed by IconId enum order
    lines.append("")
    lines.append("// Indexed to match the IconId enum (NONE -> nullptr).")
    lines.append("static const uint8_t* const ICON_TABLE[] = {")
    lines.append("  nullptr, // NONE")
    for name, _ in ICONS:
        lines.append(f"  ICON_{name},")
    lines.append("};")
    lines.append("")

    with open(out_path, "w") as f:
        f.write("\n".join(lines) + "\n")
    print(f"Wrote {out_path} with {len(ICONS)} icons at {SIZE}x{SIZE}")

    # Also save PNG previews for eyeballing
    prev_dir = os.path.join(here, "icon_preview")
    os.makedirs(prev_dir, exist_ok=True)
    for name, fn in ICONS:
        render(fn).resize((SIZE * 6, SIZE * 6), Image.NEAREST).save(
            os.path.join(prev_dir, f"{name}.png"))
    print(f"Wrote previews to {prev_dir}")


if __name__ == "__main__":
    main()
