#include "delay.h"

volatile uint32_t ms_ticks = 0;

void SysTick_Handler(void) {
    ms_ticks++;
}

void delay_init(void) {
    // Cấu hình SysTick 1ms
    SysTick_Config(SYSCLK/1000);

    // Cấu hình TIM1 đếm 1us
    RCC->APB2ENR |= (1<<11);
    TIM1->PSC = 63;
    TIM1->ARR = 0xFFFF;
    TIM1->CR1 |= (1<<0);
}

void delay_us(uint32_t us) {
    uint16_t start = TIM1->CNT;
    while ((uint16_t)(TIM1->CNT-start) < us);
}

void delay_ms(uint32_t ms) {
    uint32_t start = ms_ticks;
    while ((ms_ticks-start) < ms);
}

uint32_t millis(void) {
    return ms_ticks;
}

uint32_t micros(void) {
    return (uint32_t)TIM1->CNT;
}
