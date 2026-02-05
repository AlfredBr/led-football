/*
 * render.c - LED-style rendering with stadium decorations for LED Football
 */

#include "render.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/* Screen layout constants */
#define FIELD_OFFSET_X 150
#define FIELD_OFFSET_Y 220
#define CELL_SIZE 45
#define LED_RADIUS 16

/* Stadium colors */
#define STADIUM_DARK (Color){15, 20, 15, 255}
#define STADIUM_STANDS (Color){35, 45, 40, 255}
#define STADIUM_STANDS_LIGHT (Color){45, 58, 52, 255}
#define FIELD_GREEN (Color){20, 45, 25, 255}
#define FIELD_GREEN_LIGHT (Color){25, 55, 30, 255}
#define FIELD_LINE (Color){50, 80, 55, 255}
#define ENDZONE_HOME (Color){40, 25, 60, 255}
#define ENDZONE_VISITOR (Color){60, 35, 25, 255}

/* LED colors */
#define LED_BRIGHT_RED (Color){255, 60, 60, 255}
#define LED_DIM_RED (Color){160, 40, 40, 255}
#define LED_GLOW_BRIGHT (Color){255, 100, 100, 80}
#define LED_GLOW_DIM (Color){140, 50, 50, 50}
#define LED_OFF (Color){50, 25, 25, 255}

/* UI colors - modern and legible */
#define UI_TEXT_PRIMARY (Color){240, 240, 230, 255}
#define UI_TEXT_SECONDARY (Color){180, 185, 175, 255}
#define UI_TEXT_ACCENT (Color){255, 200, 80, 255}
#define UI_TEXT_SCORE (Color){255, 90, 90, 255}
#define UI_PANEL_BG (Color){25, 30, 28, 240}
#define UI_PANEL_BORDER (Color){70, 80, 75, 255}
#define UI_HIGHLIGHT (Color){100, 200, 120, 255}

/* Scoreboard LED colors */
#define SCORE_LED_ON (Color){255, 70, 50, 255}
#define SCORE_LED_OFF (Color){60, 30, 28, 255}
#define SCORE_LED_GLOW (Color){255, 100, 80, 40}

/*
 * 7-Segment Display Mapping for scoreboard
 */
static const unsigned char SEGMENT_PATTERNS[10] = {
    0x3F,  /* 0 */
    0x06,  /* 1 */
    0x5B,  /* 2 */
    0x4F,  /* 3 */
    0x66,  /* 4 */
    0x6D,  /* 5 */
    0x7D,  /* 6 */
    0x07,  /* 7 */
    0x7F,  /* 8 */
    0x6F,  /* 9 */
};

void Render_Init(void) {
    /* Nothing to initialize currently */
}

/* Draw a rounded rectangle helper */
static void DrawRoundedBox(int x, int y, int w, int h, int radius, Color color) {
    DrawRectangleRounded((Rectangle){x, y, w, h}, (float)radius / (float)(w < h ? w : h), 8, color);
}

/* Draw stadium light */
static void DrawStadiumLight(int x, int y, bool on) {
    /* Light pole */
    DrawRectangle(x - 2, y, 4, 25, (Color){60, 65, 60, 255});

    /* Light fixture */
    DrawRectangle(x - 12, y - 8, 24, 10, (Color){50, 55, 50, 255});

    /* Light glow */
    if (on) {
        DrawCircle(x, y - 3, 20, (Color){255, 250, 200, 30});
        DrawCircle(x, y - 3, 12, (Color){255, 250, 220, 50});
        DrawRectangle(x - 8, y - 6, 16, 4, (Color){255, 250, 230, 255});
    } else {
        DrawRectangle(x - 8, y - 6, 16, 4, (Color){80, 80, 70, 255});
    }
}

