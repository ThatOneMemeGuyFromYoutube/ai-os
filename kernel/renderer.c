#include "renderer.h"

#define RENDERER_MAX_WIDTH ASTEROS_FRAMEBUFFER_MAX_WIDTH
#define RENDERER_MAX_HEIGHT ASTEROS_FRAMEBUFFER_MAX_HEIGHT
#define RENDERER_MAX_BYTES ASTEROS_FRAMEBUFFER_MAX_BYTES

static void clear_renderer(asteros_renderer_t *renderer) {
    renderer->pixels = 0;
    renderer->width = renderer->height = 0u;
    renderer->pitch = renderer->byte_length = 0u;
    renderer->red_position = renderer->red_size = 0u;
    renderer->green_position = renderer->green_size = 0u;
    renderer->blue_position = renderer->blue_size = 0u;
}

static uint8_t channel_mask(uint8_t position, uint8_t size, uint32_t *mask) {
    if (!mask || size == 0u || size > 30u || position >= 32u ||
        (uint16_t)position + (uint16_t)size > 32u)
        return 0u;
    *mask = ((1u << size) - 1u) << position;
    return 1u;
}

asteros_renderer_status_t asteros_renderer_init(
    asteros_renderer_t *renderer,
    const asteros_framebuffer_info_t *info,
    volatile uint8_t *pixels) {
    uint32_t red_mask;
    uint32_t green_mask;
    uint32_t blue_mask;
    uint32_t required_bytes;

    if (!renderer) return ASTEROS_RENDERER_INVALID_ARGUMENT;
    clear_renderer(renderer);
    if (!info || !pixels) return ASTEROS_RENDERER_INVALID_ARGUMENT;
    if (info->bits_per_pixel != 32u || info->bytes_per_pixel != 4u)
        return ASTEROS_RENDERER_UNSUPPORTED_FORMAT;
    if (info->width == 0u || info->height == 0u ||
        info->width > RENDERER_MAX_WIDTH ||
        info->height > RENDERER_MAX_HEIGHT ||
        info->pitch < info->width * 4u ||
        info->pitch > RENDERER_MAX_BYTES / info->height)
        return ASTEROS_RENDERER_INVALID_SURFACE;

    required_bytes = info->pitch * info->height;
    if (required_bytes == 0u || required_bytes > info->byte_length ||
        info->byte_length > RENDERER_MAX_BYTES)
        return ASTEROS_RENDERER_INVALID_SURFACE;
    if (!channel_mask(info->red_position, info->red_mask_size, &red_mask) ||
        !channel_mask(info->green_position, info->green_mask_size, &green_mask) ||
        !channel_mask(info->blue_position, info->blue_mask_size, &blue_mask) ||
        (red_mask & green_mask) != 0u ||
        (red_mask & blue_mask) != 0u ||
        (green_mask & blue_mask) != 0u)
        return ASTEROS_RENDERER_UNSUPPORTED_FORMAT;

    renderer->pixels = pixels;
    renderer->width = info->width;
    renderer->height = info->height;
    renderer->pitch = info->pitch;
    renderer->byte_length = info->byte_length;
    renderer->red_position = info->red_position;
    renderer->red_size = info->red_mask_size;
    renderer->green_position = info->green_position;
    renderer->green_size = info->green_mask_size;
    renderer->blue_position = info->blue_position;
    renderer->blue_size = info->blue_mask_size;
    return ASTEROS_RENDERER_OK;
}

static uint8_t renderer_ready(const asteros_renderer_t *renderer) {
    if (!renderer || !renderer->pixels || renderer->width == 0u ||
        renderer->height == 0u || renderer->width > RENDERER_MAX_WIDTH ||
        renderer->height > RENDERER_MAX_HEIGHT ||
        renderer->pitch < renderer->width * 4u ||
        renderer->pitch > RENDERER_MAX_BYTES / renderer->height ||
        renderer->byte_length > RENDERER_MAX_BYTES ||
        renderer->byte_length < renderer->pitch * renderer->height)
        return 0u;
    return 1u;
}

static uint8_t renderer_channels_valid(const asteros_renderer_t *renderer) {
    uint32_t red_mask;
    uint32_t green_mask;
    uint32_t blue_mask;
    return (uint8_t)(channel_mask(renderer->red_position, renderer->red_size,
                                  &red_mask) &&
                     channel_mask(renderer->green_position, renderer->green_size,
                                  &green_mask) &&
                     channel_mask(renderer->blue_position, renderer->blue_size,
                                  &blue_mask) &&
                     (red_mask & green_mask) == 0u &&
                     (red_mask & blue_mask) == 0u &&
                     (green_mask & blue_mask) == 0u);
}

