#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "framebuffer.h"

#define MULTIBOOT_INFO_SIZE 118u

static uint8_t boot_info[MULTIBOOT_INFO_SIZE];

static void write_le32(uint8_t *bytes, uint32_t value) {
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
    bytes[2] = (uint8_t)(value >> 16);
    bytes[3] = (uint8_t)(value >> 24);
}

static void make_valid_info(void) {
    memset(boot_info, 0, sizeof boot_info);
    write_le32(boot_info, ASTEROS_MULTIBOOT_INFO_FRAMEBUFFER_FLAG);
    write_le32(boot_info + 88u, 0xE0000000u);
    write_le32(boot_info + 96u, 4096u);
    write_le32(boot_info + 100u, 1024u);
    write_le32(boot_info + 104u, 768u);
    boot_info[108] = 32u;
    boot_info[109] = 1u;
    /* The Multiboot v1 color-info union is 4-byte aligned at offset 112. */
    boot_info[114] = 16u; boot_info[113] = 8u;
    boot_info[114] = 8u;  boot_info[115] = 8u;
    boot_info[116] = 0u;  boot_info[117] = 8u;
}

static void expect_status(asteros_framebuffer_status_t expected) {
    asteros_framebuffer_info_t framebuffer;
    memset(&framebuffer, 0xA5, sizeof framebuffer);
    assert(asteros_framebuffer_parse_multiboot(
        ASTEROS_MULTIBOOT_BOOTLOADER_MAGIC, boot_info,
        &framebuffer) == expected);
    if (expected != ASTEROS_FRAMEBUFFER_OK) {
        assert(framebuffer.address == 0u);
        assert(framebuffer.pitch == 0u);
        assert(framebuffer.width == 0u);
        assert(framebuffer.height == 0u);
        assert(framebuffer.byte_length == 0u);
        assert(framebuffer.bytes_per_pixel == 0u);
    }
}

static void test_valid_direct_rgb_descriptor(void) {
    asteros_framebuffer_info_t framebuffer;
    make_valid_info();
    assert(asteros_framebuffer_parse_multiboot(
        ASTEROS_MULTIBOOT_BOOTLOADER_MAGIC, boot_info,
        &framebuffer) == ASTEROS_FRAMEBUFFER_OK);
    assert(framebuffer.address == 0xE0000000u);
    assert(framebuffer.pitch == 4096u);
    assert(framebuffer.width == 1024u);
    assert(framebuffer.height == 768u);
    assert(framebuffer.byte_length == 4096u * 768u);
    assert(framebuffer.bits_per_pixel == 32u);
    assert(framebuffer.bytes_per_pixel == 4u);
    assert(framebuffer.red_position == 16u && framebuffer.red_mask_size == 8u);
    assert(framebuffer.green_position == 8u && framebuffer.green_mask_size == 8u);
    assert(framebuffer.blue_position == 0u && framebuffer.blue_mask_size == 8u);
}

static void test_grub_aligned_color_union_layout(void) {
    asteros_framebuffer_info_t framebuffer;
    make_valid_info();
    /* Bytes observed in the QEMU GRUB handoff: two alignment bytes after
       framebuffer_type, followed by 00/00, 10/08, 08/08 at offset 112. */
    boot_info[110] = 0u;
    boot_info[111] = 0u;
    assert(asteros_framebuffer_parse_multiboot(
        ASTEROS_MULTIBOOT_BOOTLOADER_MAGIC, boot_info,
        &framebuffer) == ASTEROS_FRAMEBUFFER_OK);
    assert(framebuffer.red_position == 16u && framebuffer.red_mask_size == 8u);
    assert(framebuffer.green_position == 8u && framebuffer.green_mask_size == 8u);
    assert(framebuffer.blue_position == 0u && framebuffer.blue_mask_size == 8u);
}

static void test_boot_magic_and_optional_flag(void) {
    asteros_framebuffer_info_t framebuffer;
    memset(&framebuffer, 0xA5, sizeof framebuffer);
    assert(asteros_framebuffer_parse_multiboot(
        0u, (const uint8_t *)(uintptr_t)1u, &framebuffer) ==
        ASTEROS_FRAMEBUFFER_INVALID_BOOT_MAGIC);
    assert(framebuffer.address == 0u);

    make_valid_info();
    write_le32(boot_info, 0u);
    expect_status(ASTEROS_FRAMEBUFFER_NOT_AVAILABLE);
    assert(asteros_framebuffer_parse_multiboot(
        ASTEROS_MULTIBOOT_BOOTLOADER_MAGIC, 0, &framebuffer) ==
        ASTEROS_FRAMEBUFFER_INVALID_ARGUMENT);
    assert(asteros_framebuffer_parse_multiboot(
        ASTEROS_MULTIBOOT_BOOTLOADER_MAGIC, boot_info, 0) ==
        ASTEROS_FRAMEBUFFER_INVALID_ARGUMENT);
}

