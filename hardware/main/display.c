#include "display.h"
#include "u8g2_esp32_hal.h"
#include "esp_timer.h"
#include <stdio.h>

#define PIN_CS 32
#define PIN_DC 33
#define PIN_RESET 25
#define PIN_MOSI 26
#define PIN_CLK 27

void display_init(u8g2_t *u8g2)
{
    u8g2_esp32_hal_t u8g2_esp32_hal = U8G2_ESP32_HAL_DEFAULT;
    u8g2_esp32_hal.bus.spi.cs = PIN_CS;
    u8g2_esp32_hal.dc = PIN_DC;
    u8g2_esp32_hal.reset = PIN_RESET;
    u8g2_esp32_hal.bus.spi.mosi = PIN_MOSI;
    u8g2_esp32_hal.bus.spi.clk = PIN_CLK;
    u8g2_esp32_hal_init(u8g2_esp32_hal);

    u8g2_Setup_ssd1306_128x64_noname_f(u8g2, U8G2_R0, u8g2_esp32_spi_byte_cb, u8g2_esp32_gpio_and_delay_cb);
    u8g2_InitDisplay(u8g2);

    u8x8_t *u8x8 = u8g2_GetU8x8(u8g2);
    u8x8_cad_StartTransfer(u8x8);
    u8x8_cad_SendCmd(u8x8, 0xD5);
    u8x8_cad_SendArg(u8x8, 0xF0);
    u8x8_cad_EndTransfer(u8x8);

    u8g2_SetPowerSave(u8g2, 0);
}

void display_render_frame(u8g2_t *u8g2,
                          int player_x, int player_y, int player_w, int player_h,
                          const Spike *spikes, int spike_count,
                          const Bird *birds, int bird_count,
                          int score, bool is_new_highscore)
{
    u8g2_ClearBuffer(u8g2);

    // --- Minimal HUD Overlay ---
    u8g2_SetFont(u8g2, u8g2_font_5x7_tr);

    // Blink calculation (toggles every 250ms)
    bool show_score = true;
    if (is_new_highscore && score > 0)
    {
        show_score = ((esp_timer_get_time() / 250000) % 2) == 0;
    }

    if (show_score)
    {
        char score_buf[16];
        snprintf(score_buf, sizeof(score_buf), "%d", score);
        int score_width = u8g2_GetStrWidth(u8g2, score_buf);
        u8g2_DrawStr(u8g2, 128 - score_width - 2, 8, score_buf);
    }

    // Ground
    u8g2_DrawHLine(u8g2, 0, 54, 128);

    // Player (clipped)
    int p_draw_x = player_x;
    int p_draw_w = player_w;
    if (p_draw_x < 0)
    {
        p_draw_w += p_draw_x;
        p_draw_x = 0;
    }
    if (p_draw_x + p_draw_w > 128)
    {
        p_draw_w = 128 - p_draw_x;
    }
    if (p_draw_w > 0 && p_draw_x < 128)
    {
        u8g2_DrawBox(u8g2, p_draw_x, player_y, p_draw_w, player_h);
    }

    // Draw all active spikes
    for (int i = 0; i < spike_count; i++)
    {
        const Spike *s = &spikes[i];
        if (!s->active)
            continue;
        if (s->x <= 128 && s->x + s->w >= 0)
        {
            u8g2_DrawTriangle(u8g2,
                              s->x, s->y + s->h,
                              s->x + (s->w / 2), s->y,
                              s->x + s->w, s->y + s->h);
        }
    }

    // Draw all active birds
    for (int i = 0; i < bird_count; i++)
    {
        const Bird *b = &birds[i];
        if (!b->active)
            continue;
        if (b->x <= 128 && b->x + b->w >= 0)
        {
            // Body
            u8g2_DrawBox(u8g2, b->x + 4, b->y + 2, 4, 2);
            // Upper wing
            u8g2_DrawTriangle(u8g2,
                              b->x, b->y + 2,
                              b->x + 4, b->y,
                              b->x + 8, b->y + 2);
            // Lower wing
            u8g2_DrawTriangle(u8g2,
                              b->x, b->y + 4,
                              b->x + 4, b->y + 6,
                              b->x + 8, b->y + 4);
        }
    }

    u8g2_SendBuffer(u8g2);
}