static uint32_t expand_component(uint8_t component, uint8_t bits) {
    uint32_t expanded = 0u;
    uint8_t remaining = bits;
    if (bits < 8u) return (uint32_t)(component >> (8u - bits));
    while (remaining >= 8u) {
        expanded = (expanded << 8) | component;
        remaining = (uint8_t)(remaining - 8u);
    }
    if (remaining != 0u)
        expanded = (expanded << remaining) |
                   (uint32_t)(component >> (8u - remaining));
    return expanded;
}

uint32_t asteros_renderer_pack_rgb(const asteros_renderer_t *renderer,
                                   uint8_t red, uint8_t green, uint8_t blue) {
    uint32_t pixel;
    if (!renderer_ready(renderer) || !renderer_channels_valid(renderer)) return 0u;
    pixel = expand_component(red, renderer->red_size) << renderer->red_position;
    pixel |= expand_component(green, renderer->green_size) << renderer->green_position;
    pixel |= expand_component(blue, renderer->blue_size) << renderer->blue_position;
    return pixel;
}

static void write_pixel(asteros_renderer_t *renderer,
                        uint32_t x, uint32_t y, uint32_t pixel) {
    uint32_t offset = y * renderer->pitch + x * 4u;
    if (offset > renderer->byte_length - 4u) return;
    renderer->pixels[offset] = (uint8_t)pixel;
    renderer->pixels[offset + 1u] = (uint8_t)(pixel >> 8);
    renderer->pixels[offset + 2u] = (uint8_t)(pixel >> 16);
    renderer->pixels[offset + 3u] = (uint8_t)(pixel >> 24);
}

void asteros_renderer_put_pixel(asteros_renderer_t *renderer,
                                int32_t x, int32_t y, uint32_t pixel) {
    if (!renderer_ready(renderer) || x < 0 || y < 0 ||
        (uint32_t)x >= renderer->width || (uint32_t)y >= renderer->height)
        return;
    write_pixel(renderer, (uint32_t)x, (uint32_t)y, pixel);
}

static uint32_t negative_magnitude(int32_t value) {
    return (uint32_t)(-(value + 1)) + 1u;
}

static uint8_t clip_rectangle(const asteros_renderer_t *renderer,
                              int32_t *x, int32_t *y,
                              uint32_t *width, uint32_t *height,
                              uint32_t *source_x, uint32_t *source_y) {
    uint32_t skip;
    if (!renderer_ready(renderer) || !x || !y || !width || !height ||
        !source_x || !source_y || *width == 0u || *height == 0u)
        return 0u;
    if (*x < 0) {
        skip = negative_magnitude(*x);
        if (skip >= *width) return 0u;
        *width -= skip;
        *source_x += skip;
        *x = 0;
    }
    if (*y < 0) {
        skip = negative_magnitude(*y);
        if (skip >= *height) return 0u;
        *height -= skip;
        *source_y += skip;
        *y = 0;
    }
    if ((uint32_t)*x >= renderer->width ||
        (uint32_t)*y >= renderer->height)
        return 0u;
    if (*width > renderer->width - (uint32_t)*x)
        *width = renderer->width - (uint32_t)*x;
    if (*height > renderer->height - (uint32_t)*y)
        *height = renderer->height - (uint32_t)*y;
    return (uint8_t)(*width != 0u && *height != 0u);
}

void asteros_renderer_fill_rect(asteros_renderer_t *renderer,
                                int32_t x, int32_t y,
                                uint32_t width, uint32_t height,
                                uint32_t pixel) {
    uint32_t source_x = 0u;
    uint32_t source_y = 0u;
    uint32_t row;
    uint32_t column;
    if (!clip_rectangle(renderer, &x, &y, &width, &height,
                        &source_x, &source_y))
        return;
    (void)source_x;
    (void)source_y;
    for (row = 0u; row < height; row++)
        for (column = 0u; column < width; column++)
            write_pixel(renderer, (uint32_t)x + column,
                        (uint32_t)y + row, pixel);
}

static uint8_t line_outcode(const asteros_renderer_t *renderer,
                            int32_t x, int32_t y) {
    uint8_t code = 0u;
    if (x < 0) code |= 1u;
    else if ((uint32_t)x >= renderer->width) code |= 2u;
    if (y < 0) code |= 4u;
    else if ((uint32_t)y >= renderer->height) code |= 8u;
    return code;
}

