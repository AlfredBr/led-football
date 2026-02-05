/*
 * game.c - Game logic implementation for LED Football
 */

#include "game.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

/* Clock speed: quarters are 15 "minutes" but run faster than real time */
#define CLOCK_SPEED 0.25f       /* Clock minutes per real second during play */
#define QUARTER_MINUTES 15.0f

/* Defender movement intervals (seconds between moves) */
#define DEF_MOVE_INTERVAL_PRO1 0.5f
#define DEF_MOVE_INTERVAL_PRO2 0.33f
#define DEF_MOVE_INTERVAL_COLECO_BEG 0.55f
#define DEF_MOVE_INTERVAL_COLECO_PRO 0.38f

/* Timing constants */
#define BLINK_INTERVAL 0.0625f  /* ~16Hz toggle = 8Hz full cycle */
#define PLAY_END_DELAY 1.5f     /* Seconds to show tackle spot */
#define PASS_FLIGHT_TIME 0.3f   /* Seconds for pass to reach target */

/* Simple xorshift RNG for determinism */
static uint32_t Rng_Next(uint32_t *state) {
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

/* Random int in range [0, max) */
static int Rng_Range(uint32_t *state, int max) {
    if (max <= 0) return 0;
    return (int)(Rng_Next(state) % (uint32_t)max);
}

/* Random bool with given probability (0-100) */
static bool Rng_Chance(uint32_t *state, int percent) {
    return Rng_Range(state, 100) < percent;
}

/* Clamp value to range */
static int Clamp(int val, int min, int max) {
    if (val < min) return min;
    if (val > max) return max;
    return val;
}

/* Initialize players for a new play */
static void SetupPlay(GameState *game) {
    int i;

    /* Ball carrier starts at left side of grid, centered vertically */
    game->ballCarrier.x = 1;
    game->ballCarrier.y = GRID_HEIGHT / 2;
    game->ballCarrier.active = true;
    game->ballCarrier.bright = true;
    game->ballCarrier.blinking = true;

    game->yardsMovedThisPlay = 0;
    game->traversals = 0;
    game->passThrown = false;
    game->passInFlight = false;

    if (game->mode == MODE_MATTEL) {
        /* Mattel: 5 defenders, no blockers */
        game->numDefenders = 5;

        /* Blockers inactive */
        for (i = 0; i < MAX_BLOCKERS; i++) {
            game->blockers[i].active = false;
        }

        /* Spread defenders across right side of field */
        for (i = 0; i < game->numDefenders; i++) {
            game->defenders[i].x = GRID_WIDTH - 3 + Rng_Range(&game->rngState, 3);
            game->defenders[i].y = Rng_Range(&game->rngState, GRID_HEIGHT);
            game->defenders[i].active = true;
            game->defenders[i].bright = false;
            game->defenders[i].blinking = false;
        }

        game->receiver.active = false;

    } else {
        /* Coleco mode */
        game->numDefenders = (game->difficulty == DIFF_PRO2) ? 7 : 6;

        if (game->formation == FORMATION_RUN) {
            /* Two blockers beside ball carrier */
            game->blockers[0].x = game->ballCarrier.x;
            game->blockers[0].y = Clamp(game->ballCarrier.y - 1, 0, GRID_HEIGHT - 1);
            game->blockers[0].active = true;
            game->blockers[0].bright = true;
            game->blockers[0].blinking = false;

            game->blockers[1].x = game->ballCarrier.x;
            game->blockers[1].y = Clamp(game->ballCarrier.y + 1, 0, GRID_HEIGHT - 1);
            game->blockers[1].active = true;
            game->blockers[1].bright = true;
            game->blockers[1].blinking = false;

            game->receiver.active = false;

        } else {
            /* Pass formation: receiver on right, QB (ball carrier) on left */
            game->blockers[0].active = false;
            game->blockers[1].active = false;

            game->receiver.x = GRID_WIDTH - 4;
            game->receiver.y = GRID_HEIGHT / 2;
            game->receiver.active = true;
            game->receiver.bright = true;
            game->receiver.blinking = true;  /* Receiver blinks when controllable */
        }

        /* Spread defenders */
        for (i = 0; i < game->numDefenders; i++) {
            game->defenders[i].x = GRID_WIDTH / 2 + 2 + Rng_Range(&game->rngState, 4);
            game->defenders[i].y = Rng_Range(&game->rngState, GRID_HEIGHT);
            game->defenders[i].active = true;
            game->defenders[i].bright = false;
            game->defenders[i].blinking = false;
        }

        /* In pass formation, mark two defenders as pass defenders (can intercept) */
        /* They're just regular defenders but positioned deeper */
        if (game->formation == FORMATION_PASS && game->numDefenders >= 2) {
            game->defenders[0].x = GRID_WIDTH - 2;
            game->defenders[0].y = 1;
            game->defenders[1].x = GRID_WIDTH - 2;
            game->defenders[1].y = GRID_HEIGHT - 2;
        }
    }

    game->playStartPos = game->fieldPosition;
    game->defenderMoveTimer = 0.0f;
}

/* Start a new drive */
static void StartDrive(GameState *game, Team team, int fieldPos) {
    game->possession = team;
    game->fieldPosition = fieldPos;
    game->down = 1;
    game->yardsToGo = 10;
    game->driveStartPos = fieldPos;
    game->formation = FORMATION_RUN;
}

void Game_Init(GameState *game) {
    memset(game, 0, sizeof(GameState));

    game->mode = MODE_MATTEL;
    game->difficulty = DIFF_PRO1;
    game->phase = PHASE_TITLE;
    game->displayMode = DISPLAY_STATUS;

    /* Seed RNG with current time for variety between games */
    game->rngState = (uint32_t)time(NULL) ^ 0x12345678;

    Game_Reset(game);
}

void Game_Reset(GameState *game) {
    game->phase = PHASE_ARMED;
    game->displayMode = DISPLAY_STATUS;

    game->scoreHome = 0;
    game->scoreVisitor = 0;
    game->quarter = 1;
    game->gameClock = QUARTER_MINUTES;

    /* Home starts with ball at own 20 */
    StartDrive(game, TEAM_HOME, 20);

    game->blinkTimer = 0.0f;
    game->blinkState = true;
    game->playEndTimer = 0.0f;
    game->lastResult = RESULT_NONE;
    game->showMessage = false;

    SetupPlay(game);
}

/* Calculate yardage gained based on Coleco rules */
static int CalculateYardage(GameState *game) {
    int baseYards = 0;

    if (game->mode == MODE_MATTEL) {
        /* Mattel: simple 1 yard per cell moved */
        return game->ballCarrier.x - 1;  /* Started at x=1 */
    }

    /* Coleco yardage rules:
     * - Must move at least 3 yards for positive gain
     * - First full traversal = 6 yards
     * - Each additional traversal = 9 yards
     */
    int cellsMoved = game->yardsMovedThisPlay;

    if (cellsMoved == 0) {
        return -2;  /* Tackled immediately = 2 yard loss */
    } else if (cellsMoved == 1) {
        return -1;  /* One cell = 1 yard loss */
    } else if (cellsMoved == 2) {
        return 0;   /* Two cells = no gain */
    }

    /* 3+ cells moved */
    baseYards = game->traversals * 9;
    if (game->traversals == 0) {
        baseYards = cellsMoved;  /* Partial first traversal */
    } else if (game->traversals == 1) {
        baseYards = 6 + (cellsMoved - GRID_WIDTH);  /* First full + extra */
    }

    return baseYards;
}

/* Move defender toward target using Manhattan distance with randomness */
static void MoveDefender(GameState *game, Player *def, int targetX, int targetY) {
    if (!def->active) return;

    int dx = targetX - def->x;
    int dy = targetY - def->y;

    /* Choose between horizontal and vertical movement */
    /* If both are valid moves, randomly pick one */
    bool canMoveX = (dx != 0);
    bool canMoveY = (dy != 0);

    if (canMoveX && canMoveY) {
        /* Both valid - choose randomly, but slightly favor closing distance */
        if (Rng_Chance(&game->rngState, 50)) {
            /* Move X */
            def->x += (dx > 0) ? 1 : -1;
        } else {
            /* Move Y */
            def->y += (dy > 0) ? 1 : -1;
        }
    } else if (canMoveX) {
        def->x += (dx > 0) ? 1 : -1;
    } else if (canMoveY) {
        def->y += (dy > 0) ? 1 : -1;
    }

    /* Small chance to make a "mistake" - move perpendicular */
    if (Rng_Chance(&game->rngState, 15)) {
        int perpDir = Rng_Chance(&game->rngState, 50) ? 1 : -1;
        if (Rng_Chance(&game->rngState, 50) && def->y + perpDir >= 0 && def->y + perpDir < GRID_HEIGHT) {
            def->y += perpDir;
        }
    }

    /* Clamp to grid */
    def->x = Clamp(def->x, 0, GRID_WIDTH - 1);
    def->y = Clamp(def->y, 0, GRID_HEIGHT - 1);
}

/* Check for collisions and return play result */
static PlayResult CheckCollisions(GameState *game) {
    int i;

    /* Check defender vs ball carrier */
    for (i = 0; i < game->numDefenders; i++) {
        if (!game->defenders[i].active) continue;

        if (game->defenders[i].x == game->ballCarrier.x &&
            game->defenders[i].y == game->ballCarrier.y) {
            /* Tackle! Make defender blink to show tackle spot */
            game->defenders[i].blinking = true;
            game->ballCarrier.blinking = false;
            return RESULT_TACKLE;
        }
    }

    /* Coleco: check blocker collisions */
    if (game->mode == MODE_COLECO && game->formation == FORMATION_RUN) {
        for (i = 0; i < MAX_BLOCKERS; i++) {
            if (!game->blockers[i].active) continue;

            for (int j = 0; j < game->numDefenders; j++) {
                if (!game->defenders[j].active) continue;

                if (game->blockers[i].x == game->defenders[j].x &&
                    game->blockers[i].y == game->defenders[j].y) {
                    /* Blocker and defender eliminate each other */
                    game->blockers[i].active = false;
                    game->defenders[j].active = false;
                }
            }
        }
    }

    /* Check for touchdown */
    if (game->possession == TEAM_HOME && game->ballCarrier.x >= GRID_WIDTH - 1) {
        /* Reached right edge - check if enough yards for TD */
        int newFieldPos = game->fieldPosition + game->yardsMovedThisPlay;
        if (newFieldPos >= 100) {
            return RESULT_TOUCHDOWN;
        }
        /* Otherwise, wrap around for another traversal */
        game->ballCarrier.x = 0;
        game->traversals++;
    }

    if (game->possession == TEAM_VISITOR && game->ballCarrier.x <= 0) {
        int newFieldPos = game->fieldPosition - game->yardsMovedThisPlay;
        if (newFieldPos <= 0) {
            return RESULT_TOUCHDOWN;
        }
        game->ballCarrier.x = GRID_WIDTH - 1;
        game->traversals++;
    }

    return RESULT_NONE;
}

/* Process kick attempt */
static PlayResult ProcessKick(GameState *game) {
    int distToGoal;
    int kickDistance;
    int fgChance;

    if (game->possession == TEAM_HOME) {
        distToGoal = 100 - game->fieldPosition;
    } else {
        distToGoal = game->fieldPosition;
    }

    /* Generate kick distance 1-65 yards */
    kickDistance = 1 + Rng_Range(&game->rngState, 65);

    /* FG chance based on distance */
    /* Roughly: inside 30 yards = good chance, 30-50 = medium, 50+ = unlikely */
    if (distToGoal <= 30) {
        fgChance = 80;
    } else if (distToGoal <= 40) {
        fgChance = 60;
    } else if (distToGoal <= 50) {
        fgChance = 35;
    } else {
        fgChance = 10;
    }

    if (Rng_Chance(&game->rngState, fgChance)) {
        return RESULT_FIELD_GOAL;
    } else {
        /* Missed FG becomes punt/turnover */
        return RESULT_MISSED_FG;
    }
}

/* Handle pass attempt in Coleco mode */
static PlayResult ProcessPassThrow(GameState *game) {
    if (game->mode != MODE_COLECO || game->formation != FORMATION_PASS) {
        return RESULT_NONE;
    }

    game->passThrown = true;
    game->passInFlight = true;
    game->passFlightTimer = PASS_FLIGHT_TIME;
    game->passTargetX = game->receiver.x;
    game->passTargetY = game->receiver.y;

    /* Receiver stops blinking during pass flight */
    game->receiver.blinking = false;
    game->ballCarrier.blinking = false;

    return RESULT_NONE;  /* Result determined when pass arrives */
}

/* Check pass completion */
static PlayResult CheckPassResult(GameState *game) {
    bool caught = false;
    bool intercepted = false;
    int i;

    /* Check if receiver is at target location */
    if (game->receiver.x == game->passTargetX &&
        game->receiver.y == game->passTargetY) {
        caught = true;
    }

    /* Check if any defender (pass defender) is at target to intercept */
    for (i = 0; i < game->numDefenders; i++) {
        if (!game->defenders[i].active) continue;

        if (game->defenders[i].x == game->passTargetX &&
            game->defenders[i].y == game->passTargetY) {
            /* Defender at target - could be interception */
            if (Rng_Chance(&game->rngState, 60)) {
                intercepted = true;
                break;
            }
        }
    }

    /* Interception takes priority */
    if (intercepted) {
        return RESULT_INTERCEPTION;
    }

    if (caught) {
        /* Calculate yards gained from receiver position */
        if (game->possession == TEAM_HOME) {
            game->yardsMovedThisPlay = game->receiver.x * 2;  /* Approximate */
        } else {
            game->yardsMovedThisPlay = (GRID_WIDTH - 1 - game->receiver.x) * 2;
        }
        return RESULT_FIRST_DOWN;  /* Completion handled like first down */
    }

    return RESULT_INCOMPLETE;
}

/* Apply play result and update game state */
static void ApplyPlayResult(GameState *game, PlayResult result) {
    int yardsGained;
    int newFieldPos;

    game->lastResult = result;

    switch (result) {
        case RESULT_TACKLE:
            yardsGained = CalculateYardage(game);

            if (game->possession == TEAM_HOME) {
                newFieldPos = game->playStartPos + yardsGained;
            } else {
                newFieldPos = game->playStartPos - yardsGained;
            }

            /* Clamp field position */
            newFieldPos = Clamp(newFieldPos, 0, 100);

            /* Check for safety */
            if ((game->possession == TEAM_HOME && newFieldPos <= 0) ||
                (game->possession == TEAM_VISITOR && newFieldPos >= 100)) {
                game->lastResult = RESULT_SAFETY;
                if (game->possession == TEAM_HOME) {
                    game->scoreVisitor += 2;
                } else {
                    game->scoreHome += 2;
                }
                /* Safety results in kick to other team */
                StartDrive(game, (game->possession == TEAM_HOME) ? TEAM_VISITOR : TEAM_HOME,
                          (game->possession == TEAM_HOME) ? 20 : 80);
                break;
            }

            game->fieldPosition = newFieldPos;

            /* Check for first down */
            int actualYards = (game->possession == TEAM_HOME) ?
                             (newFieldPos - game->playStartPos) :
                             (game->playStartPos - newFieldPos);

            if (actualYards >= game->yardsToGo) {
                game->down = 1;
                game->yardsToGo = 10;
                game->driveStartPos = newFieldPos;
            } else {
                game->yardsToGo -= actualYards;
                if (game->yardsToGo < 1) game->yardsToGo = 1;
                game->down++;

                /* Check for turnover on downs */
                if (game->down > 4) {
                    game->lastResult = RESULT_TURNOVER_DOWNS;
                    StartDrive(game, (game->possession == TEAM_HOME) ? TEAM_VISITOR : TEAM_HOME,
                              100 - newFieldPos);
                }
            }
            break;

        case RESULT_TOUCHDOWN:
            if (game->possession == TEAM_HOME) {
                game->scoreHome += 7;
                /* Visitor gets ball at their 20 */
                StartDrive(game, TEAM_VISITOR, 80);
            } else {
                game->scoreVisitor += 7;
                StartDrive(game, TEAM_HOME, 20);
            }
            break;

        case RESULT_FIELD_GOAL:
            if (game->possession == TEAM_HOME) {
                game->scoreHome += 3;
                StartDrive(game, TEAM_VISITOR, 80);
            } else {
                game->scoreVisitor += 3;
                StartDrive(game, TEAM_HOME, 20);
            }
            break;

        case RESULT_MISSED_FG:
        case RESULT_PUNT:
            /* Turnover - opponent gets ball */
            {
                int kickDist = 30 + Rng_Range(&game->rngState, 30);
                if (game->possession == TEAM_HOME) {
                    newFieldPos = game->fieldPosition + kickDist;
                    if (newFieldPos > 100) newFieldPos = 80;  /* Touchback */
                    StartDrive(game, TEAM_VISITOR, 100 - newFieldPos);
                } else {
                    newFieldPos = game->fieldPosition - kickDist;
                    if (newFieldPos < 0) newFieldPos = 20;  /* Touchback */
                    StartDrive(game, TEAM_HOME, newFieldPos);
                }
            }
            break;

        case RESULT_INTERCEPTION:
            /* Turnover at interception spot */
            if (game->possession == TEAM_HOME) {
                int intPos = game->fieldPosition + game->passTargetX * 2;
                StartDrive(game, TEAM_VISITOR, 100 - Clamp(intPos, 0, 100));
            } else {
                int intPos = game->fieldPosition - (GRID_WIDTH - game->passTargetX) * 2;
                StartDrive(game, TEAM_HOME, Clamp(intPos, 0, 100));
            }
            break;

        case RESULT_INCOMPLETE:
        case RESULT_SACK:
            /* Loss of down, sack has yardage loss */
            if (result == RESULT_SACK) {
                if (game->possession == TEAM_HOME) {
                    game->fieldPosition = Clamp(game->fieldPosition - 2, 0, 100);
                } else {
                    game->fieldPosition = Clamp(game->fieldPosition + 2, 0, 100);
                }
            }
            game->down++;
            if (game->down > 4) {
                game->lastResult = RESULT_TURNOVER_DOWNS;
                StartDrive(game, (game->possession == TEAM_HOME) ? TEAM_VISITOR : TEAM_HOME,
                          100 - game->fieldPosition);
            }
            break;

        default:
            break;
    }
}

/* Get sound for play result */
static SoundEvent GetResultSound(PlayResult result) {
    switch (result) {
        case RESULT_TACKLE:
        case RESULT_SACK:
            return SOUND_WHISTLE_DOUBLE;
        case RESULT_TOUCHDOWN:
            return SOUND_TOUCHDOWN;
        case RESULT_FIELD_GOAL:
            return SOUND_FIELD_GOAL;
        case RESULT_TURNOVER_DOWNS:
        case RESULT_MISSED_FG:
        case RESULT_INTERCEPTION:
            return SOUND_WHISTLE_TRIPLE;
        case RESULT_INCOMPLETE:
            return SOUND_WHISTLE_DOUBLE;
        case RESULT_SAFETY:
            return SOUND_WHISTLE_TRIPLE;
        case RESULT_FIRST_DOWN:
            return SOUND_WHISTLE_SINGLE;
        default:
            return SOUND_NONE;
    }
}

SoundEvent Game_Update(GameState *game, const GameInput *input, float dt) {
    SoundEvent sound = SOUND_NONE;
    int i;

    /* Update blink timer */
    game->blinkTimer += dt;
    if (game->blinkTimer >= BLINK_INTERVAL) {
        game->blinkTimer = 0.0f;
        game->blinkState = !game->blinkState;
    }

    /* Handle global inputs */
    if (input->help) {
        game->showHelp = !game->showHelp;
        return SOUND_BLIP;
    }

    /* If help is showing, don't process other inputs */
    if (game->showHelp) {
        return SOUND_NONE;
    }

    if (input->reset) {
        Game_Reset(game);
        return SOUND_WHISTLE_SINGLE;
    }

    if (input->modeToggle && (game->phase == PHASE_TITLE || game->phase == PHASE_ARMED)) {
        game->mode = (game->mode == MODE_MATTEL) ? MODE_COLECO : MODE_MATTEL;
        Game_Reset(game);
        return SOUND_BLIP;
    }

    if (input->diff1) {
        game->difficulty = DIFF_PRO1;
        return SOUND_BLIP;
    }
    if (input->diff2) {
        game->difficulty = DIFF_PRO2;
        return SOUND_BLIP;
    }

    /* Phase-specific logic */
    switch (game->phase) {
        case PHASE_TITLE:
            if (input->status || input->score) {
                game->phase = PHASE_ARMED;
                game->displayMode = input->status ? DISPLAY_STATUS : DISPLAY_SCORE;
            }
            break;

        case PHASE_PRE_PLAY:
            /* Must press ST or SC to arm next play */
            if (input->status) {
                game->displayMode = DISPLAY_STATUS;
                game->phase = PHASE_ARMED;
                SetupPlay(game);
                return SOUND_BLIP;
            }
            if (input->score) {
                game->displayMode = DISPLAY_SCORE;
                game->phase = PHASE_ARMED;
                SetupPlay(game);
                return SOUND_BLIP;
            }
            break;

        case PHASE_ARMED:
            /* Toggle formation in Coleco mode */
            if (input->pass && game->mode == MODE_COLECO) {
                game->formation = (game->formation == FORMATION_RUN) ?
                                 FORMATION_PASS : FORMATION_RUN;
                SetupPlay(game);
                return SOUND_BLIP;
            }

            /* Any movement starts the play */
            if (input->up || input->down || input->left || input->right) {
                game->phase = PHASE_IN_PLAY;
                sound = SOUND_WHISTLE_SINGLE;
                /* Fall through to handle the movement */
            } else {
                break;
            }
            /* FALLTHROUGH */

        case PHASE_IN_PLAY:
            /* Handle pass in flight */
            if (game->passInFlight) {
                game->passFlightTimer -= dt;
                if (game->passFlightTimer <= 0) {
                    game->passInFlight = false;
                    PlayResult result = CheckPassResult(game);
                    ApplyPlayResult(game, result);
                    game->phase = PHASE_PLAY_ENDED;
                    game->playEndTimer = PLAY_END_DELAY;
                    return GetResultSound(result);
                }

                /* During pass flight, receiver can still move */
                if (input->up && game->receiver.y > 0) {
                    game->receiver.y--;
                    sound = SOUND_BLIP;
                }
                if (input->down && game->receiver.y < GRID_HEIGHT - 1) {
                    game->receiver.y++;
                    sound = SOUND_BLIP;
                }
                if (input->left && game->receiver.x > 0) {
                    game->receiver.x--;
                    sound = SOUND_BLIP;
                }
                if (input->right && game->receiver.x < GRID_WIDTH - 1) {
                    game->receiver.x++;
                    sound = SOUND_BLIP;
                }

                return sound;
            }

            /* Kick/pass input */
            if (input->kick) {
                if (game->mode == MODE_COLECO && game->formation == FORMATION_PASS && !game->passThrown) {
                    ProcessPassThrow(game);
                    return SOUND_BLIP;
                } else if (game->down == 4) {
                    PlayResult result = ProcessKick(game);
                    ApplyPlayResult(game, result);
                    game->phase = PHASE_PLAY_ENDED;
                    game->playEndTimer = PLAY_END_DELAY;
                    return GetResultSound(result);
                }
            }

            /* Player movement */
            {
                int dx = 0, dy = 0;
                if (input->up) dy = -1;
                if (input->down) dy = 1;
                if (input->left) dx = -1;
                if (input->right) dx = 1;

                if (dx != 0 || dy != 0) {
                    if (game->mode == MODE_COLECO && game->formation == FORMATION_PASS) {
                        /* Move receiver in pass formation */
                        int newX = Clamp(game->receiver.x + dx, 0, GRID_WIDTH - 1);
                        int newY = Clamp(game->receiver.y + dy, 0, GRID_HEIGHT - 1);
                        if (newX != game->receiver.x || newY != game->receiver.y) {
                            game->receiver.x = newX;
                            game->receiver.y = newY;
                            sound = SOUND_BLIP;
                        }
                    } else {
                        /* Move ball carrier (and blockers in tandem) */
                        int newX = Clamp(game->ballCarrier.x + dx, 0, GRID_WIDTH - 1);
                        int newY = Clamp(game->ballCarrier.y + dy, 0, GRID_HEIGHT - 1);

                        if (newX != game->ballCarrier.x || newY != game->ballCarrier.y) {
                            int moveX = newX - game->ballCarrier.x;
                            int moveY = newY - game->ballCarrier.y;

                            game->ballCarrier.x = newX;
                            game->ballCarrier.y = newY;

                            /* Track forward progress */
                            if ((game->possession == TEAM_HOME && moveX > 0) ||
                                (game->possession == TEAM_VISITOR && moveX < 0)) {
                                game->yardsMovedThisPlay++;
                            }

                            /* Move blockers in tandem */
                            for (i = 0; i < MAX_BLOCKERS; i++) {
                                if (game->blockers[i].active) {
                                    game->blockers[i].x = Clamp(game->blockers[i].x + moveX, 0, GRID_WIDTH - 1);
                                    game->blockers[i].y = Clamp(game->blockers[i].y + moveY, 0, GRID_HEIGHT - 1);
                                }
                            }

                            sound = SOUND_BLIP;
                        }
                    }
                }
            }

            /* Update game clock */
            game->gameClock -= dt * CLOCK_SPEED;
            if (game->gameClock <= 0) {
                game->gameClock = 0;
                game->phase = PHASE_QUARTER_END;
                return SOUND_WHISTLE_TRIPLE;
            }

            /* Move defenders */
            {
                float interval;
                if (game->mode == MODE_MATTEL) {
                    interval = (game->difficulty == DIFF_PRO2) ?
                              DEF_MOVE_INTERVAL_PRO2 : DEF_MOVE_INTERVAL_PRO1;
                } else {
                    interval = (game->difficulty == DIFF_PRO2) ?
                              DEF_MOVE_INTERVAL_COLECO_PRO : DEF_MOVE_INTERVAL_COLECO_BEG;
                }

                game->defenderMoveTimer += dt;
                if (game->defenderMoveTimer >= interval) {
                    game->defenderMoveTimer = 0.0f;

                    /* Determine target - ball carrier or receiver */
                    int targetX = game->ballCarrier.x;
                    int targetY = game->ballCarrier.y;

                    if (game->mode == MODE_COLECO && game->formation == FORMATION_PASS) {
                        /* Some defenders go for QB, some for receiver */
                        for (i = 0; i < game->numDefenders; i++) {
                            if (!game->defenders[i].active) continue;

                            /* First two go for receiver, rest for QB */
                            if (i < 2 && game->receiver.active) {
                                MoveDefender(game, &game->defenders[i],
                                           game->receiver.x, game->receiver.y);
                            } else {
                                MoveDefender(game, &game->defenders[i], targetX, targetY);
                            }
                        }
                    } else {
                        for (i = 0; i < game->numDefenders; i++) {
                            MoveDefender(game, &game->defenders[i], targetX, targetY);
                        }
                    }
                }
            }

            /* Check collisions */
            {
                PlayResult result = CheckCollisions(game);
                if (result != RESULT_NONE) {
                    ApplyPlayResult(game, result);
                    game->phase = PHASE_PLAY_ENDED;
                    game->playEndTimer = PLAY_END_DELAY;
                    return GetResultSound(result);
                }
            }

            /* Check for sack in pass formation */
            if (game->mode == MODE_COLECO && game->formation == FORMATION_PASS && !game->passThrown) {
                for (i = 0; i < game->numDefenders; i++) {
                    if (!game->defenders[i].active) continue;

                    if (game->defenders[i].x == game->ballCarrier.x &&
                        game->defenders[i].y == game->ballCarrier.y) {
                        ApplyPlayResult(game, RESULT_SACK);
                        game->phase = PHASE_PLAY_ENDED;
                        game->playEndTimer = PLAY_END_DELAY;
                        return SOUND_WHISTLE_DOUBLE;
                    }
                }
            }

            break;

        case PHASE_PLAY_ENDED:
            game->playEndTimer -= dt;
            if (game->playEndTimer <= 0) {
                game->phase = PHASE_PRE_PLAY;
            }
            break;

        case PHASE_QUARTER_END:
            if (input->status || input->score) {
                game->quarter++;
                if (game->quarter > 4) {
                    game->phase = PHASE_GAME_OVER;
                } else {
                    game->gameClock = QUARTER_MINUTES;
                    /* At halftime (start of Q3), visitor gets ball */
                    if (game->quarter == 3) {
                        StartDrive(game, TEAM_VISITOR, 80);
                    }
                    game->phase = PHASE_ARMED;
                    SetupPlay(game);
                }
                game->displayMode = input->status ? DISPLAY_STATUS : DISPLAY_SCORE;
                return SOUND_WHISTLE_SINGLE;
            }
            break;

        case PHASE_GAME_OVER:
            if (input->reset) {
                Game_Reset(game);
                return SOUND_WHISTLE_SINGLE;
            }
            break;
    }

    return sound;
}

void Game_GetFieldPosText(const GameState *game, char *buf, int bufSize) {
    int pos;
    const char *side;

    if (game->fieldPosition <= 50) {
        pos = game->fieldPosition;
        side = "HOME";
    } else {
        pos = 100 - game->fieldPosition;
        side = "VISITOR";
    }

    snprintf(buf, bufSize, "%s %d", side, pos);
}
