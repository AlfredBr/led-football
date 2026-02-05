/*
 * render.h - LED-style rendering for LED Football
 */

#ifndef RENDER_H
#define RENDER_H

#include "game.h"

/* Initialize rendering resources */
void Render_Init(void);

/* Render the complete game state */
void Render_Game(const GameState *game);

#endif /* RENDER_H */
