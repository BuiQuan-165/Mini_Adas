#include "pid.h"

void PID_Init(PID_TypeDef *pid, float p, float i, float d, float limit)
{
    pid->Kp = p;
    pid->Ki = i;
    pid->Kd = d;

    pid->setpoint = 0.0f;
    pid->integral = 0.0f;
    pid->prev_error = 0.0f;

    pid->out_max = limit;
    pid->out_min = -limit;
}

void PID_Reset(PID_TypeDef *pid)
{
    pid->integral = 0.0f;
    pid->prev_error = 0.0f;
}

float PID_Compute(PID_TypeDef *pid, float current_val, float dt)
{
    if (dt <= 0.001f) return 0.0f;

    // Tính sai số
    float error = pid->setpoint - current_val;

    // Khâu P
    float Pout = pid->Kp * error;

    // Khâu I
    pid->integral += error * dt;
    float Iout = pid->Ki * pid->integral;

    // Anti-Windup (Chống tràn khâu I khi xe bị kẹt)
    if (Iout > pid->out_max) Iout = pid->out_max;
    else if (Iout < pid->out_min) Iout = pid->out_min;

    // Khâu D
    float derivative = (error - pid->prev_error) / dt;
    float Dout = pid->Kd * derivative;

    // Lưu lại sai số cho lần chạy sau
    pid->prev_error = error;

    // Tổng hợp Output
    float output = Pout + Iout + Dout;

    // Cắt ngọn (Clamp) giới hạn bù tốc độ (Để xe không bị giật, lật ngửa)
    if (output > pid->out_max) output = pid->out_max;
    else if (output < pid->out_min) output = pid->out_min;

    return output;
}