/* Draw crowd section */
static void DrawCrowdSection(int x, int y, int w, int h, uint32_t seed) {
    /* Background */
    DrawRectangle(x, y, w, h, STADIUM_STANDS);

    /* Draw rows of "people" */
    int rows = h / 12;
    int cols = w / 8;
    uint32_t rng = seed;

    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            rng = rng * 1103515245 + 12345;
            int px = x + 4 + col * 8 + (rng % 3) - 1;
            int py = y + 6 + row * 12;

            /* Random crowd colors */
            Color crowdColors[] = {
                {180, 50, 50, 255},   /* Red */
                {50, 80, 180, 255},   /* Blue */
                {200, 180, 50, 255},  /* Yellow */
                {220, 220, 220, 255}, /* White */
                {50, 150, 80, 255},   /* Green */
            };
            Color c = crowdColors[(rng >> 8) % 5];

            /* Slight brightness variation */
            int bright = ((rng >> 16) % 40) - 20;
            c.r = (unsigned char)(c.r + bright > 255 ? 255 : (c.r + bright < 0 ? 0 : c.r + bright));
            c.g = (unsigned char)(c.g + bright > 255 ? 255 : (c.g + bright < 0 ? 0 : c.g + bright));
            c.b = (unsigned char)(c.b + bright > 255 ? 255 : (c.b + bright < 0 ? 0 : c.b + bright));

            DrawCircle(px, py, 3, c);
        }
    }
}

/* Draw a single LED dot with glow effect */
static void DrawLED(int x, int y, bool bright, bool visible) {
    int cx = FIELD_OFFSET_X + x * CELL_SIZE + CELL_SIZE / 2;
    int cy = FIELD_OFFSET_Y + y * CELL_SIZE + CELL_SIZE / 2;

    if (!visible) {
        DrawCircle(cx, cy, LED_RADIUS * 0.4f, LED_OFF);
        return;
    }

    Color ledColor = bright ? LED_BRIGHT_RED : LED_DIM_RED;
    Color glowColor = bright ? LED_GLOW_BRIGHT : LED_GLOW_DIM;

    /* Outer glow layers */
    if (bright) {
        DrawCircle(cx, cy, LED_RADIUS + 10, (Color){255, 80, 80, 25});
        DrawCircle(cx, cy, LED_RADIUS + 6, glowColor);
        DrawCircle(cx, cy, LED_RADIUS + 3, glowColor);
    }

    /* Main LED */
    DrawCircle(cx, cy, LED_RADIUS, ledColor);

    /* Inner highlight for 3D effect */
    DrawCircle(cx - LED_RADIUS / 4, cy - LED_RADIUS / 4,
              LED_RADIUS / 3, (Color){255, 180, 180, bright ? 120 : 50});
}

/* Draw a 7-segment digit for scoreboard */
static void DrawScoreDigit(int x, int y, int digit, int scale) {
    if (digit < 0 || digit > 9) digit = 0;

    unsigned char pattern = SEGMENT_PATTERNS[digit];
    int w = 6 * scale;
    int h = 10 * scale;
    int t = scale;  /* thickness */

    /* Segment positions */
    Color on = SCORE_LED_ON;
    Color off = SCORE_LED_OFF;

    /* a - top */
    Color col = (pattern & 0x01) ? on : off;
    DrawRectangle(x + t, y, w - t, t, col);
    if (pattern & 0x01) DrawRectangle(x + t, y, w - t, t, SCORE_LED_GLOW);

    /* b - top right */
    col = (pattern & 0x02) ? on : off;
    DrawRectangle(x + w, y + t, t, h/2 - t, col);

    /* c - bottom right */
    col = (pattern & 0x04) ? on : off;
    DrawRectangle(x + w, y + h/2 + t, t, h/2 - t, col);

    /* d - bottom */
    col = (pattern & 0x08) ? on : off;
    DrawRectangle(x + t, y + h, w - t, t, col);

    /* e - bottom left */
    col = (pattern & 0x10) ? on : off;
    DrawRectangle(x, y + h/2 + t, t, h/2 - t, col);

    /* f - top left */
    col = (pattern & 0x20) ? on : off;
    DrawRectangle(x, y + t, t, h/2 - t, col);

    /* g - middle */
    col = (pattern & 0x40) ? on : off;
    DrawRectangle(x + t, y + h/2, w - t, t, col);
}

