#include "gui_video.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#define TEST_WIDTH 640u
#define TEST_HEIGHT 480u
#define TEST_MAX_WIDTH 800u
#define TEST_MAX_HEIGHT 600u
#define TEST_PITCH (TEST_MAX_WIDTH * 4u + 16u)
#define TEST_BYTES (TEST_PITCH * TEST_MAX_HEIGHT)

static uint8_t pixels[TEST_BYTES];
static uint16_t cells[ASTEROS_GUI_VIDEO_CELL_COUNT];

static asteros_framebuffer_info_t make_info(uint32_t width, uint32_t height) {
    asteros_framebuffer_info_t info;
    info.address = 0xE0000000u;
    info.byte_length = TEST_PITCH * height;
    info.pitch = TEST_PITCH;
    info.width = width;
    info.height = height;
    info.bits_per_pixel = 32u;
    info.bytes_per_pixel = 4u;
    info.red_position = 16u;
    info.red_mask_size = 8u;
    info.green_position = 8u;
    info.green_mask_size = 8u;
    info.blue_position = 0u;
    info.blue_mask_size = 8u;
    return info;
}

static uint32_t read_pixel(uint32_t x, uint32_t y) {
    uint32_t offset = y * TEST_PITCH + x * 4u;
    return (uint32_t)pixels[offset] |
        ((uint32_t)pixels[offset + 1u] << 8) |
        ((uint32_t)pixels[offset + 2u] << 16) |
        ((uint32_t)pixels[offset + 3u] << 24);
}

static void fill_cells(uint16_t value) {
    uint16_t index;
    for (index = 0u; index < ASTEROS_GUI_VIDEO_CELL_COUNT; index++)
        cells[index] = value;
}

static void test_init_rejects_small_surfaces(void) {
    asteros_gui_video_t video;
    asteros_framebuffer_info_t info = make_info(639u, TEST_HEIGHT);
    assert(asteros_gui_video_init(&video, &info, pixels) ==
           ASTEROS_GUI_VIDEO_UNSUPPORTED_GEOMETRY);
    assert(asteros_gui_video_present(&video, cells) == 0u);
    info = make_info(TEST_WIDTH, 399u);
    assert(asteros_gui_video_init(&video, &info, pixels) ==
           ASTEROS_GUI_VIDEO_UNSUPPORTED_GEOMETRY);
}

static void test_cell_grid_is_centered_and_pitch_aware(void) {
    asteros_gui_video_t video;
    asteros_framebuffer_info_t info = make_info(TEST_WIDTH, TEST_HEIGHT);
    uint32_t index;
    for (index = 0u; index < TEST_BYTES; index++) pixels[index] = 0xA5u;
    fill_cells((uint16_t)(' ' | 0x0700u));
    cells[0] = (uint16_t)('A' | 0x1F00u);

    assert(asteros_gui_video_init(&video, &info, pixels) ==
           ASTEROS_GUI_VIDEO_OK);
    assert(video.origin_x == 0u && video.origin_y == 40u);
    assert(asteros_gui_video_present(&video, cells) ==
           ASTEROS_GUI_VIDEO_CELL_COUNT);
    assert(read_pixel(7u, 40u) == 0x000000AAu);
    assert(read_pixel(1u, 45u) == 0x00FFFFFFu);
    assert(read_pixel(TEST_WIDTH, 40u) == 0xA5A5A5A5u);
    assert(asteros_gui_video_present(&video, cells) == 0u);

    cells[0] = (uint16_t)('B' | 0x1F00u);
    assert(asteros_gui_video_present(&video, cells) == 1u);
    assert(read_pixel(1u, 44u) == 0x00FFFFFFu);
}

static void test_larger_surface_is_centered(void) {
    asteros_gui_video_t video;
    asteros_framebuffer_info_t info = make_info(800u, 600u);
    assert(asteros_gui_video_init(&video, &info, pixels) ==
           ASTEROS_GUI_VIDEO_OK);
    assert(video.origin_x == 80u && video.origin_y == 100u);
}

static void test_invalid_physical_extent_is_rejected(void) {
    asteros_gui_video_t video;
    asteros_framebuffer_info_t info = make_info(TEST_WIDTH, TEST_HEIGHT);
    info.address = 0xFFFFF000u;
    info.byte_length = TEST_PITCH * TEST_HEIGHT;
    assert(asteros_gui_video_init(&video, &info, pixels) ==
           ASTEROS_GUI_VIDEO_RENDERER_ERROR);
    assert(!video.active);
}

int main(void) {
    test_init_rejects_small_surfaces();
    test_cell_grid_is_centered_and_pitch_aware();
    test_larger_surface_is_centered();
    test_invalid_physical_extent_is_rejected();
    puts("gui-video: tests passed");
    return 0;
}
