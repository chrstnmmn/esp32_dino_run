#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>

typedef struct
{
    int x;
    int y;
    int w;
    int h;
    int h_normal;
    int h_crouch;
    int velocity_y;
    bool is_jumping;
    bool jump_was_pressed;
    bool just_jumped;
} Player;

void player_init(Player *p);
void player_update(Player *p, bool jump_pressed, bool crouch_pressed);

#endif