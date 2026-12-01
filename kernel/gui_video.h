#ifndef ASTEROS_GUI_VIDEO_H
#define ASTEROS_GUI_VIDEO_H

#include <stdint.h>
#include "renderer.h"

#define ASTEROS_GUI_VIDEO_COLUMNS 80u
#define ASTEROS_GUI_VIDEO_ROWS 25u
#define ASTEROS_GUI_VIDEO_CELL_WIDTH 8u
#define ASTEROS_GUI_VIDEO_CELL_HEIGHT 16u
#define ASTEROS_GUI_VIDEO_WIDTH \
    (ASTEROS_GUI_VIDEO_COLUMNS * ASTEROS_GUI_VIDEO_CELL_WIDTH)
#define ASTEROS_GUI_VIDEO_HEIGHT \
    (ASTEROS_GUI_VIDEO_ROWS * ASTEROS_GUI_VIDEO_CELL_HEIGHT)
#define ASTEROS_GUI_VIDEO_CELL_COUNT \
    (ASTEROS_GUI_VIDEO_COLUMNS * ASTEROS_GUI_VIDEO_ROWS)

typedef enum {
    ASTEROS_GUI_VIDEO_OK = 0,
    ASTEROS_GUI_VIDEO_INVALID_ARGUMENT,
    ASTEROS_GUI_VIDEO_UNSUPPORTED_GEOMETRY,
    ASTEROS_GUI_VIDEO_RENDERER_ERROR
} asteros_gui_video_status_t;

/* Pixel presentation adapter for the existing 80x25 desktop cell grid.
   It owns only a previous-cell snapshot; the framebuffer remains caller-owned
   and must already be mapped and writable. */
typedef struct {
    asteros_renderer_t renderer;
    uint16_t previous[ASTEROS_GUI_VIDEO_CELL_COUNT];
    uint32_t foreground[16];
    uint32_t background[8];
    uint16_t origin_x;
    uint16_t origin_y;
    uint8_t active;
} asteros_gui_video_t;

/* Requires a validated 32-bpp surface at least 640x400 pixels. Larger
   surfaces center the unchanged 80x25 layout. */
asteros_gui_video_status_t asteros_gui_video_init(
    asteros_gui_video_t *video,
    const asteros_framebuffer_info_t *info,
    volatile uint8_t *pixels);

/* Present changed VGA-compatible character/attribute cells. Returns the
   number of cells repainted; unchanged cells are skipped. */
uint16_t asteros_gui_video_present(
    asteros_gui_video_t *video,
    const volatile uint16_t cells[ASTEROS_GUI_VIDEO_CELL_COUNT]);

const char *asteros_gui_video_status_message(
    asteros_gui_video_status_t status);

#endif
