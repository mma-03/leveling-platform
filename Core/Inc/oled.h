#ifndef OLED_H
#define OLED_H

#include <stdint.h>
#include <stdbool.h>

#define OLED_WIDTH_PX 128
#define OLED_HEIGHT_PX 64

bool oled_init(void);
void oled_clear(void);
void oled_set_pixel(uint8_t x, uint8_t y);
void oled_draw_char(uint8_t page, uint8_t x, char c);
void oled_draw_string(uint8_t page, uint8_t x, const char *str);
bool oled_update(void);
bool oled_update_page(uint8_t page_number);

#endif