uint8_t asteros_renderer_draw_line(asteros_renderer_t *renderer,
                                   int16_t start_x, int16_t start_y,
                                   int16_t end_x, int16_t end_y,
                                   uint32_t pixel) {
    int32_t x0 = start_x;
    int32_t y0 = start_y;
    int32_t x1 = end_x;
    int32_t y1 = end_y;
    uint8_t attempts;
    int32_t dx;
    int32_t dy;
    int32_t sx;
    int32_t sy;
    int32_t error;

    if (!renderer_ready(renderer)) return 0u;
    for (attempts = 0u; attempts < 8u; attempts++) {
        uint8_t code0 = line_outcode(renderer, x0, y0);
        uint8_t code1 = line_outcode(renderer, x1, y1);
        uint8_t outside;
        int32_t x;
        int32_t y;
        if ((code0 | code1) == 0u) break;
        if ((code0 & code1) != 0u) return 0u;
        outside = code0 ? code0 : code1;
        if (outside & 4u) {
            if (y1 == y0) return 0u;
            x = x0 + ((x1 - x0) * (0 - y0)) / (y1 - y0);
            y = 0;
        } else if (outside & 8u) {
            int32_t bottom = (int32_t)renderer->height - 1;
            if (y1 == y0) return 0u;
            x = x0 + ((x1 - x0) * (bottom - y0)) / (y1 - y0);
            y = bottom;
        } else if (outside & 2u) {
            int32_t right = (int32_t)renderer->width - 1;
            if (x1 == x0) return 0u;
            y = y0 + ((y1 - y0) * (right - x0)) / (x1 - x0);
            x = right;
        } else {
            if (x1 == x0) return 0u;
            y = y0 + ((y1 - y0) * (0 - x0)) / (x1 - x0);
            x = 0;
        }
        if (outside == code0) {
            x0 = x;
            y0 = y;
        } else {
            x1 = x;
            y1 = y;
        }
    }
    if (attempts == 8u) return 0u;

    dx = x1 >= x0 ? x1 - x0 : x0 - x1;
    sx = x0 < x1 ? 1 : -1;
    dy = y1 >= y0 ? y0 - y1 : y1 - y0;
    sy = y0 < y1 ? 1 : -1;
    error = dx + dy;
    for (;;) {
        int32_t twice_error;
        write_pixel(renderer, (uint32_t)x0, (uint32_t)y0, pixel);
        if (x0 == x1 && y0 == y1) break;
        twice_error = error * 2;
        if (twice_error >= dy) {
            error += dy;
            x0 += sx;
        }
        if (twice_error <= dx) {
            error += dx;
            y0 += sy;
        }
    }
    return 1u;
}

uint8_t asteros_renderer_blit(asteros_renderer_t *renderer,
                              int32_t x, int32_t y,
                              const uint8_t *source,
                              uint32_t source_width,
                              uint32_t source_height,
                              uint32_t source_pitch,
                              uint32_t source_length) {
    uint32_t required_bytes;
    uint32_t source_x = 0u;
    uint32_t source_y = 0u;
    uint32_t width = source_width;
    uint32_t height = source_height;
    uint32_t row;
    uint32_t column;

    if (!renderer_ready(renderer) || !source || source_width == 0u ||
        source_height == 0u || source_width > RENDERER_MAX_WIDTH ||
        source_height > RENDERER_MAX_HEIGHT ||
        source_pitch < source_width * 4u ||
        source_pitch > RENDERER_MAX_BYTES / source_height)
        return 0u;
    required_bytes = source_pitch * source_height;
    if (required_bytes == 0u || required_bytes > source_length ||
        source_length > RENDERER_MAX_BYTES)
        return 0u;
    if (!clip_rectangle(renderer, &x, &y, &width, &height,
                        &source_x, &source_y))
        return 0u;

    for (row = 0u; row < height; row++) {
        uint32_t source_row = (source_y + row) * source_pitch;
        for (column = 0u; column < width; column++) {
            uint32_t offset = source_row + (source_x + column) * 4u;
            uint32_t value = (uint32_t)source[offset] |
                ((uint32_t)source[offset + 1u] << 8) |
                ((uint32_t)source[offset + 2u] << 16) |
                ((uint32_t)source[offset + 3u] << 24);
            write_pixel(renderer, (uint32_t)x + column,
                        (uint32_t)y + row, value);
        }
    }
    return 1u;
}

