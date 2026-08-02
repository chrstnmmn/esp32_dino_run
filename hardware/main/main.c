#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "u8g2.h"

#include "controls.h"
#include "display.h"
#include "player.h"
#include "spike.h"

void app_main(void) {
    printf("Starting Modular Game Engine...\n");

    controls_init();

    u8g2_t u8g2;
    display_init(&u8g2);

    Player p1;
    player_init(&p1);

    Spike s1;
    spike_init(&s1);

    while (1) {
        // 1. Read Inputs
        bool jump = controls_is_jump_pressed();
        bool crouch = controls_is_crouch_pressed();

        // 2. Update Entities
        player_update(&p1, jump, crouch);
        spike_update(&s1);

        // 3. Collision Detection
        if (spike_check_collision(&s1, &p1)) {
            // Simple crash reset for now
            spike_init(&s1);
            player_init(&p1);
        }

        // 4. Render Frame
        display_render_frame(&u8g2, p1.x, p1.y - p1.h, p1.w, p1.h, s1.x, s1.y, s1.w, s1.h);

        // 5. Frame Pacing (50 FPS)
        vTaskDelay(pdMS_TO_TICKS(20)); 
    }
}