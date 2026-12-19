// Lab3Main.c
// Runs on LM4F120/TM4C123
// Uses ST7735.c to display the clock
// patterns to the LCD.
//    16-bit color, 128 wide by 160 high LCD
// Mark McDermott, Daniel Valvano and Jonathan Valvano
// Lab solution, do not post
// August 3,2024

/* This example accompanies the book
   "Embedded Systems: Real Time Interfacing to Arm Cortex M Microcontrollers",
   ISBN: 978-1463590154, Jonathan Valvano, copyright (c) 2024

 Copyright 2025 by Jonathan W. Valvano, valvano@mail.utexas.edu
    You may use, edit, run or distribute this file
    as long as the above copyright notice remains
 THIS SOFTWARE IS PROVIDED "AS IS".  NO WARRANTIES, WHETHER EXPRESS, IMPLIED
 OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF
 MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE.
 VALVANO SHALL NOT, IN ANY CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL,
 OR CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.
 For more information about my classes, my research, and my books, see
 http://users.ece.utexas.edu/~valvano/
 */
// Specify your hardware connections, feel free to change
// PD0 is squarewave output to speaker
// PE0 is mode select
// PE1 is left
// PE2 is right 
// PE3 is up
// PE4 is down
// if alarm is sounding, any button will quiet the alarm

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
#include "ADC.h"

//#include "Timer.h"
// ---------- Prototypes   -------------------------
void DisableInterrupts(void); // Disable interrupts
void EnableInterrupts(void);  // Enable interrupts
void WaitForInterrupt(void);  // low power mode

#define UP      0x01
#define DOWN    0x02
#define LEFT    0x04
#define RIGHT   0x08
#define ENABLE  0x10   // PE4
#define SETRST  0x20   // PE5


// Clock start time (screen 0)
uint8_t clock_set_hours = 12;
uint8_t clock_set_minutes = 0;
uint8_t clock_set_seconds = 0;
uint8_t clock_set_amPM = 0;
uint8_t flash_color = 0;

// Alarm time (screen 1)
uint8_t alarm_set_hours = 12;
uint8_t alarm_set_minutes = 0;
uint8_t alarm_set_seconds = 0;
uint8_t alarm_set_amPM = 0;
uint8_t prevButtons;

int alarm_flag;
int alarm_enabled;		// 0 --> alarm disabled, 1 --> alarm enabled
int sec_prev_lut_index;
int min_prev_lut_index;
int hr_prev_lut_index;
int min_x2, min_y2;
int min_prev_x2, min_prev_y2; 
int hr_x2, hr_y2;
int hr_prev_x2, hr_prev_y2; 
int screenTracker; // 0 -> main menu, 1 -> clock faces
int prevScreenTracker;
int militaryMode = 0; //0 is 12 hr, 1 is 24 hr
int lastField = -1;
uint8_t buttons;

typedef enum {
    FIELD_HOURS,
    FIELD_MINUTES,
    FIELD_SECONDS,
    FIELD_AMPM
} TimeField;

TimeField selectedField;

void Alarm_Sound_Update(void){
    if(alarm_flag){             // only play if alarm is active
			// 1. Enable Alternate Function so PWM can drive the pin
        GPIO_PORTB_AFSEL_R |= 0x40; 
        GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R&0xF0FFFFFF)+0x07000000;
        if(note_counter == 0){  // time for next note
            if(NeverGonnaGiveYouUp[note_index].period == REST){
                PWM_Duty(0);    // silence
            } else {
                PWM_Init(NeverGonnaGiveYouUp[note_index].period, NeverGonnaGiveYouUp[note_index].period/2);
            }
            note_counter = NeverGonnaGiveYouUp[note_index].duration;
            note_index = (note_index + 1) % RICK_NOTES; // loop melody
        }
        note_counter--;
    } else {
			  // 2. DISCONNECT PWM and force pin to GND
        GPIO_PORTB_AFSEL_R &= ~0x40;    // Back to GPIO mode
        GPIO_PORTB_DATA_R &= ~0x40;     // Hard 0V
        PWM_Duty(0);  // make sure it’s silent when alarm off
        note_counter = 0; // reset counter so melody restarts next time
        note_index = 0;   // start from first note next alarm
    }
}

