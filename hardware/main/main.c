#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "u8g2.h"

#include "controls.h"
#include "display.h"
#include "player.h"
#include "spawner.h"
#include "game_over.h"
#include "buzzer.h"

void app_main(void)
{
    printf("Starting Spawner-based Game Engine...\n");

    controls_init();
    buzzer_init();

    u8g2_t u8g2;
    display_init(&u8g2);

    Player p1;
    player_init(&p1);

    spawner_init();

    bool game_over = false;
    int score = 0;
    int last_difficulty = -1;
    int highscore = 0;
    bool new_highscore_played = false;

    while (1)
    {
        bool jump = controls_is_jump_pressed();
        bool crouch = controls_is_crouch_pressed();

        if (game_over)
        {
            game_over_draw(&u8g2);
            if (jump || crouch)
            {
                game_over = false;
                score = 0;
                new_highscore_played = false;
                spawner_init();
                player_init(&p1);
                vTaskDelay(pdMS_TO_TICKS(300));
            }
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }

        player_update(&p1, jump, crouch);
        if (p1.just_jumped)
        {
            buzzer_play_jump();
        }
        spawner_update();

        // --- Score counting ---
        Spike *spikes = spawner_get_spikes();
        for (int i = 0; i < MAX_SPIKES; i++)
        {
            if (spikes[i].active && !spikes[i].scored)
            {
                // Check if obstacle has passed the player (left of player's left edge)
                if (spikes[i].x + spikes[i].w < p1.x)
                {
                    spikes[i].scored = true;
                    score++;
                }
            }
        }

        Bird *birds = spawner_get_birds();
        for (int i = 0; i < MAX_BIRDS; i++)
        {
            if (birds[i].active && !birds[i].scored)
            {
                if (birds[i].x + birds[i].w < p1.x)
                {
                    birds[i].scored = true;
                    score++;
                }
            }
        }

        // --- Difficulty scaling ---
        int difficulty = score / 5; // increase every 5 points
        if (difficulty != last_difficulty)
        {
            spawner_set_difficulty(difficulty);
            last_difficulty = difficulty;
            printf("Score: %d, Difficulty: %d\n", score, difficulty);
        }

        // --- New highscore check ---
        if (score > highscore)
        {
            highscore = score;
            if (!new_highscore_played)
            {
                buzzer_play_highscore(); // <-- NEW: fires once, the frame the record is broken
                new_highscore_played = true;
            }
        }

        // --- Collision checks ---
        bool hit = false;
        for (int i = 0; i < MAX_SPIKES; i++)
        {
            if (spikes[i].active && spike_check_collision(&spikes[i], &p1))
            {
                hit = true;
                printf("\n>>> FATAL HIT! Player hit Spike [%d] <<<\n", i);
                printf("Player Bounds: Left:%d, Right:%d, Top:%d, Bottom:%d\n",
                       p1.x, p1.x + p1.w, p1.y - p1.h, p1.y);
                printf("Spike Bounds:  Left:%d, Right:%d, Top:%d, Bottom:%d\n",
                       spikes[i].x, spikes[i].x + spikes[i].w, spikes[i].y, spikes[i].y + spikes[i].h);
                break;
            }
        }
        if (!hit)
        {
            for (int i = 0; i < MAX_BIRDS; i++)
            {
                if (birds[i].active && bird_check_collision(&birds[i], &p1))
                {
                    hit = true;
                    printf("\n>>> FATAL HIT! Player hit Bird [%d] <<<\n", i);
                    printf("Player Bounds: Left:%d, Right:%d, Top:%d, Bottom:%d\n",
                           p1.x, p1.x + p1.w, p1.y - p1.h, p1.y);
                    printf("Bird Bounds:   Left:%d, Right:%d, Top:%d, Bottom:%d\n",
                           birds[i].x, birds[i].x + birds[i].w, birds[i].y, birds[i].y + birds[i].h);
                    break;
                }
            }
        }
        if (hit)
        {
            game_over = true;
            buzzer_play_death();
            printf("Game Over! Final Score: %d\n", score);
        }

        // --- Render ---
        // --- Render ---
        display_render_frame(&u8g2,
                             p1.x, p1.y - p1.h, p1.w, p1.h,
                             spikes, MAX_SPIKES, // <-- Check the whole array!
                             birds, MAX_BIRDS);  // <-- Check the whole array!

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}