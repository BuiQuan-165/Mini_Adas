#ifndef UART_H
#define UART_H

#include "stm32f1xx.h"
#include <stdint.h>

// Biến toàn cục để báo cho hàm main biết có dữ liệu mới từ Bluetooth
extern volatile char uart_rx_buffer;
extern volatile uint8_t uart_rx_flag;

void uart_init(uint32_t baudrate);

void uart_send_char(char c);
void uart_send_str(const char* str);
void uart_send_num(int32_t v);

#endif
