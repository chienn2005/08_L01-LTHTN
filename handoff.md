# Handoff - Smart Garden Controller & Datalogger (phần của Chiến)

Cập nhật: 2026-11-29. MCU STM32F407VET6, CMake, LL (riêng RTC và SPI2 là HAL), VS Code. Dùng git, nhánh `chien`.

**Project đang làm việc: `lthtn_gen`** (CubeMX generate từ `lthtn.ioc` ngày 2026-11-29, đã ghép code từ project cũ `C-make_lthtn/lthtn`). Kết quả "trên mạch thật" ở bảng dưới là của **project cũ**; bản build từ `lthtn_gen` **chưa nạp lên mạch**.

## 1. Đang ở đâu

| Hạng mục | Trạng thái |
|---|---|
| Relay bơm / quạt / đèn | **Chạy tốt trên mạch thật** (lần thử trước, `APP_TEST 2`). Chưa bấm thử lại sau ngày 2026-11-26 |
| 4 phím UP / DOWN / SET / NEXT | **Chạy tốt trên mạch thật** (`APP_TEST 2`) |
| UART của mạch (PA9, PA10, J7) | **Đạt**: nối tắt J7 chân 3–4, mạch nhận lại đúng dòng `DATA` (đọc RAM qua ST-Link) |
| Ghi log CSV qua module CP2102 | **Đạt** (2026-11-28): `uart_logger.py` ghi 7 dòng liên tiếp, 2 giây một dòng, không dòng lỗi (J7: 2 = GND, 3 ← TXD, 4 → RXD). Module CH340 cũ không đạt |
| DHT11 (nhiệt độ, độ ẩm không khí) | **Đạt trên mạch** (2026-11-28, hà hơi: 28.5 → 31.2 °C, 77 → 95 %). Chưa so với nhiệt kế chuẩn |
| HW-390 | **Chưa đạt, tạm bỏ** (2026-11-28), xem mục HW-390 |
| LM393 | **Đạt trên mạch** (2026-11-28): sáng AO ≈ 0.4–0.9 V, `dark`=0; che AO ≈ 2.7–3.1 V, `dark`=1; `dark` đổi trong khoảng 2 giây (`LM393_STABLE_N` = 1) |
| FreeRTOS + Task_Sensors | Chưa làm (đã hoãn) |
| Mô phỏng Proteus 8.17 | Chưa làm (đã hoãn) |
| Chuyển sang `lthtn_gen` | Build Debug được, 6 bộ test trên máy tính đạt (2026-11-29). **Chưa thử trên mạch** |
| LCD, giao diện, RTC (phần chung nhóm) | Đã tách lớp, build được ở `APP_TEST 4` (2026-11-29). **Chưa thử trên mạch** |
| Scheduler, điều khiển tự động, lệnh UART | Có ở `APP_TEST 4`; build được, `test_garden` đạt (2026-11-29). **Chưa thử trên mạch** |
| Cảm ứng | Mới cấu hình chân |

**Firmware trên mạch:** lần nạp gần nhất được ghi nhận là bản nhấp nháy relay (`APP_TEST 3`, `build/lthtn_blink.elf` của project cũ), nạp và verify ngày 2026-11-29. Chưa ghi nhận kết quả quan sát relay.

### Chuyển sang `lthtn_gen` (2026-11-29)

- Code ghép vào: `Src/` và danh sách file trong `CMakeLists.txt`; `main.c` gọi `app_main()` trong khối `USER CODE`.
- Sửa chân hoặc ngoại vi: sửa `lthtn.ioc` bằng CubeMX rồi Generate Code. Chỉ code trong khối `USER CODE` của `Core/` được giữ lại.
- Thêm file `.c` mới: khai báo trong `CMakeLists.txt` ở thư mục gốc.
- RTC giữ giờ đã cài: `Check_RTC_BKUP` (`main.c`) bỏ qua việc đặt giờ khi `RTC_BKP_DR0` = `0x32F2`. Chỉ có giá trị này sau khi chỉnh giờ trên màn hình. Chưa thử trên mạch.
- **Thạch anh 32.768 kHz (Y2) chưa từng được thử.** `SystemClock_Config` chờ LSE vô hạn, nên LSE không chạy thì mạch treo khi khởi động.
- RTC và SPI2 dùng HAL (giữ HAL, chốt 2026-11-29). SysTick ngắt mỗi 1 ms, dùng chung cho `HAL_IncTick` và scheduler.
- UP / DOWN / SET / NEXT đang bật pull-up nội (mạch đã có trở 10k); PA9 không còn pull-up.
- `.vscode/` đã có `c_cpp_properties.json` và `settings.json`; so với project cũ còn thiếu `launch.json`.

