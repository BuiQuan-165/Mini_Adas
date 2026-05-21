#include "stm32f1xx.h"
#include "i2c.h"
#include "delay.h"
#include "config.h"

// Tự động tính toán xung nhịp Bus APB1 cho I2C2
// Nếu SYSCLK > 36MHz, APB1 phải chia 2
#define PCLK1_FREQ (SYSCLK/2)

// Tần số tính bằng MHz để nạp vào thanh ghi CR2
#define FREQ_MHZ (PCLK1_FREQ/1000000)

#define I2C_TIMEOUT 10

void I2C2_Init(void)
{
    RCC->APB2ENR |= (1<<3);
    RCC->APB1ENR |= (1<<22); // Clock I2C2

    // PB10 (SCL), PB11 (SDA)
    GPIOB->CRH &= ~((15<<(4*2)) | (15<<(4*3)));
    GPIOB->CRH |=  ((15<<(4*2)) | (15<<(4*3)));

    // Reset I2C
    I2C2->CR1 |=  (1<<15);
    I2C2->CR1 &= ~(1<<15);

    // Disable I2C (PE=0) trước khi nạp cấu hình xung nhịp
    I2C2->CR1 &= ~(1<<0);

    // CR2: Ghi tần số APB1 (MHz). Ví dụ: 32
    I2C2->CR2 &= ~(63<<0);
    I2C2->CR2 |=  (FREQ_MHZ<<0);

    // CCR: Chế độ Standard Mode 100kHz. CCR = PCLK1/(2*100000)
    I2C2->CCR &= ~((1<<15) | (4095<<0)); // Xóa bit FastMode và vùng dữ liệu
    I2C2->CCR |=  ((PCLK1_FREQ/200000)<<0);

    // TRISE: Time sườn lên tối đa. Standard Mode max là 1000ns.
    // TRISE = (1000ns/Chu kỳ PCLK1)+1 = FREQ_MHZ+1
    I2C2->TRISE &= ~(63<<0);
    I2C2->TRISE |=  ((FREQ_MHZ+1)<<0);

    // Kích hoạt lại I2C (PE = 1)
    I2C2->CR1 |= (1<<0);
}

uint8_t I2C2_Mem_Write(uint8_t DevAddr, uint8_t MemAddr, uint8_t *pData, uint16_t Size)
{
    uint32_t t_start = millis();

    // Chờ bus rảnh (BUSY flag)
    while (I2C2->SR2 & (1 << 1)) {
        if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT;
    }

    // Bật ACK và tạo START
    I2C2->CR1 |= (1 << 10) | (1 << 8);

    t_start = millis();
    while (!(I2C2->SR1 & (1 << 0))) { // Chờ SB = 1
        if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT;
    }

    // Gửi Địa chỉ thiết bị (Write)
    I2C2->DR = (DevAddr & 0xFE);
    t_start = millis();
    while (!(I2C2->SR1 & (1 << 1))) { // Chờ ADDR = 1
        if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT;
    }
    (void)I2C2->SR1; (void)I2C2->SR2; // Xóa cờ ADDR

    // Gửi Địa chỉ thanh ghi (MemAddr)
    t_start = millis();
    while (!(I2C2->SR1 & (1 << 7))) { // Chờ TXE = 1
        if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT;
    }
    I2C2->DR = MemAddr;

    // Gửi Data
    for (uint16_t i = 0; i < Size; i++) {
        t_start = millis();
        while (!(I2C2->SR1 & (1 << 7))) {
            if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT;
        }
        I2C2->DR = pData[i];
    }

    // Chờ BTF = 1 (Buffer rỗng, byte cuối đã bay ra ngoài) rồi stop
    t_start = millis();
    while (!(I2C2->SR1 & (1 << 2))) {
        if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT;
    }
    I2C2->CR1 |= (1 << 9);

    return I2C_OK;
}

uint8_t I2C2_Mem_Read(uint8_t DevAddr, uint8_t MemAddr, uint8_t *pData, uint16_t Size)
{
    uint32_t t_start = millis();

    // Chờ bus rảnh
    while (I2C2->SR2 & (1 << 1)) {
        if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT;
    }

    // Phase 1: ghi địa chỉ thanh ghi
    I2C2->CR1 |= (1 << 10) | (1 << 8); // ACK + START

    t_start = millis();
    while (!(I2C2->SR1 & (1 << 0))) { if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT; }

    I2C2->DR = (DevAddr & 0xFE);
    t_start = millis();
    while (!(I2C2->SR1 & (1 << 1))) { if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT; }
    (void)I2C2->SR1; (void)I2C2->SR2;

    t_start = millis();
    while (!(I2C2->SR1 & (1 << 7))) { if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT; }
    I2C2->DR = MemAddr;

    t_start = millis();
    while (!(I2C2->SR1 & (1 << 2))) { if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT; }

    // Phase 2: Repeated start và đọc data
    I2C2->CR1 |= (1 << 8); // Repeated start

    t_start = millis();
    while (!(I2C2->SR1 & (1 << 0))) { if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT; }

    I2C2->DR = (DevAddr | 0x01); // Địa chỉ thiết bị (Read)
    t_start = millis();
    while (!(I2C2->SR1 & (1 << 1))) { if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT; }

    if (Size == 1) {
        // Đọc 1 byte: Phải gài nack và stop ngay lập tức sau khi nhận diện địa chỉ
        I2C2->CR1 &= ~(1 << 10);
        (void)I2C2->SR1; (void)I2C2->SR2; // Clear ADDR
        I2C2->CR1 |=  (1 << 9);

        t_start = millis();
        while (!(I2C2->SR1 & (1 << 6))) { // Chờ RXNE = 1 (Nhận xong)
            if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT;
        }
        pData[0] = I2C2->DR;
    }
    else {
        (void)I2C2->SR1; (void)I2C2->SR2; // Clear ADDR

        for (uint16_t i = 0; i < Size; i++) {
            if (i == Size - 1) {
                // Trước khi nhận byte cuối cùng, gài nack và stop
                I2C2->CR1 &= ~(1 << 10);
                I2C2->CR1 |=  (1 << 9);
            }

            t_start = millis();
            while (!(I2C2->SR1 & (1 << 6))) {
                if (millis() - t_start > I2C_TIMEOUT) return I2C_ERR_TIMEOUT;
            }
            pData[i] = I2C2->DR;
        }
    }

    return I2C_OK;
}
