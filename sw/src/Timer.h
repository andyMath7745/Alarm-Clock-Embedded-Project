#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

// ===== Global clock state (defined in Timer.c) =====
extern volatile int seconds;
extern volatile int minutes;
extern volatile int hours;
extern volatile int am_pm;

extern volatile int sec_lut_index;
extern volatile int min_lut_index;
extern volatile int hr_lut_index;

extern volatile int prev_sec;
extern volatile int prev_min;
extern volatile int prev_hr;

// ===== Function prototypes =====
void PortC_Init(void);
void Clock_Tick(void);
void Clock_Delay(uint32_t ulCount);
void Clock_Delay1ms(uint32_t n);

#endif // TIMER_H