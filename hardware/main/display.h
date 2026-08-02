#ifndef DISPLAY_H
#define DISPLAY_H

#include "u8g2.h"

void display_init(u8g2_t *u8g2);
void display_render_frame(u8g2_t *u8g2, int player_x, int player_y, int player_w, int player_h, int spike_x, int spike_y, int spike_w, int spike_h);

#endif