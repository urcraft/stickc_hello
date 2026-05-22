"""Bake front + right rows of assets/spritesheet.png into include/sprites.h.

Strategy per row:
  1. Crop 4 source frames at 313 px stride.
  2. Flood-fill mask from 4 corners over checker-like pixels (8-connected).
  3. Build RGBA (mask -> alpha=0).
  4. Per-frame feet-centroid alignment -> shift so feet x lands at FRAME_SRC/2.

Across rows (front + right combined):
  5. Compute one global union bbox covering all aligned frames from all rows
     so every direction renders at the same on-screen scale and feet height.
  6. Crop each aligned frame to the union bbox.
  7. Resize to TARGET x TARGET preserving aspect, bottom + horizontally centered.

Left frames = right frames mirrored horizontally (sheet has no left row).

Encoding:
  - RGB565 BIG-ENDIAN (matches M5GFX SPI wire order); transparent pixels
    emit the magenta key (also byte-swapped).
  - Preview PNGs saved with real alpha for visual verification.

Header layout:
  - SPRITE_W, SPRITE_H, SPRITE_FRAMES, SPRITE_TRANSPARENT
  - enum SpriteDir { DIR_FRONT, DIR_LEFT, DIR_RIGHT, DIR_COUNT }
  - 3 x 4 PROGMEM arrays + SPRITE_DIR_FRAMES[DIR_COUNT][SPRITE_FRAMES] lookup.
"""

from collections import deque
from pathlib import Path
from PIL import Image, ImageOps

ROOT = Path(__file__).resolve().parent.parent
SHEET = ROOT / "assets" / "spritesheet.png"
HEADER = ROOT / "include" / "sprites.h"
PREVIEW_DIR = ROOT / "tools"

FRAME_SRC = 313
FRAME_COUNT = 4
TARGET = 96
KEY_RGB = (255, 0, 255)
BOTTOM_PAD = 0

# (name, row_index) for rows we bake directly from the sheet.
SOURCE_ROWS = [
    ("front", 0),
    ("right", 2),
]


def is_checker(rgb):
    r, g, b = rgb
    if min(r, g, b) < 220:
        return False
    if max(r, g, b) - min(r, g, b) > 12:
        return False
    return True


def flood_mask(img):
    w, h = img.size
    px = img.load()
    mask = [[False] * w for _ in range(h)]
    q = deque()
    for cx, cy in [(0, 0), (w - 1, 0), (0, h - 1), (w - 1, h - 1)]:
        if is_checker(px[cx, cy]) and not mask[cy][cx]:
            mask[cy][cx] = True
            q.append((cx, cy))
    while q:
        x, y = q.popleft()
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                if dx == 0 and dy == 0:
                    continue
                nx, ny = x + dx, y + dy
                if 0 <= nx < w and 0 <= ny < h and not mask[ny][nx]:
                    if is_checker(px[nx, ny]):
                        mask[ny][nx] = True
                        q.append((nx, ny))
    return mask


def to_rgba(img, mask):
    w, h = img.size
    out = Image.new("RGBA", (w, h))
    src = img.load()
    dst = out.load()
    for y in range(h):
        for x in range(w):
            if mask[y][x]:
                dst[x, y] = (0, 0, 0, 0)
            else:
                r, g, b = src[x, y]
                dst[x, y] = (r, g, b, 255)
    return out


def keep_largest_component(rgba):
    """Find all 8-connected opaque components, keep only the largest.
    Drops stray content from neighboring sheet rows bleeding into this crop."""
    w, h = rgba.size
    px = rgba.load()
    visited = [[False] * w for _ in range(h)]
    components = []  # list of (size, [(x, y), ...])
    for sy in range(h):
        for sx in range(w):
            if visited[sy][sx] or px[sx, sy][3] == 0:
                continue
            stack = [(sx, sy)]
            visited[sy][sx] = True
            pixels = []
            while stack:
                x, y = stack.pop()
                pixels.append((x, y))
                for dx in (-1, 0, 1):
                    for dy in (-1, 0, 1):
                        if dx == 0 and dy == 0:
                            continue
                        nx, ny = x + dx, y + dy
                        if (0 <= nx < w and 0 <= ny < h
                                and not visited[ny][nx]
                                and px[nx, ny][3] > 0):
                            visited[ny][nx] = True
                            stack.append((nx, ny))
            components.append((len(pixels), pixels))
    if not components:
        return rgba
    components.sort(key=lambda c: c[0], reverse=True)
    keep = set(components[0][1])
    out = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    odst = out.load()
    for y in range(h):
        for x in range(w):
            if (x, y) in keep:
                odst[x, y] = px[x, y]
    dropped = sum(c[0] for c in components[1:])
    if dropped:
        print(f"  dropped {len(components)-1} stray component(s), "
              f"{dropped} px (kept {components[0][0]} px)")
    return out


