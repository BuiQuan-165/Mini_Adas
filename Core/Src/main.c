#include "main.h"
#include "delay.h"
#include "io_device.h"
#include "motor.h"
#include "encoder.h"
#include "uart.h"
#include "hc05.h"
#include "i2c.h"
#include "oled1306.h"
#include "mpu6500.h"
#include "ultrasonic.h"
#include "pid.h"
#include <math.h>
#include <stdlib.h>

extern volatile uint8_t emergency_brake_flag;

// Nếu muốn như cũ bị lỗi Build: Xóa dòng extern này đi.
extern volatile uint8_t is_blind;

// Biến quản lý thời gian di chuyển
uint32_t t_brake = 0;
static uint32_t turn_cooldown_timer = 0;

// Biến bộ lọc chống nhiễu ảo siêu âm
static uint32_t safe_cooldown_timer = 0;

// Biến xử lý lùi
static uint32_t back_escape_timer = 0;
static uint8_t alley_clear_flag = 0;

// Biến tạm dừng siêu âm tránh đọc cũ
static uint32_t sensor_sync_timer = 0;
static uint8_t is_waiting_sync = 0;

static uint32_t blind_window_timer = 0;

// Khởi tạo mặt nạ ABS
volatile uint8_t abs_mute = 1;

RobotState_t robot_state = ROBOT_AUTONOMOUS;
PID_TypeDef yaw_pid;

// state: biến trạng thái
// 0: đi thẳng PID, tránh va chạm bên
// 1: xoay 90 độ, lùi xe
// 2: tạm dừng bánh tĩnh ổn định
// 3: khóa phanh abs lập tức
volatile uint8_t state = 0;
static uint8_t turn_dir = 0; // 1: trái, 2: phải, 3: lùi

void Clock_Init_64MHz(void)
{
    FLASH->ACR &= ~(0x07);
    FLASH->ACR |= 0x02;

    RCC->CFGR &= ~((0xF<<4) | (0x7<<8) | (0x7<<11));
    RCC->CFGR |= (0x4<<8);

    RCC->CFGR &= ~((1<<16) | (0xF<<18));
    RCC->CFGR |= (0xE<<18);

    RCC->CR |= (1<<24);
    while ((RCC->CR & (1<<25)) == 0);

    RCC->CFGR &= ~(0x3<<0);
    RCC->CFGR |= (0x2<<0);
    while ((RCC->CFGR & (0x3<<2)) != (0x2<<2));
}

void I2C_FastMode_Config(void)
{
    I2C2->CR1 &= ~(1<<0);

    I2C2->CR2 &= ~(0x3F);
    I2C2->CR2 |= 32;

    I2C2->CCR &= ~(1<<15);
    I2C2->CCR |= (1<<15);
    I2C2->CCR &= ~(1<<14);
    I2C2->CCR &= ~(0xFFF);
    I2C2->CCR |= 27;

    I2C2->TRISE = 11;
    I2C2->CR1 |= (1<<0);
}

static void update_oled_display(void)
{
    static uint32_t last_oled_time = 0;
    if (state == 1 || state == 2) return;

    if (millis() - last_oled_time >= 400)
    {
        last_oled_time = millis();
        oled_clear();

        if (robot_state == ROBOT_AUTONOMOUS) oled_str(0,0,"MODE: AUTO  ");
        else oled_str(0,0,"MODE: MANUAL");

        if (state == 3)
        {
            oled_str(1,0,"STATE: ABS BRAKE");
        }
        else if (df <= DIST_DANGER_F)
        {
            oled_str(1,0,"STATE: DANGER");
        }
        else if (millis() - safe_cooldown_timer < 800)
        {
            oled_str(1,0,"STATE: WARNING");
        }
        else
        {
            oled_str(1,0,"STATE: SAFE   ");
        }
        oled_str(2,0,"YAW: "); oled_num(2,35,(int32_t)yawAngle);
        oled_str(2,64,"F: ");  oled_num(2,84,(int32_t)df);
        oled_str(3,0,"L: ");   oled_num(3,20,(int32_t)dl);
        oled_str(3,64,"R: ");  oled_num(3,84,(int32_t)dr);
        oled_flush();
    }
}

