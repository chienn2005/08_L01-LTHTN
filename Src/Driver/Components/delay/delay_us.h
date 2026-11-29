#ifndef DELAY_US_H_
#define DELAY_US_H_
#include <stdint.h>
void delay_us_init(void);          /* enables the DWT cycle counter */
void delay_us(uint32_t us);        /* busy-wait */
#endif
