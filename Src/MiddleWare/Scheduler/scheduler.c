#include "scheduler.h"

static volatile uint32_t g_ui32SchedulerTickCount;

__attribute__((weak)) void SchedulerPortSysTickStart(uint32_t ui32TicksPerSecond) { (void)ui32TicksPerSecond; }

void SchedulerInit(uint32_t ui32TicksPerSecond)
{
    g_ui32SchedulerTickCount = 0;
    SchedulerPortSysTickStart(ui32TicksPerSecond);
}

void SchedulerSysTickIntHandler(void) { g_ui32SchedulerTickCount++; }

uint32_t SchedulerTickCountGet(void) { return g_ui32SchedulerTickCount; }

void SchedulerRun(tSchedulerTask *table, int count, uint32_t now)
{
    for (int i = 0; i < count; i++) {
        tSchedulerTask *task = &table[i];
        if (task->bActive && now - task->ui32LastCall >= task->ui32FrequencyTicks) {  /* phép trừ đúng cả khi tick tràn */
            task->ui32LastCall = now;
            task->pfnFunction(task->pvParam);
        }
    }
}
