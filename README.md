# stickc_hello

Sprite animation demo on the **M5StickC Plus2** (ESP32-PICO-V3-02, 240×135 ST7789).
A flower character idles facing forward and walks left/right when you hold the buttons.

## Sprite library

The character sprite sheet baked into the firmware:

![spritesheet](assets/spritesheet.png)

- Row 0 (used) — front idle, 4 frames
- Row 1 — back (unused)
- Row 2 (used) — side walk, 4 frames; mirrored at bake time for the opposite direction
- Row 3 — alternate side walk (unused)

## Controls

| Button | Action |
|---|---|
| `BtnA` (front M5 logo) | walk in the direction the right-facing sprite points |
| `BtnB` (side button) | walk in the opposite direction |
| neither | idle, front-facing cycle |

## Build + flash

PlatformIO:

```sh
pio run -e m5stack-stickc-plus2 -t upload
```

## Asset pipeline

`tools/bake_sprites.py` reads `assets/spritesheet.png`, isolates the character
via corner flood-fill over the checker background, drops cross-row bleed via
largest-connected-component filtering, feet-aligns each frame horizontally and
vertically so all directions share the same anchor, fits each into 96×96 with
aspect-preserving bottom-aligned resize, encodes RGB565 big-endian (M5GFX SPI
wire order), and emits `include/sprites.h` (PROGMEM arrays + direction lookup).

Re-bake:

```sh
python tools/bake_sprites.py
```

Preview PNGs are written next to the script for visual verification.

## Files

- `src/main.cpp` — render loop, button polling, direction state machine
- `include/sprites.h` — generated PROGMEM frame data
- `tools/bake_sprites.py` — sprite sheet → header baker
- `assets/spritesheet.png` — source 4×4 sprite sheet
- `docs/superpowers/specs/` — design notes
