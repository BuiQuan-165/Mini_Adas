#include "stm32f1xx.h"
#include "ultrasonic.h"
#include "delay.h"
#include "encoder.h"
#include "motor.h"
#include "main.h"

volatile uint8_t is_blind = 0;

// Khoảng cách mặc định
volatile uint32_t df = 400, dr = 400, dl = 400;

// Biến lưu thời điểm ms
static uint32_t t0_f = 0, t0_r = 0, t0_l = 0;

// Bộ đếm thời gian ngắt ABS sau khi rẽ
static uint8_t prev_blind_state = 0;
static uint32_t turn_recover_timer = 0;

// Cờ báo ngắt dừng khẩn cấp khi có vật cản đột ngột xuất hiện
volatile uint8_t emergency_brake_flag = 0;
extern volatile uint8_t state;

// Bộ đếm xác thực chống vọt khoảng cách
static uint8_t front_danger_counter = 0;

extern volatile uint8_t abs_mute;

void ultrasonic_init(void)
{
    RCC->APB2ENR |= (1<<0) | (1<<2) | (1<<3);

    GPIOA->CRH &= ~((15<<(4*0)) | (15<<(4*1)) | (15<<(4*2)));
    GPIOA->CRH |=  ((8<<(4*0)) | (8<<(4*1)) | (8<<(4*2)));
    GPIOA->ODR &= ~((1<<8) | (1<<9) | (1<<10));

    GPIOB->CRH &= ~((15<<(4*4)) | (15<<(4*5)) | (15<<(4*6)));
    GPIOB->CRH |=  ((3<<(4*4)) | (3<<(4*5)) | (3<<(4*6)));
    GPIOB->ODR &= ~((1<<12) | (1<<13) | (1<<14));

    AFIO->EXTICR[2] &= ~((15<<(4*0)) | (15<<(4*1)) | (15<<(4*2)));

    EXTI->IMR |= (1<<8) | (1<<9) | (1<<10);

    EXTI->RTSR |= (1<<8) | (1<<9) | (1<<10);
    EXTI->FTSR |= (1<<8) | (1<<9) | (1<<10);

    NVIC_EnableIRQ(EXTI9_5_IRQn);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

static void trig_sensor(uint8_t pin)
{
    GPIOB->ODR &= ~(1<<pin);
    delay_us(2);
    GPIOB->ODR |= (1<<pin);
    delay_us(15);
    GPIOB->ODR &= ~(1<<pin);
}

void ultrasonic_update_non_blocking(void)
{
    static uint32_t last_trig_time = 0;
    static uint8_t sensor_idx = 0;

    if (millis() - last_trig_time >= 50)
    {
        last_trig_time = millis();
        if (sensor_idx == 0) {
            trig_sensor(12);
            sensor_idx = 1;
        }
        else if (sensor_idx == 1) {
            trig_sensor(13);
            sensor_idx = 2;
        }
        else {
            trig_sensor(14);
            sensor_idx = 0;
        }
    }
}

void EXTI9_5_IRQHandler(void)
{
	// Xe vừa rẽ 90 độ xong (is_blind chuyển từ 1 về 0)
	if (prev_blind_state == 1 && is_blind == 0) {
		turn_recover_timer = millis();
	}
	prev_blind_state = is_blind;
    // Cảm biến trước PA8
    if (EXTI->PR & (1<<8))
    {
        EXTI->PR = (1<<8);

        if (!is_blind)
        {
        	if (GPIOA->IDR & (1<<8)) {
				t0_f = micros(); // Sườn lên
			}
        	else
        	{
        		if (t0_f != 0) // Sườn xuống, đảm bảo trước đã có sườn lên
        		{
        			uint16_t dt_us = (uint16_t)(micros() - t0_f);
        			t0_f = 0; // Reset trạng thái chống lỗi ghép cặp sườn
        			if (dt_us > 150)
        			{
        				uint32_t dist = dt_us / 58;
						if (dist >= 1 && dist <= 400)
						{
							// Delay phanh khẩn cấp: bỏ qua trong 1500ms sau khi rẽ
							uint8_t turn_cooldown_ok = (millis() - turn_recover_timer > 1500);
							if (turn_cooldown_ok && (df != 400) && ((int32_t)df - (int32_t)dist > 15) && (dist <= ABS_BRAKE) && (robot_state == ROBOT_AUTONOMOUS) && (state == 0) && (abs_mute == 0))
							{
								front_danger_counter++;
								if (front_danger_counter >= 2)
								{
									motor_emergency_abs();
									emergency_brake_flag = 1;
									front_danger_counter = 0;
									df = dist;
								}
							}
							else
							{
								front_danger_counter = 0;

								// Lọc bất đối xứng: Ccống mù sóng do tường xéo
								// Khoảng cách đột ngột nhảy vọt -> Ép tăng từ từ tối đa 20cm/lần
								if ((int32_t)dist - (int32_t)df > 20) {
									df += 20;
								} else {
									df = dist;
								}
							}
						}
        			}
        		}
			}
        }
    }

    // Cảm biến phải PA9
    if (EXTI->PR & (1<<9))
    {
        EXTI->PR = (1<<9);
        if (!is_blind)
        {
        	if (GPIOA->IDR & (1<<9)) {
				t0_r = micros();
			} else {
				if (t0_r != 0)
				{
					uint16_t dt_us = (uint16_t)(micros() - t0_r);
					t0_r = 0;
					if (dt_us >150)
					{
						uint32_t dist = dt_us / 58;
						if (dist >= 1 && dist <= 400) {
							// Lọc chống mù sóng sườn
							if ((int32_t)dist - (int32_t)dr > 20) dr += 20;
							else dr = dist;
						}
					}
				}

			}
        }
    }
}

// Cảm biến trái PA10
void EXTI15_10_IRQHandler(void)
{
    if (EXTI->PR & (1<<10))
    {
        EXTI->PR = (1<<10);
        if (!is_blind)
        {
        	if (GPIOA->IDR & (1<<10)) {
				t0_l = micros();
			} else {
				if (t0_l != 0)
				{
					uint16_t dt_us = (uint16_t)(micros() - t0_l);
					t0_l = 0;
					if (dt_us > 150)
					{
						uint32_t dist = dt_us / 58;
						if (dist >= 1 && dist <= 400) {
							// Lọc chống mù sóng sườn
							if ((int32_t)dist - (int32_t)dl > 20) dl += 20;
							else dl = dist;
						}
					}
				}

			}
        }
    }
}
