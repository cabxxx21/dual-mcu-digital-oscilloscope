#ifndef ADC_DMA_H
#define ADC_DMA_H

// ADC1 + DMA2 Stream 0 circular acquisition
// Trigger: TIM2 TRGO (EXTSEL=6 per RM0368)
// ADC: 12-bit, CH0 (PA0), ADCCLK = PCLK2/4 = 21MHz
// DMA: circular, 2048 half-word, HT/TC interrupts

#include <stdint.h>

#define RING_SZ       (2048U)
#define HALF_RING_SZ  (1024U)

extern volatile uint16_t adc_ring[RING_SZ];
extern volatile uint8_t  adc_ht_flag;
extern volatile uint8_t  adc_tc_flag;

// Init ADC1 + DMA2 Stream 0 for continuous acquisition
// Returns 0 on success
int adc_dma_init(void);

// Clear HT/TC flags (call from main after handling)
static inline void adc_dma_clear_flags(void)
{
    adc_ht_flag = 0;
    adc_tc_flag = 0;
}

#endif /* ADC_DMA_H */