/* Draw a number with 7-segment digits */
static void DrawScoreNumber(int x, int y, int number, int digits, int scale) {
    int digitWidth = 8 * scale;
    int num = number < 0 ? 0 : number;

    for (int i = digits - 1; i >= 0; i--) {
        DrawScoreDigit(x + i * digitWidth, y, num % 10, scale);
        num /= 10;
    }
}

/* Draw the main scoreboard */
static void DrawScoreboard(const GameState *game) {
    int x = 200;
    int y = 15;
    int w = 400;
    int h = 90;

    /* Scoreboard background */
    DrawRectangle(x - 5, y - 5, w + 10, h + 10, (Color){20, 22, 20, 255});
    DrawRectangle(x, y, w, h, (Color){10, 12, 10, 255});
    DrawRectangleLines(x, y, w, h, (Color){60, 65, 60, 255});

    /* Inner frame */
    DrawRectangle(x + 5, y + 5, w - 10, h - 10, (Color){5, 8, 5, 255});

    /* HOME section */
    DrawText("HOME", x + 20, y + 12, 16, UI_TEXT_SECONDARY);
    DrawScoreNumber(x + 20, y + 32, game->scoreHome, 2, 3);

    /* Quarter and Time - center */
    DrawText("QTR", x + 165, y + 12, 14, UI_TEXT_SECONDARY);
    DrawScoreNumber(x + 168, y + 28, game->quarter, 1, 2);

    int timeMin = (int)game->gameClock;
    int timeTenths = (int)((game->gameClock - timeMin) * 10);

    DrawText("TIME", x + 210, y + 12, 14, UI_TEXT_SECONDARY);
    DrawScoreNumber(x + 200, y + 28, timeMin, 2, 2);
    DrawText(".", x + 240, y + 38, 20, SCORE_LED_ON);
    DrawScoreNumber(x + 250, y + 28, timeTenths, 1, 2);

    /* VISITOR section */
    DrawText("VISITOR", x + 305, y + 12, 16, UI_TEXT_SECONDARY);
    DrawScoreNumber(x + 320, y + 32, game->scoreVisitor, 2, 3);

    /* Down and distance or possession indicator */
    if (game->displayMode == DISPLAY_STATUS) {
        char downText[32];
        snprintf(downText, sizeof(downText), "%d%s & %d",
                game->down,
                game->down == 1 ? "ST" : (game->down == 2 ? "ND" : (game->down == 3 ? "RD" : "TH")),
                game->yardsToGo);

        int tw = MeasureText(downText, 18);
        DrawText(downText, x + w/2 - tw/2, y + 68, 18, UI_TEXT_ACCENT);
    } else {
        const char *possText = (game->possession == TEAM_HOME) ? "< HOME BALL" : "VISITOR BALL >";
        int tw = MeasureText(possText, 16);
        DrawText(possText, x + w/2 - tw/2, y + 70, 16, UI_TEXT_ACCENT);
    }
}

