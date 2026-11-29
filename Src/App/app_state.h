/* Dữ liệu dùng chung của giao diện Smart Garden */
#ifndef APP_STATE_H
#define APP_STATE_H
#include <stdbool.h>
#include "rtc_clock.h"

#define SCR_MAIN      0
#define SCR_SETTINGS  1
#define SCR_CLOCK     2

typedef struct {
    /* ----- Cài đặt (chỉnh bằng phím) ----- */
    int soil_on;        /* %  : bơm bật khi độ ẩm đất < ngưỡng */
    int fan_on;         /* °C : quạt bật khi nhiệt độ >= ngưỡng */
    int water_s;        /* s  : thời gian tưới tối đa mỗi lần */
    /* ----- Số liệu cảm biến ----- */
    int  soil;          /* độ ẩm đất (%) */
    int  temp;          /* nhiệt độ (°C) */
    int  hum;           /* độ ẩm không khí (%) */
    bool is_day;        /* true = trời sáng */
    bool dht_ok;        /* false nếu DHT11 lỗi 3 lần liên tiếp */
    bool have_data;     /* đã đo được ít nhất 1 lần */
    /* ----- Trạng thái ----- */
    bool running;       /* true = đang chạy tự động (nhấn UP) */
    bool pump, fan, light;
    /* ----- Màn hình ----- */
    int screen;         /* màn hình đang chọn */
    int item;           /* mục đang chỉnh trong cài đặt (0..2) */
    int field;          /* trường đang chỉnh trong đồng hồ (0..4) */
    int edit_soil, edit_fan, edit_water;          /* bản nháp khi chỉnh cài đặt */
    int edit_h, edit_m, edit_d, edit_mo, edit_y;  /* bản nháp khi chỉnh đồng hồ */
    /* ----- Đồng hồ ----- */
    rtc_datetime_t now;
} app_state_t;

#define APP_STATE_DEFAULT { .soil_on = 40, .fan_on = 30, .water_s = 10, .is_day = true, .screen = SCR_MAIN }
#endif
