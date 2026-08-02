#include "game_over.h"

void game_over_draw(u8g2_t *u8g2)
{
  u8g2_ClearBuffer(u8g2);

  u8g2_SetFont(u8g2, u8g2_font_ncenB10_tr);
  u8g2_DrawStr(u8g2, 10, 30, "GAME OVER");

  u8g2_SetFont(u8g2, u8g2_font_5x7_tr);
  u8g2_DrawStr(u8g2, 12, 50, "Press any btn to restart");

  u8g2_SendBuffer(u8g2);
}