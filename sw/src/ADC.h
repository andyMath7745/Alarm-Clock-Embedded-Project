#ifndef ADC_H
#define ADC_H

#include <stdint.h>

// ---- Global Variables ----
// extern tells other files ADCVal is defined in the .c file
extern volatile int32_t ADCVal;

// ---- Function Prototypes ----

/**
 * @brief Initializes ADC0, Channel 7 (PD0) using Software Trigger Seq 3.
 */
void ADC_Init(void);

/**
 * @brief Performs a single ADC conversion (busy-wait synchronization).
 * @return 12-bit sample (0 to 4095)
 */
int32_t ADC_In(void);

/**
 * @brief Task to be called by a periodic timer at 1000 Hz.
 * Updates the global ADCVal.
 */
void RealTimeTask(void);

#endif // ADC_H