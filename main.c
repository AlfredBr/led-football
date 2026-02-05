/*
 * LED HANDHELD FOOTBALL - A faithful clone of classic 1970s LED football games
 *
 * BUILD INSTRUCTIONS:
 * -------------------
 * Windows (MinGW):
 *   gcc main.c game.c render.c sound.c -o led_football.exe -lraylib -lopengl32 -lgdi32 -lwinmm
 *
 * macOS:
 *   gcc main.c game.c render.c sound.c -o led_football -lraylib -framework OpenGL -framework Cocoa -framework IOKit
 *
 * Linux:
 *   gcc main.c game.c render.c sound.c -o led_football -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
 *
 * Or use the provided CMakeLists.txt:
 *   mkdir build && cd build && cmake .. && cmake --build .
 *
 * CONTROLS:
 * ---------
 *   Arrow Keys  - Move player (one cell per press)
 *   S           - Status display (arms next play)
 *   C           - Score display (arms next play)
 *   K           - Kick (4th down) / Pass (Coleco pass formation)
 *   P           - Toggle Pass/Run formation (Coleco mode only)
 *   1           - Set difficulty to PRO 1 / Beginner
 *   2           - Set difficulty to PRO 2 / Pro
 *   M           - Toggle Mattel/Coleco mode
 *   R           - Reset game
 *   ESC         - Quit
 *
 * GAME MODES:
 * -----------
 * MATTEL MODE (1977 Football):
 *   - One bright blinking running back vs five dim tacklers
 *   - Run plays and 4th-down kicks only
 *   - Based on Mattel Electronics Football (1977) manual
 *
 * COLECO MODE (1978 Electronic Quarterback):
 *   - Ball carrier + two blockers (run) or receiver + QB (pass)
 *   - Full passing game with interceptions
 *   - Based on Coleco Electronic Quarterback (1978) manual
 *
 * RULES SOURCES & APPROXIMATIONS:
 * -------------------------------
 * - Mattel Football 1977 instruction manual for basic gameplay
 * - Coleco Electronic Quarterback 1978 manual for pass/run formations
 * - Yardage accumulation rules (3-yard minimum) from Coleco manual
 * - Field representation as 9-yard "window" from Coleco manual
 * - Kick/FG probability is approximated (not from original ROMs)
 * - Defender AI uses Manhattan distance with randomness (approximation)
 * - Clock speed tuned to complete game in ~10 real minutes
 *
 * Author: Claude (Anthropic)
 * License: Public Domain / CC0
 */

#include "raylib.h"
#include "game.h"
#include "render.h"
#include "sound.h"

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600
#define TARGET_FPS 60

/* Input debounce state */
typedef struct {
    bool up, down, left, right;
    bool s, c, k, p;
    bool key1, key2;
    bool m, r, h;
} InputState;

static InputState g_prevInput = {0};

/* Check if key was just pressed (not held) */
static bool KeyJustPressed(int key, bool *prevState) {
    bool current = IsKeyDown(key);
    bool justPressed = current && !(*prevState);
    *prevState = current;
    return justPressed;
}

int main(void) {
    /* Initialize window and audio */
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "LED Handheld Football");
    SetTargetFPS(TARGET_FPS);
    InitAudioDevice();

    /* Initialize game subsystems */
    GameState game;
    Game_Init(&game);
    Sound_Init();
    Render_Init();

    /* Main game loop */
    while (!WindowShouldClose()) {
        /* Process input with debouncing */
        GameInput input = {0};

        if (KeyJustPressed(KEY_UP, &g_prevInput.up)) input.up = true;
        if (KeyJustPressed(KEY_DOWN, &g_prevInput.down)) input.down = true;
        if (KeyJustPressed(KEY_LEFT, &g_prevInput.left)) input.left = true;
        if (KeyJustPressed(KEY_RIGHT, &g_prevInput.right)) input.right = true;
        if (KeyJustPressed(KEY_S, &g_prevInput.s)) input.status = true;
        if (KeyJustPressed(KEY_C, &g_prevInput.c)) input.score = true;
        if (KeyJustPressed(KEY_K, &g_prevInput.k)) input.kick = true;
        if (KeyJustPressed(KEY_P, &g_prevInput.p)) input.pass = true;
        if (KeyJustPressed(KEY_ONE, &g_prevInput.key1)) input.diff1 = true;
        if (KeyJustPressed(KEY_TWO, &g_prevInput.key2)) input.diff2 = true;
        if (KeyJustPressed(KEY_M, &g_prevInput.m)) input.modeToggle = true;
        if (KeyJustPressed(KEY_R, &g_prevInput.r)) input.reset = true;
        if (KeyJustPressed(KEY_H, &g_prevInput.h)) input.help = true;

        /* Update game logic */
        float dt = GetFrameTime();
        SoundEvent soundEvent = Game_Update(&game, &input, dt);

        /* Play any triggered sounds */
        Sound_Play(soundEvent);

        /* Render */
        BeginDrawing();
        ClearBackground(BLACK);
        Render_Game(&game);
        EndDrawing();
    }

    /* Cleanup */
    Sound_Cleanup();
    CloseAudioDevice();
    CloseWindow();

    return 0;
}
