#include "controls.h"
#include "driver/gpio.h"

static volatile bool s_net_jump = false;
static volatile bool s_net_crouch = false;

void controls_init(void)
{
  gpio_set_direction(BTN_JUMP_PIN, GPIO_MODE_INPUT);
  gpio_set_pull_mode(BTN_JUMP_PIN, GPIO_FLOATING);

  gpio_set_direction(BTN_CROUCH_PIN, GPIO_MODE_INPUT);
  gpio_set_pull_mode(BTN_CROUCH_PIN, GPIO_FLOATING);
}

void controls_set_net_jump(bool pressed)
{
  s_net_jump = pressed;
}

void controls_set_net_crouch(bool pressed)
{
  s_net_crouch = pressed;
}

bool controls_is_jump_pressed(void)
{
  bool gpio_pressed = (gpio_get_level(BTN_JUMP_PIN) == 0);
  return gpio_pressed || s_net_jump;
}

bool controls_is_crouch_pressed(void)
{
  bool gpio_pressed = (gpio_get_level(BTN_CROUCH_PIN) == 0);
  return gpio_pressed || s_net_crouch;
}