#include "uart.h"
#include "config.h"

volatile char uart_rx_buffer = 0;
volatile uint8_t uart_rx_flag = 0;

void uart_init(uint32_t baudrate)
{
    RCC->APB2ENR |= (1 << 2); // GPIOA
    RCC->APB1ENR |= (1 << 17); // UART

    // PA2 (TX) -> Alternate Function Push-Pull 50MHz (Bit = 1011 -> 11)
    // PA3 (RX) -> Input Floating (Bit = 0100 -> 4)
    GPIOA->CRL &= ~(15<<(4*2) | 15<<(4*3));
    GPIOA->CRL |=  (11<<(4*2) | 4<<(4*3));

    // Tính toán Tốc độ Baud (Auto-Calculate)
    // Vì USART2 nằm trên bus APB1, nên xung nhịp cấp cho nó là SYSCLK/2 (32MHz)
    uint32_t pclk1 = SYSCLK / 2;
    USART2->BRR = pclk1 / baudrate;

    // Bật các chức năng trong thanh ghi CR1
    // Bit 13: UE (USART Enable) - Bật khối UART
    // Bit 5: RXNEIE (RXNE Interrupt Enable) - Bật ngắt khi nhận được data
    // Bit 3: TE (Transmitter Enable) - Bật chức năng gửi
    // Bit 2: RE (Receiver Enable) - Bật chức năng nhận
    USART2->CR1 |= (1 << 13) | (1 << 5) | (1 << 3) | (1 << 2);

    // Cấp quyền cho ngắt USART2 trong lõi ARM
    NVIC_EnableIRQ(USART2_IRQn);
}

void uart_send_char(char c)
{
    // Đợi cờ TXE (Bit 7 của SR) lên mức 1 -> Bộ đệm đã rỗng, sẵn sàng gửi tiếp
    while (!(USART2->SR & (1 << 7)));

    // Nạp ký tự vào thanh ghi dữ liệu
    USART2->DR = c;
}

void uart_send_str(const char* str)
{
    // Gửi lần lượt từng ký tự cho đến khi gặp ký tự kết thúc chuỗi '\0'
    while (*str) {
        uart_send_char(*str++);
    }
}

void uart_send_num(int32_t v)
{
    char buf[10];
    int n = 0;

    // Xử lý số âm
    if (v < 0) {
        uart_send_char('-');
        v = -v;
    }

    // Xử lý số 0
    if (v == 0) buf[n++] = '0';

    // Tách từng chữ số ra (bị ngược)
    while(v > 0) {
        buf[n++] = '0' + (v % 10);
        v /= 10;
    }

    // In ngược lại mảng để ra số đúng
    for(int i = n - 1; i >= 0; i--) {
        uart_send_char(buf[i]);
    }
}

// Hàm ngắt USART2: Tự động nhảy vào đây khi HC-05 có dữ liệu truyền tới
void USART2_IRQHandler(void)
{
    // Kiểm tra cờ RXNE (Bit 5 của thanh ghi SR) xem có đúng là ngắt do nhận data
    if (USART2->SR & (1 << 5))
    {
        // Đọc DR (Data Register) sẽ tự động xóa cờ ngắt
        uart_rx_buffer = USART2->DR;

        // Bật cờ lên 1 để báo cho file hc05_ctrl.c biết có lệnh mới để xử lý
        uart_rx_flag = 1;
    }
}
