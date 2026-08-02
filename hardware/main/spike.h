#ifndef SPIKE_H
#define SPIKE_H

#include <stdbool.h>
#include "player.h"

typedef struct {
    int x;
    int y;
    int w;
    int h;
    int speed;
} Spike;

void spike_init(Spike *s);
void spike_update(Spike *s);
bool spike_check_collision(const Spike *s, const Player *p);

#endif