### Tách lớp code LCD, phím, RTC của Hào (2026-11-29)

Đã chốt: giữ logic và nguyên lý; LCD, RTC dùng HAL; đọc phím qua `bsp_button_pressed`, chân CS/DC qua `do_t` (LL).

| Cũ | Mới |
|---|---|
| `rtc_clock.c` | `Driver/Components/rtc/` (`rtc_clock.h`, `stm32/rtc_clock.c`) |
| `lcd.c` | `Driver/Components/spi/`, `Driver/Devices/ili9341.c`, `MiddleWare/Gfx/gfx.c` |
| `buttons.c` | `MiddleWare/Button/button.c`, `App/app_menu.c` |
| `display.c` | `App/app_display.c` |
| `garden.c/.h` | `App/app_garden.c`, `App/app_state.h` |
| (mới) | `BSP/bsp_ui.c/.h`: LCD, RTC |

- Đã so code cũ (bản đã đổi macro) với code mới trên máy tính, phần cứng giả, 6 chuỗi ngẫu nhiên x 60000 lần quét: thao tác GPIO, SPI, delay, RTC và trạng thái menu giống nhau. Không gồm `app_garden.c`.
- `app_garden.c` đọc cảm biến qua BSP. Quy tắc "DHT11 lỗi 3 lần liên tiếp thì báo hỏng" viết theo chú thích cũ vì không có `sensors.c`; nhiệt độ lấy phần nguyên.
- Điều khiển relay tự động nằm trong `app_garden.c` (mục Scheduler bên dưới). Theo `Docs/Task.md`, phần này của Tài.
- `uart_log.c/.h` đã xóa. Thay bằng `app_log.c`: UP gửi `#START:`/`#STOP:` kèm ngày giờ RTC; khi RUN gửi dòng `DATA` mỗi 5 giây. `uart_logger.py` bỏ qua dòng `#` (không ghi vào CSV).
- Lỗi có sẵn trong logic, giữ nguyên: chỉnh đồng hồ cho phép ngày không tồn tại (31/02); thứ luôn là thứ Hai.
- LCD: reset đi theo NRST (J1 chân 4); đèn nền nối +3.3V (J1 chân 8), không điều khiển được.
- Bản trước khi tách: `../lthtn_gen_backup_20261129/`.

### Scheduler, điều khiển tự động, lệnh UART (2026-11-29)

Lưu đồ tham chiếu: `Docs/Smart_Garden_Sequential_Scheduler_v9 (2).drawio`.

- `MiddleWare/Scheduler/`: bảng `g_psSchedulerTable` trong `app_garden.c`, 1 tick = 1 ms. `SysTick_Handler` gọi `SchedulerSysTickIntHandler()`; `SchedulerPortSysTickStart` nằm trong `bsp.c` (giữ 1000 Hz vì HAL dùng chung).

| Task | Chu kỳ | Việc |
|---|---|---|
| `button_task` | 10 ms | Phím, menu; chuyển RUN sang STOP thì tắt cả 3 relay |
| `sensor_task` | 2 s | Đọc HW-390, LM393, DHT11 |
| `pump_task` | 1 s | RUN: bật khi đất < ngưỡng; tắt khi đủ ẩm hoặc hết "thời gian tưới", rồi nghỉ 60 s |
| `fan_task` | 5 s | RUN: bật khi DHT11 không báo lỗi và nhiệt độ (phần nguyên) > ngưỡng |
| `light_task` | 5 s | RUN: bật khi giờ RTC trong [6h, 18h) và LM393 báo tối |
| `cmd_task` | 50 ms | Lệnh UART (`app_cmd.c`) |
| `log_task` | 5 s | RUN: gửi dòng `DATA` |
| `lcd_task` | 500 ms | Vẽ màn hình |

- Lệnh UART (115200, kết thúc bằng Enter): `help`, `get`, `set soil 10..90`, `set fan 15..45`, `set water 1..120`, `pump|fan|light on|off`. Trả lời bắt đầu bằng `#`.
- Điều khiển tay chỉ khi STOP; bơm bật tay tự tắt sau "thời gian tưới", quạt và đèn giữ nguyên. `set` bị từ chối khi đang mở menu cài đặt.
- Chưa có vùng trễ quanh ngưỡng cho bơm và quạt.
- Lưu đồ còn lệch với code: điều kiện đèn, giới hạn và thời gian nghỉ của bơm, menu không chặn, phím UP/NEXT ở màn hình chính, `sensor_task`, các trường log, điều khiển tay chỉ khi STOP. Một mũi tên "Nhấn SET?" (thông số 2) chưa gắn vào RETURN.

