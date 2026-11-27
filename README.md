# Endless Expanse

A retro vector-style post-apocalyptic city game: drive an armoured tumbler through an endless snowy city. C++20, SDL2, OpenGL 3.3 core. See `PLAN.md` for the development roadmap.

## Build and run (macOS)

```sh
brew install cmake sdl2
cmake -B build
cmake --build build -j
./build/endless_expanse
ctest --test-dir build --output-on-failure
```

The first configure fetches doctest and glm from GitHub. Other platforms need an OpenGL loader (glad) added in `src/render/gl.h`.

## P1 controls

| Action | Result |
|---|---|
| Left-click on the main menu | Start the city demo |
| Mouse wheel | Zoom toward the cursor |
| Left-drag or middle-drag | Pan the camera |
| Zoom slider (right edge) | Drag to zoom |
| HUD buttons (bottom-left) | FOLLOW on/off, PAUSE, GRID on/off |
| Middle-click (no drag) | Toggle the on-screen FPS / frame-time / segment-count readout |
| Left-click while paused | Resume |
| Right-click while paused | Return to the main menu |

P1 adds a seeded, edge-connected orthogonal street network: straight main avenues, straight local streets with varying offsets, and road-clear debris. Roads are outline-only; buildings, the tumbler, enemies and trading arrive in later milestones.

## Layout

- `src/core`: simulation-side code. It must not include SDL or GL (fixed timestep, state stack, input snapshot, logging, RNG).
- `src/camera`: `Camera2D` (smooth pan/zoom, zoom-at-cursor) and `CameraView` (coordinate transforms, culling). No GL.
- `src/sim`: P0 city simulation shell (no GL, deterministic). Vehicle physics arrive in P3.
- `src/vector`: vector shapes, procedural placeholder art, the stroke font, and `Transform2D` (no GL).
- `src/render`: line batch, bloom post-process, and `Renderer`. `gl.h` is the only file that includes OpenGL headers.
- `src/platform`: SDL window, GL context, and event polling.
- `src/app`: the application loop and game states.
- `tests`: doctest unit tests for `ee_core`.
- `docs/decisions.md`: design decisions.
