# PocketLab: STM32-Based Digital Oscilloscope and Function Generator

**Course:** EE304 - Embedded Systems  
**Group Members:**
- Derya İpek Er (`2211011073`)
- Serdar Albayrak (`2111011031`)

**Development Board:** EasyMx PRO v7 for STM32  
**Microcontroller:** STM32F107VC  
**Development Environment:** Keil µVision 5  
**Programming Framework:** CMSIS (Embedded C)

---

## Project Overview

In this project, we aim to build **PocketLab**, a simple digital oscilloscope and function generator on the STM32F107VC microcontroller. The goal is to combine signal generation and basic signal measurement on a single development board for educational use and circuit testing.

## Planned Features

- **Signal Generation:** Generate sine, square, and triangular waves using `DAC1`, and adjustable PWM signals using `TIM4`.
- **Signal Measurement:** Sample incoming signals using `ADC1` with timers and DMA, and measure frequency, amplitude, and duty cycle.
- **Display & PC Viewer:** Show waveforms and measurement results on the onboard 320x240 TFT display, and send data over `USART1` to view waveforms on a PC using Python.
- **User Controls & Feedback:** Control settings (including trigger and `RUN/HOLD`) via the joystick, push buttons, and touchscreen, with LEDs and buzzer for feedback.
- **Storage & Power Saving:** Save user settings in the onboard EEPROM over `I2C`, and save power when idle using sleep mode, backlight adjustment, and disabling unused peripheral clocks.

## Repository Structure

```text
PocketLab-EE304/
├── firmware/     # STM32 CMSIS source code (Keil uVision 5)
├── pc_app/       # Python waveform viewer
├── .gitignore
└── README.md
```

## Development Plan

- **Week 3:** Project proposal and initial GitHub repository setup.
- **Weeks 4–6:** Signal generation (`DAC` and `PWM`) and signal acquisition (`ADC` and `DMA`).
- **Week 7 (Midterm):** `USART1` PC communication and waveform visualization.
- **Weeks 8–10:** Onboard TFT display, user controls, EEPROM storage, and power management.
- **Weeks 11–Final:** Full integration, testing with lab instruments, final report, and presentation.
