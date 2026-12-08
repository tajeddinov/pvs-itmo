#ifndef OLED_H
#define OLED_H
#include <stdbool.h>
#include <stdint.h>
bool oled_init(void);
void oled_clear(void);
void oled_pixel(uint8_t x, uint8_t y, bool on);
void oled_text(uint8_t x, uint8_t page, const char *text);
bool oled_show(void);
#endif
