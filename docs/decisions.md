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
Left-click selects and left-drag pans. Double-left-click on any world point, including empty space or the point under an object, sets a curved stop destination and cancels orbit. Right-click or hold-right also sets a curved stop destination and cancels orbit. Middle-drag pans. The FOLLOW button turns follow back on. While following, the wheel zooms around the ship so it stays centred.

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
The player's explicit orbit autopilot uses `Ship::setOrbitDestination(center, radius)` and circles at `orbitSpeed` (120 u/s) after braking to the circle. Point navigation uses `Ship::setCurvedDestination(point)`, which follows a Bezier path and stops exactly at the point. The direction of an orbit is chosen once on entry and kept. Aliens still use `setDestination`, which stops on arrival, so their AI is unchanged.

## D25: Flying saucer player ship
The player ship and derelict-style ship placeholder use a circular flying-saucer hull: a large outer ring, a smaller rim line and a central hub. Three circular rotors orbit just outside the outer ring at a fixed centre radius of 1.3. The outer hull, inner rim and central hub are circular. `shipSpinners()` owns those three rotor circles, and the menu and playing-state renderers rotate them at a constant `kSpinnerSpeed = 1.8` rad/s, independent of ship heading and ship speed.

## D26: Passing traffic
Pass-by encounters now spawn a group of 2 to 4 passers on parallel lanes, each crossing the player's path, instead of one ship. Passers use the triangle hull (alien shape 5, the arrowhead the player ship used before the saucer). A second passer, the HALVE COURIER, is faster and smaller. The director favours pass-bys more (weight 30), gaps are shorter (`avgInterval` 45, `minQuiet` 15, `firstDelay` 12), and up to 9 aliens can be alive at once.

## D24: Curved point navigation
Player point destinations use `Ship::setCurvedDestination`. The route is a deterministic quadratic Bezier from the ship's current position to the clicked point, with alternating sides and a bend proportional to route length. The ship steers along the curve tangent and uses the direct remaining distance for braking, so it arrives exactly at the point and stops. Inside the final stopping zone it freezes heading completely and damps velocity directly, so it does not rotate 180 degrees to brake. Engine exhaust trails are disabled during flight. Alien and orbit destinations remain separate. The path preview samples the same Bezier curve.

## D23: Orbiting selectable targets
Any selected object or alien can be orbited via the ORBIT HUD button. Double-left-click is normal point navigation and stops, rather than entering orbit. The orbit is stored as its own `Selection` (`orbitSel_`), so selecting something else leaves it alone. Each step, `PlayingState::updateOrbit` re-resolves the target through `locate()` and re-aims the ship at its current position and velocity. The ship therefore keeps up with moving NPCs: `Ship::setOrbitDestination` takes a `centerVelocity`, which is added to the approach and orbit velocities. If the target is destroyed or unloaded, the orbit ends with an "ORBIT ENDED" message. A right-click or a held right button cancels the orbit. The ORBIT button is greyed out and ignores clicks when nothing is selected. Exhaust is off while orbiting (see D22).

The braking profile uses speed relative to the moving centre for its turn-lag term. Using absolute speed made a fast ship (about 200 u/s) stop closing on a moving target.

## D27: Ambient traffic
A small number of harmless passers (`DirectorConfig::ambientTraffic`, default 8) are kept around the ship at all times, outside encounters, so flying through space is never empty. Ambient ships use `encounterId` 0, are unscripted (they never hail or attack unless provoked), spawn 1400 to 2000 units away, biased toward the direction of travel, and are removed beyond `ambientRange` (3000). Encounter caps and the director's "active" check count encounter ships only (`encounterCount()`), so ambient ships never block or inflate encounters. Static sector density is unchanged.

## D28: Nothing pops in on screen
The simulation receives the visible world rectangle from the camera each frame (`Simulation::setViewRect`, carried through origin rebases). `spawnAlien` refuses any position inside the view plus a 200-unit margin, and encounter and ambient spawn points are pushed outward along their bearing until they are off screen (`offscreenAlong`). Encounters that cannot place any ship off screen do not start. Far ships (beyond the despawn or ambient range) are only removed once they are off screen. Sector content is streamed for the visible box before it is drawn, so it does not pop either.

## D29: Streaming covers max zoom-out
The streamed sector box is the visible box plus a one-sector margin, clamped to 12 sectors from the ship (enough for a large window at 0.02x zoom). The streamer generates up to 24 sectors per step, up from 4, so zooming out does not outrun generation and no content appears at the screen edge.

## D30: Player ship uses the playership2.svg outline
`shapes::ship()` is now the single closed outline from `playership2.svg`: a notched delta with the nose on +X, normalized to unit bounding radius. It is used only for the player and the menu ship, so nothing else shares its silhouette. Derelicts use `shapes::wreck()`, a broken open-plate hull. Alien shapes 0 (dart) and 5 (passer triangle) were redrawn without the notched tail, which made them look like the player. The saucer rings and rotors (`shipSpinners`, `kSpinnerSpeed`) were removed, which supersedes D25.

## D31: Interstellar jump
`Simulation::jump()` moves the player to a random point 40-80 sectors away (random bearing, rounded to whole sectors). The landing point is chosen by up to 200 random tries inside the target sector, checking every object in the 3x3 neighbourhood with the ship's radius plus a 40-unit margin; the sector centre is the fallback. Aliens and projectiles are dropped, and the target and hail are cleared. The origin shift is the ship's displacement, so the camera stays on the ship. The jump is staged: a 0.7 s charge (three amber rings collapse onto the ship) ends with the teleport, then a 0.9 s arrival ring expands at the new position. Engine exhaust and bursts are cleared at the warp. The HUD JUMP button is enabled only while the ship is alive and no jump is in progress. The resource cost is deferred until resource gathering exists.
