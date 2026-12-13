/* main.c - PocketLab Step 1: Project skeleton + TIM4 PWM + PA0 EXTI0 button
 *
 * Board : EasyMx PRO v7 for STM32 (STM32F107VC @ 72 MHz, bare-metal CMSIS)
 * Switches:
 *   - SW10.1 = ON (VCC position for PA0 push button)
 *   - SW15.6 = ON (PORTD/H LEDs: PD8..PD15)
 *   - SW15.7 = OFF (keep PORTD/L LEDs off to avoid joystick/SPI pin conflicts)
 *
 * Behavior (Step 1 test):
 *   - TIM4 outputs a 1 kHz PWM signal on PD12 (CH1) and mirrors it on PD13 (CH2).
 *   - Pressing the PA0 push button triggers EXTI0 interrupt and cycles duty cycle:
 *     20% -> 50% -> 80% -> 20% ...
 *   - PD15 blinks every 500 ms as a system heartbeat LED.
 */
#include <stdint.h>
#include "stm32f10x.h"
#include "board.h"
#include "delay.h"
#include "pwm_gen.h"

#define BUTTON_DEBOUNCE_MS  200U
#define HEARTBEAT_MS        500U

/* Watchable in Keil Debugger */
volatile uint32_t g_pwm_freq_hz = 1000U;
volatile uint8_t  g_pwm_duty_pct = 50U;

static volatile uint8_t  button_pressed_flag = 0U;
static volatile uint32_t last_button_ms = 0U;

void EXTI0_IRQHandler(void);

/* Configure PA0 as input with internal pull-down and rising-edge EXTI0 interrupt */
static void button_pa0_exti_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN;

    /* PA0: input with pull-up/pull-down (MODE0 = 00, CNF0 = 10), ODR0 = 0 -> pull-down */
    GPIOA->CRL = (GPIOA->CRL & ~(GPIO_CRL_MODE0 | GPIO_CRL_CNF0)) | GPIO_CRL_CNF0_1;
    GPIOA->BRR = (1UL << 0U);

    /* Route EXTI0 to Port A (EXTICR[0] bits [3:0] = 0000) */
    AFIO->EXTICR[0] &= ~AFIO_EXTICR1_EXTI0;

    /* Unmask EXTI0 on rising edge (button press brings PA0 to VCC) */
    EXTI->PR   = EXTI_PR_PR0;
    EXTI->RTSR |= EXTI_RTSR_TR0;
    EXTI->FTSR &= ~EXTI_FTSR_TR0;
    EXTI->IMR  |= EXTI_IMR_MR0;

    NVIC_SetPriority(EXTI0_IRQn, 2U);
    NVIC_EnableIRQ(EXTI0_IRQn);
}

/* Configure PD15 as push-pull output for the 500 ms heartbeat LED */
static void heartbeat_led_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPDEN;
    GPIOD->CRH = (GPIOD->CRH & ~(GPIO_CRH_MODE15 | GPIO_CRH_CNF15)) |
                 GPIO_CRH_MODE15_1 | GPIO_CRH_MODE15_0;
    GPIOD->BRR = (1UL << 15U);
}

void EXTI0_IRQHandler(void)
{
    if ((EXTI->PR & EXTI_PR_PR0) != 0U)
    {
        uint32_t now = millis();
        EXTI->PR = EXTI_PR_PR0;     /* Clear pending flag */

        if ((uint32_t)(now - last_button_ms) >= BUTTON_DEBOUNCE_MS)
        {
            last_button_ms = now;
            button_pressed_flag = 1U;
        }
    }
}

int main(void)
{
    static const uint8_t duty_steps[3] = { 20U, 50U, 80U };
    uint8_t  duty_index = 1U;       /* Start at 50% duty cycle */
    uint32_t last_blink_ms;

    delay_init();                   /* 1 ms SysTick time base */
    heartbeat_led_init();           /* PD15 heartbeat LED */
    button_pa0_exti_init();         /* PA0 EXTI0 interrupt */
    pwm_init(1000U, duty_steps[duty_index]);

    g_pwm_freq_hz  = pwm_get_frequency();
    g_pwm_duty_pct = pwm_get_duty();
    last_blink_ms  = millis();

    while (1)
    {
        /* Handle debounced PA0 button press from EXTI0 interrupt */
        if (button_pressed_flag != 0U)
        {
            button_pressed_flag = 0U;
            duty_index = (uint8_t)((duty_index + 1U) % 3U);
            pwm_set_duty(duty_steps[duty_index]);
            g_pwm_duty_pct = pwm_get_duty();
        }

        /* Toggle PD15 heartbeat LED every 500 ms */
        if ((uint32_t)(millis() - last_blink_ms) >= HEARTBEAT_MS)
        {
            last_blink_ms += HEARTBEAT_MS;
            GPIOD->ODR ^= (1UL << 15U);
        }
    }
}
