#include "mpu6500.h"
#include "i2c.h"
#include "config.h"
#include "delay.h"

int16_t gx_raw, gy_raw, gz_raw;

volatile float yawAngle = 0.0f;
static float g_gz_offset = 0.0f;
static uint8_t mpu_ok = 0;

uint8_t MPU6500_Init(void)
{
    uint8_t check, data;

    // Đọc ID chip (Thanh ghi 0x75)
    if (I2C2_Mem_Read(MPU_ADDR, 0x75, &check, 1) != 0) return 1; // Lỗi I2C

    if (check == 112) // MPU6500 = 112 (0x70)
    {
        mpu_ok = 1;

        // Đánh thức cảm biến (Thanh ghi 0x6B)
        data = 0;
        I2C2_Mem_Write(MPU_ADDR, 0x6B, &data, 1);
        delay_ms(10);

        // Tốc độ lấy mẫu 1KHz (Thanh ghi 0x19)
        data = (1<<0) | (1<<1) | (1<<2);
        I2C2_Mem_Write(MPU_ADDR, 0x19, &data, 1);

        // Gia tốc +-2g (Thanh ghi 0x1C)
        data = 0;
        I2C2_Mem_Write(MPU_ADDR, 0x1C, &data, 1);

        // Gyro +-250 độ/s (Thanh ghi 0x1B)
        data = 0;
        I2C2_Mem_Write(MPU_ADDR, 0x1B, &data, 1);

        return 0; // Thành công
    }
    return 1; // Sai ID
}

void MPU6500_Calibrate(void)
{
    if (!mpu_ok) return;
    long sum = 0;
    uint8_t Rec_Data[2];

    for (int i = 0; i < 200; i++) {
        // Đọc thẳng thanh ghi trục Z (0x43+4 = 0x47)
        if (I2C2_Mem_Read(MPU_ADDR, 0x47, Rec_Data, 2) == 0) {
            int16_t z_raw = (int16_t)((Rec_Data[0] << 8) | Rec_Data[1]);
            sum += z_raw;
        }
        delay_ms(2);
    }
    g_gz_offset = (float)sum / 200.0f;
    yawAngle = 0.0f;
}

void MPU6500_UpdateYaw(void)
{
    if (!mpu_ok) return;
    static uint32_t last_time = 0;
    uint32_t now = millis();

    if (now - last_time >= 5) {
        float dt = (now - last_time) / 1000.0f;
        last_time = now;

        uint8_t Rec_Data[2];
        if (I2C2_Mem_Read(MPU_ADDR, 0x47, Rec_Data, 2) == 0) {
            int16_t z_raw = (int16_t)((Rec_Data[0] << 8) | Rec_Data[1]);
            float gz_rate = (z_raw - g_gz_offset) / 131.0f;

            // Lọc nhiễu tĩnh
            if (gz_rate > 0.5f || gz_rate < -0.5f) {
                yawAngle += gz_rate * dt;
            }
        }
    }
}


void MPU6500_Read_Gyro(float *gx, float *gy, float *gz)
{
    uint8_t Rec_Data[6];

    // Đọc 6 byte liên tục từ thanh ghi 0x43
    I2C2_Mem_Read(MPU_ADDR, 0x43, Rec_Data, 6);

    // Ghép 2 byte thành số nguyên 16-bit
    gx_raw = (int16_t)((Rec_Data[0] << 8) | Rec_Data[1]);
    gy_raw = (int16_t)((Rec_Data[2] << 8) | Rec_Data[3]);
    gz_raw = (int16_t)((Rec_Data[4] << 8) | Rec_Data[5]);

    // Tính toán ra độ/giây
    *gx = gx_raw / 131.0f;
    *gy = gy_raw / 131.0f;
    *gz = gz_raw / 131.0f;
}
