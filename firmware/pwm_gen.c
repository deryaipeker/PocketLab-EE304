/* pwm_gen.c - TIM4 remapped PWM generator on PD12 (CH1) and PD13 (CH2)
 *
 * Timer tick is configured to 1 MHz (1 us per tick), so:
 *   period_ticks = 1,000,000 / freq_hz
 *   ARR          = period_ticks - 1
 *   CCR1, CCR2   = (period_ticks * duty_percent) / 100
 */
#include "pwm_gen.h"
#include "stm32f10x.h"

#define PWM_TIMER_TICK_HZ   1000000U    /* 1 MHz -> 1 us resolution */

static uint32_t current_freq_hz = 1000U;
static uint8_t  current_duty_pct = 50U;

/* Compute TIM4 clock frequency from RCC->CFGR PPRE1 prescaler.
 * On STM32F1: if APB1 prescaler == 1, TIMxCLK = PCLK1; otherwise TIMxCLK = 2 * PCLK1.
 */
static uint32_t tim4_clock_hz(void)
{
    uint32_t ppre1 = (RCC->CFGR >> 8U) & 7U;
    uint32_t pclk1;

    if (ppre1 < 4U)
    {
        return SystemCoreClock;
    }

    pclk1 = SystemCoreClock >> (ppre1 - 3U);
    return pclk1 * 2U;
}

static void pwm_apply(void)
{
    uint32_t period_ticks = PWM_TIMER_TICK_HZ / current_freq_hz;
    uint32_t pulse_ticks;

    if (period_ticks < 2U)
    {
        period_ticks = 2U;
    }
    if (period_ticks > 65536U)
    {
        period_ticks = 65536U;
    }

    pulse_ticks = (period_ticks * (uint32_t)current_duty_pct) / 100U;

    TIM4->ARR  = (uint16_t)(period_ticks - 1U);
    TIM4->CCR1 = (uint16_t)pulse_ticks;
    TIM4->CCR2 = (uint16_t)pulse_ticks;
}

void pwm_init(uint32_t freq_hz, uint8_t duty_percent)
{
    uint32_t psc;

    /* Clamp initial values to safe range */
    if (freq_hz < PWM_MIN_FREQ_HZ)       { freq_hz = PWM_MIN_FREQ_HZ; }
    else if (freq_hz > PWM_MAX_FREQ_HZ)  { freq_hz = PWM_MAX_FREQ_HZ; }

    if (duty_percent < PWM_MIN_DUTY_PCT)      { duty_percent = PWM_MIN_DUTY_PCT; }
    else if (duty_percent > PWM_MAX_DUTY_PCT) { duty_percent = PWM_MAX_DUTY_PCT; }

    current_freq_hz  = freq_hz;
    current_duty_pct = duty_percent;

    /* 1. Enable GPIOD, AFIO (for remap), and TIM4 clocks */
    RCC->APB2ENR |= RCC_APB2ENR_IOPDEN | RCC_APB2ENR_AFIOEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;

    /* 2. Remap TIM4_CH1..CH4 to PD12..PD15 so PB6/PB7 remain free for I2C1 */
    AFIO->MAPR |= AFIO_MAPR_TIM4_REMAP;

    /* 3. Configure PD12 and PD13 as Alternate Function Push-Pull, 50 MHz
     *    MODE = 11 (50 MHz), CNF = 10 (AF Push-Pull) */
    GPIOD->CRH = (GPIOD->CRH & ~(GPIO_CRH_MODE12 | GPIO_CRH_CNF12 |
                                 GPIO_CRH_MODE13 | GPIO_CRH_CNF13)) |
                 GPIO_CRH_MODE12_1 | GPIO_CRH_MODE12_0 | GPIO_CRH_CNF12_1 |
                 GPIO_CRH_MODE13_1 | GPIO_CRH_MODE13_0 | GPIO_CRH_CNF13_1;

    /* 4. Stop timer while configuring */
    TIM4->CR1 = 0U;

    /* 5. Prescaler for 1 MHz timer tick */
    SystemCoreClockUpdate();
    psc = (tim4_clock_hz() / PWM_TIMER_TICK_HZ) - 1U;
    TIM4->PSC = (uint16_t)psc;

    /* 6. PWM Mode 1 (OCxM = 110) + preload enable (OCxPE = 1) on CH1 and CH2 */
    TIM4->CCMR1 = (6U << 4U) | TIM_CCMR1_OC1PE |
                  (6U << 12U) | TIM_CCMR1_OC2PE;

    /* 7. Enable CH1 (PD12) and CH2 (PD13) outputs, active high */
    TIM4->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E;

    /* 8. Load ARR and CCR1/CCR2, force update event, then start timer */
    pwm_apply();
    TIM4->EGR = TIM_EGR_UG;
    TIM4->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
}

void pwm_set_frequency(uint32_t freq_hz)
{
    if (freq_hz < PWM_MIN_FREQ_HZ)       { freq_hz = PWM_MIN_FREQ_HZ; }
    else if (freq_hz > PWM_MAX_FREQ_HZ)  { freq_hz = PWM_MAX_FREQ_HZ; }

    current_freq_hz = freq_hz;
    pwm_apply();
}

void pwm_set_duty(uint8_t duty_percent)
{
    if (duty_percent < PWM_MIN_DUTY_PCT)      { duty_percent = PWM_MIN_DUTY_PCT; }
    else if (duty_percent > PWM_MAX_DUTY_PCT) { duty_percent = PWM_MAX_DUTY_PCT; }

    current_duty_pct = duty_percent;
    pwm_apply();
}

uint32_t pwm_get_frequency(void)
{
    return current_freq_hz;
}

uint8_t pwm_get_duty(void)
{
    return current_duty_pct;
}
