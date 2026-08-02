#ifndef BIRD_H
#define BIRD_H

#include <stdbool.h>
#include "player.h"

#define LOW_BIRD_Y (54 - 6 - 6)   // bottom ~48
#define HIGH_BIRD_Y (54 - 12 - 6) // bottom ~42

typedef struct
{
  int x;
  int y;
  int w;
  int h;
  int speed;
  int fractional_x; // for 3.5 px/frame
  bool active;
  bool scored;
} Bird;

void bird_init(Bird *b);
void bird_update(Bird *b);
bool bird_check_collision(const Bird *b, const Player *p);

#endif