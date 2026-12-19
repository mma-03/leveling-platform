#include "oled.h"
#include "main.h"
#include <string.h>

#define OLED_PAGE_HEIGHT_PX 8
#define OLED_PAGE_COUNT (OLED_HEIGHT_PX / OLED_PAGE_HEIGHT_PX)
#define OLED_BUFFER_SIZE (OLED_WIDTH_PX * OLED_PAGE_COUNT)
#define OLED_ADDRESS 0x3C
#define OLED_ADDRESS_SHIFTED (OLED_ADDRESS << 1)
#define OLED_TIMEOUT_MS 50 // Timeout must be longer than the longest transfer (full screen: 23 ms at 400kHz)
#define OLED_CONTROL_COMMANDS 0x00
#define OLED_CONTROL_DATA 0x40
#define OLED_CMD_SET_COL_RANGE 0x21
#define OLED_CMD_SET_PAGE_RANGE 0x22

static uint8_t s_framebuffer[OLED_BUFFER_SIZE];

extern I2C_HandleTypeDef hi2c1;
// helpers
static bool oled_send_commands(uint8_t *bytes, uint16_t length) {
    return (HAL_I2C_Mem_Write(&hi2c1, OLED_ADDRESS_SHIFTED, OLED_CONTROL_COMMANDS, I2C_MEMADD_SIZE_8BIT, bytes, length, OLED_TIMEOUT_MS) == HAL_OK);
}

static bool oled_send_data(uint8_t *bytes, uint16_t length) {
    return (HAL_I2C_Mem_Write(&hi2c1, OLED_ADDRESS_SHIFTED, OLED_CONTROL_DATA, I2C_MEMADD_SIZE_8BIT, bytes, length, OLED_TIMEOUT_MS) == HAL_OK);
}

bool oled_init(void) {
    uint8_t init_config[] = {
        0xAE,       // display off while configuring
        0x8D, 0x14, // charge pump on, screen needs a higher voltage
        0x20, 0x00, // horizontal addressing mode
        0xA1, 0xC8, // flip left/right and top/bottom so image isn't mirrored
        0xA4,       // display uses RAM
        0xA6,       // normal display (not inverted)
        0xAF        // display on
    };

    if (!oled_send_commands(init_config, sizeof(init_config))) {
        return false;
    }

    return true;
}

void oled_clear(void) {
    memset(s_framebuffer, 0, sizeof(s_framebuffer)); // every pixel off
}

void oled_set_pixel(uint8_t x, uint8_t y) {
    // clipping
    // if x or y is off the screen, return
    if (x >= OLED_WIDTH_PX || y >= OLED_HEIGHT_PX) {
        return;
    }

    // find the byte
    uint16_t byte_index = (y / OLED_PAGE_HEIGHT_PX) * OLED_WIDTH_PX + x;

    // find the bit
    uint8_t bit = y % OLED_PAGE_HEIGHT_PX;

    // turn that bit on without changing the rest
    s_framebuffer[byte_index] |= 0x01 << bit;
}

bool oled_update(void) {
    // set write range to whole screen
    uint8_t write_range[] = {
        OLED_CMD_SET_COL_RANGE, 0, OLED_WIDTH_PX - 1,
        OLED_CMD_SET_PAGE_RANGE, 0, OLED_PAGE_COUNT - 1 
    };
    // send commands + the whole framebuffer
    if (!oled_send_commands(write_range, sizeof(write_range)) || !oled_send_data(s_framebuffer, OLED_BUFFER_SIZE)) {
        return false;
    }

    return true;
}

bool oled_update_page(uint8_t page_number) {
    return true;
}