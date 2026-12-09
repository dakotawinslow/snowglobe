#!/usr/bin/env python3
"""
Pack individual images into a raw spritesheet byte file.

Output formats (no header, no palette, row by row, top-left to bottom-right):
  default              RGBA8888: 4 bytes per pixel, R, G, B, A order
  --565                RGB565:   uint16_t per pixel, little-endian, no alpha
  --chromakey          drops alpha: RGB888 (3 bytes/pixel), or RGB565 with --565

Sprites are laid out left-to-right, top-to-bottom in a grid. Every cell is
the same size (the largest sprite's width/height, or --cell-size), and
smaller sprites are placed at the top-left of their cell, with the
remainder transparent (0,0,0,0).

Chroma keying:
  With --chromakey, any pixel whose source alpha is below --alpha-thresh
  (default 127, i.e. alpha < 127) is replaced by the chroma color, and no
  alpha channel is exported. The unused area of each cell counts as
  transparent, so it is keyed too. Without a value, the key is magenta:
  #FF00FF (RGB888) or 0xF81F (RGB565).

  The key may be given as 6 hex digits (RGB888, e.g. FF00FF, #FF00FF,
  0xFF00FF), or, only together with --565, as 4 hex digits giving the
  RGB565 value directly (e.g. 0xF81F).

Usage:
    python sprites.py sprites/*.png -o sheet.raw
    python sprites.py a.png b.png c.png -o sheet.raw --columns 2
    python sprites.py sprites/ -o sheet.raw --cell-size 16x16 --meta sheet.json
    python sprites.py sprites/ -o sheet.raw --565
    python sprites.py sprites/ -o sheet.raw --565 --chromakey
    python sprites.py sprites/ -o sheet.raw --565 --chromakey 0x07E0 --alpha-thresh 200
    python sprites.py sprites/ -o sheet.raw --chromakey 00FF00

Requires: pip install pillow
"""

import argparse
import math
import re
import sys
from array import array
from pathlib import Path

from PIL import Image

IMAGE_EXTS = {".png", ".bmp", ".gif", ".tga", ".tif", ".tiff", ".webp"}

DEFAULT_ALPHA_THRESH = 127
DEFAULT_KEY_RGB888 = "FF00FF"


def natural_key(path: Path):
    """Sort 'sprite2' before 'sprite10'."""
    import re

    return [int(t) if t.isdigit() else t.lower() for t in re.split(r"(\d+)", path.name)]


def collect_inputs(inputs):
    files = []
    for item in inputs:
        p = Path(item)
        if p.is_dir():
            files.extend(
                sorted(
                    (f for f in p.iterdir() if f.suffix.lower() in IMAGE_EXTS),
                    key=natural_key,
                )
            )
        elif p.is_file():
            files.append(p)
        else:
            sys.exit(f"error: not found: {item}")
    if not files:
        sys.exit("error: no input images found")
    return files


def parse_size(text):
    try:
        w, h = text.lower().split("x")
        w, h = int(w), int(h)
        if w <= 0 or h <= 0:
            raise ValueError
        return w, h
    except ValueError:
        sys.exit(f"error: bad --cell-size '{text}', expected WxH like 16x16")


def parse_alpha_thresh(text):
    try:
        v = int(text, 0)
        if not 0 <= v <= 255:
            raise ValueError
        return v
    except ValueError:
        sys.exit(f"error: bad --alpha-thresh '{text}', expected a byte (0-255)")


def rgb888_to_565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def rgb565_to_888(v):
    """Expand RGB565 to RGB888 using bit replication (round-trips exactly)."""
    r5, g6, b5 = (v >> 11) & 0x1F, (v >> 5) & 0x3F, v & 0x1F
    return (r5 << 3) | (r5 >> 2), (g6 << 2) | (g6 >> 4), (b5 << 3) | (b5 >> 2)


