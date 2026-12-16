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
├── firmware/
│   ├── PocketLab.uvprojx   # Keil uVision 5 project (STM32F107VC, CMSIS)
│   ├── main.c              # Interrupt-driven main application (EXTI + DMA + SysTick)
│   ├── pwm_gen.c / .h      # TIM4 remapped PWM generator (PD12 output & PD13 LED)
│   ├── signal_gen.c / .h   # DAC1 + TIM6 + DMA2 waveform generator (PA4)
│   ├── scope_adc.c / .h    # ADC1 + TIM3 + DMA1 oscilloscope capture & measurements (PA1)
│   ├── delay.c / .h        # 1 ms SysTick & microsecond delay helper
│   └── board.h             # EasyMx PRO v7 pin definitions
├── pc_app/                 # Python waveform viewer (upcoming)
├── .gitignore
└── README.md
```

## Development Plan & Progress Log

- [x] **Week 3:** Project proposal and initial GitHub repository setup.
- [x] **Week 4 (Part 1):** Keil µVision CMSIS project skeleton, `TIM4` adjustable PWM output (`PD12`/`PD13`), and `PA0` `EXTI0` interrupt control.
- [x] **Week 4 (Part 2):** `DAC1` (`PA4`) analog waveform generator (sine, square, triangle) driven by `TIM6` + `DMA2 Channel 3`, with joystick `EXTI` waveform/frequency selection and `PD8..PD10` status LEDs.
- [x] **Week 5:** `ADC1` (`PA1`) + `TIM3` + `DMA1 Channel 1` oscilloscope capture, rising-edge trigger, `VREFINT` calibration, real-time `Vmin/Vmax/Vpp/Vavg/Freq/Duty` calculation, and Joystick `DOWN` (`PB5`) `RUN/HOLD` control.
- [ ] **Week 6–7 (Midterm):** `USART1` PC communication and live Python waveform visualization.
- [ ] **Weeks 8–10:** Onboard TFT display, user controls, EEPROM storage, and power management.
- [ ] **Weeks 11–Final:** Full integration, testing with lab instruments, final report, and presentation.
