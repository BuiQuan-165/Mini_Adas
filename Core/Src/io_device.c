#include "io_device.h"

void io_init(void) {
    RCC->APB2ENR |= (1<<2);
    RCC->APB2ENR |= (1<<3);
    // PB1(đỏ), PA4(vàng), PA5(xanh), PB0(buzzer), push-pull
    GPIOB->CRL &= ~(15<<(4*0) | 15<<(4*1));
    GPIOA->CRL &= ~(15<<(4*4) | 15<<(4*5));

    GPIOB->CRL |= (3<<(4*0) | 3<<(4*1));
    GPIOA->CRL |= (3<<(4*4) | 3<<(4*5));

    GPIOB->ODR |= (1<<0 | 1<<1);
    GPIOA->ODR |= (1<<4 | 1<<5);

    // Tắt mặc định
    GPIOA->BRR = (1<<4 |1<<5); // LED tắt ở mức 0
    GPIOB->BRR = (1<<1);
    GPIOB->BRR = (1<<0);// Còi tắt ở mức 0
}

void led_set(uint8_t r, uint8_t y, uint8_t g) {
    GPIOA->BRR = (1<<4 | 1<<5);
    GPIOB->BRR = (1<<1);
    if(r) GPIOB->BSRR = (1<<1);
    if(y) GPIOA->BSRR = (1<<4);
    if(g) GPIOA->BSRR = (1<<5);
}

void buzzer_set(uint8_t state) {
    if(state) GPIOB->BSRR = (1<<0);
    else GPIOB->BRR = (1<<0);
}
