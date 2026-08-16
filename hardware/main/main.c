#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "u8g2.h"
#include "esp_mac.h"

#include "controls.h"
#include "display.h"
#include "title_screen.h"
#include "game_over.h"
#include "buzzer.h"
#include "wifi_app.h"
#include "ws_client.h"
#include "main_game.h"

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

    game_state_t state = STATE_TITLE;
    GameSession session = {.score = 0, .highscore = 0, .new_highscore_played = false};

    while (1)
    {
        bool jump = controls_is_jump_pressed();
        bool crouch = controls_is_crouch_pressed();

        // --- State: Title Screen ---
        if (state == STATE_TITLE)
        {
            title_screen_draw(&u8g2);
            if (jump)
            {
                state = STATE_PLAYING;
                main_game_start(&session);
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
                main_game_start(&session);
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
        bool hit = main_game_update(&u8g2, &session, jump, crouch);
        if (hit)
        {
            state = STATE_GAME_OVER;
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}