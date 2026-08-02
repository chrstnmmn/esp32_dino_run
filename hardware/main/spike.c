#include "spike.h"

#define GROUND_Y 54

void spike_init(Spike *s) {
    s->w = 8;
    s->h = 10;
    s->x = 450;             // Start far off-screen to the right
    s->y = GROUND_Y - s->h; // Rest on the ground
    s->speed = 3;           
}

void spike_update(Spike *s) {
    s->x -= s->speed;
    
    // Reset spike to the right side when it completely leaves the left screen
    if (s->x < -s->w) {
        s->x = 450; 
    }
}

bool spike_check_collision(const Spike *s, const Player *p) {
    // Player bounding box
    int p_left = p->x;
    int p_right = p->x + p->w;
    int p_top = p->y - p->h;
    int p_bottom = p->y;

    // Spike bounding box
    int s_left = s->x;
    int s_right = s->x + s->w;
    int s_top = s->y;
    int s_bottom = s->y + s->h;

    // AABB Collision Check
    if (p_right > s_left && p_left < s_right && p_bottom > s_top && p_top < s_bottom) {
        return true; // Collision detected!
    }
    
    return false;
}