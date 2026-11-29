/* Prints sample DATA lines with the firmware code; run through Tests/test_uart_logger.py. */
#include <stdio.h>
#include "app_log.h"
#include "bsp.h"
#include "console.h"
#include "error_codes.h"

uint32_t console_putchar(char c) { putchar(c); return ERROR_OK; }
bool bsp_relay_is_on(bsp_relay_t id) { return id == BSP_RELAY_FAN; }

int main(void)
{
    app_log_data(0, 0, false, true, 285, 0);
    app_log_data(4000000000u, 100, true, true, -5, 95);
    app_log_data(1000, 45, false, true, -105, 60);
    app_log_data(2000, 45, false, false, 285, 60);
    return 0;
}
