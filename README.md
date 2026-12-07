# PocketLab: STM32-Based Digital Oscilloscope and Function Generator

**Course:** EE304 - Embedded Systems  
**Group Members:**
- Derya İpek Er (`2211011073`)
- Serdar Albayrak (`2111011031`)

**Development Board:** MikroElektronika EasyMx PRO v7 for STM32  
**Microcontroller:** `STM32F107VC` (ARM Cortex-M3 @ 72 MHz)  
**Development Environment:** Keil µVision 5  
**Programming Framework:** Bare-metal CMSIS (Embedded C)

---

## Project Overview

**PocketLab** combines a basic digital oscilloscope and a function generator on a single `EasyMx PRO v7` (`STM32F107VC`) development board for educational use and circuit testing without requiring additional external benchtop instruments.

Planned capabilities:
- **Analog Signal Generation (`DAC1` + Timer + DMA):** Generates sine, square, and triangular waveforms.
- **PWM Output (`TIM4`):** Generates PWM signals with adjustable frequency and duty cycle.
- **Signal Acquisition & Measurements (`ADC1` + Timer + DMA):** Measures loopback test signals or external `0-3.3 V` inputs and calculates frequency, amplitude, and duty cycle, with a trigger mechanism and `RUN/HOLD` control to keep waveforms stable.
- **Onboard Display & PC Visualization:** Displays live waveforms and measurement results on the 320x240 `ILI9341` TFT screen and streams measurement data over `USART1` to a Python visualization tool.
- **Controls, Feedback, Storage & Power Saving:** Uses the 5-way joystick, push buttons, and resistive touchscreen for control; LEDs and piezo buzzer for feedback; `I2C1` (`24C02` EEPROM) to store user presets; and clock gating, TFT backlight adjustment, and sleep mode (`__WFI()`) when idle.

---

## System Architecture

![PocketLab System Architecture](docs/diagrams/pocketlab_architecture.png)

For detailed STM32F107VC pin assignments and EasyMx PRO v7 DIP switch settings, see [docs/pinout_and_switches.md](docs/pinout_and_switches.md).

---

## Repository Structure

```text
PocketLab-EE304/
├── docs/
│   ├── diagrams/
│   │   └── pocketlab_architecture.png   # System architecture diagram
│   └── pinout_and_switches.md           # STM32F107VC pin map & EasyMx PRO v7 DIP switches
├── firmware/                            # Keil uVision 5 CMSIS C source code
├── pc_app/                              # Python serial waveform viewer
├── .gitignore
└── README.md
```

---

## Technical Requirements Coverage

| Requirement | Implementation in PocketLab |
| :--- | :--- |
| **ADC and DAC** | `DAC1` (`PA4`) + Timer + DMA for waveform generation; `ADC1` + Timer + DMA for signal measurement (`0-3.3 V`) |
| **PWM** | `TIM4` for PWM generation with adjustable frequency and duty cycle |
| **Communication Protocol** | `USART1` (`PA9`/`PA10`) for PC Python visualization; `I2C1` (`PB6`/`PB7`) for `24C02` EEPROM preset storage |
| **Input Devices** | 5-way joystick, push buttons (`PA0`), and resistive touchscreen |
| **Output Devices** | 320x240 onboard TFT display (`GPIOE`), status LEDs, and piezo buzzer (`PE14`) |
| **Power Management** | Disabling unused peripheral clocks (`RCC`), TFT backlight brightness control (`PE9`), and sleep mode when idle |
| **Software Design** | Interrupt-based CMSIS C architecture (`EXTI`, `DMA`, `USART`, `SysTick`) |

---

## Development Stages & Progress Log

| Stage | Target | Status | Focus |
| :--- | :--- | :--- | :--- |
| **Stage 1: Setup & Proposal** | Week 3 | Done | Proposal, GitHub repo setup, architecture diagram, pin & DIP switch map |
| **Stage 2: Core Signal & Capture** | Weeks 4-6 | Planned | `DAC1` & `TIM4` PWM generation, `ADC1` + DMA acquisition, trigger & measurements |
| **Stage 3: PC Link & Midterm** | **Week 7** | Planned | `USART1` communication, Python waveform visualization, midterm demonstration |
| **Stage 4: Onboard UI & Power** | Weeks 8-10 | Planned | TFT waveform display, joystick/touch controls, `I2C1` EEPROM presets, power management |
| **Stage 5: Integration & Final** | Weeks 11-Final | Planned | Full hardware/software integration, multimeter/oscilloscope validation, final report & slides |
