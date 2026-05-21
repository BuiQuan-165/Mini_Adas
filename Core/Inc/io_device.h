#ifndef IO_DEVICE_H
#define IO_DEVICE_H
#include "config.h"

void io_init(void);
void led_set(uint8_t r, uint8_t y, uint8_t g);
void buzzer_set(uint8_t state);

#endif
