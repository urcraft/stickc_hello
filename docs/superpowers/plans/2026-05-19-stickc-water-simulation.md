# StickC Water Simulation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the Mandelbrot demo with a real-time IMU-driven water simulation on the M5StickC Plus2.

**Architecture:** Put the water physics in a small Arduino-independent module so it can be tested without hardware. Keep `src/main.cpp` focused on M5 setup, IMU input, rendering, and the frame loop.

**Tech Stack:** PlatformIO, Arduino framework, M5Unified, C++ fixed-size arrays.

---

## File Structure

- Create `include/water_sim.h`: fixed-size water simulation state, update functions, and particle data.
- Create `test/test_water_sim.cpp`: native/unit-style tests for simulation behavior.
- Modify `src/main.cpp`: initialize M5, read IMU, update simulation, render water.

## Tasks

### Task 1: Water Simulation Core

**Files:**
- Create: `include/water_sim.h`
- Create: `test/test_water_sim.cpp`

- [ ] Write tests for initialization, tilt response, damping, impulse detection, and particle cap.
- [ ] Run tests and verify they fail because `WaterSim` does not exist.
- [ ] Implement `WaterSim` with fixed arrays and no frame-loop allocation.
- [ ] Run tests and verify they pass.

### Task 2: M5 Integration

**Files:**
- Modify: `src/main.cpp`

- [ ] Replace the Mandelbrot renderer with M5 setup for the IMU and display.
- [ ] Add an IMU force mapping from acceleration to screen-left/screen-right water force.
- [ ] Render water columns and splash particles into the existing `M5Canvas`.
- [ ] Build with `pio run` and fix compile errors.

### Task 3: Verification

**Files:**
- Modify only if verification finds issues.

- [ ] Confirm `pio run` succeeds for `m5stack-stickc-plus2`.
- [ ] Confirm arrays are fixed-size and frame loop avoids heap allocation.
- [ ] Confirm fallback behavior if IMU is unavailable.
- [ ] Document any hardware-only checks left for the user.
