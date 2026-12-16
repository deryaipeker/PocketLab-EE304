/* signal_gen.h - Analog waveform generator using DAC1 (PA4) + TIM6 + DMA2 Ch3
 *
 * Generates Sine, Square, and Triangular waveforms with zero CPU load by
 * transferring a 64-sample 12-bit lookup table to DAC->DHR12R1 in circular
 * DMA mode on every TIM6 update trigger (TRGO).
 */
#ifndef SIGNAL_GEN_H
#define SIGNAL_GEN_H

#include <stdint.h>

#define SIGNAL_MIN_FREQ_HZ   20U
#define SIGNAL_MAX_FREQ_HZ   5000U

typedef enum
{
    WAVE_SINE = 0U,
    WAVE_SQUARE = 1U,
    WAVE_TRIANGLE = 2U,
    WAVE_COUNT = 3U
} wave_type_t;

void        signal_gen_init(wave_type_t wave, uint32_t freq_hz);
void        signal_gen_set_wave(wave_type_t wave);
void        signal_gen_set_frequency(uint32_t freq_hz);
wave_type_t signal_gen_get_wave(void);
uint32_t    signal_gen_get_frequency(void);

#endif /* SIGNAL_GEN_H */
