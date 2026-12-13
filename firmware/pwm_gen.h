/* pwm_gen.h - Adjustable TIM4 PWM generator (PD12 test output & PD13 LED)
 *
 * Uses TIM4 full remap (AFIO_MAPR_TIM4_REMAP) so PB6/PB7 stay free for I2C1:
 *   - PD12 = TIM4_CH1 (digital PWM test output + onboard LED)
 *   - PD13 = TIM4_CH2 (mirrors PWM duty cycle for LED brightness feedback)
 */
#ifndef PWM_GEN_H
#define PWM_GEN_H

#include <stdint.h>

#define PWM_MIN_FREQ_HZ     20U
#define PWM_MAX_FREQ_HZ     50000U
#define PWM_MIN_DUTY_PCT    10U
#define PWM_MAX_DUTY_PCT    90U

void     pwm_init(uint32_t freq_hz, uint8_t duty_percent);
void     pwm_set_frequency(uint32_t freq_hz);
void     pwm_set_duty(uint8_t duty_percent);
uint32_t pwm_get_frequency(void);
uint8_t  pwm_get_duty(void);

#endif /* PWM_GEN_H */
