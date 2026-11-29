# Bảng Pinout - SmartGardenController_Datalogger

Tài liệu tham chiếu: `SmartGardenController_Datalogger.pdf` (Sheet 3/3: `MAIN_BOARD.kicad_sch`)
Vi điều khiển chính: **STM32F407VET6** (`U4` - Kiểu đóng gói LQFP100)

---

## 1. Bảng Pinout Tín hiệu I/O của MCU (`U4` - STM32F407VET6)

| Chân MCU (Pin) | Số chân (LQFP100) | Tên Net (Label) | Khối chức năng / Ngoại vi | Chức năng & Kết nối chi tiết |
| :--- | :---: | :--- | :--- | :--- |
| **PA0/WKUP** | 23 | `AOUT_MS` | Moisture Sensor V1.2 (`J9`) | Ngõ vào Analog (`ADC`) đọc cảm biến độ ẩm đất (có tụ lọc `C22` 0.1uF) |
| **PA2** | 25 | `DOUT_LS` | Light Sensor (`J11`) | Ngõ vào Digital đọc ngưỡng cảm biến ánh sáng |
| **PA3** | 26 | `AOUT_LS` | Light Sensor (`J11`) | Ngõ vào Analog (`ADC`) đọc cảm biến ánh sáng (có tụ lọc `C24` 0.1uF) |
| **PA6** | 31 | `WaterPump` | Water Pump (`U1`, `K1`, `J6`) | Ngõ ra GPIO điều khiển Relay bơm nước (qua Opto `PC817` & MOSFET `2N7002`) |
| **PA7** | 32 | `UP` | Nút nhấn `SW2` | Ngõ vào GPIO nút nhấn **UP** (kéo lên `+3.3V` qua `R25` 10k, tụ lọc `C25` 0.1uF) |
| **PA9** | 68 | `USART1_TX` | USART1 (`J7`) | Chân truyền dữ liệu `USART1_TX` (nối chân 4 của `J7`) |
| **PA10** | 69 | `USART1_RX` | USART1 (`J7`) | Chân nhận dữ liệu `USART1_RX` (nối chân 3 của `J7`) |
| **PA13** | 72 | `SWDIO` | ST-LINK V2 (`J4`) | Chân dữ liệu nạp/debug SWD (kéo lên `+3.3V` qua `R13` 10k) |
| **PA14** | 76 | `SWCLK` | ST-LINK V2 (`J4`) | Chân xung nhịp nạp/debug SWD (kéo xuống `GND` qua `R11` 10k) |
| **PB0** | 35 | `SET` | Nút nhấn `SW4` | Ngõ vào GPIO nút nhấn **SET** (kéo lên `+3.3V` qua `R29` 10k, tụ lọc `C27` 0.1uF) |
| **PB2/BOOT1** | 37 | `BOOT1` | Cấu hình Boot | Kéo xuống `GND` qua điện trở `R28` (10k) |
| **PB12** | 51 | `LCD_CS` | LCD 3.2 inch ILI9341 (`J1`) | Chip Select cho hiển thị LCD (`SPI2_NSS` / GPIO) |
| **PB13** | 52 | `LCD_SCK` / `T_CLK` | LCD 3.2 inch ILI9341 (`J1`) | Xung nhịp `SPI2_SCK` dùng chung cho cả LCD (chân 7) và Touch (chân 10) |
| **PB14** | 53 | `LCD_MISO` / `T_DO` | LCD 3.2 inch ILI9341 (`J1`) | Dữ liệu vào `SPI2_MISO` dùng chung cho cả LCD (chân 9) và Touch (chân 13) |
| **PB15** | 54 | `LCD_MOSI` / `T_DIN` | LCD 3.2 inch ILI9341 (`J1`) | Dữ liệu ra `SPI2_MOSI` dùng chung cho cả LCD (chân 6) và Touch (chân 12) |
| **PC4** | 33 | `Fan` | Fan (`U3`, `K2`, `J10`) | Ngõ ra GPIO điều khiển Relay quạt (qua Opto `PC817` & MOSFET `2N7002`) |
| **PC5** | 34 | `DOWN` | Nút nhấn `SW3` | Ngõ vào GPIO nút nhấn **DOWN** (kéo lên `+3.3V` qua `R26` 10k, tụ lọc `C26` 0.1uF) |
| **PC8** | 65 | `SDIO_D0` | SD Card (`J2`) | Đường dữ liệu `DAT0` giao tiếp thẻ nhớ Micro SD (kéo lên `+3.3V` qua `R8` 10k) |
| **PC9** | 66 | `SDIO_D1` | SD Card (`J2`) | Đường dữ liệu `DAT1` giao tiếp thẻ nhớ Micro SD (kéo lên `+3.3V` qua `R9` 10k) |
| **PC10** | 78 | `SDIO_D2` | SD Card (`J2`) | Đường dữ liệu `DAT2` giao tiếp thẻ nhớ Micro SD (kéo lên `+3.3V` qua `R4` 10k) |
| **PC11** | 79 | `SDIO_D3` | SD Card (`J2`) | Đường dữ liệu `DAT3/CD` giao tiếp thẻ nhớ Micro SD (kéo lên `+3.3V` qua `R5` 10k) |
| **PC12** | 80 | `SDIO_CLK` | SD Card (`J2`) | Xung nhịp `CLK` giao tiếp thẻ nhớ Micro SD (kéo lên `+3.3V` qua `R7` 10k) |
| **PC14/OSC32_IN** | 8 | `OSC32_IN` | Thạch anh LSE (`Y2`) | Ngõ vào thạch anh RTC 32.768kHz (tụ `C19` 12pF) |
| **PC15/OSC32_OUT** | 9 | `OSC32_OUT` | Thạch anh LSE (`Y2`) | Ngõ ra thạch anh RTC 32.768kHz (tụ `C20` 12pF) |
| **PD2** | 83 | `SDIO_CMD` | SD Card (`J2`) | Đường lệnh `CMD` giao tiếp thẻ nhớ Micro SD (kéo lên `+3.3V` qua `R6` 10k) |
| **PD8** | 55 | `LCD_D/C` | LCD 3.2 inch ILI9341 (`J1`) | Chân chọn chế độ Data/Command cho LCD |
| **PD9** | 56 | `T_CS` | LCD 3.2 inch ILI9341 (`J1`) | Chip Select cho IC cảm ứng trên màn hình LCD |
| **PD10** | 57 | `T_IRQ` | LCD 3.2 inch ILI9341 (`J1`) | Chân tín hiệu ngắt cảm ứng (Touch IRQ) |
| **PD15** | 62 | `DATA_TS` | Temperature Sensor (`J8`) | Chân dữ liệu cảm biến nhiệt độ 1-Wire (kéo lên `+3.3V` qua `R16` 4.7k) |
| **PE9** | 40 | `Light` | Light (`U5`, `K3`, `J12`) | Ngõ ra GPIO điều khiển Relay đèn (qua Opto `PC817` & MOSFET `2N7002`) |
| **PE10** | 41 | `NEXT` | Nút nhấn `SW5` | Ngõ vào GPIO nút nhấn **NEXT** (kéo lên `+3.3V` qua `R30` 10k, tụ lọc `C28` 0.1uF) |

