/* signal_gen.c - DAC1 (PA4) + TIM6 + DMA2 Channel 3 waveform generator
 *
 * Output voltage range: ~0.20 V to ~3.10 V (DAC codes 248..3848) so the
 * STM32F107 internal output buffer stays linear without rail clipping.
 *
 * Hardware chain:
 *   TIM6 Update (TRGO) -> triggers DAC1 -> requests DMA2 Channel 3
 *   DMA2 Channel 3 (circular) -> writes next 12-bit LUT sample to DAC->DHR12R1
 */
#include "signal_gen.h"
#include "stm32f10x.h"

#define SIGNAL_LUT_SIZE     64U

static const uint16_t lut_sine[SIGNAL_LUT_SIZE] = {
    2048U, 2224U, 2399U, 2571U, 2737U, 2897U, 3048U, 3190U,
    3321U, 3439U, 3545U, 3635U, 3711U, 3770U, 3813U, 3839U,
    3848U, 3839U, 3813U, 3770U, 3711U, 3635U, 3545U, 3439U,
    3321U, 3190U, 3048U, 2897U, 2737U, 2571U, 2399U, 2224U,
    2048U, 1872U, 1697U, 1525U, 1359U, 1199U, 1048U,  906U,
     775U,  657U,  551U,  461U,  385U,  326U,  283U,  257U,
     248U,  257U,  283U,  326U,  385U,  461U,  551U,  657U,
     775U,  906U, 1048U, 1199U, 1359U, 1525U, 1697U, 1872U
};

static const uint16_t lut_square[SIGNAL_LUT_SIZE] = {
    3848U, 3848U, 3848U, 3848U, 3848U, 3848U, 3848U, 3848U,
    3848U, 3848U, 3848U, 3848U, 3848U, 3848U, 3848U, 3848U,
    3848U, 3848U, 3848U, 3848U, 3848U, 3848U, 3848U, 3848U,
    3848U, 3848U, 3848U, 3848U, 3848U, 3848U, 3848U, 3848U,
     248U,  248U,  248U,  248U,  248U,  248U,  248U,  248U,
     248U,  248U,  248U,  248U,  248U,  248U,  248U,  248U,
     248U,  248U,  248U,  248U,  248U,  248U,  248U,  248U,
     248U,  248U,  248U,  248U,  248U,  248U,  248U,  248U
};

static const uint16_t lut_triangle[SIGNAL_LUT_SIZE] = {
     248U,  360U,  473U,  586U,  698U,  810U,  923U, 1036U,
    1148U, 1260U, 1373U, 1486U, 1598U, 1710U, 1823U, 1936U,
    2048U, 2160U, 2273U, 2386U, 2498U, 2610U, 2723U, 2836U,
    2948U, 3060U, 3173U, 3286U, 3398U, 3510U, 3623U, 3736U,
    3848U, 3736U, 3623U, 3510U, 3398U, 3286U, 3173U, 3060U,
    2948U, 2836U, 2723U, 2610U, 2498U, 2386U, 2273U, 2160U,
    2048U, 1936U, 1823U, 1710U, 1598U, 1486U, 1373U, 1260U,
    1148U, 1036U,  923U,  810U,  698U,  586U,  473U,  360U
};

static wave_type_t current_wave    = WAVE_SINE;
static uint32_t    current_freq_hz = 1000U;

/* Compute TIM6 clock frequency from RCC->CFGR PPRE1 prescaler. */
static uint32_t tim6_clock_hz(void)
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

static const uint16_t *get_lut_pointer(wave_type_t wave)
{
    switch (wave)
    {
        case WAVE_SQUARE:   return lut_square;
        case WAVE_TRIANGLE: return lut_triangle;
        case WAVE_SINE:
        default:            return lut_sine;
    }
}

static void tim6_apply_frequency(uint32_t freq_hz)
{
    uint32_t tim_clk = tim6_clock_hz();
    uint32_t sample_rate = freq_hz * SIGNAL_LUT_SIZE;
    uint32_t total_ticks;
    uint32_t psc = 0U;
    uint32_t arr;

    if (sample_rate == 0U)
    {
        sample_rate = 1U;
    }

    total_ticks = (tim_clk + (sample_rate / 2U)) / sample_rate;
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

    TIM6->PSC = (uint16_t)psc;
    TIM6->ARR = (uint16_t)arr;
    TIM6->EGR = TIM_EGR_UG;
}

