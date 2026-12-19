#ifndef SWITCH_H_
#define SWITCH_H_

#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"

// Initialize PE0-PE5 as button inputs with pull-ups
void Buttons_Init(void);

// Read the state of PE0-PE5 buttons (0 = pressed)
uint8_t Buttons_Read(void);

#endif /* SWITCH_H_ */