#include <stdio.h>
#include <stdint.h>
#include "../inc/ST7735.h"
#include "../inc/PLL.h"
#include "../inc/tm4c123gh6pm.h"
#include "../inc/Timer0APWM.h"
#include "Lab3.h"

// ---- Note PWM periods (80 MHz clock) ----

#define NOTE_A3   36364   // 220 Hz
#define NOTE_B3   32388   // 247 Hz
#define NOTE_CS4  28860   // C#4 ~277 Hz
#define NOTE_D4   27241   // 294 Hz
#define NOTE_E4   24270   // 330 Hz
#define NOTE_Fs4  21622   // F#4 ~370 Hz
#define NOTE_A4   18182   // 440 Hz

#define REST         0
#define PC7  (*((volatile uint32_t *)0x40006100))

typedef struct {
  uint16_t period;
  uint16_t duration; // number of Timer2A ticks
} Note_t;


const Note_t NeverGonnaGiveYouUp[] = {

// A-B      ^D-B    ^F# ^F# ^E
{NOTE_A3, 120}, {NOTE_B3, 120},
{NOTE_D4, 120}, {NOTE_B3, 120},
{NOTE_Fs4,300}, {REST,    40}, {NOTE_Fs4,300}, {NOTE_E4,650}, {REST,    40},

// A-B      ^D-B  ^E  ^E  ^D-^C#-B
{NOTE_A3, 120}, {NOTE_B3, 120},
{NOTE_D4, 120}, {NOTE_B3, 120},
{NOTE_E4, 300}, {REST,    40}, {NOTE_E4, 300},
{NOTE_D4, 350}, {NOTE_CS4,120}, {NOTE_B3,250},

// A-B      ^D-B   ^D   ^E-^C#    A     A-^E   ^D
{NOTE_A3, 120}, {NOTE_B3, 120},
{NOTE_D4, 120}, {NOTE_B3, 120},
{NOTE_D4, 350},                  // "tell" 
{NOTE_E4, 170}, {NOTE_CS4, 350},  {REST, 30},// "a - lie" 
{NOTE_A3, 300}, {REST, 50},      // "and" (Shortened to snap into the next note)
{NOTE_A3, 180}, {NOTE_E4, 300},  // "des-ert" (The A and E now feel like one unit)
{NOTE_D4, 700}, {REST, 400},

// A-B       ^D-B    ^F#   ^F# ^E
{NOTE_A3, 120}, {NOTE_B3, 120},
{NOTE_D4, 120}, {NOTE_B3, 120},
{NOTE_Fs4,300}, {REST,    40}, {NOTE_Fs4,300}, {NOTE_E4, 650},

// A-B       ^D-B   ^A   ^C#-^D-^C#-B
{NOTE_A3, 120}, {NOTE_B3, 120},
{NOTE_D4, 120}, {NOTE_B3, 120},
{NOTE_A4,  400},
{NOTE_CS4,180}, {NOTE_D4,350}, {NOTE_CS4, 120}, {NOTE_B3, 250},

// A-B      ^D-B   ^D ^E ^C#-A   A   ^E   ^D
{NOTE_A3, 120}, {NOTE_B3, 120},
{NOTE_D4, 120}, {NOTE_B3, 120},
{NOTE_D4, 350},                  // "tell" 
{NOTE_E4, 170}, {NOTE_CS4, 350},  {REST, 30},// "a - lie" 
{NOTE_A3, 300}, {REST, 50},      // "and" (Shortened to snap into the next note)
{NOTE_A3, 180}, {NOTE_E4, 300},  // "des-ert" (The A and E now feel like one unit)
{NOTE_D4, 700}, {REST, 400},

// optional pause before looping
{REST, 1000}
};

const uint32_t RICK_NOTES = (sizeof(NeverGonnaGiveYouUp)/sizeof(Note_t));



volatile uint8_t note_index = 0;
volatile uint16_t note_counter = 0;
void AlarmSound_Init(void){
  PWM_Init(20000, 0); // dummy values
  PWM_Duty(0);           // silent initially
}



void Speaker_Init(void){
  SYSCTL_RCGCGPIO_R |= 0x02;      // activate Port B
  while((SYSCTL_PRGPIO_R&0x02)==0){}
  
    GPIO_PORTB_AMSEL_R &= ~0x40;         // Disable analog on PB6
		GPIO_PORTB_PCTL_R &= ~0x0F000000;    // Configure as GPIO initially
		GPIO_PORTB_DIR_R |= 0x40;            // PB6 output
		GPIO_PORTB_AFSEL_R &= ~0x40;         // Disable alt function (GPIO mode)
		GPIO_PORTB_DEN_R |= 0x40;            // Digital enable
		GPIO_PORTB_DATA_R &= ~0x40;          // Pull to ground (SILENCE)
}


