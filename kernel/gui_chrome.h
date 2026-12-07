#ifndef ASTEROS_GUI_CHROME_H
#define ASTEROS_GUI_CHROME_H
#include <stdint.h>
#include "renderer.h"
enum { ASTEROS_GUI_CHROME_HIT_NONE=-1, ASTEROS_GUI_CHROME_HIT_CLOSE=-2, ASTEROS_GUI_CHROME_HIT_START=-3 };
void asteros_gui_chrome_draw(asteros_renderer_t *renderer, uint16_t origin_x, uint16_t origin_y, int8_t active_app, const char *title, uint8_t show_desktop_icons);
int8_t asteros_gui_chrome_hit_test(int16_t x, int16_t y, int8_t active_app, uint8_t show_desktop_icons);
#endif
