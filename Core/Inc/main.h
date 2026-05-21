#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx.h"
#include "config.h"

/*
[ĐỘNG CƠ & ENCODER]
- PA0 : ENCODER Trái C1 (EXTI0)
- PA1 : ENCODER Trái C2
- PA6 : ENCODER Phải C1 (EXTI9_5)
- PA7 : ENCODER Phải C2
- PB6 : DRV8833 AIN2 (Trái Lùi - TIM4_CH1)
- PB7 : DRV8833 AIN1 (Trái Tiến - TIM4_CH2)
- PB8 : DRV8833 BIN1 (Phải Tiến - TIM4_CH3)
- PB9 : DRV8833 BIN2 (Phải Lùi - TIM4_CH4)

[CẢM BIẾN SIÊU ÂM]
- PB12: TRIG_FRONT, PA8 : ECHO_FRONT (EXTI9_5)
- PB13: TRIG_RIGHT, PA9 : ECHO_RIGHT (EXTI9_5)
- PB14: TRIG_LEFT, PA10: ECHO_LEFT (EXTI15_10)

[I2C & MPU & OLED]
- PB10: SCL (I2C2), PB11: SDA (I2C2)

[GIAO TIẾP & BÁO HIỆU]
- PA2 : TX (HC-05), PA3 : RX (HC-05)
- PA4 : LED_YELLOW, PA5 : LED_GREEN
- PB1 : LED_RED, PB0 : BUZZER
*/

// Trạng thái xe
typedef enum {
    ROBOT_IDLE = 0, // Đứng im chờ lệnh
    ROBOT_MANUAL, // Lái bằng tay qua Bluetooth (App điện thoại)
    ROBOT_AUTONOMOUS  // Tự động né vật cản và giữ góc Yaw
} RobotState_t;

// Biến toàn cục lưu trạng thái xe (main.c)
extern RobotState_t robot_state;

#ifdef __cplusplus
}
#endif

#endif
