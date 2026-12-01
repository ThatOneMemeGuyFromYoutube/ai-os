#ifndef ASTEROS_FRAMEBUFFER_H
#define ASTEROS_FRAMEBUFFER_H

#include <stdint.h>

#define ASTEROS_MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002u
#define ASTEROS_MULTIBOOT_INFO_FRAMEBUFFER_FLAG (1u << 12)
#define ASTEROS_FRAMEBUFFER_MAX_WIDTH 8192u
#define ASTEROS_FRAMEBUFFER_MAX_HEIGHT 8192u
#define ASTEROS_FRAMEBUFFER_MAX_BYTES 0x10000000u /* 256 MiB */

typedef enum {
    ASTEROS_FRAMEBUFFER_OK = 0,
    ASTEROS_FRAMEBUFFER_INVALID_ARGUMENT,
    ASTEROS_FRAMEBUFFER_INVALID_BOOT_MAGIC,
    ASTEROS_FRAMEBUFFER_NOT_AVAILABLE,
    ASTEROS_FRAMEBUFFER_UNSUPPORTED_TYPE,
    ASTEROS_FRAMEBUFFER_UNSUPPORTED_BPP,
    ASTEROS_FRAMEBUFFER_INVALID_COLOR_MASKS,
    ASTEROS_FRAMEBUFFER_INVALID_GEOMETRY,
    ASTEROS_FRAMEBUFFER_ADDRESS_OUT_OF_RANGE
} asteros_framebuffer_status_t;

typedef struct {
    uint32_t address;
    uint32_t pitch;
    uint32_t width;
    uint32_t height;
    uint32_t byte_length;
    uint8_t bits_per_pixel;
    uint8_t bytes_per_pixel;
    uint8_t red_position;
    uint8_t red_mask_size;
    uint8_t green_position;
    uint8_t green_mask_size;
    uint8_t blue_position;
    uint8_t blue_mask_size;
} asteros_framebuffer_info_t;

/* Parse the optional Multiboot v1 framebuffer extension. The kernel currently
   supports only 32-bpp direct-RGB surfaces addressable by i386. This routine
   validates metadata; it does not map, clear, or write the framebuffer. On a
   direct-RGB format error, raw bpp/channel fields remain available for
   diagnostics while the address/geometry/extent fields remain zero. */
asteros_framebuffer_status_t asteros_framebuffer_parse_multiboot(
    uint32_t boot_magic, const uint8_t *boot_info,
    asteros_framebuffer_info_t *framebuffer);

const char *asteros_framebuffer_status_message(
    asteros_framebuffer_status_t status);

#endif
