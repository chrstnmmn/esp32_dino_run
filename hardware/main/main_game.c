#include "main_game.h"

#include <stdio.h>

#include "player.h"
#include "spawner.h"
#include "spike.h"
#include "bird.h"
#include "display.h"
#include "buzzer.h"

/* ==========================================================================
 * Gameplay module.
 *
 * Owns the Player instance and drives one tick of STATE_PLAYING: physics,
 * spawning, scoring, difficulty scaling, collision checks, and rendering.
 * main.c never touches Player/Spike/Bird directly anymore — it only calls
 * main_game_start() and main_game_update().
 * ========================================================================== */

static Player s_player;
static int s_last_difficulty;

void main_game_start(GameSession *session)
{
    session->score = 0;
    session->new_highscore_played = false;
    // session->highscore deliberately NOT reset here — see main_game.h.

    s_last_difficulty = -1;

    player_init(&s_player);
    spawner_init();
}

static void update_score_and_difficulty(GameSession *session)
{
    Spike *spikes = spawner_get_spikes();
    for (int i = 0; i < MAX_SPIKES; i++)
    {
        if (spikes[i].active && !spikes[i].scored &&
            spikes[i].x + spikes[i].w < s_player.x)
        {
            spikes[i].scored = true;
            session->score++;
        }
    }

    Bird *birds = spawner_get_birds();
    for (int i = 0; i < MAX_BIRDS; i++)
    {
        if (birds[i].active && !birds[i].scored &&
            birds[i].x + birds[i].w < s_player.x)
        {
            birds[i].scored = true;
            session->score++;
        }
    }

    int difficulty = session->score / 5;
    if (difficulty != s_last_difficulty)
    {
        spawner_set_difficulty(difficulty);
        s_last_difficulty = difficulty;
        printf("Score: %d, Difficulty: %d\n", session->score, difficulty);
    }

    if (session->score > session->highscore)
    {
        session->highscore = session->score;
        if (!session->new_highscore_played)
        {
            buzzer_play_highscore();
            session->new_highscore_played = true;
        }
    }
}

static bool check_collisions(void)
{
    Spike *spikes = spawner_get_spikes();
    for (int i = 0; i < MAX_SPIKES; i++)
    {
        if (spikes[i].active && spike_check_collision(&spikes[i], &s_player))
        {
            printf("\n>>> FATAL HIT! Player hit Spike [%d] <<<\n", i);
            return true;
        }
    }

    Bird *birds = spawner_get_birds();
    for (int i = 0; i < MAX_BIRDS; i++)
    {
        if (birds[i].active && bird_check_collision(&birds[i], &s_player))
        {
            printf("\n>>> FATAL HIT! Player hit Bird [%d] <<<\n", i);
            return true;
        }
    }

    return false;
}

bool main_game_update(u8g2_t *u8g2, GameSession *session, bool jump_pressed, bool crouch_pressed)
{
    player_update(&s_player, jump_pressed, crouch_pressed);
    if (s_player.just_jumped)
    {
        buzzer_play_jump();
    }

    spawner_update();

    update_score_and_difficulty(session);

    bool hit = check_collisions();
    if (hit)
    {
        buzzer_play_death();
        printf("Game Over! Final Score: %d\n", session->score);
    }

    display_render_frame(u8g2,
                          s_player.x, s_player.y - s_player.h, s_player.w, s_player.h,
                          spawner_get_spikes(), MAX_SPIKES,
                          spawner_get_birds(), MAX_BIRDS,
                          session->score, session->new_highscore_played);

    return hit;
}