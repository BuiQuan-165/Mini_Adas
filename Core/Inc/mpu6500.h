#ifndef MPU6500_H
#define MPU6500_H

#include "stm32f1xx.h"

// Khai báo các biến thô toàn cục để có thể debug hoặc dùng ở main
extern int16_t ax_raw, ay_raw, az_raw;
extern int16_t gx_raw, gy_raw, gz_raw;

// Biến lưu góc Yaw để chạy thuật toán PID
extern volatile float yawAngle;

uint8_t MPU6500_Init(void);
void MPU6500_Calibrate(void);
void MPU6500_UpdateYaw(void);
void MPU6500_Read_Gyro(float *gx, float *gy, float *gz);

#endif /* MPU6500_H */
