/*
 * sound.h - Simple tone generation for LED Football
 */

#ifndef SOUND_H
#define SOUND_H

#include "game.h"

/* Initialize sound system */
void Sound_Init(void);

/* Play a sound event */
void Sound_Play(SoundEvent event);

/* Clean up sound resources */
void Sound_Cleanup(void);

#endif /* SOUND_H */
