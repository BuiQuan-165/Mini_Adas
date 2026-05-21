#ifndef PID_H
#define PID_H

#include <stdint.h>

typedef struct {
    float Kp;
    float Ki;
    float Kd;

    float setpoint; // Góc mục tiêu
    float integral;  // Biến cộng dồn I
    float prev_error; // Sai số của chu kỳ trước để tính D

    // Giới hạn đầu ra lớn và nhỏ nhất
    float out_max;
    float out_min;
} PID_TypeDef;

void PID_Init(PID_TypeDef *pid, float p, float i, float d, float limit);
void PID_Reset(PID_TypeDef *pid);
float PID_Compute(PID_TypeDef *pid, float current_val, float dt);

#endif