def feet_centroid_x(rgba):
    bb = rgba.getbbox()
    if bb is None:
        return rgba.size[0] / 2
    x0, y0, x1, y1 = bb
    fy0 = int(y0 + (y1 - y0) * 0.80)
    pixels = rgba.load()
    xs = []
    for y in range(fy0, y1):
        for x in range(x0, x1):
            if pixels[x, y][3] > 0:
                xs.append(x)
    if not xs:
        return (x0 + x1) / 2
    return sum(xs) / len(xs)


def align_horizontal(rgba, target_x):
    w, h = rgba.size
    cur = feet_centroid_x(rgba)
    dx = int(round(target_x - cur))
    canvas = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    canvas.paste(rgba, (dx, 0), rgba)
    return canvas


def feet_bottom_y(rgba):
    """Y of lowest opaque pixel (= visual feet line)."""
    bb = rgba.getbbox()
    return bb[3] if bb else rgba.size[1]


def align_vertical(rgba, target_y):
    """Shift so lowest opaque pixel sits at target_y. Keeps feet lines
    consistent across rows that have different inner padding."""
    w, h = rgba.size
    cur = feet_bottom_y(rgba)
    dy = int(round(target_y - cur))
    canvas = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    canvas.paste(rgba, (0, dy), rgba)
    return canvas


def rgb565(r, g, b):
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def to_big_endian(word):
    return ((word & 0xFF) << 8) | ((word >> 8) & 0xFF)


def bake_frame(rgba_target):
    w, h = rgba_target.size
    src = rgba_target.load()
    words = [0] * (w * h)
    key_be = to_big_endian(rgb565(*KEY_RGB))
    preview = Image.new("RGBA", (w, h))
    pdst = preview.load()
    for y in range(h):
        for x in range(w):
            r, g, b, a = src[x, y]
            if a < 128:
                words[y * w + x] = key_be
                pdst[x, y] = (0, 0, 0, 0)
            else:
                if (r, g, b) == KEY_RGB:
                    r, g, b = (254, 0, 255)
                words[y * w + x] = to_big_endian(rgb565(r, g, b))
                pdst[x, y] = (r, g, b, 255)
    return words, preview


def fit_into_target(cropped):
    cw, ch = cropped.size
    avail_h = TARGET - BOTTOM_PAD
    scale = min(TARGET / cw, avail_h / ch)
    new_w = max(1, int(round(cw * scale)))
    new_h = max(1, int(round(ch * scale)))
    resized = cropped.resize((new_w, new_h), Image.LANCZOS)
    canvas = Image.new("RGBA", (TARGET, TARGET), (0, 0, 0, 0))
    paste_x = (TARGET - new_w) // 2
    paste_y = avail_h - new_h
    canvas.paste(resized, (paste_x, paste_y), resized)
    return canvas


def process_row(sheet, row_idx, name):
    """Crop, mask, RGBA, X+Y feet-align 4 frames of one sheet row."""
    aligned = []
    for i in range(FRAME_COUNT):
        x0 = i * FRAME_SRC
        y0 = row_idx * FRAME_SRC
        crop = sheet.crop((x0, y0, x0 + FRAME_SRC, y0 + FRAME_SRC))
        mask = flood_mask(crop)
        rgba = to_rgba(crop, mask)
        rgba = keep_largest_component(rgba)
        if rgba.getbbox() is None:
            raise RuntimeError(f"{name} frame {i}: no opaque pixels")
        fx = feet_centroid_x(rgba)
        fy = feet_bottom_y(rgba)
        shifted = align_horizontal(rgba, FRAME_SRC / 2)
        shifted = align_vertical(shifted, FRAME_SRC - 8)
        aligned.append(shifted)
        print(f"{name} frame {i}: feet_x={fx:.1f} feet_y={fy}")
    return aligned


