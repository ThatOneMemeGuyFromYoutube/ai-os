#include "framebuffer.h"

enum {
    MULTIBOOT_INFO_FLAGS_OFFSET = 0u,
    MULTIBOOT_FRAMEBUFFER_ADDRESS_OFFSET = 88u,
    MULTIBOOT_FRAMEBUFFER_PITCH_OFFSET = 96u,
    MULTIBOOT_FRAMEBUFFER_WIDTH_OFFSET = 100u,
    MULTIBOOT_FRAMEBUFFER_HEIGHT_OFFSET = 104u,
    MULTIBOOT_FRAMEBUFFER_BPP_OFFSET = 108u,
    MULTIBOOT_FRAMEBUFFER_TYPE_OFFSET = 109u,
    /* The Multiboot v1 union is 4-byte aligned after framebuffer_type. */
    MULTIBOOT_FRAMEBUFFER_COLOR_INFO_OFFSET = 112u,
    MULTIBOOT_FRAMEBUFFER_DIRECT_RGB = 1u
};

static uint32_t read_le32(const uint8_t *bytes) {
    return (uint32_t)bytes[0] |
           ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) |
           ((uint32_t)bytes[3] << 24);
}

static void clear_framebuffer(asteros_framebuffer_info_t *framebuffer) {
    framebuffer->address = 0u;
    framebuffer->pitch = 0u;
    framebuffer->width = 0u;
    framebuffer->height = 0u;
    framebuffer->byte_length = 0u;
    framebuffer->bits_per_pixel = 0u;
    framebuffer->bytes_per_pixel = 0u;
    framebuffer->red_position = 0u;
    framebuffer->red_mask_size = 0u;
    framebuffer->green_position = 0u;
    framebuffer->green_mask_size = 0u;
    framebuffer->blue_position = 0u;
    framebuffer->blue_mask_size = 0u;
}

static uint8_t make_channel_mask(uint8_t position, uint8_t size,
                                 uint32_t *mask) {
    if (!mask || size == 0u || size > 32u || position >= 32u ||
        (uint16_t)position + (uint16_t)size > 32u)
        return 0u;

    if (size == 32u) {
        if (position != 0u) return 0u;
        *mask = 0xFFFFFFFFu;
    } else {
        *mask = ((1u << size) - 1u) << position;
    }
    return 1u;
}

