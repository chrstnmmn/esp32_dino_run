#include "player.h"

#define GROUND_Y   54
#define GRAVITY    1
#define JUMP_POWER -8

void player_init(Player *p) {
    p->w = 12;
    p->h_normal = 12;
    p->h_crouch = 6;
    p->h = p->h_normal;
    p->x = 20;
    p->y = GROUND_Y;
    p->velocity_y = 0;
    p->is_jumping = false;
    p->jump_was_pressed = false;
    p->just_jumped = false;
}

void player_update(Player *p, bool jump_pressed, bool crouch_pressed) {
    bool jump_triggered = jump_pressed && !p->jump_was_pressed;
    p->jump_was_pressed = jump_pressed;
    p->just_jumped = false;

    if (crouch_pressed) {
        p->h = p->h_crouch;
        if (p->is_jumping) {
            p->velocity_y += 3;
        }
    } else {
        p->h = p->h_normal;
    }

    if (jump_triggered && !p->is_jumping && !crouch_pressed) {
        p->velocity_y = JUMP_POWER;
        p->is_jumping = true;
        p->just_jumped = true;
    }

    p->velocity_y += GRAVITY;
    p->y += p->velocity_y;

    if (p->y >= GROUND_Y) {
        p->y = GROUND_Y;
        p->velocity_y = 0;
        p->is_jumping = false;
    }
}