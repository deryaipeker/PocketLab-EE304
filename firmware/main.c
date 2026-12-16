/* main.c - PocketLab Step 2: TIM4 PWM + DAC1 (TIM6/DMA2) Waveform Generator
 *
 * Board : EasyMx PRO v7 for STM32 (STM32F107VC @ 72 MHz, bare-metal CMSIS)
 * Switches:
 *   - SW10.1 = ON (VCC position for PA0 push button)
 *   - SW15.6 = ON (PORTD/H LEDs: PD8..PD15)
 *   - SW15.7 = OFF (keep PORTD/L LEDs off so PD4/PD2 joystick pins stay clean)
 *
 * Controls (all EXTI interrupt-driven with 200 ms debounce):
 *   - PA0 Push Button   (EXTI0)     : Cycle TIM4 PWM duty cycle (20% -> 50% -> 80%) on PD12/PD13
 *   - Joystick CENTER   (PC13 EXTI) : Cycle DAC1 waveform (Sine -> Square -> Triangle) on PA4
 *   - Joystick UP       (PD4 EXTI)  : Cycle DAC1 frequency (500 Hz -> 1000 Hz -> 2000 Hz) on PA4
 *
 * Status LEDs (PORTD/H):
 *   - PD8  : Active when DAC1 outputs Sine wave
 *   - PD9  : Active when DAC1 outputs Square wave
 *   - PD10 : Active when DAC1 outputs Triangle wave
 *   - PD12 / PD13 : TIM4 PWM output and LED brightness feedback
 *   - PD15 : 500 ms system heartbeat LED
 */
#include <stdint.h>
#include "stm32f10x.h"
#include "board.h"
#include "delay.h"
#include "pwm_gen.h"
#include "signal_gen.h"

#define INPUT_DEBOUNCE_MS   200U
#define HEARTBEAT_MS        500U

/* Watchable live in Keil Debugger */
volatile uint32_t g_pwm_freq_hz   = 1000U;
volatile uint8_t  g_pwm_duty_pct  = 50U;
volatile uint32_t g_dac_freq_hz   = 1000U;
volatile uint8_t  g_dac_wave_type = (uint8_t)WAVE_SINE;

static volatile uint8_t  flag_btn_pa0     = 0U;
static volatile uint8_t  flag_joy_center  = 0U;
static volatile uint8_t  flag_joy_up      = 0U;

static volatile uint32_t last_pa0_ms      = 0U;
static volatile uint32_t last_center_ms   = 0U;
static volatile uint32_t last_up_ms       = 0U;

void EXTI0_IRQHandler(void);
void EXTI4_IRQHandler(void);
void EXTI15_10_IRQHandler(void);

/* Configure PD8, PD9, PD10 (wave indicator LEDs) and PD15 (heartbeat LED) */
static void status_leds_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPDEN;

    /* Push-pull 50 MHz outputs (MODE = 11, CNF = 00) on PD8, PD9, PD10, PD15 */
    GPIOD->CRH = (GPIOD->CRH & ~(GPIO_CRH_MODE8  | GPIO_CRH_CNF8  |
                                 GPIO_CRH_MODE9  | GPIO_CRH_CNF9  |
                                 GPIO_CRH_MODE10 | GPIO_CRH_CNF10 |
                                 GPIO_CRH_MODE15 | GPIO_CRH_CNF15)) |
                 GPIO_CRH_MODE8_1  | GPIO_CRH_MODE8_0  |
                 GPIO_CRH_MODE9_1  | GPIO_CRH_MODE9_0  |
                 GPIO_CRH_MODE10_1 | GPIO_CRH_MODE10_0 |
                 GPIO_CRH_MODE15_1 | GPIO_CRH_MODE15_0;

    GPIOD->BRR = (1UL << 8U) | (1UL << 9U) | (1UL << 10U) | (1UL << 15U);
}

static void update_wave_leds(wave_type_t wave)
{
    GPIOD->BRR = (1UL << 8U) | (1UL << 9U) | (1UL << 10U);
    if (wave == WAVE_SINE)          { GPIOD->BSRR = (1UL << 8U); }
    else if (wave == WAVE_SQUARE)   { GPIOD->BSRR = (1UL << 9U); }
    else if (wave == WAVE_TRIANGLE) { GPIOD->BSRR = (1UL << 10U); }
}

