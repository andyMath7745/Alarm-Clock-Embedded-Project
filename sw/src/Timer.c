#include "Timer.h"
volatile int seconds;
volatile int minutes;
volatile int hours;
volatile int am_pm;
volatile int sec_lut_index;
volatile int min_lut_index;
volatile int hr_lut_index;
volatile int prev_sec;
volatile int prev_min;
volatile int prev_hr;
#include "../inc/tm4c123gh6pm.h"

void PortC_Init(void){
  SYSCTL_RCGCGPIO_R |= 0x00000004;     // activate clock for Port C
  while((SYSCTL_PRGPIO_R&0x04) == 0){};// allow time for clock to stabilize
  GPIO_PORTC_PCTL_R = GPIO_PORTC_PCTL_R&0x00FFFFFF;  // PC6-7 GPIO
  GPIO_PORTC_DIR_R |= 0xC0;            // PC6-7 out
  GPIO_PORTC_DEN_R |= 0xC0;            // enable digital I/O on PC6-7
  GPIO_PORTC_DATA_R &= ~0xC0;          // off
}


void Clock_Tick(void){
  GPIO_PORTC_DATA_R ^= 0x80;
  seconds++;

  if(seconds >= 60){
    seconds = 0;
    minutes++;

    if(minutes >= 60){
      minutes = 0;
      hours++;

      if(hours > 12){
        hours = 1;
      }
      if(hours == 12){
        am_pm ^= 1;
      }
    }
  }
	
}

void Clock_Delay(uint32_t ulCount){
  while(ulCount){
    ulCount--;
  }
}

// ------------Clock_Delay1ms------------
// Simple delay function which delays about n milliseconds.
// Inputs: n, number of msec to wait
// Outputs: none
void Clock_Delay1ms(uint32_t n){
  while(n){
    Clock_Delay(23746);  // 1 msec, tuned at 80 MHz, originally part of LCD module
    n--;
  }
}
