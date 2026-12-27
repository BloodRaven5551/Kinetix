<div align="center">

<img src="docs/images/kinetix-logo.png" alt="Kinetix Logo" width="84" height="84" />

# Kinetix

**A from-scratch C++20 2D physics engine &amp; interactive SDL2 sandbox — rigid bodies, soft bodies, SPH fluids &amp; chemistry, electromagnetism, portals, thermodynamics, rocketry, robotics, and multi-format spatial audio.**

<img src="docs/images/hero-banner.jpg" alt="Kinetix — 2D Physics Engine Showcase" width="100%" />

<p>
  <img src="https://img.shields.io/badge/C%2B%2B-20-3b82f6?style=flat-square" alt="C++20" />
  <img src="https://img.shields.io/badge/Build-CMake%20%2B%20Ninja-475569?style=flat-square" alt="CMake + Ninja" />
  <img src="https://img.shields.io/badge/Graphics-SDL2-0ea5e9?style=flat-square" alt="SDL2" />
  <img src="https://img.shields.io/badge/Audio-miniaudio%20%2B%20stb__vorbis-a855f7?style=flat-square" alt="Spatial Audio" />
  <img src="https://img.shields.io/badge/CTest-9%2F9%20Passing-10b981?style=flat-square" alt="9/9 CTest Passing" />
  <img src="https://img.shields.io/badge/Roadmap-12%2F12%20Stages%209--10-f59e0b?style=flat-square" alt="Stages 9-10 Complete" />
  <img src="https://img.shields.io/badge/Physics%20Core-Zero%20External%20Deps-6366f1?style=flat-square" alt="Zero External Physics Deps" />
</p>

**[Architecture](docs/architecture.md)** · **[Physics &amp; Math](docs/physics-concepts.md)** · **[Roadmap](docs/roadmap.md)**

</div>

---

> [!NOTE]
> **Strictly Decoupled &amp; Built From First Principles:** Vector math, the SAH-balanced AVL `DynamicAABBTree` BVH, SAT / Voronoi / Ghost-Vertex narrow phase, active-set `2×2` block LCP solver, Conservative-Advancement TOI CCD, Voronoi fracture, SPH fluids, electromagnetism, thermodynamics, analytical 2-bone IK, JSON serialization, animated GIF89a encoding, and the Studio UI are implemented natively in C++20. The physics core has **zero** SDL, GUI, or audio dependencies and is linked directly by all 9 standalone CTest executables.

---

## Visual Mechanism Showcase

<table>
  <tr>
    <td width="33%" align="center" valign="top">
      <img src="docs/images/showcase-sph-chemistry.jpg" alt="Multi-Phase SPH Fluid and Chemistry Lab" width="100%" /><br />
      <strong>Fluid &amp; Chemistry Lab (<code>Ctrl+8</code>)</strong><br />
      <sub>Immiscible golden Oil floating over Water, pouring granular Sand, viscous glowing Lava, steam evaporation, and chain-reaction barrels.</sub>
    </td>
    <td width="33%" align="center" valign="top">
      <img src="docs/images/showcase-orbit-streamlines.jpg" alt="Orbital Rocketry, Vector Streamlines and Experiment Pins" width="100%" /><br />
      <strong>Orbits, Streamlines &amp; Pins (<code>F7</code>)</strong><br />
      <sub>Radial <code>GravityWell</code> streamlines, dashed Kepler conics, 2-stage rockets with Mach plumes, onion-skin ghosts, and live telemetry callouts.</sub>
    </td>
    <td width="33%" align="center" valign="top">
      <img src="docs/images/showcase-portals-em-nodes.jpg" alt="Portals, Electromagnetism, Time Zones and Trigger Node Graph" width="100%" /><br />
      <strong>Portals, EM &amp; Node Graph (<code>Ctrl+9</code>)</strong><br />
      <sub>Linked <code>PortalPair</code> gates, Lorentz cyclotron swirl arcs, <code>0.25×</code> slow-mo wave zones, impact focus pulses, and Bézier signal wires.</sub>
    </td>
  </tr>
</table>

---

## Key Capabilities

