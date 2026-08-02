#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>

typedef struct {
    int x;
    int y;            // Tracks the BOTTOM of the player (resting on the ground)
    int w;
    int h;            // Current height
    int h_normal;     // Standing height
    int h_crouch;     // Ducking height
    int velocity_y;
    bool is_jumping;
} Player;

void player_init(Player *p);
void player_update(Player *p, bool jump_pressed, bool crouch_pressed);

#endif