# Sprite Animation on M5StickC Plus2 — Design

Date: 2026-05-22
Status: Approved

## Goal

Animate the top row of `assets/spritesheet.png` (front-facing flower character, 4 frames) on the M5StickC Plus2 240x135 display, looping continuously.

## Constraints

- Target board: `m5stack-stickc-plus2`, ESP32, M5Unified + M5GFX
- No filesystem: assets baked into firmware as `PROGMEM` arrays
- Source sheet: 1254x1254 RGB PNG, 4x4 grid, ~313 px per frame
- Display: 240x135, landscape rotation 3
- Sheet uses a grey/white checker pattern as a transparency proxy (no alpha channel)

## Decisions

| Topic | Choice |
|---|---|
| Scope | Replace `src/main.cpp` entirely; Life sim no longer used |
| Sprite size on display | 96x96 px |
| Frame count | 4 (top row) |
| Frame interval | 200 ms (5 fps) |
| Background | Solid `0x0024` (dark blue) |
| Char position | Centered horizontally, bottom of char at y = 131 (4 px floor margin) |
| Asset pipeline | Offline Python (PIL) → C header with RGB565 + magenta color key |
| Transparent key color | `0xF81F` (magenta RGB565) |

## Files

### New
- `tools/bake_sprites.py` — one-shot baker. Reads `assets/spritesheet.png`, crops top-row 4 frames at 313 px stride, resizes to 96x96 with `LANCZOS`, replaces checker pixels with the magenta key, encodes RGB565 (big-endian), emits `include/sprites.h` and `tools/preview_frame_N.png` (post-mask, post-resize) for visual verification.
- `include/sprites.h` — generated. Contents:
  - `#define SPRITE_W 96`
  - `#define SPRITE_H 96`
  - `#define SPRITE_FRAMES 4`
  - `#define SPRITE_TRANSPARENT 0xF81F`
  - `static const uint16_t SPRITE_FRAME_0[96*96] PROGMEM = { ... };` x4
  - `static const uint16_t* const SPRITE_FRAMES_TABLE[SPRITE_FRAMES] = { SPRITE_FRAME_0, ... };`

### Modified
- `src/main.cpp` — replaced. Setup display, create M5Canvas double-buffer, loop: advance frame every 200 ms, fill BG, `canvas.pushImage(x, y, 96, 96, frame, SPRITE_TRANSPARENT)`, `canvas.pushSprite(0,0)`.

### Untouched
- `include/life_sim.h`, `include/water_sim.h` — left on disk, no longer included.

## Asset pipeline detail

Checker masking strategy:
1. Sample pixels at (0,0) and (1,0) of source sheet to get the two checker colors.
2. Replace any pixel exactly matching either checker color with magenta `(255, 0, 255)` **before** resizing — to avoid LANCZOS bleeding partial-transparency edges into the character.
3. After resizing to 96x96, snap any pixel within a small tolerance of magenta back to exact magenta. (Resampling smears the key.) Tolerance: per-channel <= 24.
4. Encode RGB565 big-endian (matches LovyanGFX `pushImage` default for `uint16_t*`).

Preview verification:
- Save each post-resize, post-snap RGBA frame as `tools/preview_frame_N.png` with magenta pixels turned to alpha=0 so we see the actual silhouette and any halo.
- Inspect each via Read tool. If checker bleeds or character damaged: tweak threshold/tolerance and re-bake.

## Render loop

```cpp
const uint32_t now = millis();
if (now - lastFrameMs >= 200) {
    lastFrameMs = now;
    frameIdx = (frameIdx + 1) % SPRITE_FRAMES;
}
canvas.fillScreen(BG);
canvas.pushImage(CENTER_X - SPRITE_W/2, FLOOR_Y - SPRITE_H,
                 SPRITE_W, SPRITE_H,
                 SPRITE_FRAMES_TABLE[frameIdx],
                 SPRITE_TRANSPARENT);
canvas.pushSprite(0, 0);
```

Where `CENTER_X = 120`, `FLOOR_Y = 131`.

## Risks / verification

- LovyanGFX `pushImage` overload accepting a transparent color is verified against the installed M5GFX before coding; if signature differs, fall back to per-pixel `if (px != KEY) drawPixel(...)` or `pushImageWithMask`.
- Character face is white-ish; checker shades are mid-grey + white. Exact-color match (step 1) avoids touching face. Tolerance snap (step 3) operates only on near-magenta, not near-white.
- Memory: 96*96*2 bytes * 4 frames = 73,728 bytes of flash. Trivial.

## Out of scope

- Other rows of the sheet
- Walking motion across screen
- Status text, buttons, scene