int main(void)
{
    Clock_Init_64MHz();
    delay_init();
    io_init();
    motor_init();
    encoder_init();
    uart_init(9600);
    I2C2_Init();
    I2C_FastMode_Config();
    oled_init();
    ultrasonic_init();

    buzzer_set(1); delay_ms(100); buzzer_set(0);
    oled_clear(); oled_str(1,30,"CALIBRATING"); oled_flush();

    if (MPU6500_Init() == 0) {
        delay_ms(500);
        MPU6500_Calibrate();
    }

    buzzer_set(1); delay_ms(100); buzzer_set(0); delay_ms(100);
    buzzer_set(1); delay_ms(100); buzzer_set(0);

    PID_Init(&yaw_pid, KP, KI, KD, PID_LIMIT);
    uint32_t last_pid_time = millis();

    while (1)
    {
        ultrasonic_update_non_blocking();
        MPU6500_UpdateYaw();
        hc05_process_cmd();
        hc05_send_telemetry();
        update_oled_display();

        enc_L = TIM2->CNT;
        enc_R = TIM3->CNT;

        uint32_t now = millis();

        // Mode: auto
        if (robot_state == ROBOT_AUTONOMOUS)
        {
            if (emergency_brake_flag && state == 0 && df <= ABS_BRAKE) {
                state = 3;
            }

            if (now - last_pid_time >= 10)
            {
                float dt = (now - last_pid_time) / 1000.0f;
                last_pid_time = now;

                if (state == 0)
                {
                    uint8_t in_blind_window = (millis() - blind_window_timer < 500);
                    uint8_t danger_f = (df <= DIST_DANGER_F) && !in_blind_window;
                    uint8_t danger_l = (dl <= DIST_DANGER_L) && !in_blind_window;
                    uint8_t danger_r = (dr <= DIST_DANGER_R) && !in_blind_window;
                    uint8_t warning_f = (df <= DIST_WARNING_F) && !in_blind_window;
                    uint8_t warning_l = (dl <= DIST_WARNING_L) && !in_blind_window;
                    uint8_t warning_r = (dr <= DIST_WARNING_R) && !in_blind_window;
                    uint8_t allow_turn = (millis() - turn_cooldown_timer >= 500);

                    if ((millis() - turn_cooldown_timer <= 600) || warning_l || warning_r || danger_l || danger_r) {
                        abs_mute = 1;
                    } else {
                        abs_mute = 0;
                    }

                    if (danger_f || danger_l || danger_r || warning_f || warning_l || warning_r) {
                        safe_cooldown_timer = millis();
                    }

                    // ƯU tiên 1: Kẹt 3 mặt -> lùi
                    if (danger_l && danger_r && danger_f && allow_turn)
                    {
                        state = 1;
                        t_brake = 0;
                        turn_dir = 3;
                        back_escape_timer = 0;
                        alley_clear_flag = 0;

                        // Reset PID và ép góc về 0 ngay trước khi lùi để xe lùi thẳng tắp.
                        // Nếu muốn như cũ bị lùi vòng cung: Bôi đen xóa 3 dòng dưới đây đi.
                        PID_Reset(&yaw_pid);
                        yawAngle = 0.0f;
                        yaw_pid.setpoint = 0.0f;
                    }
                    // Ưu tiên 2: Kẹt phía trước -> delay chờ cân bằng xe rồi xoay 90 độ
                    else if (danger_f && allow_turn)
                    {
                        if (is_waiting_sync == 0)
                        {
                            is_waiting_sync = 1;
                            sensor_sync_timer = millis();
                            motor_stop();
                        }
                        else
                        {
                            if (millis() - sensor_sync_timer >= 150)
                            {
                                is_waiting_sync = 0;
                                state = 1;
                                t_brake = 0;

                                if (dl >= dr) turn_dir = 1;
                                else turn_dir = 2;
                            }
                            else {
                                motor_stop();
                            }
                        }
                    }
                    // Ưu tiên 3: Né sườn đa cấp độ
                    else if (danger_l || danger_r)
                    {
                        is_waiting_sync = 0;
                        led_set(0,1,0);

                        int bias = 0;
                        if (danger_l) bias = 40;
                        else if (danger_r) bias = -40;

                        int pwm_L = (int)SPEED_HALF + bias;
                        int pwm_R = (int)SPEED_HALF - bias;
                        motor_drive(pwm_L, pwm_R);

                        yaw_pid.integral = 0.0f;
                    }
                    // Đường thoáng: chạy thẳng PID
                    else
                    {
                        is_waiting_sync = 0;
                        float turn_offset = PID_Compute(&yaw_pid, yawAngle, dt);

                        if (millis() - safe_cooldown_timer < 800) {
                            led_set(0,1,0);
                            if (now % 500 < 100 && warning_f) buzzer_set(1); else buzzer_set(0);

                            int pwm_L = (int)SPEED_HALF + (int)(turn_offset * PID_DIR);
                            int pwm_R = (int)SPEED_HALF - (int)(turn_offset * PID_DIR);
                            motor_drive(pwm_L, pwm_R);
                        }
                        else {
                            led_set(0,0,1);
                            buzzer_set(0);
                            int pwm_L = (int)SPEED_FULL + (int)(turn_offset * PID_DIR);
                            int pwm_R = (int)SPEED_FULL - (int)(turn_offset * PID_DIR);
                            motor_drive(pwm_L, pwm_R);
                        }
                    }
                }

                // State: xoay hẻm cụt, lùi
                else if (state == 1)
                {
                    led_set(1,0,0);
                    buzzer_set(1);

                    // Xử lý lùi thoát hẻm (VẪN CẦN SIÊU ÂM ĐỂ DÒ HẺM)
                    if (turn_dir == 3)
                    {
                        float turn_offset = PID_Compute(&yaw_pid, yawAngle, dt);
                        int pwm_L = -(int)SPEED_BACK + (int)(turn_offset * PID_DIR);
                        int pwm_R = -(int)SPEED_BACK - (int)(turn_offset * PID_DIR);
                        motor_drive(pwm_L, pwm_R);

                        if (alley_clear_flag == 0)
                        {
                            if (dl > DIST_DANGER_L || dr > DIST_DANGER_R)
                            {
                                alley_clear_flag = 1;
                                back_escape_timer = millis();
                            }
                        }
                        else
                        {
                            if (millis() - back_escape_timer >= BACK_ESCAPE_MS)
                            {
                                motor_stop();
                                delay_ms(150);

                                if (dl >= dr) turn_dir = 1;
                                else turn_dir = 2;
                            }
                        }
                    }

                    // Khóa xoay 90 độ bằng mpu6500 với timeout chống treo
					if (turn_dir == 1 || turn_dir == 2)
					{
						is_blind = 1;
						df = 400; dl = 400; dr = 400;

						yawAngle = 0.0f;
						uint32_t turn_start_time = millis(); // Bấm giờ chống chết lâm sàng

						while (1)
						{
							MPU6500_UpdateYaw();
							float current_yaw = fabs(yawAngle);
							int current_speed;

							// Chạy full tốc độ lúc đầu
							if (current_yaw < 60.0f) {
								current_speed = SPEED_TURN;
							}
							// Giảm tốc nhưng không được yếu hơn 250 (Ngưỡng an toàn của N20)
							else {
								current_speed = 250;
							}

							if (turn_dir == 1) motor_drive(-current_speed, current_speed);
							else motor_drive(current_speed, -current_speed);

							// Đạt góc 88 độ hoặc kẹt quá 1500ms thì phải ngắt!
							if (current_yaw >= 83.0f || (millis() - turn_start_time > 1500))
							{
								motor_stop();
								break;
							}
						}
						delay_ms(50);
						is_blind = 0;
						state = 2;
					}
                }

                // Dừng để chốt hướng đi mới
                else if (state == 2)
                {
                    is_blind = 0;
                    motor_stop();
                    delay_ms(150);

                    // Ép xe vào chế độ WARNING, trong ít nhất 800ms
                    safe_cooldown_timer = millis();
                    blind_window_timer = millis();

                    yaw_pid.setpoint = yawAngle;
                    PID_Reset(&yaw_pid);

                    turn_cooldown_timer = millis();
                    abs_mute = 1;

                    state = 0;
                    last_pid_time = millis();
                }

                // State: abs
                else if (state == 3)
                {
                    motor_stop();
                    led_set(1,0,0);
                    buzzer_set(1);

                    if (df > ABS_BRAKE + 5)
                    {
                        emergency_brake_flag = 0;
                        state = 2;
                    }
                }
            }
        }
        // Mode: bluetooth
        else if (robot_state == ROBOT_MANUAL)
        {
            led_set(0,1,1);
            buzzer_set(0);
            state = 0;
            emergency_brake_flag = 0;
            last_pid_time = now;
        }
    }
}
