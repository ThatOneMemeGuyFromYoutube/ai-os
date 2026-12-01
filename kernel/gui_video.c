#include "gui_video.h"

static const uint8_t vga_palette[16][3] = {
    {  0u,   0u,   0u}, {  0u,   0u, 170u},
    {  0u, 170u,   0u}, {  0u, 170u, 170u},
    {170u,   0u,   0u}, {170u,   0u, 170u},
    {170u,  85u,   0u}, {170u, 170u, 170u},
    { 85u,  85u,  85u}, { 85u,  85u, 255u},
    { 85u, 255u,  85u}, { 85u, 255u, 255u},
    {255u,  85u,  85u}, {255u,  85u, 255u},
    {255u, 255u,  85u}, {255u, 255u, 255u}
};

asteros_gui_video_status_t asteros_gui_video_init(
    asteros_gui_video_t *video,
    const asteros_framebuffer_info_t *info,
    volatile uint8_t *pixels) {
    asteros_renderer_status_t renderer_status;
    uint8_t index;
    uint16_t cell_index;

    if (!video) return ASTEROS_GUI_VIDEO_INVALID_ARGUMENT;
    video->active = 0u;
    video->origin_x = 0u;
    video->origin_y = 0u;
    renderer_status = asteros_renderer_init(&video->renderer, info, pixels);
    if (renderer_status != ASTEROS_RENDERER_OK)
        return ASTEROS_GUI_VIDEO_RENDERER_ERROR;
    if (info->address == 0u ||
        info->byte_length > 0xFFFFFFFFu - info->address + 1u)
        return ASTEROS_GUI_VIDEO_RENDERER_ERROR;
    if (info->width < ASTEROS_GUI_VIDEO_WIDTH ||
        info->height < ASTEROS_GUI_VIDEO_HEIGHT)
        return ASTEROS_GUI_VIDEO_UNSUPPORTED_GEOMETRY;

    video->origin_x = (uint16_t)((info->width - ASTEROS_GUI_VIDEO_WIDTH) / 2u);
    video->origin_y = (uint16_t)((info->height - ASTEROS_GUI_VIDEO_HEIGHT) / 2u);
    for (index = 0u; index < 16u; index++) {
        video->foreground[index] = asteros_renderer_pack_rgb(
            &video->renderer, vga_palette[index][0],
            vga_palette[index][1], vga_palette[index][2]);
        if (index < 8u)
            video->background[index] = video->foreground[index];
    }
    for (cell_index = 0u; cell_index < ASTEROS_GUI_VIDEO_CELL_COUNT; cell_index++)
        video->previous[cell_index] = 0xFFFFu;

    /* Remove any GRUB graphics-terminal remnants outside the cell grid. */
    asteros_renderer_fill_rect(&video->renderer, 0, 0,
        video->renderer.width, video->renderer.height,
        video->background[0]);
    video->active = 1u;
    return ASTEROS_GUI_VIDEO_OK;
}

uint16_t asteros_gui_video_present(
    asteros_gui_video_t *video,
    const volatile uint16_t cells[ASTEROS_GUI_VIDEO_CELL_COUNT]) {
    uint16_t index;
    uint16_t changed = 0u;

    if (!video || !video->active || !cells) return 0u;
    for (index = 0u; index < ASTEROS_GUI_VIDEO_CELL_COUNT; index++) {
        uint16_t value = cells[index];
        uint8_t character;
        uint8_t attribute;
        uint32_t column;
        uint32_t row;
        uint32_t x;
        uint32_t y;
        char glyph[2];

        if (value == video->previous[index]) continue;
        video->previous[index] = value;
        character = (uint8_t)value;
        attribute = (uint8_t)(value >> 8);
        column = (uint32_t)index % ASTEROS_GUI_VIDEO_COLUMNS;
        row = (uint32_t)index / ASTEROS_GUI_VIDEO_COLUMNS;
        x = (uint32_t)video->origin_x +
            column * ASTEROS_GUI_VIDEO_CELL_WIDTH;
        y = (uint32_t)video->origin_y +
            row * ASTEROS_GUI_VIDEO_CELL_HEIGHT;

        asteros_renderer_fill_rect(&video->renderer, (int32_t)x, (int32_t)y,
            ASTEROS_GUI_VIDEO_CELL_WIDTH, ASTEROS_GUI_VIDEO_CELL_HEIGHT,
            video->background[(attribute >> 4) & 0x07u]);
        if (character >= 0x20u && character != 0x7Fu) {
            glyph[0] = (char)character;
            glyph[1] = '\0';
            (void)asteros_renderer_draw_text(&video->renderer,
                (int32_t)x + 1, (int32_t)y + 4, glyph, 1u,
                video->foreground[attribute & 0x0Fu]);
        }
        changed++;
    }
    return changed;
}

const char *asteros_gui_video_status_message(
    asteros_gui_video_status_t status) {
    switch (status) {
        case ASTEROS_GUI_VIDEO_OK: return "Pixel cell renderer ready";
        case ASTEROS_GUI_VIDEO_INVALID_ARGUMENT:
            return "Invalid GUI video argument";
        case ASTEROS_GUI_VIDEO_UNSUPPORTED_GEOMETRY:
            return "Framebuffer is smaller than the 80x25 pixel grid";
        case ASTEROS_GUI_VIDEO_RENDERER_ERROR:
            return "Framebuffer renderer could not bind the surface";
        default: return "Unknown GUI video error";
    }
}
