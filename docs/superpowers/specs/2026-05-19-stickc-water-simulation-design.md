# StickC Water Simulation Design

## Goal

Replace the current Mandelbrot demo with a real-time water simulation for the M5StickC Plus2 display. The screen remains in landscape orientation and behaves like a sealed glass container that is half filled with water. Physical movement and rotation of the device drive the water through the internal IMU.

## Constraints

- Target: PlatformIO Arduino project using M5Unified on `m5stack-stickc-plus2`.
- Display: 240x135 landscape, rendered through one `M5Canvas`.
- The simulation must run in real time on the ESP32-class device.
- Memory use must remain small and predictable.
- The code should avoid computationally expensive 2D fluid solvers, large frame buffers beyond the existing sprite, dynamic allocation in the frame loop, and per-pixel physics.

## Chosen Approach

Use a 1D shallow-water heightfield with lightweight splash particles.

The water surface is represented by a fixed number of columns rather than by every pixel. Each column stores a water surface height and vertical velocity. Neighbor pressure creates waves, damping removes energy over time, and the IMU acceleration vector pushes the water left or right based on the current physical tilt and motion.

This gives the important visual behavior at low cost: a tilted free surface, waves that travel across the display, overshoot, settling, and small splash droplets during stronger motion.

## Simulation Model

- Keep `W = 240` and `H = 135`.
- Use around 80 simulation columns.
- Keep water volume visually centered around half screen height.
- Each frame:
  - Call `M5.update()`.
  - Call `M5.Imu.update()`.
  - Read acceleration with `M5.Imu.getAccel(&ax, &ay, &az)`.
  - Map the relevant horizontal acceleration axis to screen-left/screen-right force.
  - Low-pass filter the force to reduce sensor noise.
  - Integrate column velocities and heights.
  - Apply neighbor smoothing/pressure for wave propagation.
  - Apply damping to keep the system stable.
  - Add impulses when acceleration changes quickly.
  - Spawn a small number of droplets when the impulse is strong enough.

The simulation uses fixed-size arrays:

- `float height[COLS]`
- `float velocity[COLS]`
- `Particle particles[MAX_PARTICLES]`

With `COLS = 80` and `MAX_PARTICLES = 24`, this stays comfortably below a few kilobytes.

## Rendering

Rendering uses the existing `M5Canvas` sprite for flicker-free updates.

Each frame:

- Clear the canvas with a dark background.
- Draw a subtle container/background.
- Convert each simulation column to a screen x range.
- Draw filled water columns from the surface to the bottom of the screen.
- Draw the surface as a brighter line or short connected segments.
- Draw active splash particles as small cyan pixels or circles.
- Push the canvas to the display.

The visual style should be readable on the small screen: dark background, saturated blue water body, light cyan highlights, and a few bright droplets.

## Error Handling

If the IMU is unavailable, the simulation still runs with a default zero force. The water remains half full and gently settles. This keeps the program usable even if IMU initialization fails or a board variant reports no IMU.

## Testing and Verification

The project is embedded-focused, so verification will be:

- Build the PlatformIO environment successfully.
- Keep the simulation math isolated in small functions where practical.
- Confirm no dynamic allocation occurs in the frame loop.
- Confirm fixed array sizes keep memory use small.
- Manually run on the device to check tilt direction, splash response, and frame rate.

## Out of Scope

- Full 2D fluid simulation.
- Particle-only fluid.
- Complex surface tension, foam, refraction, or transparency.
- Runtime settings UI.
- Software display rotation changes.
