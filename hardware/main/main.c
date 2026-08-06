#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "u8g2.h"
#include "esp_mac.h"

#include "controls.h"
#include "display.h"
#include "player.h"
#include "spawner.h"
#include "title_screen.h"
#include "game_over.h"
#include "buzzer.h"
#include "wifi_app.h"
#include "ws_client.h"

typedef enum
{
    STATE_TITLE,
    STATE_PLAYING,
    STATE_GAME_OVER
} game_state_t;

void app_main(void)
{
    printf("Starting Spawner-based Game Engine...\n");

    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);

    printf("\n========================================\n");
    printf("  ESP32 Wi-Fi MAC Address: %02X:%02X:%02X:%02X:%02X:%02X\n",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    printf("========================================\n\n");

    // Initialize Wi-Fi Connection to Laptop Hotspot
    wifi_init_sta();

    // Wait until Wi-Fi obtains an IP address
    printf("Waiting for Wi-Fi IP address...\n");
    while (!wifi_is_connected()) {
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    // Start WebSocket Client Task
    ws_client_start();

    printf("Starting Spawner-based Game Engine...\n");

    controls_init();
    buzzer_init();

    u8g2_t u8g2;
    display_init(&u8g2);

    Player p1;
    player_init(&p1);

    spawner_init();

    game_state_t state = STATE_TITLE;
    int score = 0;
    int last_difficulty = -1;
    int highscore = 0;
    bool new_highscore_played = false;

    while (1)
    {
        bool jump = controls_is_jump_pressed();
        bool crouch = controls_is_crouch_pressed();

        // --- State: Title Screen ---
        if (state == STATE_TITLE)
        {
            title_screen_draw(&u8g2);
            if (jump || crouch)
            {
                state = STATE_PLAYING;
                score = 0;
                last_difficulty = -1;
                new_highscore_played = false;
                spawner_init();
                player_init(&p1);
                vTaskDelay(pdMS_TO_TICKS(300));
            }
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }

        // --- State: Game Over ---
        if (state == STATE_GAME_OVER)
        {
            game_over_draw(&u8g2);

            if (jump)
            {
                // Restart immediately
                state = STATE_PLAYING;
                score = 0;
                last_difficulty = -1;
                new_highscore_played = false;
                spawner_init();
                player_init(&p1);
                vTaskDelay(pdMS_TO_TICKS(300));
            }
            else if (crouch)
            {
                // Return to Title Screen
                state = STATE_TITLE;
                vTaskDelay(pdMS_TO_TICKS(300));
            }

            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }

        // --- State: Playing ---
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
        int difficulty = score / 5;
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
                buzzer_play_highscore();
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
                    break;
                }
            }
        }
        if (hit)
        {
            state = STATE_GAME_OVER;
            buzzer_play_death();
            printf("Game Over! Final Score: %d\n", score);
        }

        // --- Render ---
        display_render_frame(&u8g2,
                             p1.x, p1.y - p1.h, p1.w, p1.h,
                             spikes, MAX_SPIKES,
                             birds, MAX_BIRDS,
                             score, new_highscore_played);

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}