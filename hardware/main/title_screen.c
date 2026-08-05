#include "title_screen.h"

void title_screen_draw(u8g2_t *u8g2)
{
  u8g2_ClearBuffer(u8g2);

  // Title Header
  u8g2_SetFont(u8g2, u8g2_font_ncenB10_tr);
  int title_w = u8g2_GetStrWidth(u8g2, "Dino-Run!");
  u8g2_DrawStr(u8g2, (128 - title_w) / 2, 26, "Dino-Run!");

  // Subtitle / Button Prompt
  u8g2_SetFont(u8g2, u8g2_font_5x7_tr);
  int start_w = u8g2_GetStrWidth(u8g2, "Start");
  u8g2_DrawStr(u8g2, (128 - start_w) / 2, 48, "Start");

  u8g2_SendBuffer(u8g2);
}