> **Ghi chú:** Các chân GPIO còn lại trên `U4A`, `U4B` không liệt kê trong bảng trên đều để trống (`NC` - No Connect).

---

## 2. Bảng Pinout Hệ thống, Dao động & Nguồn của MCU (`U4B`, `U4C`)

| Tên chân | Số chân (LQFP100) | Tên Net (Label) | Kết nối / Mô tả |
| :--- | :---: | :--- | :--- |
| **PH0/OSC_IN** | 12 | `OSC_IN` | Ngõ vào thạch anh ngoại HSE 8MHz (`Y1`, tụ `C13` 22pF, trở `R14` 1M) |
| **PH1/OSC_OUT** | 13 | `OSC_OUT` | Ngõ ra thạch anh ngoại HSE 8MHz (`Y1`, tụ `C14` 22pF) |
| **NRST** | 14 | `NRST` | Reset hệ thống: nối nút nhấn `SW1` (kéo lên `+3.3V` qua `R2` 10k, tụ `C3` 0.1uF), ST-LINK (`J4` chân 6) và Reset LCD (`J1` chân 4) |
| **BOOT0** | 94 | `BOOT0` | Kéo xuống `GND` qua điện trở `R27` (10k) |
| **VBAT** | 6 | `VBAT` | Nguồn nuôi RTC từ pin CR1220 (`BT1`) và `+3.3V` qua diode kép `BAT54C` (`D9`), tụ lọc `C10` 0.1uF |
| **VDD** | 11, 19, 28, 50, 75, 100 | `+3.3V` | Nguồn cấp Digital `+3.3V` (lọc qua `C2` 4.7uF và `C5, C7, C8, C9, C11, C12` 0.1uF) |
| **VSS** | 10, 27, 74, 99 | `GND` | Mass Digital |
| **VDDA** | 22 | `+3.3V` | Nguồn cấp Analog `+3.3V` (lọc qua `C17` 1uF và `C18` 0.1uF) |
| **VSSA** | 20 | `GND` | Mass Analog |
| **VREF+** | 21 | `+3.3V` | Điện áp tham chiếu ADC `+3.3V` (lọc qua `C4` 1uF và `C6` 0.1uF) |
| **VCAP_1** | 49 | `VCAP_1` | Tụ ổn áp nội MCU nối xuống `GND` qua `C16` (2.2uF/25V) |
| **VCAP_2** | 73 | `VCAP_2` | Tụ ổn áp nội MCU nối xuống `GND` qua `C23` (2.2uF/25V) |
