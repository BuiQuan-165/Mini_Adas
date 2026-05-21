#include "hc05.h"
#include "main.h"
#include "uart.h"
#include "motor.h"
#include "config.h"
#include "io_device.h"
#include "ultrasonic.h"
#include "delay.h"

// Biến lưu trạng thái hiện tại của xe để gửi lên điện thoại
static const char* current_state = "DUNG";

// Hàm nhận lệnh và điều khiển
void hc05_process_cmd(void)
{
    if (uart_rx_flag == 1)
    {
        uart_rx_flag = 0;
        char cmd = uart_rx_buffer;

        switch (cmd)
        {
            case 'F':
                motor_drive(SPEED_FULL, SPEED_FULL);
                current_state = "TIEN";
                break;

            case 'B':
                motor_drive(-SPEED_BACK, -SPEED_BACK);
                current_state = "LUI ";
                break;

            case 'L':
                motor_drive(-SPEED_TURN, SPEED_TURN);
                current_state = "TRAI";
                break;

            case 'R':
                motor_drive(SPEED_TURN, -SPEED_TURN);
                current_state = "PHAI";
                break;

            case 'S':
                motor_stop();
                current_state = "DUNG";
                break;

            case 'A': // Nhấn A: xe tự chạy
            	robot_state = ROBOT_AUTONOMOUS;
            	break;

            case 'M': // Nhấn M: giành quyền điều khiển
            	robot_state = ROBOT_MANUAL;
            	motor_stop();
            	break;
            case 'V': buzzer_set(1); break;
            case 'v': buzzer_set(0); break;
        }
    }
}

// Hàm gửi dữ liệu đo lên điện thoại
void hc05_send_telemetry(void)
{
    static uint32_t last_send_time = 0;

    // Cứ mỗi 500ms thì gửi dữ liệu 1 lần
    if (millis() - last_send_time >= 500)
    {
        last_send_time = millis();

        // Gửi trạng thái xe
        uart_send_str("Trang thai: [");
        uart_send_str(current_state);

        // Gửi khoảng cách 3 cảm biến Siêu âm
        uart_send_str("] | Sieu am - Trai: ");
        uart_send_num((int32_t)dl);

        uart_send_str("cm, Giua: ");
        uart_send_num((int32_t)df);

        uart_send_str("cm, Phai: ");
        uart_send_num((int32_t)dr);

        // Xuống dòng
        uart_send_str("cm\r\n");
    }
}
