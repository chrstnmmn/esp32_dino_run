#ifndef MAIN_GAME_H
#define MAIN_GAME_H

#include <stdbool.h>
#include "u8g2.h"

/* Tracks score/highscore for the current run. main.c owns the instance
 * (so highscore survives across restarts) and passes a pointer in. */
typedef struct
{
    int score;
    int highscore;
    bool new_highscore_played;
} GameSession;

/* Call once when transitioning TITLE/GAME_OVER -> PLAYING.
 * Resets the player + spawner + per-run score.
 * NOTE: session->highscore is intentionally left untouched so it
 * persists across runs — initialize it to 0 exactly once at startup. */
void main_game_start(GameSession *session);

/* Advances physics/spawner/score/collision by one tick and renders the frame.
 * Returns true if the player was hit this frame (caller should switch to
 * STATE_GAME_OVER). */
bool main_game_update(u8g2_t *u8g2, GameSession *session, bool jump_pressed, bool crouch_pressed);

#endif // MAIN_GAME_H