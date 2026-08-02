#ifndef SPIKE_H
#define SPIKE_H

#include <stdbool.h>
#include "player.h"

typedef struct
{
  int x;
  int y;
  int w;
  int h;
  int speed;
  bool active;
  bool scored; // whether this obstacle has been counted for score
} Spike;

void spike_init(Spike *s);
void spike_update(Spike *s);
bool spike_check_collision(const Spike *s, const Player *p);

#endif