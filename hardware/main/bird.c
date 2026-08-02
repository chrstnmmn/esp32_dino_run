#include "bird.h"

#define BIRD_BASE_SPEED 3
#define FRACTIONAL_STEP 7 // move 7 pixels every 2 frames => 3.5 px/frame

void bird_init(Bird *b)
{
  b->w = 10;
  b->h = 6;
  b->speed = BIRD_BASE_SPEED;
  b->fractional_x = 0;
  b->x = 0;
  b->y = LOW_BIRD_Y; // will be overridden by spawner
  b->active = true;
  b->scored = false;
}

void bird_update(Bird *b)
{
  b->fractional_x += FRACTIONAL_STEP;
  if (b->fractional_x >= 10)
  {
    b->x -= 1;
    b->fractional_x -= 10;
  }
  b->x -= b->speed;
}

bool bird_check_collision(const Bird *b, const Player *p)
{
  int p_left = p->x;
  int p_right = p->x + p->w;
  int p_top = p->y - p->h;
  int p_bottom = p->y;

  int b_left = b->x;
  int b_right = b->x + b->w;
  int b_top = b->y;
  int b_bottom = b->y + b->h;

  return (p_right > b_left && p_left < b_right &&
          p_bottom > b_top && p_top < b_bottom);
}