#ifndef I2C_H
#define I2C_H

#include "stm32f1xx.h"
#include <stdint.h>

// Định nghĩa mã lỗi trả về
#define I2C_OK 0   // Truyền/Nhận thành công
#define I2C_ERR_TIMEOUT 1 // Lỗi quá thời gian chờ (Treo bus, mất kết nối)

// Khai báo các hàm giao tiếp I2C2 (PB10 = SCL, PB11 = SDA)
void I2C2_Init(void);
uint8_t I2C2_Mem_Write(uint8_t DevAddr, uint8_t MemAddr, uint8_t *pData, uint16_t Size);
uint8_t I2C2_Mem_Read(uint8_t DevAddr, uint8_t MemAddr, uint8_t *pData, uint16_t Size);

#endif
