#ifndef CONTROLS_H
#define CONTROLS_H

#include <stdbool.h>

#define BTN_JUMP_PIN 16
#define BTN_CROUCH_PIN 17

void controls_init(void);
bool controls_is_jump_pressed(void);
bool controls_is_crouch_pressed(void);

// Network control setters
void controls_set_net_jump(bool pressed);
void controls_set_net_crouch(bool pressed);

#endif