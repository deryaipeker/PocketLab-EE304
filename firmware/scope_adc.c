/* scope_adc.c - ADC1 (PA1) + TIM3 + DMA1 Channel 1 oscilloscope driver
 *
 * Notes:
 *   - Input pin is PA1 (ADC1_IN1). Keep external voltages strictly within 0-3.3 V.
 *   - For loopback self-test, connect a single jumper wire from PA4 (DAC1) or
 *     PD12 (TIM4 PWM) to PA1.
 *   - At startup, ADC1 calibrates itself and reads internal VREFINT (Ch17, ~1.20 V)
 *     to estimate the board's actual VREF+ rail in millivolts.
 */
#include "scope_adc.h"
#include "delay.h"
#include "stm32f10x.h"

#define SCOPE_ADC_CHANNEL       1U          /* PA1 = ADC1_IN1 */
#define SCOPE_VREFINT_CH        17U         /* Internal 1.20 V reference */
#define SCOPE_VREFINT_MV        1200U
#define SCOPE_ADC_TIMEOUT_MS    10U
#define SCOPE_MIN_SWING_RAW     80U         /* ~65 mV threshold to reject flat/DC noise */

static uint16_t          sample_buf[SCOPE_BUF_LEN];
static volatile uint8_t  capture_ready  = 0U;
static volatile uint8_t  capture_busy   = 0U;
static uint32_t          current_srate  = SCOPE_DEFAULT_SRATE_HZ;
static uint16_t          cached_vref_mv = 3300U;

void DMA1_Channel1_IRQHandler(void);

/* Compute TIM3 clock frequency from RCC->CFGR PPRE1 prescaler. */
static uint32_t tim3_clock_hz(void)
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

static int adc_wait_cr2_clear(uint32_t mask)
{
    uint32_t start = millis();
    while ((ADC1->CR2 & mask) != 0U)
    {
        if ((uint32_t)(millis() - start) >= SCOPE_ADC_TIMEOUT_MS)
        {
            return 0;
        }
    }
    return 1;
}

/* Single polled reading used only during startup to calibrate VREF+ via VREFINT */
static int adc1_read_single_sw(uint32_t channel, uint16_t *out)
{
    uint32_t start = millis();
    ADC1->SQR3 = channel;
    ADC1->SR   = 0U;
    ADC1->CR2 |= ADC_CR2_SWSTART;

    while ((ADC1->SR & ADC_SR_EOC) == 0U)
    {
        if ((uint32_t)(millis() - start) >= SCOPE_ADC_TIMEOUT_MS)
        {
            return 0;
        }
    }
    *out = (uint16_t)ADC1->DR;
    return 1;
}

static uint16_t measure_vref_mv(void)
{
    uint16_t raw = 0U;
    uint32_t sum = 0U;
    uint32_t i;

    /* Discard first conversion after switching to internal VREFINT */
    if (!adc1_read_single_sw(SCOPE_VREFINT_CH, &raw))
    {
        return 3300U;
    }
    for (i = 0U; i < 16U; ++i)
    {
        if (!adc1_read_single_sw(SCOPE_VREFINT_CH, &raw))
        {
            return 3300U;
        }
        sum += raw;
    }

    raw = (uint16_t)((sum + 8U) / 16U);
    if (raw < 1000U || raw > 2500U)
    {
        return 3300U;
    }

    return (uint16_t)((SCOPE_VREFINT_MV * 4095U + (raw / 2U)) / raw);
}

static void tim3_apply_sample_rate(uint32_t sample_rate_hz)
{
    uint32_t tim_clk = tim3_clock_hz();
    uint32_t total_ticks = (tim_clk + (sample_rate_hz / 2U)) / sample_rate_hz;
    uint32_t psc = 0U;
    uint32_t arr;

    if (total_ticks < 2U)
    {
        total_ticks = 2U;
    }
    if (total_ticks > 65536U)
    {
        psc = (total_ticks - 1U) / 65536U;
    }
    arr = (total_ticks / (psc + 1U)) - 1U;
    if (arr < 1U)
    {
        arr = 1U;
    }

    TIM3->PSC = (uint16_t)psc;
    TIM3->ARR = (uint16_t)arr;
    TIM3->EGR = TIM_EGR_UG;
}

void DMA1_Channel1_IRQHandler(void)
{
    if ((DMA1->ISR & DMA_ISR_TCIF1) != 0U)
    {
        /* Stop TIM3 and disable DMA1 Ch1 so sample_buf stays frozen until read */
        TIM3->CR1 &= ~TIM_CR1_CEN;
        DMA1_Channel1->CCR &= ~DMA_CCR1_EN;
        DMA1->IFCR = DMA_IFCR_CGIF1;

        capture_busy  = 0U;
        capture_ready = 1U;
    }
}

