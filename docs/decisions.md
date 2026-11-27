# Decisions

Short records of choices made during development. Newest last.

## D1: OpenGL 3.3 core, renderer isolated in `src/render`
macOS caps OpenGL at 4.1, so we target 3.3 core. Only `src/render` and `src/platform` touch GL/SDL, so a different backend can be swapped in later. `src/core` and `src/vector` must stay free of SDL and GL.

## D2: World space is Y-down
World coordinates match screen and mouse coordinates (origin top-left in screen space, +Y downwards), so no flips are needed anywhere. A positive rotation turns clockwise on screen. A shape's forward direction is +X. Cameras (M3) build on `Renderer::worldView()`.

## D3: Logical points for all drawing and line widths
Everything is drawn in logical points (the same units as mouse input). `Renderer` converts to drawable pixels using the pixel ratio (2.0 on Retina). Line widths are specified in points and stay constant when zooming.

## D4: Line rendering
Each segment is one GPU instance, expanded to a quad in the vertex shader. The fragment shader draws a capsule distance field, giving anti-aliased edges and round caps/joins with no MSAA. Blending is additive (`SRC_ALPHA, ONE`) so overlapping strokes brighten, like a vector monitor.

## D5: Bloom
Scene renders to an RGBA16F target. Bloom is a downsample plus separable gaussian chain. Off: render straight to the screen. Low: one level at half resolution. High: three levels (1/2, 1/4, 1/8).

## D6: Stroke font
Text is drawn with a built-in vector stroke font (4x6 grid, A-Z, 0-9, common punctuation, lowercase shown as uppercase) so the HUD matches the vector look. Glyphs are data in `src/vector/StrokeFont.cpp`.

## D7: GL loader deferred
macOS provides GL 3.3 core functions directly via `<OpenGL/gl3.h>`. A loader (glad) will be added in `src/render/gl.h` when another platform is targeted.

## D8: Camera
`Camera2D` lives in `src/camera` (no GL) and is stepped by the fixed simulation timestep; rendering uses `view(alpha)` to interpolate. Zoom eases exponentially in log space, and zooming holds a world-space anchor under the cursor until the zoom settles. Dragging pans immediately (no lag). Zoom range is 0.02x (far out) to 4x (close). Mouse conversions use `current()`; drawing uses `view(alpha)`.

## D9: Mouse button assignments
- Wheel: zoom at cursor.
- Left-drag (after 4 px) or middle-drag on empty space: pan.
- Plain left-click on the world is reserved for selection (M4). Right-click is reserved for "go here" (M4).
- Middle-click without dragging toggles the debug readout.
- Pause is an on-screen button, not a click gesture.

## D10: Culling and level of detail
Shapes outside the viewport are skipped on the CPU. Shapes whose on-screen radius is under 3 px collapse to a single dot (1 segment instead of ~10-50). The player ship is drawn as an enlarged icon when zoomed far out so it never disappears. The grid spacing grows by 10x steps to stay readable.

## D11: Ship model and autopilot
`Ship` (in `src/sim`, no GL) has inertia, a turn-rate limit and forward-only thrust, so stopping means flipping and braking. The autopilot steers toward a desired velocity: a sqrt(2*a*d) braking profile (planned at 55% of full thrust, with the turn-around time subtracted from the available distance), linear within 20 units for a smooth final approach, and capped at max speed. It only thrusts when the nose is within 60 degrees of the desired direction, ignores tiny velocity errors (dead zone) so it never flip-flops, and finishes inside 4 units at under 30 units/s. Drag assist (QOL, on by default) bleeds speed when there is no destination. Tests cover arrival, overshoot, determinism, speed and turn-rate limits, and mid-flight retargeting.

## D12: Mouse scheme in play
Right-click sets a destination (hold to keep steering). Left-click selects; double-click flies to the selection. Left or middle drag pans and turns camera FOLLOW off; the FOLLOW button turns it back on. While following, the wheel zooms around the ship so it stays centred.

