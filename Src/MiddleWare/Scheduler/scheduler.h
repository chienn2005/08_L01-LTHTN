/* Bộ lập lịch tuần tự theo bảng, không ngắt task đang chạy: task phải trả về nhanh */
#ifndef SCHEDULER_H
#define SCHEDULER_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    void (*pfnFunction)(void *pvParam);
    void *pvParam;
    uint32_t ui32FrequencyTicks;    /* chu kỳ gọi, tính bằng tick */
    uint32_t ui32LastCall;          /* tick của lần gọi gần nhất */
    bool bActive;
} tSchedulerTask;

/* Đặt tick về 0 và cho SysTick ngắt ui32TicksPerSecond lần mỗi giây */
void SchedulerInit(uint32_t ui32TicksPerSecond);
void SchedulerSysTickIntHandler(void);                    /* gọi trong SysTick_Handler */
uint32_t SchedulerTickCountGet(void);
void SchedulerPortSysTickStart(uint32_t ui32TicksPerSecond);   /* BSP cài đặt */

/* Gọi liên tục. Duyệt bảng theo thứ tự, chạy các task đang bật và đã đến hạn */
void SchedulerRun(tSchedulerTask *table, int count, uint32_t now);
#endif
