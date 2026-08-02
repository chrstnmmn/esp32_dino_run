#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "driver/gpio.h" 
#include "u8g2.h"
#include "u8g2_esp32_hal.h"

// --- Hardware SPI Pins (Matched to OLED Silkscreen) ---
#define PIN_CS    32
#define PIN_DC    33
#define PIN_RESET 25 // RES
#define PIN_MOSI  26 // SDA
#define PIN_CLK   27 // SCLK

// --- Button Pins (Hardware Debounced) ---
#define JUMP_PIN   16
#define CROUCH_PIN 17

// --- Game Physics Constants ---
#define GROUND_Y      54  // Screen is 64px high, ground is near the bottom
#define GRAVITY       1
#define JUMP_POWER    -8  // Negative velocity moves UP the screen



void app_main(void) {
    printf("Starting Physical Button Game Engine...\n");

    // 1. Configure the Buttons (Inputs with NO internal pull-ups)
    // Your external 330-ohm resistors act as the pull-ups now
    gpio_set_direction(JUMP_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(JUMP_PIN, GPIO_FLOATING); 
    
    gpio_set_direction(CROUCH_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(CROUCH_PIN, GPIO_FLOATING); 

    // 2. Initialize Display (High Speed Mode)
    u8g2_esp32_hal_t u8g2_esp32_hal = U8G2_ESP32_HAL_DEFAULT;
    u8g2_esp32_hal.bus.spi.cs = PIN_CS;
    u8g2_esp32_hal.dc = PIN_DC;
    u8g2_esp32_hal.reset = PIN_RESET;
    u8g2_esp32_hal.bus.spi.mosi = PIN_MOSI;
    u8g2_esp32_hal.bus.spi.clk = PIN_CLK;
    u8g2_esp32_hal_init(u8g2_esp32_hal);

    // Initialize the SSD1309 in Full Framebuffer mode (_f)
    u8g2_t u8g2;
    u8g2_Setup_ssd1309_128x64_noname2_f(&u8g2, U8G2_R0, u8g2_esp32_spi_byte_cb, u8g2_esp32_gpio_and_delay_cb);
    u8g2_InitDisplay(&u8g2);
    // OLED Hardware Overclocking (Boosts internal oscillator for faster pixel refresh)
    u8x8_t *u8x8 = u8g2_GetU8x8(&u8g2);    // Get the low-level U8x8 structure
    u8x8_cad_StartTransfer(u8x8);          // Open the SPI bus
    u8x8_cad_SendCmd(u8x8, 0xD5);          // Command: Set Display Clock Divide Ratio
    u8x8_cad_SendArg(u8x8, 0xF0);          // Argument: Max frequency
    u8x8_cad_EndTransfer(u8x8);            // Close the SPI bus

    u8g2_SetPowerSave(&u8g2, 0); // Wake up display

    // --- Game State Variables ---
    int dino_x = 20;             // Fixed horizontal position
    int dino_y = GROUND_Y;       // Tracks the BOTTOM of the dino
    int dino_w = 12;             // Width of the square
    int dino_h_normal = 12;      // Standing height
    int dino_h_crouch = 6;       // Crouching height
    int current_h = dino_h_normal; 
    
    int velocity_y = 0;
    bool is_jumping = false;

    // 3. The 50 FPS Game Loop
    while (1) {
        // --- A. Read Inputs ---
        // With external pull-ups, logic LOW (0) means the button is actively pressed
        int jump_pressed = (gpio_get_level(JUMP_PIN) == 0);
        int crouch_pressed = (gpio_get_level(CROUCH_PIN) == 0);

       // --- B. Update Physics ---
        
        // 1. Posture & Fast Fall Logic
        if (crouch_pressed) {
            current_h = dino_h_crouch; // Body shape crouches (ground or mid-air)
            
            // If we are in the air, plummet to the ground!
            if (is_jumping) {
                // Add extra downward force every frame while held
                velocity_y += 3; 
            }
        } else {
            current_h = dino_h_normal;
        }

        // 2. Jump Logic
        // Added !crouch_pressed so you can't jump while actively crouching
        if (jump_pressed && !is_jumping && !crouch_pressed) {
            velocity_y = JUMP_POWER;
            is_jumping = true;
        }

        // 3. Apply Standard Gravity
        velocity_y += GRAVITY;
        dino_y += velocity_y;

        // 4. Ground Collision
        if (dino_y >= GROUND_Y) {
            dino_y = GROUND_Y;    // Snap to ground
            velocity_y = 0;       // Stop falling
            is_jumping = false;   // Allow jumping again
        }

        // --- C. Render Frame ---
        u8g2_ClearBuffer(&u8g2);
        
        // Draw Ground Line
        u8g2_DrawHLine(&u8g2, 0, GROUND_Y, 128);
        
        // Draw Dino (U8g2 draws boxes from the top-left corner)
        // Calculating top-left Y coordinate: (dino_y - current_h)
        u8g2_DrawBox(&u8g2, dino_x, dino_y - current_h, dino_w, current_h);

        // Blast the entire buffer to the screen at once
        u8g2_SendBuffer(&u8g2);

        // --- D. Frame Pacing ---
        // 20ms delay yields exactly 50 Frames Per Second
        vTaskDelay(pdMS_TO_TICKS(20)); 
    }
}