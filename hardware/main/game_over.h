#ifndef GAME_OVER_H
#define GAME_OVER_H

#include "u8g2.h"

void game_over_draw(u8g2_t *u8g2);
void game_over_draw_animated(u8g2_t *u8g2, bool show_cta_prompt);

#endif