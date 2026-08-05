#ifndef DISPLAY_H
#define DISPLAY_H

#include "u8g2.h"
#include "spike.h"
#include "bird.h"

void display_init(u8g2_t *u8g2);
void display_render_frame(u8g2_t *u8g2,
                          int player_x, int player_y, int player_w, int player_h,
                          const Spike *spikes, int spike_count,
                          const Bird *birds, int bird_count,
                          int score, bool is_new_highscore);

#endif