<table>
  <thead>
    <tr>
      <th width="50%">Physics Core &amp; Simulation Systems</th>
      <th width="50%">Physics Studio, Audio &amp; Engineering Tools</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td valign="top">
        <ul>
          <li><strong>Rigid Dynamics &amp; 8 Colliders:</strong> <code>Static</code>, <code>Kinematic</code> (path / orbit / pendulum drivers), and <code>Dynamic</code> bodies across Circle, AABB, OBB, N-Gon Polygon, Capsule, Compound, Plane, and two-sided / freehand <code>ChainCollider</code> terrain.</li>
          <li><strong>BVH, Block LCP &amp; TOI CCD:</strong> Fat-AABB SAH/AVL <code>DynamicAABBTree</code>, SAT + Sutherland–Hodgman 2-point manifolds, active-set <code>2×2</code> Delassus solver, <code>featureId</code> warm starting, <code>PreSolve</code> conveyors &amp; one-way platforms, and swept CCD.</li>
          <li><strong>7 Bilateral Joints &amp; Soft Bodies:</strong> Distance, Revolute, Weld, Prismatic, Pulley, Gear, and Wheel joints with collidable link spans, breakage recoil, and cut remnants; tearable/sliceable Verlet ropes, cloth, and rings.</li>
          <li><strong>Destruction, Slicing &amp; Adhesion:</strong> Real-time Voronoi fracture conserving mass/momentum/charge, live Slicer Blade (<code>/</code>) cutting bodies, cloth, ropes, and finite pulley loops, and breakable sticky contact welds.</li>
          <li><strong>SPH Fluids &amp; Phase Chemistry:</strong> Spatial-hash <code>Water</code>, buoyant golden <code>Oil</code>, viscous glowing <code>Lava</code>, and granular <code>Sand</code> — steam boiling on Lava/fire, oil ignition, and quantity-based water extinguishing.</li>
          <li><strong>Fields, Portals, Heat &amp; Rockets:</strong> Coulomb/Lorentz electromagnetism, linked <code>PortalPair</code> gates, localized <code>TimeZone</code> dilation (<code>0.05×–4.0×</code>), thermodynamics &amp; chain-reaction barrels, planetary <code>GravityWell</code>s, multi-stage rockets, and Kepler conics.</li>
          <li><strong>Play Mode, Robotics &amp; VFX:</strong> No-code <code>TriggerRule</code>s wired to <code>WASD</code>/<code>Space</code>/sensors/impacts/timers; 1-click Ragdoll, Rover, Rocket &amp; 2-bone IK Robotic Arm builders; pooled plumes, shock diamonds, steam, sparks, and ribbon trails.</li>
        </ul>
      </td>
      <td valign="top">
        <ul>
          <li><strong>Multi-Format Spatial Audio:</strong> Powered by vendored <code>miniaudio.h</code> + <code>stb_vorbis.c</code> (<code>48 kHz</code> stereo, 32 voices, <code>tanh</code> limiter). 8 built-in procedural SFX, <code>.wav/.mp3/.flac/.ogg</code> custom imports, per-object sound overrides, stereo panning, slow-mo pitch shifting, and acoustic ripple rings.</li>
          <li><strong>Animated GIF, Strip &amp; Replay Audio:</strong> Zero-dependency GIF89a + <code>NETSCAPE2.0</code> looping exporter (<code>captures/clip_NNN.gif</code>), full-scene <code>3×2</code> BMP contact-sheet strips, <code>F12</code> BMP screenshots, and synchronized spatial audio during <code>F8</code> replay playback.</li>
          <li><strong>A/B Split-Screen Comparison Lab:</strong> Two synchronized side-by-side physics arenas with presets (<code>Gravity</code>, <code>Restitution</code>, <code>Friction</code>, <code>CCD</code>, <code>Custom</code>), live per-arena steppers, motion trails, and delta telemetry.</li>
          <li><strong>Visual Overlays &amp; Instruments:</strong> Animated <strong>Field Streamlines</strong>, shape-exact <strong>Motion Onion-Skinning</strong>, optional <strong>Cinematic Impact Cam</strong> (<code>0.22×</code> slow-mo + shake + focus ring), <strong>Live Heatmaps</strong>, and draggable <strong>Experiment Pins</strong> (<code>v, a, KE, T, q, h</code> + peaks).</li>
          <li><strong>Power-User Workbench:</strong> Command Palette (<code>Ctrl+K</code>), visual <strong>Trigger Node Graph</strong>, Cursor Radial Pie Menu (<code>Z</code>), movable/resizable/scrollable <strong>Prefab Shelf</strong> (<code>Ctrl+P</code>) with custom saved <strong>Blueprints</strong>, Light/Dark + 5 Accent themes, and <code>settings.json</code> persistence.</li>
          <li><strong>Multi-Tab Scenes &amp; Persistence:</strong> Per-tab 50-step Undo/Redo, Copy/Paste/Duplicate, scrollable Scene Outliner, native JSON Save/Open dialogs, rolling <code>Spd/Tmp/Alt</code> sparklines, CSV export, and a 3-tab in-app Manual.</li>
        </ul>
      </td>
    </tr>
  </tbody>
