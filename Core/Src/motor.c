#include "motor.h"

void motor_init(void)
{
    RCC->APB2ENR |= (1<<3);
    RCC->APB1ENR |= (1<<2); // TIM4

    // PB6, PB7 (Kênh 1, 2)
    GPIOB->CRL &= ~(15<<(4*6) | 15<<(4*7));
    GPIOB->CRL |=  (11<<(4*6) | 11<<(4*7));

    // PB8, PB9 (Kênh 3, 4)
    GPIOB->CRH &= ~(15<<(4*0) | 15<<(4*1));
    GPIOB->CRH |=  (11<<(4*0) | 11<<(4*1));

    TIM4->PSC = 31;
    TIM4->ARR = PWM_PERIOD;

    // CCMR1 (Kênh 1, 2) & CCMR2 (Kênh 3, 4): Chế độ PWM Mode 1 (Bit 6, 5, 4 = 110 -> 6)
    // Bật Preload (Bit 3 = 1) -> 0110 1000 = (6 << 4) | (1 << 3)
    TIM4->CCMR1 |= (6<<4) | (1<<3) | (6<<12) | (1<<11);
    TIM4->CCMR2 |= (6<<4) | (1<<3) | (6<<12) | (1<<11);

    // CCER: Cho phép xuất tín hiệu ra chân thật (Bật CC1E, CC2E, CC3E, CC4E)
    TIM4->CCER |= (1<<0) | (1<<4) | (1<<8) | (1<<12);

    // Bật Timer (CEN)
    TIM4->CR1 |= (1<<0);
}

void motor_drive(int L, int R)
{
    // Chiều động cơ config.h
    L = L*MOTOR_L_DIR;
    R = R*MOTOR_R_DIR;

    // Giới hạn max tốc độ
    if (L>(int)PWM_PERIOD) L = PWM_PERIOD;
    else if (L<-(int)PWM_PERIOD) L = -PWM_PERIOD;
    if (R>(int)PWM_PERIOD) R = PWM_PERIOD;
    else if (R<-(int)PWM_PERIOD) R = -PWM_PERIOD;
    // DRV8833 logic: Tới (PWM, 0), Lùi (0, PWM)
    if (L >= 0) { TIM4->CCR1 = L; TIM4->CCR2 = 0; }
    else { TIM4->CCR1 = 0; TIM4->CCR2 = -L; }

    if (R >= 0) { TIM4->CCR3 = R; TIM4->CCR4 = 0; }
    else { TIM4->CCR3 = 0; TIM4->CCR4 = -R; }
}

void motor_stop(void)
{
    // Kéo cả 2 chân lên mức cao để khóa cứng trục động cơ (Phanh từ tính - Brake)
    TIM4->CCR1 = PWM_PERIOD; TIM4->CCR2 = PWM_PERIOD;
    TIM4->CCR3 = PWM_PERIOD; TIM4->CCR4 = PWM_PERIOD;
}

// Khởi tạo hàm abs thcujw tế
void motor_emergency_abs(void)
{
    // Đảo chiều động cơ lùi hết cỡ ngay lập tức để bẻ gãy quán tính tiến của xe
    motor_drive(-(int)PWM_PERIOD, -(int)PWM_PERIOD);

    // Giữ xung lùi giật cục trong khoảng thời gian rất ngắn bằng vòng lặp rỗng
    // Để bánh xe khựng lại ngay mà không kịp chạy lùi về sau
    for (volatile uint32_t i = 0; i < 200000; i++);

    // Sau khi triệt tiêu động năng thì khóa cứng bánh xe
    motor_stop();
}
