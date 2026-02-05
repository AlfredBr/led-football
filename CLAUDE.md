# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

LED Handheld Football is a faithful clone of classic 1970s LED football handheld games (Mattel 1977 and Coleco 1978), written in pure C99 using raylib for graphics and audio.

## Build Commands

**Windows (MinGW) - Direct compilation:**
```bash
gcc main.c game.c render.c sound.c -o led_football.exe -I"E:/raylib/src" -L"E:/raylib/src" -lraylib -lopengl32 -lgdi32 -lwinmm
```

**Using Make:**
```bash
make                              # Auto-detect platform
make RAYLIB_PATH=/path/to/raylib  # Custom raylib location
make debug                        # Debug build with symbols
make clean                        # Remove built files
```

**Using CMake:**
```bash
mkdir build && cd build
cmake .. -DRAYLIB_DIR=/path/to/raylib
cmake --build .
```

## Architecture

The codebase follows a clean separation of concerns with four modules:

- **main.c** - Entry point, main loop, input debouncing. Coordinates game/render/sound subsystems.
- **game.h/game.c** - Core game logic, state machine, AI. Contains `GameState` struct with all game data. `Game_Update()` is the main tick function returning `SoundEvent` for audio.
- **render.h/render.c** - All drawing code using raylib. Stadium visuals, LED rendering with glow effects, 7-segment scoreboard, help screen overlay.
- **sound.h/sound.c** - Procedural audio generation. Creates square wave tones for whistles and the "Charge!" melody at runtime.

## Key Data Structures

**GameState** (game.h) - Central state containing:
- Mode (Mattel/Coleco), difficulty, phase (state machine)
- Field state: possession, fieldPosition (0-100), down, yardsToGo
- Player entities: ballCarrier, blockers[], receiver, defenders[]
- Timing: defenderMoveTimer, blinkTimer, gameClock

**GamePhase** - State machine: TITLE → PRE_PLAY → ARMED → IN_PLAY → PLAY_ENDED → (loop or QUARTER_END/GAME_OVER)

## Game Modes

- **Mattel '77**: 1 runner vs 5 defenders, run + kick only
- **Coleco '78**: Run formation (carrier + 2 blockers) or Pass formation (QB + receiver), 6-7 defenders

## Grid System

- GRID_WIDTH=12, GRID_HEIGHT=5
- Horizontal axis = yards toward end zone
- Vertical axis = sideline lanes
- Field represents a sliding 9-yard window of 100-yard field