/* Configure PA0 (active-HIGH, pull-down), PC13 & PD4 joystick (active-LOW, pull-up) */
static void inputs_exti_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPCEN |
                    RCC_APB2ENR_IOPDEN | RCC_APB2ENR_AFIOEN;

    /* PA0: input with pull-down (MODE=00, CNF=10, ODR=0) */
    GPIOA->CRL = (GPIOA->CRL & ~(GPIO_CRL_MODE0 | GPIO_CRL_CNF0)) | GPIO_CRL_CNF0_1;
    GPIOA->BRR = (1UL << 0U);

    /* PC13 (Joystick CENTER): input with pull-up (MODE=00, CNF=10, ODR=1) */
    GPIOC->CRH = (GPIOC->CRH & ~(GPIO_CRH_MODE13 | GPIO_CRH_CNF13)) | GPIO_CRH_CNF13_1;
    GPIOC->BSRR = (1UL << 13U);

    /* PD4 (Joystick UP): input with pull-up (MODE=00, CNF=10, ODR=1) */
    GPIOD->CRL = (GPIOD->CRL & ~(GPIO_CRL_MODE4 | GPIO_CRL_CNF4)) | GPIO_CRL_CNF4_1;
    GPIOD->BSRR = (1UL << 4U);

    /* Route EXTI0 -> PA0 (0000), EXTI4 -> PD4 (0011), EXTI13 -> PC13 (0010) */
    AFIO->EXTICR[0] &= ~AFIO_EXTICR1_EXTI0;
    AFIO->EXTICR[1] = (AFIO->EXTICR[1] & ~AFIO_EXTICR2_EXTI4)  | AFIO_EXTICR2_EXTI4_PD;
    AFIO->EXTICR[3] = (AFIO->EXTICR[3] & ~AFIO_EXTICR4_EXTI13) | AFIO_EXTICR4_EXTI13_PC;

    /* Clear pending flags */
    EXTI->PR = EXTI_PR_PR0 | EXTI_PR_PR4 | EXTI_PR_PR13;

    /* PA0 -> rising edge; PC13 & PD4 -> falling edge (active-LOW joystick) */
    EXTI->RTSR = (EXTI->RTSR | EXTI_RTSR_TR0) & ~(EXTI_RTSR_TR4 | EXTI_RTSR_TR13);
    EXTI->FTSR = (EXTI->FTSR | EXTI_FTSR_TR4 | EXTI_FTSR_TR13) & ~EXTI_FTSR_TR0;

    /* Unmask EXTI0, EXTI4, EXTI13 */
    EXTI->IMR |= EXTI_IMR_MR0 | EXTI_IMR_MR4 | EXTI_IMR_MR13;

    NVIC_SetPriority(EXTI0_IRQn, 2U);
    NVIC_SetPriority(EXTI4_IRQn, 2U);
    NVIC_SetPriority(EXTI15_10_IRQn, 2U);

    NVIC_EnableIRQ(EXTI0_IRQn);
    NVIC_EnableIRQ(EXTI4_IRQn);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

void EXTI0_IRQHandler(void)
{
    if ((EXTI->PR & EXTI_PR_PR0) != 0U)
    {
        uint32_t now = millis();
        EXTI->PR = EXTI_PR_PR0;
        if ((uint32_t)(now - last_pa0_ms) >= INPUT_DEBOUNCE_MS)
        {
            last_pa0_ms = now;
            flag_btn_pa0 = 1U;
        }
    }
}

void EXTI4_IRQHandler(void)
{
    if ((EXTI->PR & EXTI_PR_PR4) != 0U)
    {
        uint32_t now = millis();
        EXTI->PR = EXTI_PR_PR4;
        if ((uint32_t)(now - last_up_ms) >= INPUT_DEBOUNCE_MS)
        {
            last_up_ms = now;
            flag_joy_up = 1U;
        }
    }
}

void EXTI15_10_IRQHandler(void)
{
    if ((EXTI->PR & EXTI_PR_PR13) != 0U)
    {
        uint32_t now = millis();
        EXTI->PR = EXTI_PR_PR13;
        if ((uint32_t)(now - last_center_ms) >= INPUT_DEBOUNCE_MS)
        {
            last_center_ms = now;
            flag_joy_center = 1U;
        }
    }
}

int main(void)
{
    static const uint8_t  pwm_duty_steps[3] = { 20U, 50U, 80U };
    static const uint32_t dac_freq_steps[3] = { 500U, 1000U, 2000U };

    uint8_t     pwm_idx  = 1U;              /* 50% duty cycle */
    uint8_t     freq_idx = 1U;              /* 1000 Hz DAC output */
    wave_type_t wave     = WAVE_SINE;       /* Sine wave on PA4 */
    uint32_t    last_blink_ms;

    delay_init();                           /* 1 ms SysTick time base */
    status_leds_init();                     /* PD8..PD10 wave LEDs + PD15 heartbeat */
    inputs_exti_init();                     /* PA0, PC13 (CENTER), PD4 (UP) EXTI */

    pwm_init(1000U, pwm_duty_steps[pwm_idx]);
    signal_gen_init(wave, dac_freq_steps[freq_idx]);
    update_wave_leds(wave);

    g_pwm_freq_hz   = pwm_get_frequency();
    g_pwm_duty_pct  = pwm_get_duty();
    g_dac_freq_hz   = signal_gen_get_frequency();
    g_dac_wave_type = (uint8_t)signal_gen_get_wave();
    last_blink_ms   = millis();

    while (1)
    {
        /* PA0 button: cycle TIM4 PWM duty cycle */
        if (flag_btn_pa0 != 0U)
        {
            flag_btn_pa0 = 0U;
            pwm_idx = (uint8_t)((pwm_idx + 1U) % 3U);
            pwm_set_duty(pwm_duty_steps[pwm_idx]);
            g_pwm_duty_pct = pwm_get_duty();
        }

        /* Joystick CENTER (PC13): cycle DAC1 waveform (Sine -> Square -> Triangle) */
        if (flag_joy_center != 0U)
        {
            flag_joy_center = 0U;
            wave = (wave_type_t)(((uint32_t)wave + 1U) % (uint32_t)WAVE_COUNT);
            signal_gen_set_wave(wave);
            update_wave_leds(wave);
            g_dac_wave_type = (uint8_t)signal_gen_get_wave();
        }

        /* Joystick UP (PD4): cycle DAC1 frequency (500 Hz -> 1000 Hz -> 2000 Hz) */
        if (flag_joy_up != 0U)
        {
            flag_joy_up = 0U;
            freq_idx = (uint8_t)((freq_idx + 1U) % 3U);
            signal_gen_set_frequency(dac_freq_steps[freq_idx]);
            g_dac_freq_hz = signal_gen_get_frequency();
        }

        /* Toggle PD15 heartbeat LED every 500 ms */
        if ((uint32_t)(millis() - last_blink_ms) >= HEARTBEAT_MS)
        {
            last_blink_ms += HEARTBEAT_MS;
            GPIOD->ODR ^= (1UL << 15U);
        }
    }
}