### DHT11 (2026-11-28)

- Cảm biến trên J8 là **DHT11**, không phải DS18B20 như đề (`Docs/Task.md`). Các lần đọc trước thất bại khi firmware còn dùng giao thức DS18B20.
- Driver: `Src/Driver/Devices/dht11.c`. Dòng `DATA` thêm cột cuối `air_hum_pct`; `temp_c` và `air_hum_pct` để trống khi đọc lỗi. File CSV cũ có header 7 cột: ghi sang file mới.
- `ds18b20.c/.h` không còn trong project.

### HW-390 (2026-11-28)

- Đo PA0 qua ST-Link: khô ≈ 980 mV, nhúng nước ≈ 988 mV, rút cảm biến ≈ 977–987 mV. Chân thả nổi cũng cho mức này (J9 chân 3 chỉ nối PA0 và C22), nên nhiều khả năng tín hiệu cảm biến không tới PA0.
- Lần quét đầu điện áp có lên khoảng 2.0 V khi thao tác.
- Đo AOUT trên cảm biến khô và ướt đều không có áp. Suy đoán: cảm biến hỏng, có thể kèm dây AOUT hở. **Chưa chứng minh.**
- Chưa làm: nối J9 chân 3 xuống chân 1 xem PA0 về 0 mV; đo thông mạch AOUT → J9 chân 3; thử cảm biến hoặc cáp khác.
- Thông số: ngõ ra 0–3.0 V, đầu cắm PH2.0-3P. J9: 1 = GND, 2 = +5V, 3 = AOUT.

### UART (2026-11-28)

- CP2102 nối J7: chân 2 = GND, chân 3 ← TXD, chân 4 → RXD; không nối 5V, 3.3V, DTR. Cổng `/dev/ttyUSB0`.
- Mới thử chiều mạch → máy tính. Chiều máy tính → mạch (gõ lệnh ở `APP_TEST 1`) chưa thử.
- Module CH340 dùng ngày 2026-11-26 cho dữ liệu lỗi hoặc không nhận gì; đã thay.

## 2. Việc làm tiếp

1. Nạp bản `lthtn_gen` (`APP_TEST 0`), kiểm tra bằng `tools/swd_log.py`; sau đó thử lại relay, phím, UART.
2. Nạp bản `APP_TEST 4` (**tháo bơm** vì HW-390 chưa đạt): thử màn hình (hướng hiển thị: lật thì đổi `0x36` trong `ili9341.c`), menu, độ trễ phím, chỉnh giờ rồi reset; thử relay tự động và lệnh UART bằng terminal serial (tắt `uart_logger.py` trong lúc đó). Che LM393 khỏi ánh đèn, nếu không đèn có thể bật tắt luân phiên.
3. HW-390: làm các bước còn lại ở mục HW-390. Khi tín hiệu đã đổi theo khô/ướt thì hiệu chuẩn `dry_mv` trong `Src/BSP/bsp.c`.
4. Báo nhóm/thầy việc dùng DHT11 thay DS18B20; kiểm tra Proteus 8.17 mô phỏng được DHT11.
5. Bấm thử relay (cần build và nạp bản `APP_TEST 2`).
6. Còn thử: rút DHT11 xem có báo lỗi (`Docs/plan_test-debug.md` bước 7); ghi log UART chạy dài.
7. FreeRTOS + Task_Sensors, thay các vòng chờ `delay_us`.
8. Proteus.
9. Báo Tài: điều khiển tự động đã viết trong `app_garden.c`, thống nhất bản giữ lại.
10. Sửa lưu đồ cho khớp code (mục Scheduler).

## 3. Lệnh

Chạy trong thư mục `lthtn_gen`. Build trong VS Code (preset Debug), hoặc:

```bash
B=$HOME/.local/share/stm32cube/bundles
export PATH=$B/cmake/4.4.0+st.1/bin:$B/ninja/1.13.2+st.1/bin:$B/gnu-tools-for-stm32/14.3.1+st.2/bin:$PATH
cmake --preset Debug
cmake --build build/Debug
```

Nạp qua ST-Link:

```bash
~/.local/share/stm32cube/bundles/programmer/2.24.0+st.1/bin/STM32_Programmer_CLI -c port=SWD -w build/Debug/lthtn.elf -v -rst
```

Ghi log (Ctrl+C để dừng):

```bash
python3 tools/uart_logger.py /dev/ttyUSB0 garden_log.csv
```

Xem dữ liệu cảm biến qua ST-Link, không cần UART (30 giây, firmware `APP_TEST 0`):