int scope_init(uint32_t sample_rate_hz)
{
    if (sample_rate_hz < SCOPE_MIN_SRATE_HZ)      { sample_rate_hz = SCOPE_MIN_SRATE_HZ; }
    else if (sample_rate_hz > SCOPE_MAX_SRATE_HZ) { sample_rate_hz = SCOPE_MAX_SRATE_HZ; }
    current_srate = sample_rate_hz;

    /* 1. Enable GPIOA, ADC1 (PCLK2/6 = 12 MHz), TIM3, and DMA1 clocks */
    RCC->CFGR    = (RCC->CFGR & ~RCC_CFGR_ADCPRE) | RCC_CFGR_ADCPRE_DIV6;
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_ADC1EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
    RCC->AHBENR  |= RCC_AHBENR_DMA1EN;

    /* 2. Configure PA1 as Analog Input (MODE1 = 00, CNF1 = 00) */
    GPIOA->CRL &= ~(GPIO_CRL_MODE1 | GPIO_CRL_CNF1);

    /* 3. Reset and calibrate ADC1 using SWSTART + TSVREFE */
    RCC->APB2RSTR |= RCC_APB2RSTR_ADC1RST;
    RCC->APB2RSTR &= ~RCC_APB2RSTR_ADC1RST;

    ADC1->CR1   = 0U;
    ADC1->CR2   = ADC_CR2_EXTSEL | ADC_CR2_EXTTRIG | ADC_CR2_TSVREFE;
    ADC1->SMPR1 = ADC_SMPR1_SMP17;                  /* 239.5 cycles for VREFINT */
    ADC1->SMPR2 = ADC_SMPR2_SMP1_1;                 /* 13.5 cycles for Ch1 (~2.2 us total) */
    ADC1->SQR1  = 0U;                               /* 1 conversion in regular sequence */
    ADC1->SQR2  = 0U;
    ADC1->SQR3  = SCOPE_VREFINT_CH;

    ADC1->CR2 |= ADC_CR2_ADON;
    delay_ms(1U);

    ADC1->CR2 |= ADC_CR2_RSTCAL;
    if (!adc_wait_cr2_clear(ADC_CR2_RSTCAL)) { return 0; }
    ADC1->CR2 |= ADC_CR2_CAL;
    if (!adc_wait_cr2_clear(ADC_CR2_CAL))    { return 0; }

    /* Measure actual board VREF+ once during init */
    cached_vref_mv = measure_vref_mv();

    /* 4. Switch ADC1 to TIM3_TRGO external trigger (EXTSEL = 100) + DMA mode */
    ADC1->SQR3 = SCOPE_ADC_CHANNEL;
    ADC1->SR   = 0U;
    ADC1->CR2  = ADC_CR2_ADON | ADC_CR2_DMA | ADC_CR2_EXTTRIG | ADC_CR2_EXTSEL_2;

    /* 5. Configure TIM3 master mode: Update event -> TRGO (MMS = 010) */
    SystemCoreClockUpdate();
    TIM3->CR1 = 0U;
    TIM3->CR2 = TIM_CR2_MMS_1;
    tim3_apply_sample_rate(current_srate);

    /* 6. Enable DMA1 Channel 1 interrupt in NVIC */
    DMA1_Channel1->CCR = 0U;
    DMA1->IFCR         = DMA_IFCR_CGIF1;
    NVIC_SetPriority(DMA1_Channel1_IRQn, 1U);
    NVIC_EnableIRQ(DMA1_Channel1_IRQn);

    capture_ready = 0U;
    capture_busy  = 0U;
    return 1;
}

void scope_set_sample_rate(uint32_t sample_rate_hz)
{
    if (sample_rate_hz < SCOPE_MIN_SRATE_HZ)      { sample_rate_hz = SCOPE_MIN_SRATE_HZ; }
    else if (sample_rate_hz > SCOPE_MAX_SRATE_HZ) { sample_rate_hz = SCOPE_MAX_SRATE_HZ; }

    current_srate = sample_rate_hz;
    if (capture_busy == 0U)
    {
        tim3_apply_sample_rate(current_srate);
    }
}

uint32_t scope_get_sample_rate(void)
{
    return current_srate;
}

