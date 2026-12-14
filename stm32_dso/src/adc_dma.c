#include "stm32f4xx.h"
#include "adc_dma.h"

// Fallback define if header omits CAL bit (RM0368: ADC_CR2 bit2 = CAL)
#ifndef ADC_CR2_CAL
#define ADC_CR2_CAL  (1U << 2)
#endif
#ifndef ADC_CR2_RSTCAL
#define ADC_CR2_RSTCAL  (1U << 3)
#endif

volatile uint16_t adc_ring[RING_SZ];
volatile uint8_t  adc_ht_flag = 0;
volatile uint8_t  adc_tc_flag = 0;

// Init ADC1 (CH0) + DMA2 Stream 0 circular
// TIM2 TRGO triggers conversion
// ADCCLK = PCLK2/4 = 21MHz (ADCPRE = 01)
int adc_dma_init(void)
{
    // Enable ADC1 clock
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    // ADC common: ADCCLK = PCLK2/4
    ADC->CCR &= ~ADC_CCR_ADCPRE;
    ADC->CCR |= (0x1U << ADC_CCR_ADCPRE_Pos);  // ADCPRE = 01 -> /4

    // ADC1: 12-bit, right align, single channel
    ADC1->CR1 = 0;
    ADC1->CR2 = 0;

    // Resolution 12-bit (RES = 00)
    ADC1->CR1 &= ~ADC_CR1_RES;

    // Scan mode off (default), single conversion mode

    // External trigger: TIM2_TRGO (EXTSEL = 6 = 0110 per RM0368)
    // Rising edge (EXTEN = 01)
    ADC1->CR2 &= ~(ADC_CR2_EXTSEL | ADC_CR2_EXTEN);
    ADC1->CR2 |= (6U << ADC_CR2_EXTSEL_Pos) | (1U << ADC_CR2_EXTEN_Pos);

    // DMA mode: circular, continuous requests (DDS = 0)
    ADC1->CR2 |= ADC_CR2_DMA;

    // Channel 0 (PA0), rank 1, sample time in SMPR2
    ADC1->SQR1 = 0;  // L = 0 (1 conversion)
    ADC1->SQR3 = 0;  // SQ1 = CH0

    // Sample time: 3 cycles (0b000) for fast timebase
    ADC1->SMPR2 &= ~(0x7U << 0);  // SMP0 = 0
    ADC1->SMPR2 |= (0U << 0);

    // Enable ADC
    ADC1->CR2 |= ADC_CR2_ADON;

    // Small delay for voltage regulator stabilization
    for (volatile int i = 0; i < 1000; i++) { }

    // Calibration: reset then calibrate (RM0368)
    ADC1->CR2 |= ADC_CR2_RSTCAL;
    while (ADC1->CR2 & ADC_CR2_RSTCAL) { }
    ADC1->CR2 |= ADC_CR2_CAL;
    while (ADC1->CR2 & ADC_CR2_CAL) { }

    // DMA2 Stream 0 Channel 0 configuration
    // Peripheral: ADC1->DR, Memory: adc_ring
    DMA2_Stream0->CR = 0;
    while (DMA2_Stream0->CR & DMA_SxCR_EN) { }  // Wait disable

    // Clear all flags
    DMA2->LIFCR = DMA_LIFCR_CFEIF0 | DMA_LIFCR_CDMEIF0 |
                  DMA_LIFCR_CTEIF0 | DMA_LIFCR_CHTIF0 | DMA_LIFCR_CTCIF0;

    // Stream config:
    // CHSEL = 0 (channel 0), MBURST=0, PBURST=0, CT=0, DBM=0
    // PL=0 (low priority), MSIZE=01 (16-bit), PSIZE=01 (16-bit)
    // MINC=1, PINC=0, CIRC=1, DIR=00 (P2M), PFCTRL=0
    // TCIE=1, HTIE=1, TEIE=0, DMEIE=0, FEIE=0
    DMA2_Stream0->CR = (0U << 25)           // CHSEL = 0
                     | (0U << 23)           // MBURST
                     | (0U << 21)           // PBURST
                     | (0U << 19)           // CT
                     | (0U << 18)           // DBM
                     | (0U << 16)           // PL
                     | (1U << 13)           // MSIZE = 01 (16-bit)
                     | (1U << 11)           // PSIZE = 01 (16-bit)
                     | DMA_SxCR_MINC        // Memory increment
                     | (0U << 9)            // PINC = 0
                     | DMA_SxCR_CIRC        // Circular mode
                     | (0U << 6)            // DIR = 00 (P2M)
                     | (0U << 5)            // PFCTRL = 0
                     | DMA_SxCR_TCIE        // Transfer complete interrupt
                     | DMA_SxCR_HTIE;       // Half transfer interrupt

    // Peripheral address: ADC1 data register
    DMA2_Stream0->PAR = (uint32_t)&ADC1->DR;

    // Memory address: ring buffer
    DMA2_Stream0->M0AR = (uint32_t)adc_ring;

    // Number of data items
    DMA2_Stream0->NDTR = RING_SZ;

    // Enable stream
    DMA2_Stream0->CR |= DMA_SxCR_EN;

    // Enable NVIC interrupt for DMA2 Stream 0
    NVIC_EnableIRQ(DMA2_Stream0_IRQn);

    return 0;
}

// DMA2 Stream 0 interrupt handler
void DMA2_Stream0_IRQHandler(void)
{
    // Half transfer (1024 samples)
    if (DMA2->LISR & (1U << 4)) {  // HTIF0
        DMA2->LIFCR = DMA_LIFCR_CHTIF0;
        adc_ht_flag = 1;
    }

    // Transfer complete (2048 samples)
    if (DMA2->LISR & (1U << 5)) {  // TCIF0
        DMA2->LIFCR = DMA_LIFCR_CTCIF0;
        adc_tc_flag = 1;
    }
}