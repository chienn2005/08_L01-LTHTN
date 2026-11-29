# **Topic: Smart Garden Controller & Datalogger**

# **1\. Thành viên 1: Mô phỏng proteus & Sensor Drivers \- CHIẾN**

**Quan trọng: linh kiện phải mô phỏng được trên proteus 8.17**

* **Mảng đảm nhận chính:** Thiết kế Driver cảm biến và mô phỏng DL(Chủ nhật).
* **Nhiệm vụ cụ thể:**
  * Viết driver đọc ADC cảm biến độ ẩm đất HW-390 với thuật toán chuyển đổi tuyến tính nghịch (0V \- 3.0V sang 0% \- 100%).
  * Viết driver giao tiếp 1-Wire đọc cảm biến nhiệt độ DS18B20 và module cảm biến ánh sáng LM393.
  * Viết driver xuất tín hiệu Relay điều khiển Bơm, Quạt, Đèn.
  * Thiết kế và thực hiện mô phỏng hệ thống trên phần mềm Proteus.
  * Tích hợp và quản lý Task\_Sensors trong môi trường FreeRTOS.

# **2\. Thành viên 2: UI/UX, Button FSM, Power Management & FreeRTOS Architecture \- HÀO**

**Quan trọng: linh kiện phải mô phỏng được trên proteus 8.17**

* **Mảng đảm nhận chính:** Giao diện hiển thị OLED LCD, xử lý phím bấm và quản lý trạng thái nguồn.
* **Nhiệm vụ cụ thể: (** DL 8/11)
  * Lập trình thuật toán chống dội (Debounce) và bắt sự kiện cho 6 phím bấm (Up, Down, Set, Next, Power, Start).
  * Thiết kế giao diện hiển thị thông số chính và menu cài đặt 3 bước (Độ ẩm, Nhiệt độ, Thời gian tưới) trên OLED LCD.
  * Lập trình máy trạng thái quản lý nguồn (Power Management) hỗ trợ chế độ tiết kiệm năng lượng (Sleep Mode/Stop Mode) và Wake-up qua ngắt ngoài.
  * Phối hợp xác định vị trí bố trí phím bấm và màn hình OLED LCD tối ưu trên PCB.
  * Tích hợp và quản lý Task\_Input\_UI và Task\_LCD\_Display trong môi trường FreeRTOS.

# **3\. Thành viên 3: Control Logic, SD Datalogger & FreeRTOS Architecture \- TÀI**

**Quan trọng: linh kiện phải mô phỏng được trên proteus 8.17**

* **Mảng đảm nhận chính:** Thuật toán điều khiển tự động, lưu trữ dữ liệu SD Card và kiến trúc FreeRTOS.
* **Nhiệm vụ cụ thể:**
  * Thiết kế sơ đồ nguyên lý (Schematic) **(DL: 31/10)** và layout mạch PCB 2 lớp trên Kicad.Chừa port cho LCD.
  * Xây dựng thuật toán điều khiển tự động Bơm (theo độ ẩm), Quạt (theo nhiệt độ) và Đèn (theo ánh sáng ban ngày/ban đêm).
  * Tích hợp bộ thư viện FatFS trên STM32 (giao tiếp SPI/SDIO) để ghi log file text dưới định dạng "thời gian:độ ẩm:nhiệt độ".
  * Quản lý quá trình tạo, mở và đóng file an toàn khi nhận sự kiện từ phím Start / Power.
  * Bố trí kiến trúc tổng thể FreeRTOS, cấu hình mức ưu tiên Task và sử dụng cơ chế IPC (Queue, Mutex, Event Group) để đồng bộ dữ liệu giữa các Task.
  * Tích hợp và quản lý Task\_Control\_Actuators và Task\_SDCard\_Logger trong môi trường FreeRTOS.

**Quan trọng: linh kiện phải mô phỏng được trên proteus 8.17**

3 sensor: Nhiệt độ, Độ ẩm, Ánh sáng
Giao thức: uart (dma), SPI (LCD), ADC
Điều khiển relay bật đèn, quạt, máy bơm

**Quan trọng: linh kiện phải mô phỏng được trên proteus 8.17**
