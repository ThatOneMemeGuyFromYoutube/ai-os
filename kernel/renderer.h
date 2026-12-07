#ifndef ASTEROS_RENDERER_H
#define ASTEROS_RENDERER_H

#include <stdint.h>
#include "framebuffer.h"

#define ASTEROS_RENDERER_MAX_TEXT_CHARS 4096u

typedef enum {
    ASTEROS_RENDERER_OK = 0,
    ASTEROS_RENDERER_INVALID_ARGUMENT,
    ASTEROS_RENDERER_INVALID_SURFACE,
    ASTEROS_RENDERER_UNSUPPORTED_FORMAT
} asteros_renderer_status_t;

/* A caller-owned, already mapped 32-bpp direct-RGB pixel surface. The
   renderer never maps physical memory or allocates a back buffer. */
typedef struct {
    volatile uint8_t *pixels;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
    uint32_t byte_length;
    uint8_t red_position;
    uint8_t red_size;
    uint8_t green_position;
    uint8_t green_size;
    uint8_t blue_position;
    uint8_t blue_size;
} asteros_renderer_t;

/* Bind a buffer to validated Multiboot framebuffer metadata. The supplied
   pointer must address at least info->byte_length writable bytes. */
asteros_renderer_status_t asteros_renderer_init(
    asteros_renderer_t *renderer,
    const asteros_framebuffer_info_t *info,
    volatile uint8_t *pixels);

uint32_t asteros_renderer_pack_rgb(const asteros_renderer_t *renderer,
                                   uint8_t red, uint8_t green, uint8_t blue);

void asteros_renderer_put_pixel(asteros_renderer_t *renderer,
                                int32_t x, int32_t y, uint32_t pixel);
void asteros_renderer_fill_rect(asteros_renderer_t *renderer,
                                int32_t x, int32_t y,
                                uint32_t width, uint32_t height,
                                uint32_t pixel);

/* Signed 16-bit endpoints cover all supported surfaces and useful off-screen
   margins while keeping clipping arithmetic bounded on i386. */
uint8_t asteros_renderer_draw_line(asteros_renderer_t *renderer,
                                   int16_t x0, int16_t y0,
                                   int16_t x1, int16_t y1,
                                   uint32_t pixel);

/* Source pixels use the destination's packed format. Rows may be padded;
   source memory must not overlap the destination surface. */
uint8_t asteros_renderer_blit(asteros_renderer_t *renderer,
                              int32_t x, int32_t y,
                              const uint8_t *source,
                              uint32_t source_width,
                              uint32_t source_height,
                              uint32_t source_pitch,
                              uint32_t source_length);

/* 5x7 ASCII glyphs use a one-pixel horizontal gap. Lowercase letters have
   distinct glyphs; unsupported bytes render as '?'. Text length is bounded. */
uint16_t asteros_renderer_draw_text(asteros_renderer_t *renderer,
                                    int32_t x, int32_t y,
                                    const char *text, uint16_t max_chars,
                                    uint32_t foreground);

const char *asteros_renderer_status_message(asteros_renderer_status_t status);

#endif
