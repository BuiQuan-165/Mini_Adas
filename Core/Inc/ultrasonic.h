#ifndef ULTRASONIC_H
#define ULTRASONIC_H
#include "config.h"

extern volatile uint32_t df, dr, dl;
extern volatile uint8_t is_blind;

void ultrasonic_init(void);
void ultrasonic_update_non_blocking(void);

#endif
