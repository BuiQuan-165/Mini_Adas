#ifndef ENCODER_H
#define ENCODER_H

#include "stm32f1xx.h"

// Biến lưu trữ số xung
extern volatile int32_t enc_L, enc_R;

void encoder_init(void);
void encoder_reset(void);

#endif
