#ifndef CONFIG_H
#define CONFIG_H

#include "stm32f1xx.h"
#include <stdint.h>
#include <math.h>

// Hệ thống
#define SYSCLK 64000000UL
#define PWM_PERIOD 999U

// Chiều động cơ và PID
#define MOTOR_L_DIR -1
#define MOTOR_R_DIR -1
#define PID_DIR -1

// Hệ số PID
#define KP 17.0f
#define KI 0.1f
#define KD 2.0f
#define PID_LIMIT 100.0f // Giới hạn bù PWM tối đa

// Tốc độ động cơ
#define SPEED_FULL 450U
#define SPEED_HALF 300U
#define SPEED_TURN 300U
#define SPEED_BACK 350U

// Khoảng cách siêu âm
#define DIST_DANGER_F 15U
#define DIST_DANGER_L 10U
#define DIST_DANGER_R 10U
#define DIST_WARNING_F 60U
#define DIST_WARNING_L 15U
#define DIST_WARNING_R 15U
#define DIST_MAX 400U

// Khoảng cách lùi an toàn và phanh ABS
#define BACK_ESCAPE_MS 300U
#define ABS_BRAKE 25U

// Địa chỉ I2C (Dịch trái 1 bit để sẵn sàng nạp vào thanh ghi DR)
// OLED: Gốc 0x3C -> Dịch trái 1 bit thành 0x78
#define OLED_ADDR (0x3C<<1)

// MPU6500: Gốc 0x68 -> Dịch trái 1 bit thành 0xD0
#define MPU_ADDR  (0x68 << 1)

#endif
