/* scope_adc.h - Oscilloscope acquisition using ADC1 (PA1) + TIM3 + DMA1 Ch1
 *
 * Hardware chain:
 *   TIM3 Update (TRGO) -> triggers ADC1 Ch1 (PA1, strictly 0-3.3 V)
 *   DMA1 Channel 1     -> transfers 256 12-bit samples into SRAM buffer
 *   DMA1_Channel1_IRQ  -> stops TIM3 and flags capture_ready = 1
 *
 * Also computes rising-edge trigger index, Vmin, Vmax, Vpp, Vavg, frequency,
 * and duty cycle using pure integer math (no FPU needed on Cortex-M3).
 */
#ifndef SCOPE_ADC_H
#define SCOPE_ADC_H

#include <stdint.h>

#define SCOPE_BUF_LEN           256U
#define SCOPE_MIN_SRATE_HZ      2000U
#define SCOPE_MAX_SRATE_HZ      200000U
#define SCOPE_DEFAULT_SRATE_HZ  50000U

typedef struct
{
    uint16_t vmin_mv;       /* Minimum voltage in millivolts */
    uint16_t vmax_mv;       /* Maximum voltage in millivolts */
    uint16_t vpp_mv;        /* Peak-to-peak voltage in millivolts */
    uint16_t vavg_mv;       /* Average voltage in millivolts */
    uint16_t vref_mv;       /* Calibrated VREF+ in millivolts (via VREFINT) */
    uint32_t freq_hz;       /* Estimated signal frequency in Hz (0 if DC/flat) */
    uint8_t  duty_pct;      /* Estimated high-time duty cycle 0..100% */
    uint16_t trigger_idx;   /* First rising-edge index in [0 .. SCOPE_BUF_LEN/2 - 1] */
    uint8_t  triggered;     /* 1 if a valid rising-edge trigger was found */
} scope_meas_t;

int             scope_init(uint32_t sample_rate_hz);
void            scope_set_sample_rate(uint32_t sample_rate_hz);
uint32_t        scope_get_sample_rate(void);
void            scope_start_capture(void);
uint8_t         scope_is_ready(void);
void            scope_analyze(scope_meas_t *out);
void            scope_analyze_buffer(const uint16_t *buf, uint32_t len,
                                     uint32_t sample_rate_hz, uint16_t vref_mv,
                                     scope_meas_t *out);
const uint16_t *scope_get_buffer(void);
uint16_t        scope_get_vref_mv(void);

#endif /* SCOPE_ADC_H */