def parse_chromakey(text, use_565):
    """Return (r, g, b) as RGB888 for the chroma key."""
    s = text.strip().lower()
    if s.startswith("#"):
        s = s[1:]
    elif s.startswith("0x"):
        s = s[2:]
    try:
        value = int(s, 16)
    except ValueError:
        sys.exit(f"error: bad --chromakey '{text}', expected hex like FF00FF")

    if len(s) == 6:
        return (value >> 16) & 0xFF, (value >> 8) & 0xFF, value & 0xFF
    if len(s) == 4:
        if not use_565:
            sys.exit(
                f"error: --chromakey '{text}' is a 4-digit RGB565 value; "
                "use --565 or give 6 hex digits (RRGGBB)"
            )
        return rgb565_to_888(value)
    sys.exit(
        f"error: bad --chromakey '{text}', expected 6 hex digits (RRGGBB) "
        "or, with --565, 4 hex digits (RGB565)"
    )


def encode_565(rgb_image):
    """RGB image -> little-endian uint16 RGB565 bytes."""
    raw = rgb_image.tobytes()  # R, G, B, R, G, B, ...
    px = array(
        "H",
        (rgb888_to_565(r, g, b) for r, g, b in zip(raw[0::3], raw[1::3], raw[2::3])),
    )
    if sys.byteorder == "big":
        px.byteswap()
    return px.tobytes()


