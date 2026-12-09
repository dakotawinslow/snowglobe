#!/usr/bin/env python3
"""
Convert one image to a raw RGB565 (little-endian) binary, trimming fully
transparent borders and chroma-keying the remaining transparent pixels.

Writes:
  -o FILE        raw pixel bytes of the trimmed image, row-major, 2 bytes/px
  --meta FILE    C #define macros describing the sprite (optional)

Macros emitted (NAME is given by --name, default: sanitized file stem):
  SPRITE_<NAME>_W / _H          trimmed size in pixels (what is in the array)
  SPRITE_<NAME>_OFFX / _OFFY    position of the trimmed image inside the
                                original canvas (draw at pos + offset)
  SPRITE_<NAME>_SRC_W / _SRC_H  original canvas size
  SPRITE_<NAME>_KEY             chroma key value (RGB565)
  SPRITE_<NAME>                 brace initializer for a Sprite:
                                {(uint16_t *)DATA, {W, H}, {OFFX, OFFY}}

Pixels with alpha < --alpha-thresh count as transparent: they are trimmed at
the edges and replaced by the chroma key everywhere else (default magenta,
0xF81F).

Usage:
    python png2bin.py Santa_walk1.png -o walk1.bin --meta walk1.meta.txt
    python png2bin.py in.png -o out.bin --name WALK1 --key 0x07E0

Requires: pip install pillow
"""

import argparse
import re
import sys
from array import array
from pathlib import Path

from PIL import Image


def c_name(stem):
    name = re.sub(r"[^A-Za-z0-9]+", "_", stem).strip("_").upper()
    return ("_" + name) if not name or name[0].isdigit() else name


def parse_key(text):
    s = text.strip().lower()
    s = s[1:] if s.startswith("#") else s[2:] if s.startswith("0x") else s
    try:
        v = int(s, 16)
    except ValueError:
        sys.exit(f"error: bad --key '{text}'")
    if len(s) == 4:
        return v
    if len(s) == 6:
        r, g, b = (v >> 16) & 255, (v >> 8) & 255, v & 255
        return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
    sys.exit(f"error: --key must be 4 hex digits (RGB565) or 6 (RRGGBB): '{text}'")


def main():
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("input", help="source image")
    ap.add_argument("-o", "--output", required=True, help="output .bin file")
    ap.add_argument("--meta", metavar="FILE", help="write C macros to FILE")
    ap.add_argument("--name", help="macro name (default: from file name)")
    ap.add_argument("--key", default="F81F", help="RGB565 or RRGGBB chroma key")
    ap.add_argument("--alpha-thresh", type=int, default=127, help="alpha < N is clear")
    args = ap.parse_args()

    name = args.name or c_name(Path(args.input).stem)
    key = parse_key(args.key)
    im = Image.open(args.input).convert("RGBA")
    src_w, src_h = im.size

    clear = im.getchannel("A").point(lambda a: 255 if a < args.alpha_thresh else 0)
    opaque = clear.point(lambda a: 255 - a)
    bbox = opaque.getbbox()  # (left, top, right, bottom) of non-clear pixels
    if bbox is None:
        print(f"warning: {args.input} is fully transparent; emitting 1x1", file=sys.stderr)
        bbox = (0, 0, 1, 1)
    im = im.crop(bbox)
    clear = clear.crop(bbox)
    offx, offy = bbox[0], bbox[1]
    w, h = im.size

    raw = im.convert("RGB").tobytes()
    mask = clear.tobytes()
    px = array(
        "H",
        (
            key if m else ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
            for r, g, b, m in zip(raw[0::3], raw[1::3], raw[2::3], mask)
        ),
    )
    if sys.byteorder == "big":
        px.byteswap()
    Path(args.output).write_bytes(px.tobytes())

    if args.meta:
        p = f"SPRITE_{name}"
        Path(args.meta).write_text(
            f"\n// {Path(args.input).name}\n"
            f"#define {p}_W {w}\n"
            f"#define {p}_H {h}\n"
            f"#define {p}_OFFX {offx}\n"
            f"#define {p}_OFFY {offy}\n"
            f"#define {p}_SRC_W {src_w}\n"
            f"#define {p}_SRC_H {src_h}\n"
            f"#define {p}_KEY 0x{key:04X}\n"
            f"#define {p} {{(uint16_t *){p}_DATA, "
            f"{{{p}_W, {p}_H}}, {{{p}_OFFX, {p}_OFFY}}}}\n"
        )
    print(f"{args.input}: {src_w}x{src_h} -> {w}x{h} at +{offx},+{offy} ({w*h*2} bytes)")


if __name__ == "__main__":
    main()
