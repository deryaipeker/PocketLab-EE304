/* ============================================================
   board.h - EasyMx PRO v7 for STM32 (STM32F107VC) pin map

   Pin assignments follow the board schematic. The DIP switch that
   must be ON for each peripheral is noted next to it.
   ============================================================ */
#ifndef BOARD_H
#define BOARD_H

#include "stm32f10x.h"

/* ---------- EasyTFT, ILI9341, 8-bit 8080 bus (SW11) ---------- */
#define TFT_PORT            GPIOE
#define TFT_DATA_MASK       0x00FFU     /* PE0..PE7 = D0..D7 */
#define TFT_PIN_RST         8U
#define TFT_PIN_BLED        9U
#define TFT_PIN_RD          10U
#define TFT_PIN_WR          11U
#define TFT_PIN_RS          12U
#define TFT_PIN_CS          15U

/* ---------- Resistive touch panel (SW11) ---------- */
#define TP_PORT             GPIOB
#define TP_PIN_X_LEFT       1U          /* DriveX_Left,  ADC ch9 (reads Y) */
#define TP_PIN_X_RIGHT      8U          /* DriveX_Right */
#define TP_PIN_Y_UP         9U          /* DriveY_Up */
#define TP_PIN_Y_DOWN       0U          /* DriveY_Down,  ADC ch8 (reads X) */
#define TP_ADC_CH_X         8U
#define TP_ADC_CH_Y         9U

/* ---------- Navigation switch, active low (pull-ups) ---------- */
#define JOY_UP_PORT         GPIOD
#define JOY_UP_PIN          4U
#define JOY_DOWN_PORT       GPIOB
#define JOY_DOWN_PIN        5U
#define JOY_LEFT_PORT       GPIOD
#define JOY_LEFT_PIN        2U
#define JOY_RIGHT_PORT      GPIOA
#define JOY_RIGHT_PIN       6U
#define JOY_CENTER_PORT     GPIOC
#define JOY_CENTER_PIN      13U

/* ---------- Piezo buzzer: PE14 = TIM1_CH4 (full remap) ---------- */
#define BUZZER_PORT         GPIOE
#define BUZZER_PIN          14U

/* ---------- LM35 analog temperature sensor: PC0 = ADC ch10 (SW14.6) ---------- */
#define LM35_PORT           GPIOC
#define LM35_PIN            0U
#define LM35_ADC_CH         10U
#define LM35_ADC_VREF_MV    1800U       /* ADC full-scale value used for the LM35 conversion */

/* ---------- DS1820 one-wire temperature sensor ---------- */
#define ONEWIRE_PORT        GPIOB
#define ONEWIRE_PIN         10U

/* ---------- 24C02 I2C EEPROM, I2C1 pins (SW14 EEPROM-SCL/SDA) ---------- */
#define EEPROM_I2C_PORT     GPIOB
#define EEPROM_SCL_PIN      6U
#define EEPROM_SDA_PIN      7U
#define EEPROM_I2C_ADDR     0x50U       /* 7-bit address */

/* ---------- USB UART A: USART1 PA9 TX / PA10 RX (SW12.1, SW12.2) ---------- */
#define UART1_PORT          GPIOA
#define UART1_TX_PIN        9U
#define UART1_RX_PIN        10U

/* ---------- USB UART B: USART2 remapped, PD5 TX / PD6 RX (SW12.3, SW12.4) ---------- */
#define UART2_PORT          GPIOD
#define UART2_TX_PIN        5U
#define UART2_RX_PIN        6U

/* ---------- SPI3 (remapped): PC10 SCK, PC11 MISO, PC12 MOSI (SW13.1-3) ---------- */
#define SPI_PORT            GPIOC
#define SPI_SCK_PIN         10U
#define SPI_MISO_PIN        11U
#define SPI_MOSI_PIN        12U

/* Serial flash chip select (SW13.8) */
#define FLASH_CS_PORT       GPIOD
#define FLASH_CS_PIN        7U

/* microSD card chip select (SW14.3, SW14.4) */
#define MMC_CS_PORT         GPIOD
#define MMC_CS_PIN          3U

/* ---------- MP3 codec VS1053 (SW13.1-7) ---------- */
#define MP3_PORT            GPIOC
#define MP3_DREQ_PIN        6U          /* input */
#define MP3_RST_PIN         7U
#define MP3_CS_PIN          8U          /* command interface (xCS) */
#define MP3_DCS_PIN         9U          /* data interface (xDCS / BSYNC) */

/* ---------- 128x64 GLCD (KS0108), shares GPIOE with the TFT ---------- */
#define GLCD_PORT           GPIOE       /* PE0..PE7 = D0..D7 */
#define GLCD_RST_PIN        8U
#define GLCD_CS1_PIN        10U
#define GLCD_CS2_PIN        11U
#define GLCD_RS_PIN         12U
#define GLCD_RW_PIN         13U
#define GLCD_EN_PIN         15U

/* ---------- Potentiometer for the ADC demo: PA3 = ADC ch3 (J8/J9) ---------- */
#define POT_PORT            GPIOA
#define POT_PIN             3U
#define POT_ADC_CH          3U

#endif /* BOARD_H */