/* Draw the playing field with stadium styling */
static void DrawField(const GameState *game) {
    int fieldW = GRID_WIDTH * CELL_SIZE;
    int fieldH = GRID_HEIGHT * CELL_SIZE;
    int x = FIELD_OFFSET_X;
    int y = FIELD_OFFSET_Y;

    /* Field surface with gradient effect */
    for (int row = 0; row < GRID_HEIGHT; row++) {
        Color rowColor = (row % 2 == 0) ? FIELD_GREEN : FIELD_GREEN_LIGHT;
        DrawRectangle(x, y + row * CELL_SIZE, fieldW, CELL_SIZE, rowColor);
    }

    /* End zones */
    DrawRectangle(x - 50, y, 50, fieldH, ENDZONE_HOME);
    DrawRectangle(x + fieldW, y, 50, fieldH, ENDZONE_VISITOR);

    /* End zone text */
    DrawTextPro(GetFontDefault(), "HOME",
               (Vector2){x - 40, y + fieldH/2 + 30}, (Vector2){0, 0},
               -90, 20, 2, (Color){80, 60, 100, 255});
    DrawTextPro(GetFontDefault(), "GOAL",
               (Vector2){x + fieldW + 35, y + fieldH/2 - 30}, (Vector2){0, 0},
               90, 20, 2, (Color){100, 70, 60, 255});

    /* Yard lines */
    for (int i = 0; i <= GRID_WIDTH; i++) {
        int lx = x + i * CELL_SIZE;
        int thickness = (i % 3 == 0) ? 2 : 1;
        DrawRectangle(lx - thickness/2, y - 5, thickness, fieldH + 10, FIELD_LINE);
    }

    /* Sidelines */
    DrawRectangle(x - 3, y - 3, fieldW + 6, 3, (Color){220, 220, 220, 255});
    DrawRectangle(x - 3, y + fieldH, fieldW + 6, 3, (Color){220, 220, 220, 255});

    /* Hash marks */
    for (int i = 1; i < GRID_WIDTH; i++) {
        int lx = x + i * CELL_SIZE;
        DrawRectangle(lx - 1, y + fieldH/3 - 4, 2, 8, FIELD_LINE);
        DrawRectangle(lx - 1, y + 2*fieldH/3 - 4, 2, 8, FIELD_LINE);
    }

    /* Field border */
    DrawRectangleLines(x - 52, y - 5, fieldW + 104, fieldH + 10, (Color){100, 110, 100, 255});

    (void)game;
}

/* Draw stadium structure around field */
static void DrawStadium(void) {
    int fieldW = GRID_WIDTH * CELL_SIZE;
    int fieldH = GRID_HEIGHT * CELL_SIZE;
    int x = FIELD_OFFSET_X;
    int y = FIELD_OFFSET_Y;

    /* Upper stands */
    DrawCrowdSection(x - 60, y - 80, fieldW + 120, 70, 12345);

    /* Lower stands - left */
    DrawCrowdSection(20, y - 20, x - 80, fieldH + 40, 67890);

    /* Lower stands - right */
    DrawCrowdSection(x + fieldW + 60, y - 20, 800 - (x + fieldW + 60) - 20, fieldH + 40, 24680);

    /* Stadium lights */
    DrawStadiumLight(80, y - 60, true);
    DrawStadiumLight(200, y - 95, true);
    DrawStadiumLight(350, y - 95, true);
    DrawStadiumLight(500, y - 95, true);
    DrawStadiumLight(650, y - 95, true);
    DrawStadiumLight(720, y - 60, true);

    /* Stadium frame/structure */
    DrawRectangle(0, 0, 800, 12, (Color){40, 45, 42, 255});
    DrawRectangle(0, 0, 15, 600, (Color){40, 45, 42, 255});
    DrawRectangle(785, 0, 15, 600, (Color){40, 45, 42, 255});
}

