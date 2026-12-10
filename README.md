# Core Relay (CS-250 Lab 12)

Group: see `GROUP_MEMBERS.txt`.

## Build and run

Needs CMake 3.16+, a C++17 compiler, and raylib (installed CMake package or unpacked source).

```sh
cmake -S . -B build -DRELAY_RAYLIB_SOURCE_DIR="C:/Libraries/raylib-5.5"   # or -DCMAKE_PREFIX_PATH=<raylib install>
cmake --build build --config Debug
build\Debug\core_relay.exe          # Linux/macOS: ./build/core_relay
```

Console checks only (no raylib): `cmake -S . -B build-core -DRELAY_BUILD_WINDOW=OFF && cmake --build build-core && ctest --test-dir build-core` (`./build-core/core_relay_console [seed]` also prints that seed's attempt log and winning trace). Sample output: `docs/console_output.txt`.

## Project layout

The project is split into a **functionality** part (no graphics) and a **GUI** part. The window only
talks to the game through `GameSession`, so either part can be changed without touching the other.

### Functionality (no raylib)

| File | Purpose |
|---|---|
| `src/relay_support.cpp`, `include/relay_support.hpp` | Instructor helpers (unchanged) |
| `include/relay_game.hpp`, `src/relay_game.cpp` | BFS `findPath`, `Planner`, `Simulation` (FIFO queues, `stepTick()`), iterative-DFS `carveMaze`, `generateLevel` |
| `include/game_session.hpp`, `src/game_session.cpp` | `GameSession`: modes (planning / running / paused / finished), robot selection, click handling, Run/Pause/Step/Reset, level loading and generation, status messages |
| `tests/console_check.cpp` | Checks for Tasks 1-6 |
| `tests/session_check.cpp` | Checks for `GameSession` (both also run with `ctest`) |

### GUI (raylib)

| File | Purpose |
|---|---|
| `src/main.cpp` | Opens the window, runs the frame loop (input, `session.update`, drawing) |
| `src/gui/theme.hpp` | Window size, colours, robot names, `UiState` (seed box, warm-up state) |
| `src/gui/widgets.*` | Fonts, text, rounded boxes, windows, buttons, robot / tile drawings, background |
| `src/gui/board_view.*` | Board position, pixel-to-tile conversion, drawing the board window |
| `src/gui/panels.*` | Controls, robot plans, event log and warm-up windows |
| `src/gui/input.*` | Keyboard shortcuts and board clicks |

## Controls

- Click a robot to select it; click a tile to append a BFS route from its planned endpoint (right-click if the tile holds another robot). Wait / Clear Plan edit the selected robot. Edits are allowed in planning (before Run and after Reset).
- Run/Pause (Space), Step (N), Reset (R). One tick per 0.5 s while running.
- Fixed Map, Generate (seed box, Enter also generates), Load Solution (puts the validated winning replay into the plans), Force reject (tests the 100-attempt failure branch), Warm-up grid.
- Each tick is also printed to stdout in the console-trace format for tick-by-tick comparison.

## Generation attempts

A rejected maze costs one attempt, and each extra support-placement replay on the same maze costs one; the cap is 100. On exhaustion the fixed map is loaded with a failure message.
