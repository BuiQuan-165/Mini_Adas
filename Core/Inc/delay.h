#ifndef DELAY_H
#define DELAY_H
#include "config.h"

void delay_init(void);
void delay_us(uint32_t us);
void delay_ms(uint32_t ms);
uint32_t millis(void);
uint32_t micros(void);

#endif
