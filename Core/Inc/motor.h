#ifndef MOTOR_H
#define MOTOR_H

#include "stm32f1xx.h"
#include "config.h"

void motor_init(void);

void motor_drive(int L, int R);
void motor_stop(void);
void motor_emergency_abs(void);

#endif
