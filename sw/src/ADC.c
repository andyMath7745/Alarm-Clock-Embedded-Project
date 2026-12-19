
#include <stdio.h>
#include <stdint.h>
#include "../inc/ST7735.h"
#include "../inc/PLL.h"
#include "../inc/tm4c123gh6pm.h"
#include "../inc/Timer0A.h"
#include "../inc/Timer2A.h"
#include "../inc/Timer1A.h"
#include "../inc/Timer3A.h"
#include "Timer.h"
#include "Lab3.h"
#include "../inc/Timer0APWM.h"
#include "Switch.h"
#include "../inc/ADCSWTrigger.h"
#include "Speaker.h"
#include "Bitmap_LUT.h"

volatile int32_t ADCVal = 0;

void ADC_Init(void){ //PE4, PE5, or PE1
// write this
	ADC0_InitSWTriggerSeq3_Ch7(); //initializes PD0 
}
int32_t ADC_In(void){ //1000 Hz sampling rate w periodic timer, ADC synch is busy wait 
    // write this
  return ADC0_InSeq3();
}

void RealTimeTask(void){
  ADCVal = ADC_In(); 
}