def emit_header(direction_frames):
    """direction_frames: list of (name, [words_per_frame])."""
    lines = []
    lines.append("// Generated by tools/bake_sprites.py. DO NOT EDIT.")
    lines.append("#pragma once")
    lines.append("#include <Arduino.h>")
    lines.append("")
    lines.append(f"#define SPRITE_W {TARGET}")
    lines.append(f"#define SPRITE_H {TARGET}")
    lines.append(f"#define SPRITE_FRAMES {FRAME_COUNT}")
    lines.append(f"#define SPRITE_TRANSPARENT 0x{to_big_endian(rgb565(*KEY_RGB)):04X}")
    lines.append("")
    lines.append("enum SpriteDir {")
    for name, _ in direction_frames:
        lines.append(f"    DIR_{name.upper()},")
    lines.append("    DIR_COUNT")
    lines.append("};")
    lines.append("")

    for name, frames in direction_frames:
        for i, words in enumerate(frames):
            arr_name = f"SPRITE_{name.upper()}_{i}"
            lines.append(f"static const uint16_t {arr_name}[{TARGET*TARGET}] PROGMEM = {{")
            row = []
            for w in words:
                row.append(f"0x{w:04X}")
                if len(row) == 12:
                    lines.append("    " + ", ".join(row) + ",")
                    row = []
            if row:
                lines.append("    " + ", ".join(row) + ",")
            lines.append("};")
            lines.append("")

    lines.append("static const uint16_t* const SPRITE_DIR_FRAMES[DIR_COUNT][SPRITE_FRAMES] = {")
    for name, _ in direction_frames:
        ptrs = ", ".join(f"SPRITE_{name.upper()}_{i}" for i in range(FRAME_COUNT))
        lines.append(f"    {{ {ptrs} }},")
    lines.append("};")
    lines.append("")
    HEADER.write_text("\n".join(lines), encoding="ascii")


def main():
    sheet = Image.open(SHEET).convert("RGB")

    # Process source rows; collect aligned RGBA frames per direction.
    src_aligned = {}
    for name, row_idx in SOURCE_ROWS:
        src_aligned[name] = process_row(sheet, row_idx, name)

    # Global union bbox across all aligned frames from all source rows,
    # so every direction shares the same scale + feet height on screen.
    all_aligned = [f for frames in src_aligned.values() for f in frames]
    bboxes = [a.getbbox() for a in all_aligned]
    ux0 = min(b[0] for b in bboxes)
    uy0 = min(b[1] for b in bboxes)
    ux1 = max(b[2] for b in bboxes)
    uy1 = max(b[3] for b in bboxes)
    print(f"global union bbox: ({ux0},{uy0})-({ux1},{uy1}) "
          f"size={ux1-ux0}x{uy1-uy0}")

    # Build final RGBA per direction (incl. mirrored left).
    final_rgba = {}
    for name in src_aligned:
        final_rgba[name] = [
            fit_into_target(a.crop((ux0, uy0, ux1, uy1)))
            for a in src_aligned[name]
        ]
    # Left = horizontal mirror of right.
    final_rgba["left"] = [
        ImageOps.mirror(f) for f in final_rgba["right"]
    ]

    # Emission order matches enum order in header.
    order = ["front", "left", "right"]
    direction_frames = []
    for name in order:
        words_list = []
        for i, rgba in enumerate(final_rgba[name]):
            words, preview = bake_frame(rgba)
            preview.save(PREVIEW_DIR / f"preview_{name}_{i}.png")
            words_list.append(words)
            print(f"{name} frame {i}: baked, preview saved")
        direction_frames.append((name, words_list))

    emit_header(direction_frames)
    print(f"wrote {HEADER}")


if __name__ == "__main__":
    main()
