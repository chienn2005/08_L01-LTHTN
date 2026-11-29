| Các lớp của một hệ thống nhúng |
| :---: |
| Application |
| Middle Ware |
| Board Support Package |
| Driver |
| Hardware |

*Hình 8-1: Các lớp của một hệ thống nhúng*

## 8.2.1 Hardware (Phần cứng)

Lớp dưới cùng của hệ thống là phần cứng (Hardware). Nó bao gồm bộ vi điều khiển (MCU/SoC), ngoại vi (ADC, UART, SPI, $I^2C$, ...), bộ nhớ, và các linh kiện ngoại vi khác như cảm biến, thiết bị chuyển đổi tín hiệu, ...

Phần cứng là nền tảng vật lý cho toàn bộ hệ thống và quyết định các khả năng vật lý mà hệ thống có thể thực thi.

## 8.2.2 Drivers (Trình điều khiển)

Lớp drivers cung cấp các giao diện chức năng mà phần mềm có thể sử dụng để truy cập và điều khiển phần cứng. Mỗi driver đều được thiết kế để giao tiếp với một ngoại vi cụ thể.

Driver bao gồm các lớp giao diện như:
* GPIO, ADC, DAC
* UART, SPI, $I^2C$, CAN
* PWM, Timer
* USB, Ethernet

Driver có thể được chia làm hai loại: driver cho thiết bị on-chip (ví dụ như GPIO, USART) và driver cho thiết bị off-chip, ví dụ như ADC ngoài.

## 8.2.3 Board Support Package (BSP)

BSP là tập hợp các thành phần cần thiết để khởi động và tương tác với một board mạch cụ thể. BSP thường gồm:
* Startup code (reset vector, vector table, init stack)
* Linker script
* Clock config, pin muxing config
* Device tree hoặc cấu hình môi trường build (như trong Zephyr/RTOS)
* Cấu hình cụ thể cho bo mạch
* Các hàm tương tác đến phần cứng cụ thể trên bo mạch, ví dụ như LED, USART.

## 8.2.4 Middleware (Phần mềm trung gian)

Middleware là tầng trung gian cung cấp các dịch vụ cao hơn driver như:
* Giao thức truyền thông: TCP/IP stack, USB stack
* File system (FATFS, LittleFS)
* Giao thức truyền dữ liệu: MQTT, HTTP, Modbus, CANOpen...
* Graphics Library: TouchGFX, LVGL
* RTOS (Real-Time Operating System): FreeRTOS, Zephyr

Middleware giúp thiết lập và chuẩn hóa giao diện, đồng thời cung cấp nhiều tính năng cao cấp mà không phải tự viết lại từ đầu.

## 8.2.5 Application Code (Mã ứng dụng)

Đây là lớp trên cùng, nơi chứa mã xử lý chính của người dùng, tập trung vào chức năng để cung cấp cho thiết bị. Ví dụ:
* Điều khiển LED theo điều kiện nhận được
* Đọc dữ liệu từ cảm biến và truyền qua UART
* Tính toán và hiển thị kết quả

Application code sử dụng các API từ middleware hoặc drivers để truy cập và sử dụng các tài nguyên phần cứng.

## 8.2.6 Lợi ích của kiến trúc phân lớp

* **Tách biệt chức năng:** Dễ phát triển và debug từng lớp
* **Tái sử dụng:** Middleware, Driver, BSP có thể chia sẻ cho nhiều dự án
* **Mở rộng:** Đổi phần cứng hoặc giao thức mà không ảnh hưởng đến logic ứng dụng
* **Bảo trì:** Tổ chức rõ ràng, dễ đọc và dễ bổ sung/tinh chỉnh