def main():
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument(
        "inputs", nargs="+", help="image files and/or directories of images"
    )
    ap.add_argument(
        "-o",
        "--output",
        default="spritesheet.raw",
        help="output raw bytes file (default: spritesheet.raw)",
    )
    ap.add_argument(
        "-c",
        "--columns",
        type=int,
        default=0,
        help="sprites per row (default: roughly square grid)",
    )
    ap.add_argument(
        "--cell-size",
        metavar="WxH",
        help="fixed cell size; default is the largest sprite",
    )
    ap.add_argument(
        "--meta", metavar="FILE", help="also write a text file of C #define macros describing the layout"
    )
    ap.add_argument(
        "--565",
        dest="rgb565",
        action="store_true",
        help="export uint16_t RGB565 (little-endian) instead of RGBA8888; "
        "alpha is not exported",
    )
    ap.add_argument(
        "--chromakey",
        metavar="HEX",
        nargs="?",
        const="",
        default=None,
        help="replace pixels with alpha < --alpha-thresh by this color and "
        "export no alpha channel. HEX is RRGGBB (or RGB565 value with --565). "
        "Default if no value given: magenta (#FF00FF / 0xF81F)",
    )
    ap.add_argument(
        "--alpha-thresh",
        metavar="BYTE",
        default=str(DEFAULT_ALPHA_THRESH),
        help="with --chromakey, pixels with alpha < BYTE become the key color "
        f"(default: {DEFAULT_ALPHA_THRESH})",
    )
    args = ap.parse_args()

    alpha_thresh = parse_alpha_thresh(args.alpha_thresh)
    use_chroma = args.chromakey is not None

    key_rgb = None
    if use_chroma:
        key_rgb = parse_chromakey(args.chromakey or DEFAULT_KEY_RGB888, args.rgb565)
    elif args.alpha_thresh != str(DEFAULT_ALPHA_THRESH):
        print(
            "warning: --alpha-thresh has no effect without --chromakey",
            file=sys.stderr,
        )

    files = collect_inputs(args.inputs)
    images = [Image.open(f).convert("RGBA") for f in files]

    if args.cell_size:
        cell_w, cell_h = parse_size(args.cell_size)
        for f, im in zip(files, images):
            if im.width > cell_w or im.height > cell_h:
                sys.exit(
                    f"error: {f} ({im.width}x{im.height}) exceeds "
                    f"cell size {cell_w}x{cell_h}"
                )
    else:
        cell_w = max(im.width for im in images)
        cell_h = max(im.height for im in images)

    count = len(images)
    cols = args.columns if args.columns > 0 else math.ceil(math.sqrt(count))
    cols = min(cols, count)
    rows = math.ceil(count / cols)

    sheet = Image.new("RGBA", (cols * cell_w, rows * cell_h), (0, 0, 0, 0))
    sprites_meta = []
    for i, (f, im) in enumerate(zip(files, images)):
        x = (i % cols) * cell_w
        y = (i // cols) * cell_h
        # Copy pixels directly (no alpha blending) so RGBA values are preserved.
        sheet.paste(im, (x, y))
        sprites_meta.append(
            {"index": i, "name": f.name, "x": x, "y": y, "w": im.width, "h": im.height}
        )

    # Work out the output pixel format.
    if use_chroma:
        # Key out transparent pixels, then drop alpha.
        rgb = sheet.convert("RGB")
        mask = sheet.getchannel("A").point(lambda a: 255 if a < alpha_thresh else 0)
        rgb.paste(key_rgb, mask=mask)  # mask is strictly 0/255: exact replace
    elif args.rgb565:
        rgb = sheet.convert("RGB")
        if sheet.getchannel("A").getextrema()[0] < 255:
            print(
                "warning: --565 has no alpha channel; transparent pixels keep "
                "their raw RGB values. Use --chromakey to mark them.",
                file=sys.stderr,
            )
    else:
        rgb = None  # plain RGBA8888

    if args.rgb565:
        fmt = "RGB565"
        bytes_per_px = 2
        raw = encode_565(rgb)
    elif use_chroma:
        fmt = "RGB888"
        bytes_per_px = 3
        raw = rgb.tobytes()
    else:
        fmt = "RGBA8888"
        bytes_per_px = 4
        raw = sheet.tobytes()  # RGBA, row-major, 4 bytes/pixel

    assert len(raw) == sheet.width * sheet.height * bytes_per_px
    Path(args.output).write_bytes(raw)

    key_desc = ""
    key_meta = None
    if use_chroma:
        if args.rgb565:
            key_meta = f"0x{rgb888_to_565(*key_rgb):04X}"
        else:
            key_meta = "#{:02X}{:02X}{:02X}".format(*key_rgb)
        key_desc = f", chromakey {key_meta} for alpha < {alpha_thresh}"

    print(
        f"Wrote {args.output}: {len(raw)} bytes "
        f"({fmt}, {sheet.width}x{sheet.height} px, {count} sprites, "
        f"{cols}x{rows} grid of {cell_w}x{cell_h} cells{key_desc})"
    )

    if args.meta:
        lines = [
            "",
            "// Spritesheet metadata (generated by tools/sprites.py)",
            f"#define SPRITESHEET_FORMAT \"{fmt}\"",
            f"#define SPRITESHEET_W {sheet.width}",
            f"#define SPRITESHEET_H {sheet.height}",
            f"#define SPRITESHEET_CELL_W {cell_w}",
            f"#define SPRITESHEET_CELL_H {cell_h}",
            f"#define SPRITESHEET_COLUMNS {cols}",
            f"#define SPRITESHEET_ROWS {rows}",
            f"#define SPRITESHEET_COUNT {count}",
        ]
        if use_chroma:
            if args.rgb565:
                lines.append(f"#define SPRITESHEET_CHROMAKEY {key_meta}")
            else:
                lines.append(f"#define SPRITESHEET_CHROMAKEY 0x{key_meta[1:]}")
        seen = set()
        for m in sprites_meta:
            name = re.sub(r"[^A-Za-z0-9]+", "_", Path(m["name"]).stem).strip("_").upper()
            if not name or name[0].isdigit():
                name = "_" + name
            if name in seen:
                sys.exit(f"error: duplicate sprite macro name {name} ({m['name']})")
            seen.add(name)
            lines.append("")
            lines.append(f"// {m['name']} (index {m['index']})")
            for k in ("x", "y", "w", "h"):
                lines.append(f"#define SPRITE_{name}_{k.upper()} {m[k]}")
            lines.append(f"#define SPRITE_{name}_INDEX {m['index']}")
        Path(args.meta).write_text("\n".join(lines) + "\n")
        print(f"Wrote layout metadata to {args.meta}")


if __name__ == "__main__":
    main()