static void test_unsupported_types_and_pixel_formats(void) {
    make_valid_info();
    boot_info[109] = 0u;
    expect_status(ASTEROS_FRAMEBUFFER_UNSUPPORTED_TYPE);

    make_valid_info();
    boot_info[109] = 2u;
    expect_status(ASTEROS_FRAMEBUFFER_UNSUPPORTED_TYPE);

    make_valid_info();
    boot_info[108] = 24u;
    expect_status(ASTEROS_FRAMEBUFFER_UNSUPPORTED_BPP);

    make_valid_info();
    boot_info[113] = 0u;
    expect_status(ASTEROS_FRAMEBUFFER_INVALID_COLOR_MASKS);
    {
        asteros_framebuffer_info_t framebuffer;
        assert(asteros_framebuffer_parse_multiboot(
            ASTEROS_MULTIBOOT_BOOTLOADER_MAGIC, boot_info,
            &framebuffer) == ASTEROS_FRAMEBUFFER_INVALID_COLOR_MASKS);
        assert(framebuffer.bits_per_pixel == 32u);
        assert(framebuffer.red_position == 16u);
        assert(framebuffer.red_mask_size == 0u);
        assert(framebuffer.green_position == 8u);
        assert(framebuffer.green_mask_size == 8u);
    }

    make_valid_info();
    boot_info[112] = 16u;
    expect_status(ASTEROS_FRAMEBUFFER_INVALID_COLOR_MASKS);

    make_valid_info();
    boot_info[112] = 28u;
    expect_status(ASTEROS_FRAMEBUFFER_INVALID_COLOR_MASKS);
}

static void test_geometry_and_extent_bounds(void) {
    make_valid_info();
    write_le32(boot_info + 100u, 0u);
    expect_status(ASTEROS_FRAMEBUFFER_INVALID_GEOMETRY);

    make_valid_info();
    write_le32(boot_info + 104u, 0u);
    expect_status(ASTEROS_FRAMEBUFFER_INVALID_GEOMETRY);

    make_valid_info();
    write_le32(boot_info + 100u, ASTEROS_FRAMEBUFFER_MAX_WIDTH + 1u);
    expect_status(ASTEROS_FRAMEBUFFER_INVALID_GEOMETRY);

    make_valid_info();
    write_le32(boot_info + 104u, ASTEROS_FRAMEBUFFER_MAX_HEIGHT + 1u);
    expect_status(ASTEROS_FRAMEBUFFER_INVALID_GEOMETRY);

    make_valid_info();
    write_le32(boot_info + 96u, 4095u);
    expect_status(ASTEROS_FRAMEBUFFER_INVALID_GEOMETRY);

    make_valid_info();
    write_le32(boot_info + 96u, 0xFFFFFFFFu);
    write_le32(boot_info + 104u, 2u);
    expect_status(ASTEROS_FRAMEBUFFER_INVALID_GEOMETRY);
}

static void test_i386_address_bounds(void) {
    make_valid_info();
    write_le32(boot_info + 92u, 1u);
    expect_status(ASTEROS_FRAMEBUFFER_ADDRESS_OUT_OF_RANGE);

    make_valid_info();
    write_le32(boot_info + 88u, 0u);
    expect_status(ASTEROS_FRAMEBUFFER_ADDRESS_OUT_OF_RANGE);

    make_valid_info();
    write_le32(boot_info + 88u, 0xFFF00000u);
    expect_status(ASTEROS_FRAMEBUFFER_ADDRESS_OUT_OF_RANGE);
}

static void test_extent_may_end_exactly_at_four_gib(void) {
    asteros_framebuffer_info_t framebuffer;
    make_valid_info();
    write_le32(boot_info + 88u, 0xFFF00000u);
    write_le32(boot_info + 104u, 256u);
    assert(asteros_framebuffer_parse_multiboot(
        ASTEROS_MULTIBOOT_BOOTLOADER_MAGIC, boot_info,
        &framebuffer) == ASTEROS_FRAMEBUFFER_OK);
    assert(framebuffer.address == 0xFFF00000u);
    assert(framebuffer.byte_length == 0x00100000u);
}

int main(void) {
    test_valid_direct_rgb_descriptor();
    test_grub_aligned_color_union_layout();
    test_boot_magic_and_optional_flag();
    test_unsupported_types_and_pixel_formats();
    test_geometry_and_extent_bounds();
    test_i386_address_bounds();
    test_extent_may_end_exactly_at_four_gib();
    assert(strcmp(asteros_framebuffer_status_message(ASTEROS_FRAMEBUFFER_OK),
                  "Framebuffer metadata validated") == 0);
    puts("framebuffer: Multiboot descriptor tests passed");
    return 0;
}
