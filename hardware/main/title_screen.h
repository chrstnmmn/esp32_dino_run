#ifndef TITLE_SCREEN_H
#define TITLE_SCREEN_H

#include <stdint.h>
#include <stdbool.h>
#include "u8g2.h"

#ifdef __cplusplus
extern "C"
{
#endif

  /**
   * @brief Renders the complete Title Screen onto the OLED display.
   * * Preserves the exact 3-layer Lopaka composition:
   * 1. Title Banner ("DINO >>> RUN!")
   * 2. Start Call-To-Action ("Jump to Start")
   * 3. Ground & Hazard Terrain
   * * @param u8g2 Pointer to the initialized U8g2 display structure.
   */
  void title_screen_draw(u8g2_t *u8g2);

  /**
   * @brief Renders the Title Screen with optional blinking for the "Start" prompt.
   * * @param u8g2 Pointer to the initialized U8g2 display structure.
   * @param show_start_prompt Set true to render the start button layer, false to hide (for blink animation).
   */
  void title_screen_draw_animated(u8g2_t *u8g2, bool show_start_prompt);

#ifdef __cplusplus
}
#endif

#endif // TITLE_SCREEN_H