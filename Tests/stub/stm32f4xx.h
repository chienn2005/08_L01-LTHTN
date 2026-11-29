/* Minimal CMSIS stand-in so atomic.h (ENTER/EXIT_CRITICAL) compiles on a PC. Drivers need nothing else. */
#ifndef STUB_STM32F4XX_H_
#define STUB_STM32F4XX_H_
#include <stdint.h>
#define __NVIC_PRIO_BITS 4
static inline void __set_BASEPRI(uint32_t v) { (void)v; }
static inline uint8_t __LDREXB(volatile uint8_t *p) { return *p; }
static inline uint32_t __STREXB(uint8_t v, volatile uint8_t *p) { *p = v; return 0; }
static inline void __DMB(void) {}
#endif
