#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "renderer.h"

#define TEST_WIDTH 4u
#define TEST_HEIGHT 3u
#define TEST_PITCH 20u
#define TEST_LENGTH (TEST_PITCH * TEST_HEIGHT)

static uint8_t pixels[TEST_LENGTH];
static asteros_renderer_t renderer;
static asteros_framebuffer_info_t info;

static void reset_surface(void) {
    memset(pixels, 0xA5, sizeof pixels);
    memset(&info, 0, sizeof info);
    info.address = 0xE0000000u;
    info.pitch = TEST_PITCH;
    info.width = TEST_WIDTH;
    info.height = TEST_HEIGHT;
    info.byte_length = TEST_LENGTH;
    info.bits_per_pixel = 32u;
    info.bytes_per_pixel = 4u;
    info.red_position = 16u;
    info.red_mask_size = 8u;
    info.green_position = 8u;
    info.green_mask_size = 8u;
    info.blue_position = 0u;
    info.blue_mask_size = 8u;
    assert(asteros_renderer_init(&renderer, &info, pixels) == ASTEROS_RENDERER_OK);
}

static uint32_t read_pixel(uint32_t x, uint32_t y) {
    uint32_t offset = y * TEST_PITCH + x * 4u;
    return (uint32_t)pixels[offset] |
           ((uint32_t)pixels[offset + 1u] << 8) |
           ((uint32_t)pixels[offset + 2u] << 16) |
           ((uint32_t)pixels[offset + 3u] << 24);
}

static void test_init_rejects_bad_surfaces_and_masks(void) {
    reset_surface();
    assert(asteros_renderer_init(0, &info, pixels) == ASTEROS_RENDERER_INVALID_ARGUMENT);
    assert(asteros_renderer_init(&renderer, 0, pixels) == ASTEROS_RENDERER_INVALID_ARGUMENT);
    assert(asteros_renderer_init(&renderer, &info, 0) == ASTEROS_RENDERER_INVALID_ARGUMENT);

    info.pitch = info.width * 4u - 1u;
    assert(asteros_renderer_init(&renderer, &info, pixels) == ASTEROS_RENDERER_INVALID_SURFACE);
    info.pitch = TEST_PITCH;
    info.byte_length = TEST_LENGTH - 1u;
    assert(asteros_renderer_init(&renderer, &info, pixels) == ASTEROS_RENDERER_INVALID_SURFACE);
    info.byte_length = TEST_LENGTH;
    info.red_position = info.green_position;
    assert(asteros_renderer_init(&renderer, &info, pixels) == ASTEROS_RENDERER_UNSUPPORTED_FORMAT);
    info.red_position = 16u;
    info.bits_per_pixel = 24u;
    assert(asteros_renderer_init(&renderer, &info, pixels) == ASTEROS_RENDERER_UNSUPPORTED_FORMAT);
    assert(renderer.pixels == 0);
}

static void test_rgb_packing_and_pixel_clipping(void) {
    reset_surface();
    assert(asteros_renderer_pack_rgb(&renderer, 0x12u, 0x34u, 0x56u) == 0x00123456u);
    asteros_renderer_put_pixel(&renderer, 2, 1, 0x11223344u);
    assert(read_pixel(2u, 1u) == 0x11223344u);
    asteros_renderer_put_pixel(&renderer, -1, 0, 0xFFFFFFFFu);
    asteros_renderer_put_pixel(&renderer, 0, -1, 0xFFFFFFFFu);
    asteros_renderer_put_pixel(&renderer, 4, 0, 0xFFFFFFFFu);
    asteros_renderer_put_pixel(&renderer, 0, 3, 0xFFFFFFFFu);
    assert(read_pixel(0u, 0u) == 0xA5A5A5A5u);
    assert(pixels[16u] == 0xA5u && pixels[17u] == 0xA5u);
}

static void test_fill_clips_negative_and_oversized_rectangles(void) {
    uint32_t x;
    uint32_t y;
    reset_surface();
    asteros_renderer_fill_rect(&renderer, -2, -1, 4u, 3u, 0x01020304u);
    assert(read_pixel(0u, 0u) == 0x01020304u);
    assert(read_pixel(1u, 0u) == 0x01020304u);
    assert(read_pixel(0u, 1u) == 0x01020304u);
    assert(read_pixel(1u, 1u) == 0x01020304u);
    assert(read_pixel(2u, 0u) == 0xA5A5A5A5u);

    asteros_renderer_fill_rect(&renderer, 1, 1, UINT_MAX, UINT_MAX, 0x55667788u);
    for (y = 1u; y < TEST_HEIGHT; y++)
        for (x = 1u; x < TEST_WIDTH; x++)
            assert(read_pixel(x, y) == 0x55667788u);
    asteros_renderer_fill_rect(&renderer, INT_MIN, INT_MIN,
                               UINT_MAX, UINT_MAX, 0xFFFFFFFFu);
    assert(read_pixel(0u, 0u) == 0xFFFFFFFFu);
}

