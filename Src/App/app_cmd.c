/* Lệnh qua UART, mỗi lệnh một dòng. Trả lời bắt đầu bằng '#' để uart_logger.py bỏ qua.
 *   help | get | set soil|fan|water <số> | pump|fan|light on|off (chỉ khi STOP) */
#include "app_cmd.h"
#include "app_garden.h"
#include "console.h"
#include "error_codes.h"
#include <stdlib.h>
#include <string.h>

#define LINE_MAX_LEN 32

static const char *const relay_name[BSP_RELAY_COUNT] = { "pump", "fan", "light" };

static void set_value(app_state_t *st, const char *name, const char *text)
{
    const struct { const char *name; int *value; int lo, hi; } item[] = {   /* giới hạn giống menu */
        { "soil",  &st->soil_on, 10,  90 },
        { "fan",   &st->fan_on,  15,  45 },
        { "water", &st->water_s,  1, 120 },
    };
    if (st->screen == SCR_SETTINGS) {       /* menu sẽ lưu bản nháp đè lên giá trị mới */
        console_printf("#ERR dang mo menu cai dat\r\n");
        return;
    }
    char *end;
    long v = strtol(text, &end, 10);
    for (int i = 0; i < 3; i++) {
        if (strcmp(name, item[i].name) != 0) continue;
        if (end == text || *end != '\0' || v < item[i].lo || v > item[i].hi) {
            console_printf("#ERR %s: %d..%d\r\n", name, item[i].lo, item[i].hi);
        } else {
            *item[i].value = (int)v;
            console_printf("#OK %s=%d\r\n", name, (int)v);
        }
        return;
    }
    console_printf("#ERR set soil|fan|water <so>\r\n");
}

static void execute(app_state_t *st, char *line)
{
    char *word[4] = { 0 };
    int n = 0;
    for (char *w = strtok(line, " "); w && n < 4; w = strtok(0, " ")) word[n++] = w;
    if (n == 0) return;

    if (n == 1 && strcmp(word[0], "get") == 0) {
        console_printf("#soil_on=%d fan_on=%d water=%d run=%d pump=%d fan=%d light=%d\r\n",
                       st->soil_on, st->fan_on, st->water_s, st->running, st->pump, st->fan, st->light);
        if (st->have_data) console_printf("#soil=%d dark=%d", st->soil, !st->is_day);
        if (st->dht_ok)    console_printf(" temp=%d hum=%d", st->temp, st->hum);
        console_printf("\r\n");
        return;
    }
    if (n == 3 && strcmp(word[0], "set") == 0) { set_value(st, word[1], word[2]); return; }
    for (int i = 0; n == 2 && i < BSP_RELAY_COUNT; i++) {
        bool on = strcmp(word[1], "on") == 0;
        if (strcmp(word[0], relay_name[i]) != 0 || (!on && strcmp(word[1], "off") != 0)) continue;
        if (app_garden_manual((bsp_relay_t)i, on)) console_printf("#OK %s %s\r\n", word[0], word[1]);
        else                                       console_printf("#ERR dang RUN, nhan UP de STOP\r\n");
        return;
    }
    console_printf("#help | get | set soil|fan|water <so> | pump|fan|light on|off\r\n");
}

void app_cmd_poll(app_state_t *st)
{
    static char line[LINE_MAX_LEN];
    static int len;
    static bool too_long;
    char c;

    while (console_getchar(&c) == ERROR_OK) {
        if (c == '\r' || c == '\n') {
            line[len] = '\0';
            if (too_long) console_printf("#ERR lenh qua dai\r\n");   /* không chạy lệnh bị cắt cụt */
            else          execute(st, line);
            len = 0;  too_long = false;
        } else if (len < LINE_MAX_LEN - 1) {
            line[len++] = c;
        } else {
            too_long = true;
        }
    }
}
