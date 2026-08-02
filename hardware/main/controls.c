#include "controls.h"
#include "driver/gpio.h"

void controls_init(void) {
    gpio_set_direction(BTN_JUMP_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(BTN_JUMP_PIN, GPIO_FLOATING); 
    
    gpio_set_direction(BTN_CROUCH_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(BTN_CROUCH_PIN, GPIO_FLOATING); 
}

bool controls_is_jump_pressed(void) {
    return (gpio_get_level(BTN_JUMP_PIN) == 0);
}

bool controls_is_crouch_pressed(void) {
    return (gpio_get_level(BTN_CROUCH_PIN) == 0);
}