#ifndef BITMAP_LUT_H
#define BITMAP_LUT_H

#include <stdint.h>

// ---- Coordinate Lookup Table ----
// extern tells the compiler the data is in the .c file
// The empty first bracket [] allows the size to be flexible
extern const int16_t xy_lut[][2];

// ---- Clock Face Bitmap ----
// Using uint16_t because ST7735 usually uses 16-bit color (RGB565)
extern const uint16_t white_clock_face[];

// ---- Helper Macros (Optional) ----


#endif // BITMAP_LUT_H