asteros_framebuffer_status_t asteros_framebuffer_parse_multiboot(
    uint32_t boot_magic, const uint8_t *boot_info,
    asteros_framebuffer_info_t *framebuffer) {
    uint32_t flags;
    uint32_t address;
    uint32_t pitch;
    uint32_t width;
    uint32_t height;
    uint32_t red_mask;
    uint32_t green_mask;
    uint32_t blue_mask;
    uint8_t bits_per_pixel;
    uint8_t framebuffer_type;
    uint8_t red_position;
    uint8_t red_size;
    uint8_t green_position;
    uint8_t green_size;
    uint8_t blue_position;
    uint8_t blue_size;
    uint32_t byte_length;

    if (!framebuffer) return ASTEROS_FRAMEBUFFER_INVALID_ARGUMENT;
    clear_framebuffer(framebuffer);
    if (boot_magic != ASTEROS_MULTIBOOT_BOOTLOADER_MAGIC)
        return ASTEROS_FRAMEBUFFER_INVALID_BOOT_MAGIC;
    if (!boot_info) return ASTEROS_FRAMEBUFFER_INVALID_ARGUMENT;

    flags = read_le32(boot_info + MULTIBOOT_INFO_FLAGS_OFFSET);
    if (!(flags & ASTEROS_MULTIBOOT_INFO_FRAMEBUFFER_FLAG))
        return ASTEROS_FRAMEBUFFER_NOT_AVAILABLE;

    framebuffer_type = boot_info[MULTIBOOT_FRAMEBUFFER_TYPE_OFFSET];
    if (framebuffer_type != MULTIBOOT_FRAMEBUFFER_DIRECT_RGB)
        return ASTEROS_FRAMEBUFFER_UNSUPPORTED_TYPE;
    bits_per_pixel = boot_info[MULTIBOOT_FRAMEBUFFER_BPP_OFFSET];
    red_position = boot_info[MULTIBOOT_FRAMEBUFFER_COLOR_INFO_OFFSET];
    red_size = boot_info[MULTIBOOT_FRAMEBUFFER_COLOR_INFO_OFFSET + 1u];
    green_position = boot_info[MULTIBOOT_FRAMEBUFFER_COLOR_INFO_OFFSET + 2u];
    green_size = boot_info[MULTIBOOT_FRAMEBUFFER_COLOR_INFO_OFFSET + 3u];
    blue_position = boot_info[MULTIBOOT_FRAMEBUFFER_COLOR_INFO_OFFSET + 4u];
    blue_size = boot_info[MULTIBOOT_FRAMEBUFFER_COLOR_INFO_OFFSET + 5u];
    /* Keep raw format bytes on failure for the About-screen diagnostic. */
    framebuffer->bits_per_pixel = bits_per_pixel;
    framebuffer->red_position = red_position;
    framebuffer->red_mask_size = red_size;
    framebuffer->green_position = green_position;
    framebuffer->green_mask_size = green_size;
    framebuffer->blue_position = blue_position;
    framebuffer->blue_mask_size = blue_size;
    if (bits_per_pixel != 32u)
        return ASTEROS_FRAMEBUFFER_UNSUPPORTED_BPP;

    address = read_le32(boot_info + MULTIBOOT_FRAMEBUFFER_ADDRESS_OFFSET);
    if (read_le32(boot_info + MULTIBOOT_FRAMEBUFFER_ADDRESS_OFFSET + 4u) != 0u ||
        address == 0u)
        return ASTEROS_FRAMEBUFFER_ADDRESS_OUT_OF_RANGE;

    pitch = read_le32(boot_info + MULTIBOOT_FRAMEBUFFER_PITCH_OFFSET);
    width = read_le32(boot_info + MULTIBOOT_FRAMEBUFFER_WIDTH_OFFSET);
    height = read_le32(boot_info + MULTIBOOT_FRAMEBUFFER_HEIGHT_OFFSET);
    if (width == 0u || height == 0u ||
        width > ASTEROS_FRAMEBUFFER_MAX_WIDTH ||
        height > ASTEROS_FRAMEBUFFER_MAX_HEIGHT ||
        pitch < width * 4u)
        return ASTEROS_FRAMEBUFFER_INVALID_GEOMETRY;

    if (pitch > ASTEROS_FRAMEBUFFER_MAX_BYTES / height)
        return ASTEROS_FRAMEBUFFER_INVALID_GEOMETRY;
    byte_length = pitch * height;
    if (byte_length == 0u)
        return ASTEROS_FRAMEBUFFER_INVALID_GEOMETRY;
    /* Permit an extent ending exactly at 4 GiB, but never wrap past it. */
    if (byte_length > 0xFFFFFFFFu - address + 1u)
        return ASTEROS_FRAMEBUFFER_ADDRESS_OUT_OF_RANGE;

    if (!make_channel_mask(red_position, red_size, &red_mask) ||
        !make_channel_mask(green_position, green_size, &green_mask) ||
        !make_channel_mask(blue_position, blue_size, &blue_mask) ||
        (red_mask & green_mask) != 0u ||
        (red_mask & blue_mask) != 0u ||
        (green_mask & blue_mask) != 0u)
        return ASTEROS_FRAMEBUFFER_INVALID_COLOR_MASKS;

    framebuffer->address = address;
    framebuffer->pitch = pitch;
    framebuffer->width = width;
    framebuffer->height = height;
    framebuffer->byte_length = byte_length;
    framebuffer->bytes_per_pixel = 4u;
    return ASTEROS_FRAMEBUFFER_OK;
}

const char *asteros_framebuffer_status_message(
    asteros_framebuffer_status_t status) {
    switch (status) {
        case ASTEROS_FRAMEBUFFER_OK: return "Framebuffer metadata validated";
        case ASTEROS_FRAMEBUFFER_INVALID_ARGUMENT: return "Invalid framebuffer parser argument";
        case ASTEROS_FRAMEBUFFER_INVALID_BOOT_MAGIC: return "Invalid Multiboot boot magic";
        case ASTEROS_FRAMEBUFFER_NOT_AVAILABLE: return "No Multiboot framebuffer was supplied";
        case ASTEROS_FRAMEBUFFER_UNSUPPORTED_TYPE: return "Unsupported Multiboot framebuffer type";
        case ASTEROS_FRAMEBUFFER_UNSUPPORTED_BPP: return "Unsupported framebuffer depth (requires 32 bpp)";
        case ASTEROS_FRAMEBUFFER_INVALID_COLOR_MASKS: return "Invalid RGB framebuffer channel masks";
        case ASTEROS_FRAMEBUFFER_INVALID_GEOMETRY: return "Invalid framebuffer geometry or extent";
        case ASTEROS_FRAMEBUFFER_ADDRESS_OUT_OF_RANGE: return "Framebuffer is outside the i386 address space";
        default: return "Unknown framebuffer error";
    }
}