/* Original compact column-major 5x7 glyphs for ASCII 0x20 through 0x60. */
static const uint8_t font5x7[65][5] = {
    {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00},
    {0x03,0x00,0x03,0x00,0x00}, {0x14,0x7F,0x14,0x7F,0x14},
    {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62},
    {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00},
    {0x00,0x1C,0x22,0x41,0x00}, {0x00,0x41,0x22,0x1C,0x00},
    {0x14,0x08,0x3E,0x08,0x14}, {0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08},
    {0x00,0x60,0x60,0x00,0x00}, {0x20,0x10,0x08,0x04,0x02},
    {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39},
    {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E},
    {0x00,0x36,0x36,0x00,0x00}, {0x00,0x56,0x36,0x00,0x00},
    {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14},
    {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06},
    {0x32,0x49,0x79,0x41,0x3E}, {0x7E,0x11,0x11,0x11,0x7E},
    {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41},
    {0x7F,0x09,0x09,0x09,0x01}, {0x3E,0x41,0x49,0x49,0x7A},
    {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00},
    {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40}, {0x7F,0x02,0x0C,0x02,0x7F},
    {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E},
    {0x7F,0x09,0x19,0x29,0x46}, {0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F},
    {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F},
    {0x63,0x14,0x08,0x14,0x63}, {0x07,0x08,0x70,0x08,0x07},
    {0x61,0x51,0x49,0x45,0x43}, {0x00,0x7F,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20}, {0x00,0x41,0x41,0x7F,0x00},
    {0x04,0x02,0x01,0x02,0x04}, {0x40,0x40,0x40,0x40,0x40},
    {0x00,0x01,0x02,0x04,0x00}
};

/* Lowercase a-z, column-major with bit 0 at the top, matching font5x7. */
static const uint8_t lowercase5x7[26][5] = {
    {0x20,0x54,0x54,0x54,0x78}, {0x7F,0x48,0x44,0x44,0x38},
    {0x38,0x44,0x44,0x44,0x20}, {0x38,0x44,0x44,0x48,0x7F},
    {0x38,0x54,0x54,0x54,0x18}, {0x08,0x7E,0x09,0x01,0x02},
    {0x0C,0x52,0x52,0x52,0x3E}, {0x7F,0x08,0x04,0x04,0x78},
    {0x00,0x44,0x7D,0x40,0x00}, {0x20,0x40,0x44,0x3D,0x00},
    {0x7F,0x10,0x28,0x44,0x00}, {0x00,0x41,0x7F,0x40,0x00},
    {0x7C,0x04,0x18,0x04,0x78}, {0x7C,0x08,0x04,0x04,0x78},
    {0x38,0x44,0x44,0x44,0x38}, {0x7C,0x14,0x14,0x14,0x08},
    {0x08,0x14,0x14,0x18,0x7C}, {0x7C,0x08,0x04,0x04,0x08},
    {0x48,0x54,0x54,0x54,0x20}, {0x04,0x3F,0x44,0x40,0x20},
    {0x3C,0x40,0x40,0x20,0x7C}, {0x1C,0x20,0x40,0x20,0x1C},
    {0x3C,0x40,0x30,0x40,0x3C}, {0x44,0x28,0x10,0x28,0x44},
    {0x0C,0x50,0x50,0x50,0x3C}, {0x44,0x64,0x54,0x4C,0x44}
};

static const uint8_t *glyph_for(char character) {
    uint8_t code = (uint8_t)character;
    if (code >= (uint8_t)'a' && code <= (uint8_t)'z')
        return lowercase5x7[code - (uint8_t)'a'];
    if (code < 0x20u || code > 0x60u) code = (uint8_t)'?';
    return font5x7[code - 0x20u];
}

uint16_t asteros_renderer_draw_text(asteros_renderer_t *renderer,
                                    int32_t x, int32_t y,
                                    const char *text, uint16_t max_chars,
                                    uint32_t foreground) {
    uint16_t count;
    if (!renderer_ready(renderer) || !text) return 0u;
    if (max_chars > ASTEROS_RENDERER_MAX_TEXT_CHARS)
        max_chars = ASTEROS_RENDERER_MAX_TEXT_CHARS;
    for (count = 0u; count < max_chars && text[count]; count++) {
        const uint8_t *glyph = glyph_for(text[count]);
        uint8_t column;
        uint8_t row;
        if (x > 0x7FFFFFFF - 5 || y > 0x7FFFFFFF - 7) break;
        for (column = 0u; column < 5u; column++)
            for (row = 0u; row < 7u; row++)
                if (glyph[column] & (uint8_t)(1u << row))
                    asteros_renderer_put_pixel(renderer,
                        x + column, y + row, foreground);
        if (x > 0x7FFFFFFF - 6) break;
        x += 6;
    }
    return count;
}

const char *asteros_renderer_status_message(asteros_renderer_status_t status) {
    switch (status) {
        case ASTEROS_RENDERER_OK: return "Renderer surface ready";
        case ASTEROS_RENDERER_INVALID_ARGUMENT: return "Invalid renderer argument";
        case ASTEROS_RENDERER_INVALID_SURFACE: return "Invalid renderer surface geometry";
        case ASTEROS_RENDERER_UNSUPPORTED_FORMAT: return "Unsupported renderer pixel format";
        default: return "Unknown renderer error";
    }
}
