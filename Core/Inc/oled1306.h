#ifndef OLED_H
#define OLED_H

#include <stdint.h>
#include "config.h"

void oled_init(void);
void oled_clear(void);
void oled_flush(void);
void oled_str(uint8_t pg, uint8_t col, const char *s);
void oled_num(uint8_t pg, uint8_t col, int32_t v);

#endif
