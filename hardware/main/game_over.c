#include "game_over.h"

void game_over_draw(u8g2_t *u8g2)
{
  u8g2_ClearBuffer(u8g2);

  // Header
  u8g2_SetFont(u8g2, u8g2_font_ncenB10_tr);
  int title_w = u8g2_GetStrWidth(u8g2, "Game Over");
  u8g2_DrawStr(u8g2, (128 - title_w) / 2, 22, "Game Over");

  // Menu Options
  u8g2_SetFont(u8g2, u8g2_font_5x7_tr);
  int opt1_w = u8g2_GetStrWidth(u8g2, "Jump  : Restart");
  u8g2_DrawStr(u8g2, (128 - opt1_w) / 2, 40, "Jump  : Restart");

  int opt2_w = u8g2_GetStrWidth(u8g2, "Crouch: Title Screen");
  u8g2_DrawStr(u8g2, (128 - opt2_w) / 2, 52, "Crouch: Title Screen");

  u8g2_SendBuffer(u8g2);
}