#ifndef ASTEROS_GUI_H
#define ASTEROS_GUI_H

#include <stdint.h>
#include "framebuffer.h"

typedef enum {
    ASTEROS_GUI_FRAMEBUFFER_NONE = 0,
    ASTEROS_GUI_FRAMEBUFFER_READY,
    ASTEROS_GUI_FRAMEBUFFER_REJECTED,
    ASTEROS_GUI_FRAMEBUFFER_ACTIVE
} asteros_gui_framebuffer_status_t;

void gui_init(void);
void gui_set_framebuffer_status(asteros_gui_framebuffer_status_t status);
void gui_set_framebuffer_parse_status(asteros_framebuffer_status_t status);
void gui_set_framebuffer_parse_info(const asteros_framebuffer_info_t *info);
/* Bind the validated, already mapped Multiboot surface before gui_init(). */
uint8_t gui_set_framebuffer_surface(const asteros_framebuffer_info_t *info,
                                    volatile uint8_t *pixels);
void gui_set_ata_disk_present(uint8_t present);
void gui_set_asteros_volume_present(uint8_t present);
void gui_set_asteros_block_device_present(uint8_t present);
void gui_draw(void);
void gui_handle_key(char key);
void gui_handle_mouse(int8_t dx,int8_t dy,uint8_t buttons);

#ifdef ASTEROS_GUI_TEST
extern volatile uint16_t asteros_gui_test_vga[80u * 25u];
#endif

#endif
