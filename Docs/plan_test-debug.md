# Kế hoạch test & debug trên board thật (STM32F407VET6) – phần của Chiến

Đi từ dưới lên, giống thứ tự viết code: mỗi bước phải đạt rồi mới sang bước sau, để khi có lỗi biết ngay nó nằm ở tầng nào.

## Chuẩn bị

- **Dụng cụ:** đồng hồ vạn năng, ST-Link, USB-UART CH340 (3.3 V), PuTTY trên laptop. Có oscilloscope/logic analyzer thì tốt (nhất là cho DHT11), không có vẫn làm được.
- **Relay chưa nối tải.** Chỉ nối tải thật (bơm, quạt, đèn) ở bước cuối; tải điện lưới 220 V nối sau cùng.
- **Ghi kết quả** mỗi bước vào bảng ở mục cuối (bước, mong đợi, thật). Dùng luôn cho báo cáo.
- **Host test phải pass trước** (không cần board): `python3 Tests/test_uart_logger.py`, và `Tests/test_drivers.c`, `Tests/test_console.c`, `Tests/test_relay_buttons.c` (lệnh gcc nằm ở đầu mỗi file).
- **Build:** mở folder trong VS Code, preset `Debug`, bấm Build (`cmake`, `ninja`, `arm-none-eabi-gcc` không có trong PATH hệ thống; VS Code lấy từ `.vscode/settings.json`). Ra `build/Debug/lthtn.elf`. Mặc định là `APP_TEST=0` (đọc cảm biến, gửi dòng `DATA,...`). Để làm các bước dưới, đổi thành `1` trong [app_main.c](../Src/App/app_main.c) rồi build lại: firmware chạy chương trình test qua console ([app_test.c](../Src/App/app_test.c)).
- **Quyền truy cập ST-Link (Linux, làm một lần trước khi nạp/debug):** chạy lệnh dưới, rồi rút và cắm lại ST-Link.

  ```bash
  sudo cp ~/.local/share/stm32cube/bundles/stlink-gdbserver/7.14.0+st.2/bin/49-stlink*.rules /etc/udev/rules.d/
  sudo udevadm control --reload-rules && sudo udevadm trigger
  ```

- **Nạp:** `~/.local/share/stm32cube/bundles/programmer/2.24.0+st.1/bin/STM32_Programmer_CLI -c port=SWD -w build/Debug/lthtn.elf -v -rst` (chạy từ thư mục project).
- **Debug:** mở Run and Debug (Ctrl+Shift+D), chọn `Debug STM32F407 (ST-Link)` ([launch.json](../.vscode/launch.json)), bấm F5: tự build, nạp và dừng ở `main`.

### Nối dây (theo schematic Docs/SmartGardenController_Datalogger.pdf)

| Thiết bị | Header | Nối |
|---|---|---|
| ST-Link (SWD) | J4 | pin 1 = SWCLK (PA14), pin 2 = SWDIO (PA13), GND, NRST có sẵn. Chỉ cấp 3V3 từ ST-Link khi board chưa có nguồn riêng |
| CH340 (USART1) | J7 | pin 3 = RX MCU (PA10) ← **TX CH340**; pin 4 = TX MCU (PA9) → **RX CH340**; GND chung. Chỉnh jumper CH340 về 3.3 V, không nối 5 V. Nhãn J7 theo phía MCU nên vẫn nối chéo; đo thông với PA9/PA10 nếu không chắc |
| HW-390 | J9 | VCC = 5 V (module có ổn áp, ngõ ra 0–3.0 V theo `ref_manual/HW-390.pdf`); AO → PA0 (qua C22) |
| LM393 | J11 | VCC = 3.3 V; DO → PA2, AO → PA3 (qua C24) |
| DHT11 | J8 | DATA_TS → PD15 (open-drain) |
| Relay bơm / quạt / đèn | – | PA6 / PC4 / PE9 (theo schematic), qua PC817 → 2N7002 → relay, mức khởi tạo Low |

