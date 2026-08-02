#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "driver/gpio.h" 
#include "u8g2.h"
#include "u8g2_esp32_hal.h"

// --- Hardware SPI Pins ---
#define PIN_CS    32
#define PIN_DC    33
#define PIN_RESET 25 
#define PIN_MOSI  26 
#define PIN_CLK   27 

// --- Button Pins ---
#define JUMP_PIN   16
#define CROUCH_PIN 17

// --- Game Physics Constants ---
#define GROUND_Y      54  
#define GRAVITY       1
#define JUMP_POWER    -8  

void app_main(void) {
    printf("Starting Physics Engine with Spikes...\n");

    // 1. Configure the Buttons (External pull-ups)
    gpio_set_direction(JUMP_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(JUMP_PIN, GPIO_FLOATING); 
    
    gpio_set_direction(CROUCH_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(CROUCH_PIN, GPIO_FLOATING); 

    // 2. Initialize Display
    u8g2_esp32_hal_t u8g2_esp32_hal = U8G2_ESP32_HAL_DEFAULT;
    u8g2_esp32_hal.bus.spi.cs = PIN_CS;
    u8g2_esp32_hal.dc = PIN_DC;
    u8g2_esp32_hal.reset = PIN_RESET;
    u8g2_esp32_hal.bus.spi.mosi = PIN_MOSI;
    u8g2_esp32_hal.bus.spi.clk = PIN_CLK;
    u8g2_esp32_hal_init(u8g2_esp32_hal);

    u8g2_t u8g2;
    u8g2_Setup_ssd1309_128x64_noname2_f(&u8g2, U8G2_R0, u8g2_esp32_spi_byte_cb, u8g2_esp32_gpio_and_delay_cb);
    u8g2_InitDisplay(&u8g2);
    
    // OLED Hardware Overclocking
    u8x8_t *u8x8 = u8g2_GetU8x8(&u8g2);
    u8x8_cad_StartTransfer(u8x8);
    u8x8_cad_SendCmd(u8x8, 0xD5); 
    u8x8_cad_SendArg(u8x8, 0xF0); 
    u8x8_cad_EndTransfer(u8x8);

    u8g2_SetPowerSave(&u8g2, 0); 

    // --- Game State Variables ---
    bool game_over = false;

    // Player Data
    int dino_x = 20;             
    int dino_y = GROUND_Y;       
    int dino_w = 12;             
    int dino_h_normal = 12;      
    int dino_h_crouch = 6;       
    int current_h = dino_h_normal; 
    int velocity_y = 0;
    bool is_jumping = false;

    // Spike Data
    int spike_w = 8;
    int spike_h = 10;
    int spike_speed = 3;  // Moves 3 pixels per frame (150px per second)
    int spike_x = 450;    // Spawn far off screen (takes ~3 seconds to appear)

    // 3. The 50 FPS Game Loop
    while (1) {
        // --- A. Read Inputs ---
        int jump_pressed = (gpio_get_level(JUMP_PIN) == 0);
        int crouch_pressed = (gpio_get_level(CROUCH_PIN) == 0);

        // --- B. Handle Game Over State ---
        if (game_over) {
            u8g2_ClearBuffer(&u8g2);
            
            // Draw Game Over Title
            u8g2_SetFont(&u8g2, u8g2_font_ncenB10_tr);
            u8g2_DrawStr(&u8g2, 10, 30, "GAME OVER");
            
            // Draw CTA
            u8g2_SetFont(&u8g2, u8g2_font_5x7_tr);
            u8g2_DrawStr(&u8g2, 12, 50, "Press any btn to restart");
            
            u8g2_SendBuffer(&u8g2);

            // Check for restart (Either button)
            if (jump_pressed || crouch_pressed) {
                // Reset variables
                game_over = false;
                dino_y = GROUND_Y;
                velocity_y = 0;
                is_jumping = false;
                spike_x = 450; 
                
                // Anti-bounce delay: Prevents the player from instantly 
                // jumping the moment the game restarts
                vTaskDelay(pdMS_TO_TICKS(300)); 
            }

            vTaskDelay(pdMS_TO_TICKS(20));
            continue; // Skip the rest of the physics loop while dead
        }


        // --- C. Update Physics (Playing State) ---
        
        // 1. Posture & Fast Fall
        if (crouch_pressed) {
            current_h = dino_h_crouch; 
            if (is_jumping) {
                velocity_y += 3; // Fast fall
            }
        } else {
            current_h = dino_h_normal;
        }

        // 2. Jump
        if (jump_pressed && !is_jumping && !crouch_pressed) {
            velocity_y = JUMP_POWER;
            is_jumping = true;
        }

        // 3. Apply Gravity
        velocity_y += GRAVITY;
        dino_y += velocity_y;

        // 4. Ground Collision
        if (dino_y >= GROUND_Y) {
            dino_y = GROUND_Y;    
            velocity_y = 0;       
            is_jumping = false;   
        }

        // 5. Update Spike Position
        spike_x -= spike_speed;
        if (spike_x < -spike_w) {
            // Reset position to ~3 seconds away (150 pixels/sec * 3 = 450)
            spike_x = 450; 
        }

        // 6. Collision Detection (AABB)
        int d_left = dino_x;
        int d_right = dino_x + dino_w;
        int d_top = dino_y - current_h;
        int d_bottom = dino_y;

        int s_left = spike_x;
        int s_right = spike_x + spike_w;
        int s_top = GROUND_Y - spike_h;
        int s_bottom = GROUND_Y;

        // If all four sides of the bounding boxes overlap, it's a hit!
        if (d_right > s_left && d_left < s_right && d_bottom > s_top && d_top < s_bottom) {
            game_over = true;
        }


        // --- D. Render Frame ---
        u8g2_ClearBuffer(&u8g2);
        
        // Draw Ground
        u8g2_DrawHLine(&u8g2, 0, GROUND_Y, 128);
        
        // Draw Dino
        u8g2_DrawBox(&u8g2, dino_x, dino_y - current_h, dino_w, current_h);

        // Draw Spike (Using a triangle for a sharper look)
        // Triangle points: (Bottom Left), (Top Center), (Bottom Right)
        u8g2_DrawTriangle(&u8g2, 
            spike_x, GROUND_Y, 
            spike_x + (spike_w / 2), GROUND_Y - spike_h, 
            spike_x + spike_w, GROUND_Y
        );

        u8g2_SendBuffer(&u8g2);

        // Frame Pacing (50 FPS)
        vTaskDelay(pdMS_TO_TICKS(20)); 
    }
}