```bash
python3 tools/swd_log.py 30
```

Đọc thanh ghi khi chip đang chạy (không reset): thêm `-c port=SWD mode=HOTPLUG -r32 <địa chỉ> <số byte>`. Đừng dùng `-coreReg` khi muốn chip tiếp tục chạy: lệnh này làm chip dừng (reset bằng `-rst`).

Test trên máy tính: `python3 Tests/test_uart_logger.py`; `python3 Tests/test_swd_log.py`; bốn file `test_console.c`, `test_drivers.c`, `test_relay_buttons.c`, `test_garden.c` có lệnh `gcc` ở đầu file. Cả sáu bộ test đạt ngày 2026-11-29 trên `lthtn_gen` (chạy lại sau khi thêm scheduler).

## 4. Chế độ chạy (`APP_TEST` trong `Src/App/app_main.c`)

| Giá trị | Chức năng |
|---|---|
| `0` | Đọc cảm biến, gửi dòng `DATA,...` mỗi khoảng 2 giây. Phím không điều khiển relay |
| `1` | Test qua console (`app_test.c`) |
| `2` | UP = bơm, DOWN = quạt, SET = đèn, NEXT = cả 3, reset = tắt hết |
| `3` | Cả 3 relay bật 1 giây, tắt 1 giây, lặp lại |
| `4` (mặc định) | Giao diện LCD, menu 4 phím, điều khiển tự động, lệnh UART (`app_garden.c`). UART: `#START`/`#STOP`, và `DATA` khi RUN |

## 5. Chân (theo schematic)

Nguồn đúng: `Docs/SmartGardenController_Datalogger.pdf` sheet 3; bảng tóm tắt: `Docs/PINOUT.md`.

| Chức năng | Chân |
|---|---|
| Độ ẩm đất AO | PA0 |
| Ánh sáng DO / AO | PA2 / PA3 |
| DHT11 | PD15 (J8, R16 4.7k kéo lên) |
| Bơm / quạt / đèn | PA6 / PC4 / PE9 |
| UP / DOWN / SET / NEXT | PA7 / PC5 / PB0 / PE10 (bấm = Low) |
| UART TX / RX | PA9 / PA10, 115200 |
| LCD (Hào) | PB12 `LCD_CS`, PB13-PB15 SPI2, PD8 `LCD_DC` |
| Cảm ứng (Hào) | PD9 `T_CS`, PD10 `T_IRQ` |
| RTC | PC14 / PC15 (LSE 32.768 kHz) |
| Thẻ SD | PC8-PC12, PD2: chưa cấu hình trong ioc |

## 6. Cần nhớ

- Đổi tên label trong ioc thì phải sửa `Src/BSP/board.h` cho khớp.
- Không bật DMA hay ngắt cho USART1 trong CubeMX: `bsp_uart.c` tự cấu hình và đã có `DMA2_Stream7_IRQHandler`.
- ST-Link cần luật udev `/etc/udev/rules.d/49-stlinkv2.rules` (đã cài 2026-11-29).
- Cuộn relay dùng 5V: cấp qua J3 hoặc J5.
- Tải nối vào chân 2 (COM) và chân 3 (NO) của J6 / J10 / J12.
- Cấp nguồn ngoài thì rút dây 3V3 của ST-Link.
- Các bước test trên mạch chi tiết: `Docs/plan_test-debug.md` (phần lớn các bước cần đặt `APP_TEST 1`).
- Không lọc: độ ẩm đất (`HW390_AVG_N` = 1) và ánh sáng (`LM393_STABLE_N` = 1) đổi trong khoảng 2 giây nhưng dễ nhấp nháy; relay tự động đang dùng trực tiếp các giá trị này, chưa có trễ ngưỡng.
- Đọc DHT11 tắt ngắt khoảng 5 ms (`dht11.c`).
- ST-Link thỉnh thoảng mất kết nối (`No debug probe detected`, `Unable to get core ID`): cắm lại USB, kiểm tra dây SWD.
- Báo Hào: chân 4 phím như bảng trên.

## 7. Cấu trúc code

`Src/App` → `Src/BSP` (`board.h` là bản đồ chân) → `Src/Driver/Devices` (linh kiện ngoài chip) và `Src/Driver/Components` (ngoại vi trong chip, phần STM32 nằm trong `stm32/`; header portable nằm ngoài). `Src/MiddleWare`: console, atomic, ring buffer, gfx, button, scheduler. App chỉ gọi phần cứng qua `bsp.h`, `bsp_ui.h`. `tools/`: script chạy trên laptop.