Các chân PA0, PA2, PA3, PA9, PA10, PA13, PA14, PA6, PC4, PE9, PD15 đã đối chiếu với `Docs/SmartGardenController_Datalogger.pdf`: khớp [board.h](../Src/BSP/board.h).

### PuTTY

- Connection type **Serial**; Serial line `/dev/ttyUSB0` (Windows: `COMx`); Speed 115200.
- Connection → Serial: 8 data bits, 1 stop bit, Parity None, Flow control **None**.
- Terminal: Local echo = Force off.
- Session → Logging: bật lưu log ra file **trước khi bấm Open** (dùng cho bước 8).
- Gõ từng phím, không cần Enter.
- Linux báo permission denied: `sudo usermod -aG dialout $USER` rồi đăng nhập lại.
- Đóng picocom/minicom/Serial Monitor khác trước khi mở.
- Kiểm tra nhận thiết bị: `lsusb` thấy `1a86:7523` (CH340) và `0483:3748` (ST-Link V2; V2-1 là `0483:374b`, vẫn dùng được).

### Phím điều khiển (chương trình test)

| Phím | Tác dụng |
|---|---|
| `1` / `2` / `3` | đảo relay bơm / quạt / đèn |
| `0` | tắt hết relay |
| `s` | in 1 dòng đầy đủ: ADC thô, mV, %, DO, dark, nhiệt độ, ok/err, trạng thái relay |
| `a` | bật/tắt tự in mỗi giây |
| `k` | stress relay: mỗi relay đổi trạng thái 20 lần (10 chu kỳ bật/tắt, cách 100 ms), mất ~6 s, trong lúc đó không nhận phím |
| `r` | reset bộ đếm ok/err của DHT11 |
| `h` | help |

## Bước 0: Kiểm tra điện, chưa nạp code

| Kiểm | Mong đợi | Nếu sai |
|---|---|---|
| Điện trở 3.3 V–GND (chưa cấp nguồn) | Không chập (vài kΩ trở lên) | Tìm chỗ hàn chạm |
| Cấp nguồn, đo VDD và VDDA | 3.3 V | Kiểm tra LDO |
| Nguồn HW-390 (J9) / LM393 (J11) | J9 = 5 V; J11 = 3.3 V | Sửa trước khi đi tiếp. J11 mà là 5 V thì AO có thể vượt 3.3 V, hỏng ADC |
| Pull-up PD15 (DATA_TS) lên 3.3 V | ≈ 4.7 kΩ (R16, đã hàn) | Hở/sai trị số → kiểm mối hàn |
| Nguồn cuộn relay | Đúng điện áp ghi trên relay | Kiểm đường nguồn relay |
| BOOT0 | Mức thấp | Chip không chạy code nạp vào |

## Bước 1: Nạp code và clock

- Nạp bằng ST-Link, dừng ở `main` bằng debugger.
- Bước qua `SystemClock_Config`: các vòng `while` chờ HSE và PLL phải thoát được. Treo ở HSE → thạch anh 8 MHz có vấn đề.
- **Đạt khi:** chạy tới `app_main()`, `SystemCoreClock = 168000000`.

## Bước 2: UART console (làm trước tất cả cảm biến)

- Nối TX↔RX chéo, chung GND, PuTTY 115200 8N1.
- **Đạt khi (APP_TEST=1):** thấy banner `=== Smart Garden bring-up test (Chien) ===` và help. Gõ `s` ra 1 dòng status; sau đó mỗi giây tự in (khi `a` bật). Cảm biến chưa đúng cũng không sao, chỉ cần có chữ.
- **Đạt khi (APP_TEST=0):** mỗi khoảng 2 giây thấy một dòng `DATA,board_ms,soil_pct,dark,temp_c,pump,fan,light,air_hum_pct`. Chế độ này không nhận phím.
- Gõ `h` (APP_TEST=1) → help in lại (xác nhận chiều RX).
- **Không có chữ:** kiểm dây chéo và baud; pause debugger xem chương trình có kẹt trong `bsp_init` không (banner chỉ in sau `bsp_init`, xem bước 3); dùng debugger xem `con.active == true` chưa; kiểm DMA2 stream 7 (TX) / stream 2 (RX), channel 4.
- Từ đây mọi bước sau đọc kết quả qua console.

