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
#define OLED_GLYPH_WIDTH_PX 5
#define OLED_GLYPH_INDEX_SPACE 0 // entry 0 in s_font is the space, used for unknown characters
#define OLED_CHAR_SPACING_PX 1

typedef struct {
    char    c; // which character this is
    uint8_t columns[OLED_GLYPH_WIDTH_PX]; // 5 column bytes, bit 0 = top row
} oled_glyph_t;

/* 
5x7 font table for the characters the OLED display needs
The glyph data below was generated for this project with AI (Claude), 
each character was drawn as a 5x7 pixel grid and converted to column bytes.

It is not copied from any existing font.

Everything else in this module (lookup, drawing, framebuffer and I2C driver logic) is my own work.
*/
static const oled_glyph_t s_font[] = {
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00}},
    {'-', {0x00, 0x08, 0x08, 0x08, 0x00}},
    {'.', {0x00, 0x60, 0x60, 0x00, 0x00}},
    {':', {0x00, 0x36, 0x36, 0x00, 0x00}},
    {'0', {0x3E, 0x51, 0x49, 0x45, 0x3E}},
    {'1', {0x00, 0x42, 0x7F, 0x40, 0x00}},
    {'2', {0x42, 0x61, 0x51, 0x49, 0x46}},
    {'3', {0x21, 0x41, 0x45, 0x4B, 0x31}},
    {'4', {0x18, 0x14, 0x12, 0x7F, 0x10}},
    {'5', {0x27, 0x45, 0x45, 0x45, 0x39}},
    {'6', {0x3C, 0x4A, 0x49, 0x49, 0x30}},
    {'7', {0x01, 0x71, 0x09, 0x05, 0x03}},
    {'8', {0x36, 0x49, 0x49, 0x49, 0x36}},
    {'9', {0x06, 0x49, 0x49, 0x29, 0x1E}},
    {'T', {0x01, 0x01, 0x7F, 0x01, 0x01}},
    {'i', {0x00, 0x44, 0x7D, 0x40, 0x00}},
    {'l', {0x00, 0x41, 0x7F, 0x40, 0x00}},
    {'t', {0x04, 0x3F, 0x44, 0x40, 0x20}},
};
// End of generated font data

static uint8_t s_framebuffer[OLED_BUFFER_SIZE];

extern I2C_HandleTypeDef hi2c1;
// helpers
static bool oled_send_commands(uint8_t *bytes, uint16_t length) {
    return (HAL_I2C_Mem_Write(&hi2c1, OLED_ADDRESS_SHIFTED, OLED_CONTROL_COMMANDS, I2C_MEMADD_SIZE_8BIT, bytes, length, OLED_TIMEOUT_MS) == HAL_OK);
}

static bool oled_send_data(uint8_t *bytes, uint16_t length) {
    return (HAL_I2C_Mem_Write(&hi2c1, OLED_ADDRESS_SHIFTED, OLED_CONTROL_DATA, I2C_MEMADD_SIZE_8BIT, bytes, length, OLED_TIMEOUT_MS) == HAL_OK);
}

static const uint8_t * oled_font_lookup(char c) {
    int glyph_count = sizeof(s_font) / sizeof(s_font[0]); // total size / size of one
    for (int i = 0; i < glyph_count; i++) {
        if (c == s_font[i].c) {
            return s_font[i].columns;
        }
    }
    return s_font[OLED_GLYPH_INDEX_SPACE].columns; // unknown characters give ' ' (space)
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

void oled_draw_char(uint8_t page, uint8_t x, char c) {
    if (page >= OLED_PAGE_COUNT) {
        return;
    }
    const uint8_t *columns = oled_font_lookup(c);
    uint16_t byte_index = (page * OLED_WIDTH_PX + x);
    
    for (int i = 0; i < OLED_GLYPH_WIDTH_PX; i++) {
        if (x + i >= OLED_WIDTH_PX) {
            return;
        }
        s_framebuffer[byte_index + i] = columns[i];
    }
}

void oled_draw_string(uint8_t page, uint8_t x, const char *str) {
    for(int i = 0; str[i] != '\0'; i++) {
        oled_draw_char(page, x, str[i]);
        x += OLED_GLYPH_WIDTH_PX + OLED_CHAR_SPACING_PX;
        if (x >= OLED_WIDTH_PX) {
            return;
        }
    }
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
    if (page_number >= OLED_PAGE_COUNT) {
        return false;
    }

    uint8_t write_range[] = {
        OLED_CMD_SET_COL_RANGE, 0, OLED_WIDTH_PX - 1,
        OLED_CMD_SET_PAGE_RANGE, page_number, page_number
    };

    uint16_t page_start = page_number * OLED_WIDTH_PX;

    if (!oled_send_commands(write_range, sizeof(write_range)) || !oled_send_data(&s_framebuffer[page_start], OLED_WIDTH_PX)) {
        return false;
    }

    return true;
}