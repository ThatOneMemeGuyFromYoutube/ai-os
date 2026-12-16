#ifndef ASTEROS_GUI_CHROME_H
#define ASTEROS_GUI_CHROME_H
#include <stdint.h>
#include "renderer.h"
enum { ASTEROS_GUI_CHROME_HIT_NONE=-1, ASTEROS_GUI_CHROME_HIT_CLOSE=-2, ASTEROS_GUI_CHROME_HIT_START=-3 };
void asteros_gui_chrome_draw(asteros_renderer_t *renderer, uint16_t origin_x, uint16_t origin_y, int8_t active_app, const char *title, uint8_t show_desktop_icons);
int8_t asteros_gui_chrome_hit_test(int16_t x, int16_t y, int8_t active_app, uint8_t show_desktop_icons);
/* Draw a pixel-native desktop pointer in viewport coordinates. Shape: 0 star,
   1 plus, 2 cross, 3 arrow. Color selects one of five high-contrast inks. */
void asteros_gui_pointer_erase(asteros_renderer_t *renderer);
void asteros_gui_pointer_draw(asteros_renderer_t *renderer, int16_t x, int16_t y,
                              uint8_t shape, uint8_t color);
#endif