## Bước 3: Delay µs (DWT)

- Vòng lặp phải ra đúng ~1 dòng mỗi 2 giây: bấm đồng hồ 60 giây, đếm ~30 dòng.
- Có scope: đo PD15 lúc bắt đầu đọc DHT11, xung thấp ≈ 20 ms.
- **Đạt khi:** thời gian đúng. DWT không chạy thì chương trình treo **trong** `bsp_init` (`adc_dma_start` gọi `delay_us(3)`), tức là không có banner.

## Bước 4: Relay (chưa có tải)

- Bật từng relay bằng `1`, `2`, `3` (bơm, quạt, đèn). `0` tắt hết.
- **Đạt khi:** nghe tiếng "tách"; LED trên mạch relay sáng; VOM đo tiếp điểm thông; chân PA6/PC4/PE9 mức High = relay đóng (khớp `BOARD_RELAY_ACTIVE_LEVEL = 1`); `s` hiện `P/F/L` đúng.
- **Kiểm thêm:** phím `k` (10 chu kỳ bật/tắt mỗi relay). Chip không được reset (không thấy banner lại) và console không ra rác.
- **Fail:** relay chạy ngược → kiểm tra mức active. Reset hoặc rác khi đóng cắt → nhiễu mass relay: kiểm diode flyback, tụ nguồn, tách GND relay/MCU.

## Bước 5: HW-390 (độ ẩm đất)

- **Lần cắm đầu:** để cảm biến khô trong không khí, đo PA0 phải **≤ 3.0 V** (xác nhận module có ổn áp) rồi mới đi tiếp.
- Giá trị % không lọc trung bình (`HW390_AVG_N` = 1): đổi ngay ở lần lấy mẫu kế tiếp. `raw`/`mV` là giá trị tức thời.
- Đo song song điện áp chân PA0 bằng VOM. Console in thêm ADC thô và mV, không chỉ %.
- Ba trường hợp: để trong không khí, cắm vào đất ướt, nhúng đầu dò vào cốc nước (**không quá vạch trên thân, không để ướt phần linh kiện**).

| Trường hợp | Mong đợi |
|---|---|
| mV in ra so với VOM | Lệch dưới khoảng 50 mV |
| Không khí (khô) | % thấp, gần 0 |
| Nước | % cao, nhưng có thể chỉ ~50–60 %, vì cảm biến thật không về 0 V |
| Giá trị đứng yên | Dao động vài % (không lọc trung bình) |

- Điểm kiểm thêm bằng nguồn giả: **rút HW-390 khỏi J9 trước** (không thì ngõ ra cảm biến chập với nguồn), rồi đưa vào AO: GND → 100 %; 1.5 V (biến trở) → ~50 %; 3.3 V → 0 % (mọi mức ≥ 3.0 V đều 0 %). Không đưa quá 3.3 V.
- Ghi lại mV lúc khô và lúc trong nước. Đây là số liệu để quyết định có hiệu chỉnh ngưỡng ướt hay không. Nên hỏi thầy vì đề ghi 0–3.0 V.
- **Fail:** `raw` luôn 0 hoặc 4095 → sai chân hoặc ADC chưa chạy; nhảy lung tung → thiếu GND chung, hoặc DMA/sampling time.

## Bước 6: LM393 (ánh sáng)

- **AO:** xem ADC thô, che tay rồi rọi đèn pin, số phải thay đổi rõ.
- **DO:** vặn biến trở trên module cho LED module đổi trạng thái ở mức sáng mong muốn.
- **Cực tính:** che tối thì `dark` phải ra 1. Ra ngược thì đổi `BOARD_LIGHT_DARK_HIGH` thành 0 trong [board.h](../Src/BSP/board.h). Schematic và `PINOUT.md` không ghi mức DO, nên phải đo.
- **Lọc:** để ánh sáng sát ngưỡng (che hờ), xem `dark` có nhảy liên tục không. `LM393_STABLE_N` = 1 nên trạng thái đổi ngay ở lần lấy mẫu kế tiếp; nhấp nháy thì tăng giá trị này.