## D13: Sectors and procedural world
The galaxy is implicit: a seed plus the home sector. A sector is a 6000x6000-unit square generated purely from `hash(seed, x, y)` (`src/world/Sector.cpp`), so it is deterministic and can be regenerated at any time; nothing is saved. Positions are sector-local (within +-3000). Contents: star (55%) with 0-4 planets on orbits, 0-2 nebulae, 0-2 asteroid fields, 0-3 debris clusters, derelict (12%), anomaly (8%). The start sector keeps a 400-unit empty disc around the ship. Object kinds and colours are plain enums (`Tint`), mapped to the palette only in the app layer.

## D14: Floating origin
World space is relative to the "origin sector". When the ship leaves it, `PlayingState::rebaseOrigin` moves the origin and shifts the ship, destination, camera, and exhaust by one sector (`shiftOrigin`). All floats stay within a few thousand units, so there is no precision jitter anywhere in the galaxy. Absolute positions (HUD, parallax stars, grid phase) are computed in double. Selections store absolute sector coordinates so they survive a shift.

## D15: Streaming
`SectorStreamer` keeps the 3x3 around the ship loaded synchronously, loads other sectors needed by the view (max 9x9) nearest-first at 4 per simulation step, and evicts sectors more than one step outside the wanted box. Zooming far out therefore never stalls a frame.

## D16: Home hint
Home is 30-45 sectors from the start in a seeded direction. The player only gets an 8-way compass heading and a distance rounded to 5 sectors (`homeHint`). M8 will add ways to refine this.

## D17: Simulation split
`Simulation` (src/sim) is headless and owns the world: galaxy, streamer, origin, player ship and vitals, aliens, projectiles, hazards, director and an event queue. It is origin-relative; the caller applies `takeOriginShift()` to camera, exhaust and bursts. `PlayingState` is only input, rendering and HUD.

## D18: Collisions and hazards
Circle-only collisions via a 30x30 `SectorGrid` broadphase (polygon narrow-phase deferred). Solids push the ship out with restitution 0.4; impact damage is (normal speed - 40) * 0.25, tripled for stars. Mines trigger at radius + 45, blast 140 units for 35 damage, once (persisted in `destroyed_`). Black holes pull linearly out to 8 horizon radii and deal 30 piercing damage/s inside. Nebulae add 0.6/s drag, stop shield regen and halve alien sensor range; red nebulae drain 3 shield/s then 1 hull/s.

## D19: Vitals and weapons
Shield absorbs first and regenerates after 4 s undamaged; piercing damage bypasses it. The turret fires at the selected alien with lead aim (damage 12, cooldown 0.35 s, range 750), only if FIRE: FREE is on or the alien is hostile/provoked.

## D20: Aliens and director
Alien types are data (`assets/data/aliens.json`, roles raider/trader/passer/distress). AI states: Idle, Patrol, Hail, Flee, Pursue, Attack, Trade; aliens flee once below 25% strength. `EncounterDirector` runs one encounter at a time (first at 20 s, then ~75 s +-40%, longer after combat, max 6 aliens). Difficulty = 1 + distance from start / 25.

## D21: Placeholder rewards
Accepting a hail gives +30 hull and full shield (trader) or +15 hull (survivors). M8 replaces this with resources.

## D22: Orbit arrival for the player
The player's autopilot no longer stops on its destination. `Ship::setOrbitDestination(center, radius)` brakes to the circle, then circles it at `orbitSpeed` (120 u/s) with a radial correction. The direction is chosen once on entry and kept. Right-click circles the point at 120 units. Double-click circles the object at its radius plus the standoff. Aliens still use `setDestination`, which stops on arrival, so their AI is unchanged.

## D23: Orbiting selectable targets
Any selected object or alien can be orbited, via the ORBIT HUD button or double-click. The orbit is stored as its own `Selection` (`orbitSel_`), so selecting something else leaves it alone. Each step, `PlayingState::updateOrbit` re-resolves the target through `locate()` and re-aims the ship at its current position and velocity. The ship therefore keeps up with moving NPCs: `Ship::setOrbitDestination` takes a `centerVelocity`, which is added to the approach and orbit velocities. If the target is destroyed or unloaded, the orbit ends with an "ORBIT ENDED" message. A right-click or a held right button cancels the orbit. The ORBIT button is greyed out and ignores clicks when nothing is selected. Exhaust is off while orbiting (see D22).

