#include "player.h"

#define GROUND_Y   54  
#define GRAVITY    1
#define JUMP_POWER -8  

void player_init(Player *p) {
    p->w = 12;
    p->h_normal = 12;
    p->h_crouch = 6;
    p->h = p->h_normal;
    
    p->x = 20;           // Lock player to the left side of the screen
    p->y = GROUND_Y;     // Rest on the ground
    
    p->velocity_y = 0;
    p->is_jumping = false;
}

void player_update(Player *p, bool jump_pressed, bool crouch_pressed) {
    // 1. Posture & Fast Fall Logic
    if (crouch_pressed) {
        p->h = p->h_crouch; 
        if (p->is_jumping) {
            p->velocity_y += 3; // Slam down quickly if crouch is pressed mid-air
        }
    } else {
        p->h = p->h_normal;
    }

    // 2. Jump Logic
    if (jump_pressed && !p->is_jumping && !crouch_pressed) {
        p->velocity_y = JUMP_POWER;
        p->is_jumping = true;
    }

    // 3. Apply Gravity
    p->velocity_y += GRAVITY;
    p->y += p->velocity_y;

    // 4. Ground Collision
    if (p->y >= GROUND_Y) {
        p->y = GROUND_Y;    
        p->velocity_y = 0;       
        p->is_jumping = false;   
    }
}