static void dma2_ch3_load_lut(const uint16_t *lut)
{
    /* Pause TIM6 while reconfiguring DMA2 Channel 3 */
    TIM6->CR1 &= ~TIM_CR1_CEN;

    DMA2_Channel3->CCR &= ~DMA_CCR3_EN;
    DMA2->IFCR = DMA_IFCR_CGIF3;

    DMA2_Channel3->CPAR  = (uint32_t)&DAC->DHR12R1;
    DMA2_Channel3->CMAR  = (uint32_t)lut;
    DMA2_Channel3->CNDTR = SIGNAL_LUT_SIZE;

    /* Memory -> Peripheral, circular, 16-bit memory & peripheral, memory increment, high priority */
    DMA2_Channel3->CCR = DMA_CCR3_DIR |
                         DMA_CCR3_CIRC |
                         DMA_CCR3_MINC |
                         DMA_CCR3_PSIZE_0 |
                         DMA_CCR3_MSIZE_0 |
                         DMA_CCR3_PL_1 |
                         DMA_CCR3_EN;

    TIM6->CR1 |= TIM_CR1_CEN;
}

void signal_gen_init(wave_type_t wave, uint32_t freq_hz)
{
    if (wave >= WAVE_COUNT)                { wave = WAVE_SINE; }
    if (freq_hz < SIGNAL_MIN_FREQ_HZ)      { freq_hz = SIGNAL_MIN_FREQ_HZ; }
    else if (freq_hz > SIGNAL_MAX_FREQ_HZ) { freq_hz = SIGNAL_MAX_FREQ_HZ; }

    current_wave    = wave;
    current_freq_hz = freq_hz;

    /* 1. Enable GPIOA, DMA2, TIM6, and DAC peripheral clocks */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    RCC->AHBENR  |= RCC_AHBENR_DMA2EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM6EN | RCC_APB1ENR_DACEN;

    /* 2. Configure PA4 (DAC_OUT1) as Analog Input (MODE4=00, CNF4=00) */
    GPIOA->CRL &= ~(GPIO_CRL_MODE4 | GPIO_CRL_CNF4);

    /* 3. Configure TIM6 master mode: Update event -> TRGO (MMS = 010) */
    SystemCoreClockUpdate();
    TIM6->CR1 = 0U;
    TIM6->CR2 = TIM_CR2_MMS_1;
    tim6_apply_frequency(current_freq_hz);

    /* 4. Configure DAC1: enabled, output buffer on (BOFF1=0),
     *    triggered by TIM6_TRGO (TEN1=1, TSEL1=000), DMA1 request enabled */
    DAC->CR = 0U;
    DAC->CR = DAC_CR_EN1 | DAC_CR_TEN1 | DAC_CR_DMAEN1;

    /* 5. Load initial LUT into DMA2 Channel 3 and start TIM6 */
    dma2_ch3_load_lut(get_lut_pointer(current_wave));
}

void signal_gen_set_wave(wave_type_t wave)
{
    if (wave >= WAVE_COUNT)
    {
        wave = WAVE_SINE;
    }
    current_wave = wave;
    dma2_ch3_load_lut(get_lut_pointer(current_wave));
}

void signal_gen_set_frequency(uint32_t freq_hz)
{
    if (freq_hz < SIGNAL_MIN_FREQ_HZ)      { freq_hz = SIGNAL_MIN_FREQ_HZ; }
    else if (freq_hz > SIGNAL_MAX_FREQ_HZ) { freq_hz = SIGNAL_MAX_FREQ_HZ; }

    current_freq_hz = freq_hz;
    tim6_apply_frequency(current_freq_hz);
}

wave_type_t signal_gen_get_wave(void)
{
    return current_wave;
}

uint32_t signal_gen_get_frequency(void)
{
    return current_freq_hz;
}