static void test_line_clipping_and_rejection(void) {
    uint32_t x;
    reset_surface();
    assert(asteros_renderer_draw_line(&renderer, -10, 1, 10, 1, 0x01010101u));
    for (x = 0u; x < TEST_WIDTH; x++)
        assert(read_pixel(x, 1u) == 0x01010101u);
    assert(!asteros_renderer_draw_line(&renderer, -10, -1, -2, -8, 0xFFFFFFFFu));
    assert(asteros_renderer_draw_line(&renderer, 0, 0, 3, 2, 0xAABBCCDDu));
    assert(read_pixel(0u, 0u) == 0xAABBCCDDu);
    assert(read_pixel(3u, 2u) == 0xAABBCCDDu);
    assert(asteros_renderer_draw_line(&renderer, INT16_MIN, 2,
                                      INT16_MAX, 2, 0x12345678u));
    for (x = 0u; x < TEST_WIDTH; x++)
        assert(read_pixel(x, 2u) == 0x12345678u);
}

static void test_line_clipping_extreme_endpoint_grid(void) {
    static const int16_t endpoints[] = {
        INT16_MIN, -8192, -1, 0, 1, 8191, 8192, INT16_MAX
    };
    uint8_t buffer[TEST_LENGTH + 16u];
    uint32_t a;
    uint32_t b;
    uint32_t c;
    uint32_t d;
    reset_surface();
    memset(buffer, 0x5A, sizeof buffer);
    assert(asteros_renderer_init(&renderer, &info, buffer + 8u) == ASTEROS_RENDERER_OK);
    for (a = 0u; a < sizeof endpoints / sizeof endpoints[0]; a++)
        for (b = 0u; b < sizeof endpoints / sizeof endpoints[0]; b++)
            for (c = 0u; c < sizeof endpoints / sizeof endpoints[0]; c++)
                for (d = 0u; d < sizeof endpoints / sizeof endpoints[0]; d++)
                    (void)asteros_renderer_draw_line(&renderer,
                        endpoints[a], endpoints[b], endpoints[c], endpoints[d],
                        0x12345678u);
    for (a = 0u; a < 8u; a++) assert(buffer[a] == 0x5Au);
    for (a = TEST_LENGTH + 8u; a < sizeof buffer; a++)
        assert(buffer[a] == 0x5Au);
}

static void test_blit_clipping_padded_rows_and_validation(void) {
    const uint8_t source[] = {
        1,0,0,0, 2,0,0,0, 0xEE,0xEE,0xEE,0xEE,
        3,0,0,0, 4,0,0,0, 0xEE,0xEE,0xEE,0xEE
    };
    reset_surface();
    assert(asteros_renderer_blit(&renderer, -1, 1, source, 2u, 2u, 12u,
                                 sizeof source));
    assert(read_pixel(0u, 1u) == 2u);
    assert(read_pixel(0u, 2u) == 4u);
    assert(!asteros_renderer_blit(&renderer, 0, 0, source, 2u, 2u, 7u,
                                  sizeof source));
    assert(!asteros_renderer_blit(&renderer, 0, 0, source, 2u, 2u, 12u,
                                  sizeof source - 1u));
    assert(!asteros_renderer_blit(&renderer, 0, 0, 0, 2u, 2u, 8u, 16u));
}

