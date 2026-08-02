#include "display.h"
#include "u8g2_esp32_hal.h"

#define PIN_CS    32
#define PIN_DC    33
#define PIN_RESET 25 
#define PIN_MOSI  26 
#define PIN_CLK   27 

void display_init(u8g2_t *u8g2) {
    u8g2_esp32_hal_t u8g2_esp32_hal = U8G2_ESP32_HAL_DEFAULT;
    u8g2_esp32_hal.bus.spi.cs = PIN_CS;
    u8g2_esp32_hal.dc = PIN_DC;
    u8g2_esp32_hal.reset = PIN_RESET;
    u8g2_esp32_hal.bus.spi.mosi = PIN_MOSI;
    u8g2_esp32_hal.bus.spi.clk = PIN_CLK;
    u8g2_esp32_hal_init(u8g2_esp32_hal);

    // Locked in V4.2 hardware fix constructor
    u8g2_Setup_ssd1306_128x64_noname_f(u8g2, U8G2_R0, u8g2_esp32_spi_byte_cb, u8g2_esp32_gpio_and_delay_cb);
    u8g2_InitDisplay(u8g2);
    
    // Hardware Overclocking
    u8x8_t *u8x8 = u8g2_GetU8x8(u8g2);
    u8x8_cad_StartTransfer(u8x8);
    u8x8_cad_SendCmd(u8x8, 0xD5); 
    u8x8_cad_SendArg(u8x8, 0xF0); 
    u8x8_cad_EndTransfer(u8x8);
    u8g2_SetPowerSave(u8g2, 0); 
}

void display_render_frame(u8g2_t *u8g2, int player_x, int player_y, int player_w, int player_h, int spike_x, int spike_y, int spike_w, int spike_h) {
    u8g2_ClearBuffer(u8g2);
    
    // 1. Draw Ground
    u8g2_DrawHLine(u8g2, 0, 54, 128);
    
    // 2. Draw Player with Clipping Shield
    int p_draw_x = player_x;
    int p_draw_w = player_w;
    if (p_draw_x < 0) {
        p_draw_w += p_draw_x; 
        p_draw_x = 0;       
    }
    if (p_draw_x + p_draw_w > 128) {
        p_draw_w = 128 - p_draw_x; 
    }
    if (p_draw_w > 0 && p_draw_x < 128) {
        u8g2_DrawBox(u8g2, p_draw_x, player_y, p_draw_w, player_h);
    }

    // 3. Draw Spike (Triangle) with Screen Boundary Shield
    // We only render when the spike is completely or partially on the 0-127 screen
    if (spike_x <= 128 && spike_x + spike_w >= 0) {
        u8g2_DrawTriangle(u8g2, 
            spike_x, spike_y + spike_h,                    // Bottom-left
            spike_x + (spike_w / 2), spike_y,              // Top-center (Peak)
            spike_x + spike_w, spike_y + spike_h           // Bottom-right
        );
    }

    u8g2_SendBuffer(u8g2);
}