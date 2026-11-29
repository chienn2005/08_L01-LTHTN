/* gcc -I Tests/stub -I Src/MiddleWare/Console -I Src/MiddleWare/Common -I Src/MiddleWare/Common/ports/stm32f4xx -I Src/MiddleWare/container Tests/test_console.c Src/MiddleWare/Console/console.c Src/MiddleWare/container/ring_buf.c Src/MiddleWare/Common/atomic.c -o /tmp/tc && /tmp/tc */
#include <assert.h>
#include <string.h>
#include "console.h"
#include "ring_buf.h"
#include "error_codes.h"
static char out[256]; static int n;
uint32_t console_putchar(char c) { out[n++] = c; return ERROR_OK; }  /* overrides the weak stub, like the BSP does */
int main(void)
{
    console_printf("x=%d h=0x%x s=%s %05d %%", 42, 255, "ok", -7);
    assert(strcmp(out, "x=42 h=0xff s=ok -0007 %") == 0);

    RingBuf_t rb; uint8_t sto[4], v;
    ring_buf_init(&rb, sto, 4);                       /* holds 3 */
    assert(ring_buf_put(&rb, 1) == ERROR_OK && ring_buf_put(&rb, 2) == ERROR_OK && ring_buf_put(&rb, 3) == ERROR_OK);
    assert(ring_buf_put(&rb, 4) == ERROR_BUFFER_FULL);
    assert(ring_buf_get(&rb, &v) == ERROR_OK && v == 1);
    assert(ring_buf_num_free(&rb) == 1);
    return 0;
}
