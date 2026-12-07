# PocketLab Pinout & EasyMx PRO v7 DIP Switch Map

Target MCU: **STM32F107VC** (72 MHz SYSCLK, 25 MHz HSE, 256 KB Flash, 64 KB SRAM, no hardware FPU)  
Board: **MikroElektronika EasyMx PRO v7 for STM32**

## 1. Peripheral Pin Allocation

| Peripheral / Function | STM32F107VC Pins | Interface / Timer / DMA | Notes |
| :--- | :--- | :--- | :--- |
| **Analog Signal Generator** | `PA4` | `DAC1`, `TIM6`, `DMA2 Ch3` | 12-bit LUT output (Sine, Square, Triangle, Sawtooth) |
| **Oscilloscope Analog In** | `PA1` or `PC1` | `ADC1`, `TIM3`, `DMA1 Ch1` | Strictly `0 - 3.3 V`; jumper from `PA4`/`PD12` for loopback self-test |
| **Internal Reference Calib.** | Internal | `ADC1 Ch17` (`VREFINT`) | Used to calibrate `Vdd` and improve voltage accuracy |
| **Digital PWM Test Output** | `PD12` | `TIM4_CH1` (remapped) | Adjustable 10% - 90% duty cycle square wave |
| **Status LEDs (PWM Dimming)** | `PD13`, `PD14`, `PD15` | `TIM4_CH2..4` (remapped) | Part of `PORTD/H` (`PD8..PD15`) |
| **EasyTFT (`ILI9341` 320x240)** | `PE0..PE7` (D0-D7), `PE8` RST, `PE9` BLED, `PE10` RD, `PE11` WR, `PE12` RS, `PE15` CS | 8-bit 8080 Parallel (`GPIOE`) | `PE9` also used for backlight dimming in `HOLD`/idle mode |
| **Resistive Touchscreen** | `PB1` X_LEFT (`ADC Ch9`), `PB8` X_RIGHT, `PB9` Y_UP, `PB0` Y_DOWN (`ADC Ch8`) | GPIO + `ADC1` | On-screen `RUN/HOLD`, `WAVE`, `TIME/DIV` controls |
| **5-Way Joystick** | `PD4` UP, `PB5` DOWN, `PD2` LEFT, `PA6` RIGHT, `PC13` CENTER | Separate `EXTI` lines (2, 4, 5, 6, 13) | All 5 pin numbers are distinct, so each has its own `EXTI` line |
| **Push Button** | `PA0` | `EXTI0` | Mode / wake button |
| **Trigger Potentiometer** | `PA3` | `ADC1 Ch3` | Trigger level / fine adjustment |
| **Piezo Buzzer** | `PE14` | `TIM1_CH4` (full remap) | Keypress & trigger audio feedback |
| **24C02 EEPROM** | `PB6` SCL, `PB7` SDA | `I2C1` (7-bit addr `0x50`) | Saves last settings & calibration across power cycles |
| **PC Serial Link (USB UART A)** | `PA9` TX, `PA10` RX | `USART1` (56000 baud, RX/TX IRQ) | Live waveform frames & `HOLD`/`WAVE`/`FREQ` commands |

---

## 2. Required EasyMx PRO v7 DIP Switch Settings

| Switch | Required State | Purpose / Warning |
| :--- | :--- | :--- |
| **`SW10.1`** | **ON** | Enables `PA0` push button |
| **`SW11`** | **ON** | Connects EasyTFT (`ILI9341`) and resistive touch panel |
| **`SW12.1`, `SW12.2`** | **ON** | Connects `USART1` (`PA9` TX, `PA10` RX) to USB UART A |
| **`SW14` (EEPROM)** | **ON** | Connects `24C02` EEPROM to `I2C1` (`PB6`, `PB7`) |
| **`SW15.6` (`PORTD/H`)** | **ON** | Enables LEDs on `PD8..PD15` (used for `PD13..PD15` PWM status LEDs) |
| **`SW15.7` (`PORTD/L`)** | **OFF** | **Important:** Keep OFF to avoid conflicts on `PD2` and `PD4` (joystick) and `PD3`/`PD7` |
| **`J8` / `J9`** | Connected (`PA3`) | Connects onboard potentiometer to `PA3` |

---

## 3. Hardware Safety Note

- The `STM32F107VC` ADC pins are **not 5 V tolerant** in analog mode. External signals applied to the oscilloscope input pin must remain strictly within **`0 V` to `3.3 V`**.
- For bench testing without an external signal generator, connect a single jumper wire from **`PA4`** (`DAC1`) or **`PD12`** (`TIM4` PWM) directly to the selected `ADC1` input pin (`PA1` or `PC1`).