</table>

---

## Architecture &amp; Fixed-Timestep Pipeline

<p align="center">
  <img src="docs/images/architecture-pipeline.svg" alt="CustomPhysicsEngine Decoupled Architecture and 9-Stage Pipeline" width="100%" />
</p>

See **[docs/architecture.md](docs/architecture.md)** for the full class layering, file inventory, 10-stage `PhysicsWorld::update` specification, and Studio UI chrome layout, and **[docs/physics-concepts.md](docs/physics-concepts.md)** for complete mathematical derivations.

---

## Showcase Presets &amp; Interactive Labs

| Shortcut | Preset / Lab | What It Demonstrates |
|---|---|---|
| `` ` `` / `0` | **Blank Sandbox** | Clean open canvas ready to sketch, drag prefabs/blueprints, or pour fluids |
| `F1` | **Mixed Sandbox** | Rigid shapes, collisions, restitution, and Coulomb friction fundamentals |
| `F2` | **High-Speed CCD** | Fast projectiles &amp; thin obstacles verifying swept TOI anti-tunneling |
| `F3` | **Pyramid Stacking** | Tall box stacking showcasing `2×2` block LCP stability &amp; island sleeping |
| `F4` | **Joints Showcase** | Pulley, gear, wheel, spring, weld, revolute, and sliceable physical links |
| `F5` | **Compound &amp; Soft** | Composite shapes, hanging ropes, cloth sheets, and pressure rings |
| `F6` | **Fluid &amp; Rocket** | Buoyancy tanks, wind tunnels, and local gimbaled rocket thrusters |
| `F7` | **Orbital Rocket** | Planetary gravity wells, field streamlines, decouplers, and Kepler conics |
| `Ctrl+8` | **Fluid &amp; Chemistry Lab** | Buoyant Oil over Water, Lava basin, flammable crates, barrels &amp; Sand |
| `Ctrl+9` | **Portals &amp; EM Lab** | Perpetual portal loop with `0.28×` slow-mo zone + Lorentz/Coulomb curves |
| `Ctrl+0` | **Robotics &amp; Ragdoll Arena** | Live 2-bone IK arm, rover triggering barrel blast, ragdoll &amp; `Space` jump |
| *World / View* | **A/B Comparison Lab** | Synchronized dual arenas comparing gravity, restitution, friction, or CCD |

---

## Quick Start (Windows / MSYS2 UCRT64)

### Prerequisites
- Windows 10/11 with **MSYS2 UCRT64** (`g++` C++20, `CMake >= 3.20`, `Ninja`, `SDL2`).

### Configure, Build &amp; Test

```powershell
# 1. Configure (first time)
cmake -S . -B build -G Ninja

# 2. Build the Studio and all 9 unit test executables
cmake --build build

# 3. Run all 9 CTest suites
ctest --test-dir build --output-on-failure

# 4. Launch Physics Studio
.\build\CustomPhysicsEngine.exe
```

### Build a Standalone Single-File Release `.exe`

Compiles a self-contained, GUI-only Windows executable (`dist\Kinetix.exe` + `dist\Kinetix-win64.zip`) with statically linked runtime &amp; SDL2 libraries, embedded **Kinetix** hex emblem icon, and zero external MSYS2 DLL dependencies:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\package_release.ps1 -ToDesktop
```

---

## Studio Controls &amp; Shortcuts

<details>
<summary><strong>Click to expand complete keyboard, mouse, and tool shortcuts</strong></summary>

<br />