/* Draw all players on the field */
static void DrawPlayers(const GameState *game, bool blinkOn) {
    int i;

    /* Draw defenders */
    for (i = 0; i < game->numDefenders; i++) {
        if (!game->defenders[i].active) continue;

        bool visible = true;
        if (game->defenders[i].blinking) {
            visible = blinkOn;
        }

        DrawLED(game->defenders[i].x, game->defenders[i].y,
               game->defenders[i].bright, visible);
    }

    /* Draw blockers */
    for (i = 0; i < MAX_BLOCKERS; i++) {
        if (!game->blockers[i].active) continue;
        DrawLED(game->blockers[i].x, game->blockers[i].y,
               game->blockers[i].bright, true);
    }

    /* Draw receiver */
    if (game->receiver.active) {
        bool visible = !game->receiver.blinking || blinkOn;
        DrawLED(game->receiver.x, game->receiver.y, game->receiver.bright, visible);
    }

    /* Draw ball carrier */
    if (game->ballCarrier.active) {
        bool visible = !game->ballCarrier.blinking || blinkOn;
        DrawLED(game->ballCarrier.x, game->ballCarrier.y,
               game->ballCarrier.bright, visible);
    }

    /* Draw pass in flight */
    if (game->passInFlight) {
        float t = 1.0f - (game->passFlightTimer / 0.3f);
        int startX = FIELD_OFFSET_X + game->ballCarrier.x * CELL_SIZE + CELL_SIZE / 2;
        int endX = FIELD_OFFSET_X + game->passTargetX * CELL_SIZE + CELL_SIZE / 2;
        int startY = FIELD_OFFSET_Y + game->ballCarrier.y * CELL_SIZE + CELL_SIZE / 2;
        int endY = FIELD_OFFSET_Y + game->passTargetY * CELL_SIZE + CELL_SIZE / 2;

        int ballX = startX + (int)((endX - startX) * t);
        int ballY = startY + (int)((endY - startY) * t);

        DrawCircle(ballX, ballY, 8, LED_GLOW_BRIGHT);
        DrawCircle(ballX, ballY, 5, LED_BRIGHT_RED);
    }
}

/* Draw game info panel */
static void DrawInfoPanel(const GameState *game) {
    int x = 20;
    int y = FIELD_OFFSET_Y + GRID_HEIGHT * CELL_SIZE + 15;

    /* Mode - left side */
    const char *modeText = (game->mode == MODE_MATTEL) ? "MATTEL '77" : "COLECO '78";
    DrawText(modeText, x, y, 16, UI_TEXT_PRIMARY);

    /* Difficulty - below mode */
    const char *diffText;
    if (game->mode == MODE_MATTEL) {
        diffText = (game->difficulty == DIFF_PRO2) ? "PRO 2" : "PRO 1";
    } else {
        diffText = (game->difficulty == DIFF_PRO2) ? "PRO" : "BEGINNER";
    }
    DrawText(diffText, x, y + 18, 14, UI_TEXT_SECONDARY);

    /* Formation - next to difficulty for Coleco */
    if (game->mode == MODE_COLECO) {
        const char *formText = (game->formation == FORMATION_PASS) ? "PASS" : "RUN";
        int diffWidth = MeasureText(diffText, 14);
        DrawText(formText, x + diffWidth + 15, y + 18, 14, UI_TEXT_ACCENT);
    }

    /* Field position - center */
    char fieldText[32];
    Game_GetFieldPosText(game, fieldText, sizeof(fieldText));

    int centerX = 400;
    char ballText[48];
    snprintf(ballText, sizeof(ballText), "BALL: %s", fieldText);
    int tw = MeasureText(ballText, 18);
    DrawText(ballText, centerX - tw/2 - 20, y + 8, 18, UI_TEXT_PRIMARY);

    /* Direction arrow */
    if (game->possession == TEAM_HOME) {
        DrawText(">>>", centerX + tw/2, y + 8, 20, UI_HIGHLIGHT);
    } else {
        DrawText("<<<", centerX - tw/2 - 50, y + 8, 20, UI_HIGHLIGHT);
    }
}

