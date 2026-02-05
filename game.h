/*
 * game.h - Game logic and state management for LED Football
 */

#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stdint.h>

/*
 * Grid dimensions:
 * - GRID_WIDTH (12) represents yards toward end zone (horizontal)
 * - GRID_HEIGHT (5) represents sideline lanes (vertical)
 * - The display shows a 9-yard "window" of the 100-yard field
 */
#define GRID_WIDTH 12
#define GRID_HEIGHT 5

#define MAX_DEFENDERS 7
#define MAX_BLOCKERS 2

/* Game modes matching original handhelds */
typedef enum {
    MODE_MATTEL,    /* 1977 Mattel Football - run + kick only */
    MODE_COLECO     /* 1978 Coleco Electronic Quarterback - full passing game */
} GameMode;

/* Game phase state machine */
typedef enum {
    PHASE_TITLE,        /* Title screen / mode select */
    PHASE_PRE_PLAY,     /* After play ends, waiting for ST/SC */
    PHASE_ARMED,        /* ST/SC pressed, ready to start play */
    PHASE_IN_PLAY,      /* Active gameplay */
    PHASE_PLAY_ENDED,   /* Play just ended, showing tackle spot */
    PHASE_QUARTER_END,  /* Quarter ended, showing time 0.0 */
    PHASE_GAME_OVER     /* Game finished */
} GamePhase;

/* Display mode for top UI */
typedef enum {
    DISPLAY_STATUS,     /* DOWN / YARDS TO GO / FIELD POS */
    DISPLAY_SCORE       /* HOME / TIME / VISITOR */
} DisplayMode;

/* Team possession */
typedef enum {
    TEAM_HOME,
    TEAM_VISITOR
} Team;

/* Difficulty levels */
typedef enum {
    DIFF_PRO1,          /* Mattel: normal speed; Coleco: 6 defenders */
    DIFF_PRO2           /* Mattel: 50% faster; Coleco: 7 defenders, faster */
} Difficulty;

/* Formation type (Coleco mode only) */
typedef enum {
    FORMATION_RUN,      /* Ball carrier + 2 blockers */
    FORMATION_PASS      /* QB/BC + movable receiver */
} Formation;

/* Sound events triggered by game logic */
typedef enum {
    SOUND_NONE,
    SOUND_WHISTLE_SINGLE,   /* Play start */
    SOUND_WHISTLE_DOUBLE,   /* Tackle / incomplete */
    SOUND_WHISTLE_TRIPLE,   /* Turnover / missed FG */
    SOUND_TOUCHDOWN,        /* TD celebration (charge) */
    SOUND_FIELD_GOAL,       /* FG made */
    SOUND_BLIP              /* Movement feedback */
} SoundEvent;

/* Play result for state transitions */
typedef enum {
    RESULT_NONE,
    RESULT_TACKLE,
    RESULT_FIRST_DOWN,
    RESULT_TOUCHDOWN,
    RESULT_TURNOVER_DOWNS,
    RESULT_FIELD_GOAL,
    RESULT_MISSED_FG,
    RESULT_PUNT,
    RESULT_SAFETY,
    RESULT_INTERCEPTION,
    RESULT_INCOMPLETE,
    RESULT_SACK
} PlayResult;

/* Player entity on the grid */
typedef struct {
    int x;              /* 0 to GRID_WIDTH-1 (yards toward goal) */
    int y;              /* 0 to GRID_HEIGHT-1 (lane) */
    bool active;        /* Is this player in play? */
    bool bright;        /* Bright (true) or dim (false) LED */
    bool blinking;      /* Should blink at ~8Hz */
} Player;

/* Input from main loop */
typedef struct {
    bool up, down, left, right;
    bool status;        /* S key - show status, arm play */
    bool score;         /* C key - show score, arm play */
    bool kick;          /* K key - kick/pass */
    bool pass;          /* P key - toggle run/pass formation */
    bool diff1, diff2;  /* 1/2 keys - difficulty */
    bool modeToggle;    /* M key - toggle Mattel/Coleco */
    bool reset;         /* R key - reset game */
    bool help;          /* H key - toggle help screen */
} GameInput;

/* Complete game state */
typedef struct {
    /* Mode and settings */
    GameMode mode;
    Difficulty difficulty;
    GamePhase phase;
    DisplayMode displayMode;
    Formation formation;    /* Coleco only */

    /* Field state */
    Team possession;
    int fieldPosition;      /* 0-100: 0=home goal, 100=visitor goal */
    int down;               /* 1-4 */
    int yardsToGo;          /* Yards needed for first down */
    int driveStartPos;      /* Field position at start of drive */
    int playStartPos;       /* Field position at start of this play */

    /* Score and time */
    int scoreHome;
    int scoreVisitor;
    int quarter;            /* 1-4 */
    float gameClock;        /* Minutes remaining in quarter (15.0 down to 0.0) */

    /* Players */
    Player ballCarrier;
    Player blockers[MAX_BLOCKERS];
    Player receiver;        /* Coleco pass formation */
    Player defenders[MAX_DEFENDERS];
    int numDefenders;

    /* Coleco-specific tracking */
    int yardsMovedThisPlay; /* For the 3-yard minimum rule */
    int traversals;         /* Full grid traversals this play */
    bool passThrown;        /* Has pass been thrown? */
    bool passInFlight;      /* Is ball currently in air? */
    int passTargetX;        /* Where pass is heading */
    int passTargetY;

    /* Timing */
    float defenderMoveTimer;
    float blinkTimer;
    bool blinkState;
    float playEndTimer;     /* Delay after play ends */
    float passFlightTimer;  /* Pass travel time */

    /* Random seed for determinism */
    uint32_t rngState;

    /* UI state */
    PlayResult lastResult;
    bool showMessage;
    char message[64];
    float messageTimer;
    bool showHelp;      /* Help screen toggle */
} GameState;

/* Initialize a new game */
void Game_Init(GameState *game);

/* Reset game to initial state */
void Game_Reset(GameState *game);

/* Update game logic, returns sound event to play */
SoundEvent Game_Update(GameState *game, const GameInput *input, float dt);

/* Get current field position as text (e.g., "HOME 35" or "VISITOR 20") */
void Game_GetFieldPosText(const GameState *game, char *buf, int bufSize);

#endif /* GAME_H */
