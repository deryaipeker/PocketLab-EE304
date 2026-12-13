/* delay.h - SysTick millisecond tick and DWT microsecond delays */
#ifndef DELAY_H
#define DELAY_H

#include <stdint.h>

/* Starts the 1 ms SysTick interrupt and the DWT cycle counter. */
void     delay_init(void);

/* Milliseconds since delay_init(). */
uint32_t millis(void);

void     delay_ms(uint32_t ms);
void     delay_us(uint32_t us);

#endif /* DELAY_H */