The braking profile uses speed relative to the moving centre for its turn-lag term. Using absolute speed made a fast ship (about 200 u/s) stop closing on a moving target.

## D24: Pivot to a snow-covered post-apocalyptic city
The space game is retired and replaced in place. The player drives an armoured tumbler through an endless snowy city. The engine (platform, render, core, camera, vector, streamer, floating origin, HUD framework) is kept. The starfield, space ship, aliens, hazards, nebulae, exhaust, and space director are removed in P0. Home (D16) and the win state are under review (PLAN.md open question 1).

Movement stays mouse-only. Clicking a point drives the tumbler there, and it slows to stop on the point. The orbit concept (D22, D23) is removed.

## D25: City world rules and look
- Sectors are 6000x6000, seeded by `hash(seed, x, y)`. A road crosses each sector edge at a position chosen by hashing that edge, so neighbours agree without loading each other.
- Blocks sit between roads. Alleys branch from roads. Obstacles (wrecks, rocks, rubble, collapsed buildings) never cut a road centreline.
- Fixed light: shadows are cast at 45° with length proportional to height. They are dark translucent polygons drawn on the ground layer, under the roofs. Vehicles, wrecks and NPCs cast shadows too.
- The world is greyscale. Amber is the only highlight colour (player, selection, target, key HUD states). Bloom is removed from the default path.
- Snow is a purely visual top layer with no effect on physics. Traction changes only on ice patches.
- Tyre tracks are faint ribbons that fade out over time.
- Rest bases allow rest, refuel, and repair. Trading with friendlies and bases is kept from the space build (data-driven).
- The run is endless with no win state. Fail state and recovery are in P9.

## D26: Permadeath and home as the goal
- When the tumbler dies or runs out of fuel and supplies, the run ends and the game restarts from the beginning. Nothing carries over between runs. Save slots hold only the current run.
- Home is a long-term goal and the only win state. Its location is found through clues from exploration. The run is endless until then.
- Replaces the soft recovery and endless-with-no-win assumptions in D24 and D25.

## D27: Finding home by triangulation
- The home base broadcasts a signal periodically.
- The player must locate transmission relays scattered across the city. Enough relays fix the home position (at least 3 for a 2D fix).
- Victory: reach the signal source and return home. The exact meaning of "source" versus "home" is an open question in PLAN.md §8a.
- This replaces the clue-based approach in D26.

## D28: P0 city-pivot shell
P0 replaces the executable's space scene with a greyscale city shell: no starfield, ship, aliens, hazards, orbit, or bloom. The renderer is direct-to-screen with a grey background. The camera and sector streamer remain, and P0 has an empty sector world with a mouse pan/zoom UI and a sector grid. The old ship, alien, vitals, encounter, exhaust, asset-loader, and bloom sources are removed from the build. P1 will add the road graph and seeded city sectors.

## D29: P1 sector road graph
P1 generates a small deterministic orthogonal road graph inside every sector. Each sector has two main avenues and two local streets: four straight roads total. Vertical lanes remain aligned across rows, horizontal lanes remain aligned across columns, and every lane intersects the graph. Debris is placed outside road corridors. Buildings remain in P2.

## D30: P1 road colors
The ground grid renders between `#444444` and `#777777`, and the filled interior of every road is `#222222`. Roads use source-over blending for exact solid colors with no road edge outlines. There is no central circular junction, curves or diagonals.

## D31: P1 connected city lanes
The lane layout is deliberately small. Two edge-to-edge main roads and two edge-to-edge local roads create a guaranteed connected network. Lane positions vary by sector column or row but do not change orientation or introduce random endpoints.

## D32: P2 building footprints and 45-degree shadows
P2 uses seeded solid rooftop rectangles placed inside the road-cleared block areas. Each building stores a sector-local centre, half-width and half-depth, height and variant. The fixed shadow offset is proportional to height and points down-right at 45 degrees. Shadows are filled translucent polygons, drawn before solid rooftops. Buildings and roads have no outlines.

## D33: P2 random ground grid fills
The ground is divided into 500-unit square cells. Each cell has a deterministic random greyscale value interpolated between `#444444` and `#777777`; no line is drawn at cell or sector borders. The cells stay fixed as sectors stream and origin shifts. The GRID HUD toggle shows or hides the filled grid.
