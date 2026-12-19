<!-- ============================================================  
     DEMO VIDEO  
     [Watch the demo](https://drive.google.com/file/d/1AI4s4yz0qo7eag3k2nBaynMbU9uuOt4l/view?usp=sharing)  
     ============================================================ -->
# Embedded Alarm Clock — TM4C123  
  
A full-featured digital + analog alarm clock built from scratch on a  
Texas Instruments **TM4C123GH6PM** (ARM Cortex-M4) microcontroller, with a  
custom-designed PCB, a color LCD interface, and a PWM-driven speaker that  
plays a melody when the alarm goes off.  
  
## What It Does  
  
The clock boots into a time-set screen, lets you configure an alarm, then  
runs as a real clock — showing both a digital readout and a rendered  
analog clock face with moving hour, minute, and second hands. When the  
alarm time hits, the screen flashes "TURN ME OFF!" and the speaker plays  
a melody until you wave your hand over the IR sensor to dismiss it.  
  
## Key Features  
  
- **Interrupt-driven timekeeping** — a 1 Hz timer ISR (`Clock_Tick`)  
  keeps accurate time independently of the main loop, so the UI stays  
  responsive.  
- **Multi-screen UI state machine** — four screens (set clock → set  
  alarm → running clock → alarm alert) navigated with six buttons  
  (up/down/left/right/enable/set), with a cursor that highlights the  
  field being edited.  
- **Analog clock rendering** — hour/minute/second hands drawn on a  
  bitmap clock face using a precomputed XY lookup table, with  
  erase-and-redraw logic so hands don't leave ghost trails.  
- **12-hour / 24-hour mode toggle** — switch display formats on the fly.  
- **PWM melody alarm** — the alarm plays "Never Gonna Give You Up"  
  through a speaker driven by hardware PWM (yes, the clock rickrolls you).  
- **Touchless alarm dismissal** — an IR sensor read through the ADC lets  
  you silence the alarm by waving your hand over the device.  
- **Custom PCB** — schematic and board layout designed in KiCad.  
  
## Tech Stack  
  
| Layer | Technology |  
|---|---|  
| MCU | TI TM4C123GH6PM (ARM Cortex-M4, 80 MHz) |  
| Language | C (bare-metal, no RTOS) |  
| Display | ST7735 128×160 16-bit color LCD (SPI) |  
| Audio | PWM-driven speaker (Timer0A PWM) |  
| Timing | Timer1A/2A/3A periodic interrupts |  
| Input | GPIO buttons (Port E), ADC IR sensor (PD0) |  
| Toolchains | Keil µVision, TI Code Composer Studio |  
| Hardware | KiCad schematic & PCB design |  
  
## Repository Layout
sw/src/ Application firmware (main loop, timers, speaker, buttons, ADC)
sw/inc/ Low-level peripheral drivers (ST7735, PLL, timers, ADC)
hw/ KiCad schematics, PCB files, and custom part libraries
Resources/ Datasheets and reference documentation

  
## How It Works (Architecture)  
  
- `sw/src/Lab3Main.c` — main loop and screen state machine  
  (`screenTracker` 0–3), button handling, LCD drawing, alarm trigger logic  
- `sw/src/Timer.c` — `Clock_Tick` ISR increments sec/min/hr each second  
- `sw/src/Speaker.c` — note table (PWM period + duration) for the melody  
- `sw/src/Switch.c` — Port E button init and debounced reads  
- `sw/src/ADC.c` — periodic ADC sampling of the IR sensor  
- `sw/src/Bitmap_LUT.c` — clock-face bitmap and hand-position lookup table  
  
## Building & Flashing  
  
Open `sw/src/Lab3.uvprojx` in Keil µVision (or the CCS project files) and  
flash to the TM4C123 LaunchPad over JTAG.  
  
## Credits  
  
Built in collaboration with **Janani Ramamoorthy**, who co-developed the  
firmware and hardware design.  
