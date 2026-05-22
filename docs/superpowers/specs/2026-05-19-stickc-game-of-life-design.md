# StickC Game Of Life Design

## Goal

Replace the current water display with a real-time artificial life simulation on the M5StickC Plus2. The simulation shows Conway's Game of Life on the landscape 240x135 screen and lets the user cycle between recognizable seed patterns with a hardware button.

## Controls

- `BtnA`: cycle to the next life preset.
- `BtnB`: reseed the current preset.

`BtnA` is the primary control because it is the easiest button to hit on the StickC. `BtnB` is reserved for quickly restarting a pattern without changing the selected type.

## Chosen Approach

Use a fixed-size Conway Life grid rendered as small display cells. The simulation keeps two boolean grids and swaps between them each generation. Pattern presets are loaded into the grid by deterministic helper functions so they can be tested without M5 hardware.

The first presets are:

- Glider
- Lightweight spaceship
- Pulsar
- Gosper glider gun
- Random soup

## Simulation Model

- Keep `W = 240` and `H = 135`.
- Use `CELL_SIZE = 3`, `COLS = 80`, and `ROWS = 45`.
- Store current and next grid states in fixed arrays.
- Use standard Conway rules:
  - Live cell survives with 2 or 3 neighbors.
  - Dead cell becomes live with exactly 3 neighbors.
  - All other cells are dead in the next generation.
- Treat edges as hard boundaries, not wrapping.
- Advance generations on a fixed timer rather than every display frame so the pattern remains readable.

## Rendering

Rendering uses the existing `M5Canvas` sprite.

Each frame:

- Clear the canvas with a dark background.
- Draw live cells as compact bright squares.
- Draw subtle generation/preset status text in the top-left corner.
- Push the canvas to the display.

The visual style should be readable on the small screen: dark background, bright living cells, and distinct colors per preset.

## Error Handling

No sensor input is required. If a button is unavailable or not pressed, the simulation continues to run. Pattern cycling and reseeding are edge-triggered through `wasPressed()` so a held button does not skip repeatedly.

## Testing and Verification

- Unit test standard Conway transitions with a blinker oscillator.
- Unit test still-life stability with a block.
- Unit test glider movement over several generations.
- Unit test preset cycling and reseeding behavior in the hardware-independent simulation module.
- Build the PlatformIO firmware successfully.

## Out of Scope

- Editable rulesets.
- Touch or serial UI.
- Full-color per-cell age trails.
- Toroidal wrapping.
