#include <stdio.h>
#include <stdint.h>
#include "../inc/ST7735.h"
#include "../inc/PLL.h"
#include "../inc/tm4c123gh6pm.h"
#include "../inc/Timer0A.h"
#include "../inc/Timer2A.h"
#include "Timer.h"
#include "Lab3.h"
#include "Switch.h"

// Function to initialize PE0-PE5 as inputs with pull-ups
void Buttons_Init(void){
    SYSCTL_RCGCGPIO_R |= 0x10;       // Enable clock for Port E
    while((SYSCTL_PRGPIO_R & 0x10) == 0){}; // Wait until Port E is ready
    
		GPIO_PORTE_PUR_R &= ~0X3F;
    GPIO_PORTE_DIR_R &= ~0x3F;       // PE0-PE5 as inputs (clear bits)
    GPIO_PORTE_DEN_R |= 0x3F;        // Enable digital function on PE0-PE5
}

// Function to read buttons
uint8_t Buttons_Read(void){
    return ~(GPIO_PORTE_DATA_R) & 0x3F;  // Return PE0-PE5 states (0 = pressed due to pull-up)
}