| Input / Shortcut | Action |
|---|---|
| `Ctrl+K` | Open **Command Palette** (fuzzy-search 100+ commands, tools, audio &amp; views) |
| `Z` (hold or tap) | Open **Cursor Radial Pie Menu** (8 tools + quick-spawn strip) |
| `Ctrl+P` | Toggle movable/resizable/scrollable **Prefab &amp; Blueprint Shelf** *(starts closed)* |
| **Mouse Wheel** / **MMB Drag** (`Alt+Drag`) | Zoom at cursor (`0.25×`–`4.0×`) / infinite world pan |
| `Home` / `.` / `Shift+Home` | Frame all objects / frame selected / reset default camera |
| `W` / `G` / `R` / `S` | Drag / Move (`X`/`Y` lock) / Rotate / Scale active tool |
| `P` / `/` / `U` | Sketch Terrain chain / Slicer Blade / Pour SPH Water, Oil, Lava, Sand |
| `Q` / `E` &nbsp;\|&nbsp; `[` / `]` | Tilt `±5°` (`Shift` `±15°`) \| Scale `0.9×` / `1.1×` |
| `Ctrl+Z` / `Ctrl+Y` | Per-tab Undo / Redo (up to 50 snapshots) |
| `Ctrl+C` / `Ctrl+V` / `Shift+D` / `Del` (`X`) | Copy, Paste at cursor, Duplicate, or Delete selected object |
| `Ctrl+N` / `Ctrl+O` / `Ctrl+S` / `Ctrl+Shift+S` | New blank tab / Open JSON scene / Save / Save As |
| `Space` / `Right` | Play / Pause (or Play-Mode Jump input) / Step 1 frame |
| `WASD` / `Arrows` / `E` | Live Play-Mode inputs wired to `TriggerRule` actuators |
| `1`–`5` / `F` | Quick-select spawn shape (Circle, Box, N-Gon, Capsule, L-Shape) / Fire bullet |
| `K` / `B` / `V` / `C` / `L` / `Alt+S` | Contacts / BVH AABBs / Velocity vectors / CoM / Raycast laser / Sleep tint |
| `Alt+G` / `T` / `N` | Snap to grid (`0.5 m` / `15°`) / Toggle left dock / Toggle right dock |
| `F8` / `F9` / `F10` / `F11` / `F12` | Replay Record (+ Audio) / Snapshot / Rewind / Fullscreen / BMP Screenshot |

</details>

---

## Repository Structure

```text
CustomPhysicsEngine/
├── CMakeLists.txt
├── LICENSE
├── settings.json               # Auto-saved UI theme, accent, audio &amp; overlay prefs
├── blueprints/                 # User-saved Physics Blueprints (*.json)
├── captures/                   # F12 BMP screenshots, 3×2 strips &amp; animated GIF clips
├── scripts/
│   └── package_release.ps1     # Standalone Release single-EXE &amp; ZIP packager
├── third_party/
│   ├── miniaudio.h             # Audio backend (CustomPhysicsEngine target only)
│   └── stb_vorbis.c            # Ogg Vorbis decoder (CustomPhysicsEngine target only)
├── docs/
│   ├── architecture.md         # Layering, file map, 10-stage pipeline &amp; Studio chrome
│   ├── physics-concepts.md     # Math derivations (LCP, SPH, EM, heat, IK, audio, orbits)
│   ├── roadmap.md              # Phases 1–15, Tiers 1–4, Stages 0–10 &amp; Phase 16 (3D)
│   ├── images/                 # Showcase banners, mechanism art &amp; architecture SVG
│   └── html/                   # Styled offline HTML/CSS documentation portal
├── include/
│   ├── Math/                   # Vector2
│   ├── Collision/              # 8 Colliders, BroadPhase, DynamicAABBTree, ContactSolver
│   ├── Physics/                # PhysicsWorld, RigidBody, 7 Joints, SoftBody, SPHFluid,
│   │                           # PhysicsAssembler, SceneSerializer, SimulationRecorder
│   └── Renderer/               # Renderer, EditorUI, SoundEngine, VFXSystem, GifWriter,
│                               # ABCompareLab, ExperimentPins, StudioSettings, FileDialog
├── src/                        # Engine, audio &amp; Studio implementations
└── tests/                      # 9 independent headless CTest suites
```

---

## Verification &amp; Test Suites

All **9/9 CTest suites** compile and pass with zero SDL or audio dependencies:

| Suite | Coverage Highlights | Status |
|---|---|---|
| `Vector2Tests` | Vector arithmetic, dot/2D cross products, normalization, distances | Passed |
| `MaterialTests` | Density, restitution bounds, static/dynamic Coulomb friction invariants | Passed |
| `RigidBodyTests` | Euler integration, local/world forces &amp; torques, body types, inertia, sleep | Passed |
| `RotationalPhysicsTests` | Angular impulses, lever arms, rolling resistance | Passed |
| `CollisionTests` | All 8 colliders, SAT manifolds, capsules, raycasts, chains, 500-proxy BVH | Passed |
| `ContactSolverTests` | Sequential impulses, `2×2` block LCP solver, overrides, conveyors, warm start | Passed |
| `JointTests` | All 7 joints, motors/limits, link collisions, CCD snaps, breakage recoil | Passed |
| `PhysicsDiagnosticsTests` | Linear/rotational KE, gravitational PE, total energy, momentum | Passed |
| `PhysicsWorldTests` | CCD TOI, islands, fluids, rockets, fracture, slicing, sticky welds, SPH &amp; reactions, EM, portals, time zones, thermodynamics, triggers, IK, VFX | Passed |
