#ifndef SPEAKER_H
#define SPEAKER_H

#include <stdint.h>

// ---- Note PWM periods (80 MHz clock) ----
#define NOTE_A3   36364   // 220 Hz
#define NOTE_B3   32388   // 247 Hz
#define NOTE_CS4  28860   // C#4 ~277 Hz
#define NOTE_D4   27241   // 294 Hz
#define NOTE_E4   24270   // 330 Hz
#define NOTE_Fs4  21622   // F#4 ~370 Hz
#define NOTE_A4   18182   // 440 Hz

#define REST 0

typedef struct {
  uint16_t period;
  uint16_t duration;   // number of Timer ticks
} Note_t;

// ---- External song data ----
extern const Note_t NeverGonnaGiveYouUp[];
extern const uint32_t RICK_NOTES;

// ---- Sound state ----
extern volatile uint8_t note_index;
extern volatile uint16_t note_counter;

// ---- Function prototypes ----
void AlarmSound_Init(void);
void Speaker_Init(void);

#endif // SPEAKER_H