## Bước 7: DHT11 (nhiệt độ, độ ẩm không khí)

| Kiểm | Mong đợi |
|---|---|
| Đọc bình thường | Nhiệt độ gần nhiệt kế khác (sai số cảm biến ±2 °C), độ ẩm ±5 %; `ok` tăng mỗi 2 giây, `err = 0` |
| Hà hơi vào cảm biến | Độ ẩm tăng trong vài giây |
| Rút cảm biến (tắt nguồn, rút, bật lại) | `temp=ERR`, `err` tăng; không ra số 0 như thật |
| Cắm lại (tắt nguồn, cắm, bật lại) | Đọc bình thường |

- **Luôn báo lỗi:** đo điện trở kéo lên, rồi dùng scope xem PD15: xung start thấp ≈ 20 ms, cảm biến trả lời thấp 80 µs, cao 80 µs, rồi 40 bit.
- **Thỉnh thoảng lỗi:** kiểm nguồn và dây; lỗi checksum ([dht11.c](../Src/Driver/Devices/dht11.c)) → nghi nhiễu.

## Bước 8: Chạy chung lâu dài

- Chạy tất cả cùng lúc 30–60 phút, log ra laptop (PuTTY Logging).
- Bật tắt relay định kỳ trong lúc đó.
- Nối tải điện áp thấp (quạt 12 V) trước, rồi mới tải thật.
- **Đạt khi:** không reset, không treo; số lần DHT11 báo lỗi gần 0; số ADC không nhảy mạnh lúc relay đóng cắt; sensor không bị nhiễu khi tải thật chạy.

## Debug khi fail

- **Reset:** banner in lại (APP_TEST=1) hoặc `board_ms` tụt về số nhỏ (APP_TEST=0) nghĩa là chip vừa reset. Đo 3.3 V lúc relay đóng; xem BOR/watchdog.
- **Mất log, không có banner lại:** chương trình treo. Pause debugger xem có đang ở `HardFault_Handler` hoặc vòng chờ trong `delay_us` không.
- **Debugger (ST-Link, SWD):** breakpoint ở `bsp_init`, `adc_dma_get`, `dht11_read`; xem `soil_pct`, `dark`, `temp_x10` trong `app_test.c` (Live Expressions). `g_soil_pct`, `g_dark`, `g_temp_x10` chỉ cập nhật khi `APP_TEST=0`.
- **ADC/DMA:** mảng `buf` trong `adc_dma.c` có đổi không; clock ADC/DMA2 đã bật chưa; thứ tự rank PA0 trước, PA3 sau.
- **DHT11:** scope/logic analyzer tại PD15 là cách nhanh nhất, đối chiếu timing với datasheet.
- **Hard fault:** đọc CFSR/HFSR và PC trên stack, đối chiếu file `.map`.
- **Mỗi lỗi ghi lại:** hiện tượng, cách tái hiện, nguyên nhân, cách sửa.

## Kết quả (điền khi test)

| Bước | Mong đợi | Kết quả thật | Pass/Fail | Ngày | Ghi chú |
|---|---|---|---|---|---|
| 0 Điện | | | | | |
| 1 Clock | | | | | |
| 2 UART | | | | | |
| 3 Delay | | | | | |
| 4 Relay | | | | | |
| 5 HW-390 | | | | | |
| 6 LM393 | | | | | |
| 7 DHT11 | | | | | |
| 8 Chạy lâu | | | | | |

## Điều kiện sang FreeRTOS

- Bước 0–8 đều pass.
- `BOARD_LIGHT_DARK_HIGH` và ngưỡng khô HW-390 đã xác nhận bằng đo thật.
- Trước khi dùng thật: quyết định cách điều khiển khi đọc nhiệt độ lỗi (`APP_TEST=0` để trống ô `temp_c` trong dòng `DATA`, nhưng `g_temp_x10` vẫn giữ giá trị cũ).

- Sau đó đặt `APP_TEST=0` và chuyển vòng lặp `app_main` thành `Task_Sensors` (chu kỳ 2 s, `vTaskDelay`).