static void test_bitmap_text_and_bounded_cursor(void) {
    uint8_t text_pixels[8u * 8u * 4u];
    uint16_t count;
    uint32_t lit = 0u;
    uint32_t x;
    uint32_t y;
    reset_surface();
    info.width = 8u;
    info.height = 8u;
    info.pitch = 32u;
    info.byte_length = sizeof text_pixels;
    memset(text_pixels, 0xA5, sizeof text_pixels);
    assert(asteros_renderer_init(&renderer, &info, text_pixels) == ASTEROS_RENDERER_OK);
    count = asteros_renderer_draw_text(&renderer, 0, 0, "A", 1u, 0xFFFFFFFFu);
    assert(count == 1u);
    for (y = 0u; y < 7u; y++)
        for (x = 0u; x < 5u; x++) {
            uint32_t offset = y * 32u + x * 4u;
            uint32_t pixel = (uint32_t)text_pixels[offset] |
                ((uint32_t)text_pixels[offset + 1u] << 8) |
                ((uint32_t)text_pixels[offset + 2u] << 16) |
                ((uint32_t)text_pixels[offset + 3u] << 24);
            if (pixel == 0xFFFFFFFFu) lit++;
        }
    assert(lit > 10u);

    memset(text_pixels, 0xA5, sizeof text_pixels);
    count = asteros_renderer_draw_text(&renderer, -2, 0, "a?", 2u, 0x01020304u);
    assert(count == 2u);
    assert(text_pixels[2u * 32u] != 0xA5u); /* clipped lowercase 'a', source column 2 */
    assert(asteros_renderer_draw_text(&renderer, 0, 0, "ignored", 0u,
                                      0xFFFFFFFFu) == 0u);
    assert(asteros_renderer_draw_text(&renderer, 0, 0, 0, 2u,
                                      0xFFFFFFFFu) == 0u);
}

static void test_lowercase_glyphs_are_distinct_and_bounded(void) {
    uint8_t text_pixels[12u * 8u * 4u];
    uint32_t lower_lit = 0u;
    uint32_t upper_lit = 0u;
    uint32_t x;
    uint32_t y;
    reset_surface();
    info.width = 12u;
    info.height = 8u;
    info.pitch = 48u;
    info.byte_length = sizeof text_pixels;
    memset(text_pixels, 0, sizeof text_pixels);
    assert(asteros_renderer_init(&renderer, &info, text_pixels) == ASTEROS_RENDERER_OK);
    assert(asteros_renderer_draw_text(&renderer, 0, 0, "a", 1u,
                                      0xFFFFFFFFu) == 1u);
    for (y = 0u; y < 7u; y++)
        for (x = 0u; x < 5u; x++) {
            uint32_t offset = y * 48u + x * 4u;
            uint32_t pixel = (uint32_t)text_pixels[offset] |
                ((uint32_t)text_pixels[offset + 1u] << 8) |
                ((uint32_t)text_pixels[offset + 2u] << 16) |
                ((uint32_t)text_pixels[offset + 3u] << 24);
            if (pixel == 0xFFFFFFFFu) lower_lit++;
        }
    assert(lower_lit > 0u);
    assert(text_pixels[5u * 48u] == 0xFFu); /* lowercase a has a descender-free top gap */
    memset(text_pixels, 0, sizeof text_pixels);
    assert(asteros_renderer_draw_text(&renderer, 0, 0, "A", 1u,
                                      0xFFFFFFFFu) == 1u);
    for (y = 0u; y < 7u; y++)
        for (x = 0u; x < 5u; x++) {
            uint32_t offset = y * 48u + x * 4u;
            uint32_t pixel = (uint32_t)text_pixels[offset] |
                ((uint32_t)text_pixels[offset + 1u] << 8) |
                ((uint32_t)text_pixels[offset + 2u] << 16) |
                ((uint32_t)text_pixels[offset + 3u] << 24);
            if (pixel == 0xFFFFFFFFu) upper_lit++;
        }
    assert(upper_lit > 0u);
    assert(lower_lit != upper_lit);
    memset(text_pixels, 0, sizeof text_pixels);
    assert(asteros_renderer_draw_text(&renderer, 0, 0, "az", 1u,
                                      0xFFFFFFFFu) == 1u);
    assert(asteros_renderer_draw_text(&renderer, 0, 0, "az", 2u,
                                      0xFFFFFFFFu) == 2u);
}

int main(void) {
    test_init_rejects_bad_surfaces_and_masks();
    test_rgb_packing_and_pixel_clipping();
    test_fill_clips_negative_and_oversized_rectangles();
    test_line_clipping_and_rejection();
    test_line_clipping_extreme_endpoint_grid();
    test_blit_clipping_padded_rows_and_validation();
    test_bitmap_text_and_bounded_cursor();
    test_lowercase_glyphs_are_distinct_and_bounded();
    assert(strcmp(asteros_renderer_status_message(ASTEROS_RENDERER_OK),
                  "Renderer surface ready") == 0);
    puts("renderer: clipped 32-bpp drawing primitives passed");
    return 0;
}
