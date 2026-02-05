# LED Handheld Football

A faithful clone of classic 1970s red LED handheld football games, written in pure C99 using [raylib](https://www.raylib.com/).

Recreates both the **Mattel Electronics Football (1977)** and **Coleco Electronic Quarterback (1978)** experiences with authentic LED-dot visuals, stadium atmosphere, and procedurally generated sound effects.

![Screenshot](screenshot.png)

## Features

- **Two game modes** — Mattel '77 (simple running game) and Coleco '78 (run + pass formations)
- **LED-style rendering** — Bright blinking dots, dim defenders, glow effects on a dark field
- **Stadium atmosphere** — Crowd, lights, end zones, and a 7-segment scoreboard
- **Procedural audio** — Square-wave whistles and a "Charge!" touchdown melody
- **Authentic rules** — Downs, first downs, field goals, punts, turnovers, safeties, interceptions
- **In-game help screen** — Press H anytime to learn controls and rules
- **Two difficulty levels** per mode

## Building

Requires [raylib](https://github.com/raysan5/raylib) (v4.0+) and a C99 compiler.

### Windows (MinGW)

```bash
gcc main.c game.c render.c sound.c -o led_football.exe -I/path/to/raylib/src -L/path/to/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
```

### macOS

```bash
gcc main.c game.c render.c sound.c -o led_football -lraylib -framework OpenGL -framework Cocoa -framework IOKit
```

### Linux

```bash
gcc main.c game.c render.c sound.c -o led_football -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
```

### Using Make

```bash
make                                # Auto-detect platform
make RAYLIB_PATH=/path/to/raylib    # Custom raylib location
make debug                          # Debug build
```

### Using CMake

```bash
mkdir build && cd build
cmake .. -DRAYLIB_DIR=/path/to/raylib
cmake --build .
```

## Controls

| Key | Action |
|-----|--------|
| Arrow Keys | Move player (one cell per press) |
| S | Show status (down/yards/field pos) and arm next play |
| C | Show score (home/time/visitor) and arm next play |
| K | Kick (4th down) / Throw pass (Coleco pass formation) |
| P | Toggle Run/Pass formation (Coleco mode) |
| M | Switch Mattel/Coleco mode (before play starts) |
| 1 / 2 | Set difficulty (PRO 1 or PRO 2) |
| H | Toggle help screen |
| R | Reset game |
| ESC | Quit |

## How to Play

1. **Press S or C** to arm the next play (this mimics the original hardware workflow)
2. **Use arrow keys** to move — your player is the bright blinking dot
3. **Dodge defenders** (dim dots) and run toward the right side of the field
4. **Score touchdowns** by reaching the opponent's end zone
5. Get **10 yards in 4 downs** for a first down, or **press K on 4th down** to kick

## Game Modes

### Mattel '77 (Classic)

The original LED football experience. One bright blinking running back versus five dim defenders. Simple, addictive, and surprisingly challenging.

- **PRO 1** — Normal defender speed
- **PRO 2** — Defenders move ~50% faster

### Coleco '78 (Advanced)

Adds passing and blocking to the formula.

- **Run formation** — Ball carrier + 2 blockers that move in tandem. Blockers eliminate defenders on contact.
- **Pass formation** — Move the receiver with arrow keys, press K to throw. Watch out for interceptions!
- **Beginner** — 6 defenders
- **Pro** — 7 defenders, faster movement

## Rules Reference

| Event | Points |
|-------|--------|
| Touchdown | 7 |
| Field Goal | 3 |
| Safety | 2 |

- 4 quarters of 15 game-minutes each (~10 real minutes total)
- Home kicks off at own 20; visitor receives at start of 3rd quarter
- Failed 4th-down run = turnover at tackle spot
- Missed field goal = punt/turnover
- Coleco yardage rule: must advance 3+ cells for positive yardage

## Architecture

| File | Purpose |
|------|---------|
| `main.c` | Entry point, main loop, input debouncing |
| `game.h` / `game.c` | Game logic, state machine, AI |
| `render.h` / `render.c` | LED rendering, stadium visuals, UI |
| `sound.h` / `sound.c` | Procedural square-wave audio generation |

## Acknowledgments

Inspired by the **Mattel Electronics Football** (1977) and **Coleco Electronic Quarterback** (1978) handheld games. Rules approximated from original instruction manuals. Defender AI and kick probabilities are approximations, not reverse-engineered from original hardware.

## License

Public Domain / CC0