/* Draw prompt messages */
static void DrawPrompt(const GameState *game, bool blinkOn) {
    const char *msg = NULL;
    int y = FIELD_OFFSET_Y + GRID_HEIGHT * CELL_SIZE + 40;

    switch (game->phase) {
        case PHASE_TITLE:
            msg = "Press [S] STATUS or [C] SCORE to start";
            break;
        case PHASE_PRE_PLAY:
            msg = "Press [S] or [C] to set up next play";
            break;
        case PHASE_ARMED:
            msg = "Use ARROW KEYS to start play";
            break;
        case PHASE_QUARTER_END:
            msg = "END OF QUARTER - Press [S] or [C]";
            break;
        case PHASE_GAME_OVER:
            msg = "GAME OVER - Press [R] to restart";
            break;
        default:
            break;
    }

    if (msg) {
        int textWidth = MeasureText(msg, 18);
        Color msgColor = blinkOn ? UI_TEXT_PRIMARY : UI_TEXT_SECONDARY;
        DrawText(msg, 400 - textWidth / 2, y, 18, msgColor);
    }

    /* Play result - show above the prompt */
    if (game->phase == PHASE_PLAY_ENDED || game->phase == PHASE_PRE_PLAY) {
        const char *result = NULL;
        Color resultColor = UI_TEXT_SCORE;

        switch (game->lastResult) {
            case RESULT_TACKLE: result = "TACKLED!"; break;
            case RESULT_TOUCHDOWN: result = "TOUCHDOWN!"; resultColor = UI_TEXT_ACCENT; break;
            case RESULT_FIELD_GOAL: result = "FIELD GOAL!"; resultColor = UI_TEXT_ACCENT; break;
            case RESULT_MISSED_FG: result = "MISSED FG - TURNOVER"; break;
            case RESULT_TURNOVER_DOWNS: result = "TURNOVER ON DOWNS"; break;
            case RESULT_SAFETY: result = "SAFETY!"; break;
            case RESULT_INTERCEPTION: result = "INTERCEPTED!"; break;
            case RESULT_INCOMPLETE: result = "INCOMPLETE"; break;
            case RESULT_SACK: result = "SACKED!"; break;
            default: break;
        }

        if (result) {
            int textWidth = MeasureText(result, 24);
            DrawText(result, 400 - textWidth / 2, y + 22, 24, resultColor);
        }
    }
}

/* Draw controls help - compact single line at bottom */
static void DrawControls(void) {
    int y = 580;
    const char *controls = "[H] Help  [Arrows] Move  [S] Status  [C] Score  [K] Kick  [P] Pass  [M] Mode  [1/2] Diff  [R] Reset";
    int tw = MeasureText(controls, 12);
    DrawText(controls, 400 - tw/2, y, 12, (Color){120, 125, 115, 255});
}

