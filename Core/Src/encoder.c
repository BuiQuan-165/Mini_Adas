#include "encoder.h"

volatile int32_t enc_L = 0;
volatile int32_t enc_R = 0;

void encoder_init(void)
{
    RCC->APB2ENR |= (1<<2); // GPIOA
    RCC->APB1ENR |= (1<<0) | (1<<1); // TIM2 và TIME3

    // PA0, PA1 (TIM2 CH1, CH2) -> Input Floating (4)
    GPIOA->CRL &= ~((15<<(4*0)) | (15<<(4*1)));
    GPIOA->CRL |=  ((4<<(4*0)) | (4<<(4*1)));

    // PA6, PA7 (TIM3 CH1, CH2) -> Input Floating
    GPIOA->CRL &= ~((15<<(4*6)) | (15<<(4*7)));
    GPIOA->CRL |=  ((4<<(4*6)) | (4<<(4*7)));

    // Thiết lập TIM2 chạy chế độ Encoder Mode và bật bộ lọc nhiễu sườn IC1F/IC2F tối đa 15
    TIM2->SMCR |= (3<<0);
    TIM2->CCMR1 &= ~((15<<(4*1)) | (15<<(4*3))); // Xóa các bit lọc cũ ở vị trí IC1F (bit 4-7) và IC2F (bit 12-15)
    TIM2->CCMR1 |= (1<<0) | (1<<8) | (15<<(4*1)) | (15<<(4*3)); // CC1S=01, CC2S=01, bật bộ lọc chống xung cơ khí ảo
    TIM2->CR1 |= (1<<0); // CEN = 1 (Bật bộ đếm phần cứng bánh trái)

    TIM3->SMCR |= (3<<0);
    TIM3->CCMR1 &= ~((15<<(4*1)) | (15<<(4*3)));
    TIM3->CCMR1 |= (1<<0) | (1<<8) | (0xF<<(4*1)) | (0xF<<(4*3));
    TIM3->CR1 |= (1<<0); // CEN = 1 (Bật bộ đếm phần cứng bánh phải)
}

void encoder_reset(void)
{
    TIM2->CNT = 0;
    TIM3->CNT = 0;
    enc_L = 0;
    enc_R = 0;
}