int main(void){
  DisableInterrupts();
  PLL_Init(Bus80MHz);    // bus clock at 80 MHz
	
  // write this
  
	AlarmSound_Init();
	
  seconds = 0;
  minutes = 0;
  hours = 0;
  am_pm = 0;
	
	screenTracker = 0;
	prevScreenTracker = 0;
	selectedField = FIELD_HOURS;
	prevButtons = 0;
	
	alarm_flag= 0;
	alarm_enabled = 0;		// 0 --> alarm disabled, 1 --> alarm enabled
	
	prev_sec = seconds;
	sec_lut_index = (seconds + 59) % 60;
	sec_prev_lut_index = sec_lut_index;
	
	prev_min = minutes;
	min_lut_index = (minutes + 59) % 60;
	min_prev_lut_index = min_lut_index;
	
	prev_hr = hours;
	hr_lut_index  = (((hours % 12) * 5) + (minutes / 12) + 59) % 60;
	hr_prev_lut_index = hr_lut_index;
	
	Timer1A_Init(Clock_Tick, 80000000, 2);
	Timer2A_Init(Alarm_Sound_Update, 80000, 2);
	Timer3A_Init(&RealTimeTask,80000,1);
	ADC_Init();
	Speaker_Init();
	Buttons_Init();
	PortC_Init();
	ST7735_InitR(INITR_REDTAB);
	ST7735_SetCursor(0, 0);
	ST7735_FillScreen(ST7735_BLACK);
	char TimeString[16];
	char AlarmEnable[16];
	char AlarmDisable[16];
	EnableInterrupts();
	
  while(1){
		DisableInterrupts();
    uint8_t curr_s = seconds;
    uint8_t curr_m = minutes;
    uint8_t curr_h = hours;
    uint8_t curr_ap = am_pm;
    EnableInterrupts();
			
			buttons = Buttons_Read();
			uint8_t pressed = buttons & ~prevButtons;
			prevButtons = buttons;

			if(screenTracker == 0){
				// ST7735_FillRect(0, 60, 128, 20, ST7735_BLACK);
				ST7735_SetCursor(2, 4);
				ST7735_OutString("Clock Time:");
				
				ST7735_SetCursor(5, 7);
				sprintf(TimeString, "%02d:%02d:%02d %s",
				clock_set_hours, clock_set_minutes, clock_set_seconds,
				clock_set_amPM ? "PM" : "AM");
				ST7735_OutString(TimeString);
				
	if(selectedField != lastField) {
    // 1. Wipe the old cursor area (using white spaces)
    ST7735_SetTextColor(ST7735_WHITE); 
    ST7735_SetCursor(5, 8);
    ST7735_OutString("              "); 

    // 2. Map field to cursor position
    switch(selectedField) {
        case FIELD_HOURS:   ST7735_SetCursor(5, 8);  break;
        case FIELD_MINUTES: ST7735_SetCursor(8, 8);  break;
        case FIELD_SECONDS: ST7735_SetCursor(11, 8); break;
        case FIELD_AMPM:    ST7735_SetCursor(14, 8); break;
    }

    // 3. Force Magenta right here
    ST7735_SetTextColor(ST7735_MAGENTA); 
    ST7735_OutString("^");
		ST7735_SetTextColor(ST7735_YELLOW);
    
    // Update our tracker so it doesn't redraw until we move again
    lastField = selectedField; 
 
}
			
				if(pressed & RIGHT) {
						if(selectedField == FIELD_HOURS) selectedField = FIELD_MINUTES;
						else if(selectedField == FIELD_MINUTES) selectedField = FIELD_SECONDS;
						else if(selectedField == FIELD_SECONDS) selectedField = FIELD_AMPM;
				}

				if(pressed & LEFT) {
						if(selectedField == FIELD_AMPM) selectedField = FIELD_SECONDS;
						else if(selectedField == FIELD_SECONDS) selectedField = FIELD_MINUTES;
						else if(selectedField == FIELD_MINUTES) selectedField = FIELD_HOURS;
				}

				// Modify selected field
				if(pressed & UP) {
						switch(selectedField) {
								case FIELD_HOURS:
										clock_set_hours = (clock_set_hours % 12) + 1;
										break;
								case FIELD_MINUTES:
										clock_set_minutes = (clock_set_minutes + 1) % 60;
										break;
								case FIELD_SECONDS:
										clock_set_seconds = (clock_set_seconds + 1) % 60;
										break;
								case FIELD_AMPM:
										clock_set_amPM ^= 1;
										break;
						}
				}

				if(pressed & DOWN) {
						switch(selectedField) {
								case FIELD_HOURS:
										clock_set_hours = (clock_set_hours == 1) ? 12 : clock_set_hours - 1;
										break;
								case FIELD_MINUTES:
										clock_set_minutes = (clock_set_minutes == 0) ? 59 : clock_set_minutes - 1;
										break;
								case FIELD_SECONDS:
										clock_set_seconds = (clock_set_seconds == 0) ? 59 : clock_set_seconds - 1;
										break;
								case FIELD_AMPM:
										clock_set_amPM ^= 1;
										break;
						}
				}

				// SET/RESET ? finalize time ? go to clock screen
				if(pressed & SETRST) {
						// Load clock start time
					/*
						hours   = clock_set_hours;
						minutes = clock_set_minutes;
						seconds = clock_set_seconds;
						am_pm   = clock_set_amPM;
					*/

						alarm_flag = 0;
						selectedField = FIELD_HOURS;
						//prevScreenTracker = screenTracker;
						ST7735_SetCursor(0, 0);
						lastField = -1;
						ST7735_FillScreen(ST7735_BLACK);
						screenTracker = 1;   // go to ALARM CONFIG
						
				}
			}
			
			/*
			else if((prevScreenTracker == 0) && (screenTracker == 1)){
				ST7735_SetCursor(0, 0);
				ST7735_FillScreen(ST7735_BLACK);
				prevScreenTracker = 1;
			}
*/			
			
			else if(screenTracker == 1){
					ST7735_SetCursor(2, 4);
					ST7735_OutString("Alarm Time:");

					ST7735_SetCursor(2, 5);
				  ST7735_SetTextColor(ST7735_ORANGE);
					ST7735_OutString(alarm_enabled ? "ENABLED " : "DISABLED");
					ST7735_SetTextColor(ST7735_YELLOW);
				
				  ST7735_SetCursor(5, 7);
					sprintf(TimeString, "%02d:%02d:%02d %s",
					alarm_set_hours, alarm_set_minutes, alarm_set_seconds,
					alarm_set_amPM ? "PM" : "AM");
					ST7735_OutString(TimeString);
				
					if(selectedField != lastField) {
    // 1. Wipe the old cursor area (using white spaces)
						ST7735_SetTextColor(ST7735_WHITE); 
						ST7735_SetCursor(5, 8);
						ST7735_OutString("              "); 

						// 2. Map field to cursor position
						switch(selectedField) {
								case FIELD_HOURS:   ST7735_SetCursor(5, 8);  break;
								case FIELD_MINUTES: ST7735_SetCursor(8, 8);  break;
								case FIELD_SECONDS: ST7735_SetCursor(11, 8); break;
								case FIELD_AMPM:    ST7735_SetCursor(14, 8); break;
						}

						// 3. Force Magenta right here
						ST7735_SetTextColor(ST7735_MAGENTA); 
						ST7735_OutString("^");
						ST7735_SetTextColor(ST7735_YELLOW);
						
						// Update our tracker so it doesn't redraw until we move again
						lastField = selectedField; 
						
				 
				}
				

					if(pressed & RIGHT) {
						if(selectedField == FIELD_HOURS) selectedField = FIELD_MINUTES;
						else if(selectedField == FIELD_MINUTES) selectedField = FIELD_SECONDS;
						else if(selectedField == FIELD_SECONDS) selectedField = FIELD_AMPM;
					}

					if(pressed & LEFT) {
							if(selectedField == FIELD_AMPM) selectedField = FIELD_SECONDS;
							else if(selectedField == FIELD_SECONDS) selectedField = FIELD_MINUTES;
							else if(selectedField == FIELD_MINUTES) selectedField = FIELD_HOURS;
					}

					// Modify selected field
					if(pressed & UP) {
							switch(selectedField) {
									case FIELD_HOURS:
											alarm_set_hours = (alarm_set_hours % 12) + 1;
											break;
									case FIELD_MINUTES:
											alarm_set_minutes = (alarm_set_minutes + 1) % 60;
											break;
									case FIELD_SECONDS:
											alarm_set_seconds = (alarm_set_seconds + 1) % 60;
											break;
									case FIELD_AMPM:
											alarm_set_amPM ^= 1;
											break;
							}
					}

					if(pressed & DOWN) {
							switch(selectedField) {
									case FIELD_HOURS:
											alarm_set_hours = (alarm_set_hours == 1) ? 12 : alarm_set_hours - 1;
											break;
									case FIELD_MINUTES:
											alarm_set_minutes = (alarm_set_minutes == 0) ? 59 : alarm_set_minutes - 1;
											break;
									case FIELD_SECONDS:
											alarm_set_seconds = (alarm_set_seconds == 0) ? 59 : alarm_set_seconds - 1;
											break;
									case FIELD_AMPM:
											alarm_set_amPM ^= 1;
											break;
							}
					}
				
					// Toggle alarm enable
					if(pressed & ENABLE){
							alarm_enabled ^= 1;
						
					}

					// SET ? go to clock run screen
			if(pressed & SETRST){
					DisableInterrupts(); // Stop the clock from ticking while we set it
					
					hours   = clock_set_hours;
					minutes = clock_set_minutes;
					seconds = clock_set_seconds;
					am_pm   = clock_set_amPM;
					
					// Sync indices so the FIRST draw doesn't have "ghost" hands
					sec_lut_index = seconds % 60;
					min_lut_index = minutes % 60;
					hr_lut_index  = (((hours % 12) * 5) + (minutes / 12)) % 60;
					
					// Set previous to current so the first "erase" does nothing
					sec_prev_lut_index = sec_lut_index;
					min_prev_lut_index = min_lut_index;
					hr_prev_lut_index = hr_lut_index;
					
					prev_sec = 99;
					prev_min = minutes;
					prev_hr = hours;

					ST7735_FillScreen(ST7735_WHITE);
					ST7735_DrawBitmap(7, 137, white_clock_face, 116, 114);
					
					screenTracker = 2;
					EnableInterrupts(); // Start ticking now that we are ready
				}
			}

			/*
			else if((prevScreenTracker == 1) && (screenTracker == 2)){
				ST7735_SetCursor(0, 0);
				ST7735_FillScreen(ST7735_WHITE);
				ST7735_DrawBitmap(7, 137, white_clock_face, 116, 114);
				prevScreenTracker = 2;
			}  
			*/
			
else if(screenTracker == 2){
                int displayHours = curr_h;
                
                // 1. DIGITAL TEXT DISPLAY
                // We draw this every loop iteration to ensure the screen feels responsive
                ST7735_SetColors(ST7735_BLACK, ST7735_WHITE);
                ST7735_SetCursor(5, 1);
                
                if(militaryMode) {
                    // 12-hour AM/PM to 24-hour math for display only
                    if(curr_ap == 1 && curr_h != 12) displayHours += 12;      // 1 PM -> 13
                    else if(curr_ap == 0 && curr_h == 12) displayHours = 0;   // 12 AM -> 00
                    
                    ST7735_SetColors(ST7735_RED, ST7735_WHITE);
                    // Extra spaces at the end to clear " AM" or " PM" text
                    sprintf(TimeString, "  %02d:%02d:%02d    ", displayHours, curr_m, curr_s);
                } else {
                    ST7735_SetColors(ST7735_BLACK, ST7735_WHITE);
                    sprintf(TimeString, "%02d:%02d:%02d %s", curr_h, curr_m, curr_s, curr_ap ? "PM" : "AM");
                }
                ST7735_OutString(TimeString);

                // 2. MODE LABEL
                ST7735_SetCursor(8, 15); 
                if(militaryMode) {
                    ST7735_SetColors(ST7735_RED, ST7735_WHITE);
                    ST7735_OutString("24-HR");
                } else {
                    ST7735_SetColors(ST7735_BLACK, ST7735_WHITE);
                    ST7735_OutString("12-HR");
                }

                // 3. ANALOG HAND DRAWING (Only runs once per second)
                if(prev_sec != curr_s){
																		// --- SECOND HAND: Always erase/redraw (it moves every second) ---
									  //ST7735_DrawBitmap(7, 137, white_clock_face, 116, 114);
										ST7735_Line(64, 80, xy_lut[sec_prev_lut_index][0], xy_lut[sec_prev_lut_index][1], ST7735_WHITE);

										// --- MINUTE HAND: Only erase if index changed ---
										uint8_t new_min_index = curr_m % 60;
										if(new_min_index != min_prev_lut_index) {
												min_prev_x2 = 64 + (((xy_lut[min_prev_lut_index][0] - 64) * 30) / 35);
												min_prev_y2 = 80 + (((xy_lut[min_prev_lut_index][1] - 80) * 30) / 35);
												ST7735_Line(64, 80, min_prev_x2, min_prev_y2, ST7735_WHITE);
										}

										// --- HOUR HAND: Only erase if index changed ---
										uint8_t new_hr_index = (((curr_h % 12) * 5) + (curr_m / 12)) % 60;
										if(new_hr_index != hr_prev_lut_index) {
												hr_prev_x2 = 64 + (((xy_lut[hr_prev_lut_index][0] - 64) * 23) / 35);
												hr_prev_y2 = 80 + (((xy_lut[hr_prev_lut_index][1] - 80) * 23) / 35);
												ST7735_Line(64, 80, hr_prev_x2, hr_prev_y2, ST7735_WHITE);
										}

										// B. UPDATE INDICES
										sec_lut_index = (curr_s + 59) % 60; // Note: Ensure this +59 logic matches your LUT design
										min_lut_index = new_min_index;
										hr_lut_index  = new_hr_index;

										// C. DRAW NEW HANDS
										ST7735_Line(64, 80, xy_lut[sec_lut_index][0], xy_lut[sec_lut_index][1], ST7735_BLUE);
										
										// Always redraw Minute/Hour hand in color to "repair" them in case 
										// the second hand erased a pixel where they overlapped.
										min_x2 = 64 + ((((xy_lut[min_lut_index][0]) - 64) * 30) / 35);
										min_y2 = 80 + ((((xy_lut[min_lut_index][1]) - 80) * 30) / 35);
										ST7735_Line(64, 80, min_x2, min_y2, ST7735_MAGENTA);
										
										hr_x2 = 64 + ((((xy_lut[hr_lut_index][0]) - 64) * 23) / 35);
										hr_y2 = 80 + ((((xy_lut[hr_lut_index][1]) - 80) * 23) / 35);
										ST7735_Line(64, 80, hr_x2, hr_y2, ST7735_ORANGE);

										// Redraw the center hub so erasing doesn't leave a white dot in the middle
										//ST7735_FillRect(63, 79, 4, 4, ST7735_BLACK);
                    //ST7735_DrawBitmap(7, 137, white_clock_face, 116, 114);
										// D. UPDATE TRACKERS
										sec_prev_lut_index = sec_lut_index;
										min_prev_lut_index = min_lut_index;
										hr_prev_lut_index = hr_lut_index;
										prev_sec = curr_s;
                    
                    // E. ALARM TRIGGER CHECK (Checked only after display is updated)
                    if(alarm_enabled && 
                       curr_h  == alarm_set_hours &&
                       curr_m  == alarm_set_minutes &&
                       curr_s  == alarm_set_seconds &&
                       curr_ap == alarm_set_amPM){
                        alarm_flag = 1;
                        screenTracker = 3; 
                    }
                }

                // 4. BUTTON HANDLING
                if(pressed & SETRST){
                    ST7735_SetCursor(0, 0);
                    lastField = -1;
                    ST7735_FillScreen(ST7735_BLACK);
                    alarm_flag = 0;
                    selectedField = FIELD_HOURS;
                    screenTracker = 0;   // Reset clock
                    ST7735_SetColors(ST7735_YELLOW, ST7735_BLACK);
                }
                
                else if(pressed & ENABLE){
                    ST7735_SetCursor(0, 0);
                    lastField = -1;
                    ST7735_FillScreen(ST7735_BLACK);
                    alarm_flag = 0;
                    selectedField = FIELD_HOURS;
                    screenTracker = 1;   // Reset alarm only
                    ST7735_SetColors(ST7735_YELLOW, ST7735_BLACK);
                }
                
                if(pressed & RIGHT){
                    militaryMode ^= 1;
                    // Force a full update on next loop by making prev_sec invalid
                    prev_sec = 99; 
                }
            }	

		else if(screenTracker == 3){
        
        // A. Flash Effect (Toggles every second)
        if(prev_sec != seconds){
            flash_color ^= 1;
            prev_sec = seconds; // Sync so it doesn't flash too fast
            
            if(flash_color){
                ST7735_FillScreen(ST7735_RED);
								ST7735_SetColors(ST7735_WHITE, ST7735_RED);
            } else {
                ST7735_FillScreen(ST7735_BLACK);
                ST7735_SetColors(ST7735_WHITE, ST7735_BLACK);
            }
            ST7735_SetCursor(5, 7);
            ST7735_OutString("TURN ME OFF!");
        }

        // B. IR Sensor Check (The "Wave Hand" Dismissal)
        // Adjust '2000' based on your sensor's sensitivity (0-4095 range)
        if(ADCVal > 3000){ 
            
            alarm_flag = 0; // Stop the Rick Roll
            
            // Restore the Clock Face
            ST7735_FillScreen(ST7735_WHITE);
            ST7735_DrawBitmap(7, 137, white_clock_face, 116, 114);
            ST7735_SetTextColor(ST7735_YELLOW); // Reset text color
            
            prev_sec = 99;     // Force hands to redraw immediately
            screenTracker = 2; // Return to peaceful clock mode
        }
    }
			
		}
	
		Clock_Delay1ms(10); //latest rn
		
	}