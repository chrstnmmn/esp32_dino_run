#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "u8g2.h"
#include "u8g2_esp32_hal.h"

// --- Hardware SPI Pins (Matched to Silkscreen Sequence) ---
#define PIN_CS    32
#define PIN_DC    33
#define PIN_RESET 25 // RES
#define PIN_MOSI  26 // SDA
#define PIN_CLK   27 // SCLK

void app_main(void) {
    printf("Starting High-Speed OLED Test...\n");

    // 1. Initialize the ESP32 SPI hardware abstraction layer
    u8g2_esp32_hal_t u8g2_esp32_hal = U8G2_ESP32_HAL_DEFAULT;
    u8g2_esp32_hal.bus.spi.cs = PIN_CS;
    u8g2_esp32_hal.dc = PIN_DC;
    u8g2_esp32_hal.reset = PIN_RESET;
    u8g2_esp32_hal.bus.spi.mosi = PIN_MOSI;
    u8g2_esp32_hal.bus.spi.clk = PIN_CLK;
    
    u8g2_esp32_hal_init(u8g2_esp32_hal);

    // 2. Initialize the SSD1309 display instance (_f means Full Framebuffer)
    u8g2_t u8g2;
    u8g2_Setup_ssd1309_128x64_noname2_f(
        &u8g2, 
        U8G2_R0, 
        u8g2_esp32_spi_byte_cb, 
        u8g2_esp32_gpio_and_delay_cb
    );
    
    u8g2_InitDisplay(&u8g2);
    u8g2_SetPowerSave(&u8g2, 0); // Wake up the display

    // Animation Variables
    int box_x = 0;
    int direction = 2; // Move 2 pixels per frame
    char fps_str[20];
    int frame_count = 0;

    // 3. High-Speed Render Loop
    while (1) {
        // Step A: Clear the internal RAM buffer
        u8g2_ClearBuffer(&u8g2);
        
        // Step B: Draw your graphics
        u8g2_SetFont(&u8g2, u8g2_font_6x10_tr);
        u8g2_DrawStr(&u8g2, 10, 20, "High Speed Mode!");
        
        // Draw the frame counter
        sprintf(fps_str, "Frames: %d", frame_count++);
        u8g2_DrawStr(&u8g2, 10, 35, fps_str);

        // Draw a bouncing box to test refresh rate
        u8g2_DrawBox(&u8g2, box_x, 45, 10, 10);
        box_x += direction;
        if(box_x >= 118 || box_x <= 0) {
            direction = -direction; // Reverse direction at the edges
        }

        // Step C: Blast the entire buffer to the screen at once
        u8g2_SendBuffer(&u8g2);

        // A tiny 10ms delay to give FreeRTOS time for background tasks 
        // (This still gives you up to 100 Frames Per Second!)
        vTaskDelay(pdMS_TO_TICKS(10)); 
    }
}