/* Draw the help screen overlay */
static void DrawHelpScreen(const GameState *game) {
    /* Semi-transparent background */
    DrawRectangle(0, 0, 800, 600, (Color){0, 0, 0, 220});

    /* Help panel */
    int px = 50, py = 30, pw = 700, ph = 540;
    DrawRectangle(px, py, pw, ph, (Color){20, 25, 22, 255});
    DrawRectangleLines(px, py, pw, ph, (Color){100, 180, 120, 255});
    DrawRectangle(px + 2, py + 2, pw - 4, 40, (Color){40, 60, 45, 255});

    /* Title */
    DrawText("LED FOOTBALL - HELP", px + 20, py + 12, 24, UI_TEXT_ACCENT);
    DrawText("[H] to close", px + pw - 130, py + 15, 16, UI_TEXT_SECONDARY);

    int y = py + 55;
    int col1 = px + 20;
    int col2 = px + 400;

    /* How to Play section */
    DrawText("HOW TO PLAY", col1, y, 18, UI_HIGHLIGHT);
    y += 25;
    DrawText("1. Press [S] or [C] to set up each play", col1, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("2. Use ARROW KEYS to move your player", col1, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("3. Reach the right side for a TOUCHDOWN!", col1, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("4. Avoid the defenders (dim red dots)", col1, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("5. Get 10 yards in 4 downs for a first down", col1, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("6. On 4th down, press [K] to kick", col1, y, 14, UI_TEXT_PRIMARY);

    /* Controls section */
    y += 35;
    DrawText("CONTROLS", col1, y, 18, UI_HIGHLIGHT);
    y += 25;
    DrawText("[Arrow Keys]", col1, y, 14, UI_TEXT_ACCENT);
    DrawText("Move your player", col1 + 120, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("[S] Status", col1, y, 14, UI_TEXT_ACCENT);
    DrawText("Show down/yards, arm next play", col1 + 120, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("[C] Score", col1, y, 14, UI_TEXT_ACCENT);
    DrawText("Show score/time, arm next play", col1 + 120, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("[K] Kick", col1, y, 14, UI_TEXT_ACCENT);
    DrawText("Kick on 4th down / Throw pass", col1 + 120, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("[P] Formation", col1, y, 14, UI_TEXT_ACCENT);
    DrawText("Toggle Run/Pass (Coleco only)", col1 + 120, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("[M] Mode", col1, y, 14, UI_TEXT_ACCENT);
    DrawText("Switch Mattel/Coleco (before play)", col1 + 120, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("[1] [2]", col1, y, 14, UI_TEXT_ACCENT);
    DrawText("Change difficulty level", col1 + 120, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("[R] Reset", col1, y, 14, UI_TEXT_ACCENT);
    DrawText("Restart the game", col1 + 120, y, 14, UI_TEXT_PRIMARY);

    /* Game Modes section - right column */
    y = py + 55;
    DrawText("GAME MODES", col2, y, 18, UI_HIGHLIGHT);

    y += 25;
    DrawText("MATTEL '77 (Classic)", col2, y, 16, UI_TEXT_ACCENT);
    y += 20;
    DrawText("- Simple running game", col2, y, 14, UI_TEXT_PRIMARY);
    y += 16;
    DrawText("- 1 runner vs 5 defenders", col2, y, 14, UI_TEXT_PRIMARY);
    y += 16;
    DrawText("- Run or kick on 4th down", col2, y, 14, UI_TEXT_PRIMARY);
    y += 16;
    DrawText("- PRO 1: Normal speed", col2, y, 14, UI_TEXT_SECONDARY);
    y += 16;
    DrawText("- PRO 2: Faster defenders", col2, y, 14, UI_TEXT_SECONDARY);

    y += 25;
    DrawText("COLECO '78 (Advanced)", col2, y, 16, UI_TEXT_ACCENT);
    y += 20;
    DrawText("- Run & Pass formations", col2, y, 14, UI_TEXT_PRIMARY);
    y += 16;
    DrawText("- RUN: 1 carrier + 2 blockers", col2, y, 14, UI_TEXT_PRIMARY);
    y += 16;
    DrawText("- PASS: Move receiver, press [K]", col2, y, 14, UI_TEXT_PRIMARY);
    y += 16;
    DrawText("- Blockers can eliminate defenders", col2, y, 14, UI_TEXT_PRIMARY);
    y += 16;
    DrawText("- BEGINNER: 6 defenders", col2, y, 14, UI_TEXT_SECONDARY);
    y += 16;
    DrawText("- PRO: 7 defenders, faster", col2, y, 14, UI_TEXT_SECONDARY);

    /* Scoring */
    y += 30;
    DrawText("SCORING", col2, y, 18, UI_HIGHLIGHT);
    y += 25;
    DrawText("Touchdown: 7 pts", col2, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("Field Goal: 3 pts", col2, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("Safety: 2 pts", col2, y, 14, UI_TEXT_PRIMARY);

    /* Tips */
    y += 30;
    DrawText("TIPS", col2, y, 18, UI_HIGHLIGHT);
    y += 25;
    DrawText("- Bright blinking dot = you", col2, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("- Dim dots = defenders", col2, y, 14, UI_TEXT_PRIMARY);
    y += 18;
    DrawText("- Move up/down to dodge!", col2, y, 14, UI_TEXT_PRIMARY);

    (void)game;
}

void Render_Game(const GameState *game) {
    bool blinkOn = game->blinkState;

    /* Dark stadium background */
    DrawRectangle(0, 0, 800, 600, STADIUM_DARK);

    /* Draw stadium structure */
    DrawStadium();

    /* Draw scoreboard */
    DrawScoreboard(game);

    /* Draw field */
    DrawField(game);

    /* Draw players */
    DrawPlayers(game, blinkOn);

    /* Draw info panel */
    DrawInfoPanel(game);

    /* Draw prompts */
    DrawPrompt(game, blinkOn);

    /* Draw controls */
    DrawControls();

    /* Draw help screen overlay if active */
    if (game->showHelp) {
        DrawHelpScreen(game);
    }
}
