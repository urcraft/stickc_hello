# StickC Game Of Life Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build a Conway Game of Life simulation for the M5StickC Plus2 with button cycling between artificial life presets.

**Architecture:** Put the cellular automaton, preset loading, and deterministic random seed behavior in `include/life_sim.h`. Keep `src/main.cpp` focused on M5 initialization, button handling, frame timing, and drawing through `M5Canvas`.

**Tech Stack:** PlatformIO, Arduino framework, M5Unified, Unity tests, fixed-size C++ arrays.

---

## File Structure

- Create `include/life_sim.h`: hardware-independent Game of Life state, update rules, presets, preset cycling, and deterministic random fill.
- Create `test/test_life_sim.cpp`: unit tests for Conway behavior and preset controls.
- Modify `src/main.cpp`: replace water simulation rendering with LifeSim setup, input, timing, and display drawing.
- Modify `platformio.ini`: add a native test environment if needed for fast local Unity tests.

## Tasks

### Task 1: Life Simulation Core

**Files:**
- Create: `include/life_sim.h`
- Create: `test/test_life_sim.cpp`

- [ ] Write tests for a stable block, blinker oscillator, glider movement, preset cycling, and reseeding.
- [ ] Run native tests and verify they fail because `LifeSim` does not exist.
- [ ] Implement `LifeSim` with fixed arrays, Conway rules, preset loaders, and deterministic random fill.
- [ ] Run native tests and verify they pass.

### Task 2: M5 Integration

**Files:**
- Modify: `src/main.cpp`

- [ ] Replace water-specific state with `LifeSim`.
- [ ] Initialize the display in landscape orientation and create the existing full-screen canvas.
- [ ] Use `M5.BtnA.wasPressed()` to cycle presets.
- [ ] Use `M5.BtnB.wasPressed()` to reseed the current preset.
- [ ] Advance the simulation on a fixed generation interval.
- [ ] Draw live cells and status text into the canvas.

### Task 3: Verification

**Files:**
- Modify only if verification finds issues.

- [ ] Run the native unit tests.
- [ ] Run `pio run -e m5stack-stickc-plus2`.
- [ ] Confirm the frame loop does not allocate memory.
- [ ] Note that final button feel and pattern speed require hardware confirmation.
