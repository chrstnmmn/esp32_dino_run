#include "spike.h"

#define GROUND_Y 54

void spike_init(Spike *s)
{
    s->w = 8;
    s->h = 10;
    s->x = 0;
    s->y = GROUND_Y - s->h;
    s->speed = 3;
    s->active = true;
    s->scored = false;
}

void spike_update(Spike *s)
{
    s->x -= s->speed;
}

bool spike_check_collision(const Spike *s, const Player *p)
{
    int p_left = p->x;
    int p_right = p->x + p->w;
    int p_top = p->y - p->h;
    int p_bottom = p->y;

    int s_left = s->x;
    int s_right = s->x + s->w;
    int s_top = s->y;
    int s_bottom = s->y + s->h;

    return (p_right > s_left && p_left < s_right &&
            p_bottom > s_top && p_top < s_bottom);
}