void scope_start_capture(void)
{
    if (capture_busy != 0U)
    {
        return;
    }

    capture_ready = 0U;
    capture_busy  = 1U;

    TIM3->CR1 &= ~TIM_CR1_CEN;
    tim3_apply_sample_rate(current_srate);

    /* Clear any stale ADC EOC flag before arming DMA */
    (void)ADC1->DR;
    ADC1->SR = 0U;

    DMA1_Channel1->CCR &= ~DMA_CCR1_EN;
    DMA1->IFCR = DMA_IFCR_CGIF1;

    DMA1_Channel1->CPAR  = (uint32_t)&ADC1->DR;
    DMA1_Channel1->CMAR  = (uint32_t)sample_buf;
    DMA1_Channel1->CNDTR = SCOPE_BUF_LEN;

    /* Peripheral -> Memory, single-shot, 16-bit transfers, memory increment, TC IRQ */
    DMA1_Channel1->CCR = DMA_CCR1_MINC |
                         DMA_CCR1_PSIZE_0 |
                         DMA_CCR1_MSIZE_0 |
                         DMA_CCR1_PL_1 |
                         DMA_CCR1_TCIE |
                         DMA_CCR1_EN;

    TIM3->CNT  = 0U;
    TIM3->CR1 |= TIM_CR1_CEN;
}

uint8_t scope_is_ready(void)
{
    return capture_ready;
}

void scope_analyze_buffer(const uint16_t *buf, uint32_t len,
                          uint32_t sample_rate_hz, uint16_t vref_mv,
                          scope_meas_t *out)
{
    uint16_t raw_min = 4095U;
    uint16_t raw_max = 0U;
    uint32_t raw_sum = 0U;
    uint32_t i;
    uint16_t swing;
    uint16_t mid;
    uint16_t hyst;
    uint16_t low_th;
    uint16_t high_th;
    uint8_t  armed = 0U;
    uint32_t first_edge = 0U;
    uint32_t last_edge  = 0U;
    uint32_t edge_count = 0U;

    if (out == 0 || buf == 0 || len < 4U)
    {
        return;
    }

    for (i = 0U; i < len; ++i)
    {
        uint16_t v = buf[i];
        if (v < raw_min) { raw_min = v; }
        if (v > raw_max) { raw_max = v; }
        raw_sum += v;
    }

    out->vref_mv     = vref_mv;
    out->vmin_mv     = (uint16_t)(((uint32_t)raw_min * vref_mv + 2047U) / 4095U);
    out->vmax_mv     = (uint16_t)(((uint32_t)raw_max * vref_mv + 2047U) / 4095U);
    out->vpp_mv      = (uint16_t)(out->vmax_mv - out->vmin_mv);
    out->vavg_mv     = (uint16_t)(((raw_sum / len) * vref_mv + 2047U) / 4095U);
    out->freq_hz     = 0U;
    out->duty_pct    = 0U;
    out->trigger_idx = 0U;
    out->triggered   = 0U;

    swing = (uint16_t)(raw_max - raw_min);
    if (swing < SCOPE_MIN_SWING_RAW)
    {
        return; /* Flat DC signal or noise floor */
    }

    mid     = (uint16_t)((raw_min + raw_max) / 2U);
    hyst    = (uint16_t)(swing / 10U);
    if (hyst < 10U) { hyst = 10U; }
    low_th  = (mid > hyst) ? (uint16_t)(mid - hyst) : raw_min;
    high_th = (uint16_t)(mid + hyst);

    /* Find rising edges with hysteresis so noise never double-triggers */
    for (i = 0U; i < len; ++i)
    {
        uint16_t v = buf[i];
        if (armed == 0U)
        {
            if (v <= low_th)
            {
                armed = 1U;
            }
        }
        else if (v >= high_th)
        {
            if (edge_count == 0U)
            {
                first_edge = i;
            }
            if (out->triggered == 0U && i < (len / 2U))
            {
                out->trigger_idx = (uint16_t)i;
                out->triggered   = 1U;
            }
            last_edge = i;
            edge_count++;
            armed = 0U;
        }
    }

    /* Frequency & duty cycle over an exact integer number of complete periods */
    if (edge_count >= 2U && last_edge > first_edge)
    {
        uint32_t periods = edge_count - 1U;
        uint32_t span    = last_edge - first_edge;
        uint32_t high_cnt = 0U;

        out->freq_hz = (uint32_t)(((uint64_t)sample_rate_hz * periods + (span / 2U)) / span);

        for (i = first_edge; i < last_edge; ++i)
        {
            if (buf[i] >= mid)
            {
                high_cnt++;
            }
        }
        out->duty_pct = (uint8_t)((high_cnt * 100U + (span / 2U)) / span);
    }
}

void scope_analyze(scope_meas_t *out)
{
    scope_analyze_buffer(sample_buf, SCOPE_BUF_LEN, current_srate, cached_vref_mv, out);
}

const uint16_t *scope_get_buffer(void)
{
    return sample_buf;
}

uint16_t scope_get_vref_mv(void)
{
    return cached_vref_mv;
}
