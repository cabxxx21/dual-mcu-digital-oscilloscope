#include "stm32f4xx.h"
#include "spi_slave.h"
#include "protocol.h"

#define FRAME_SIZE  1036U

static uint8_t spi_rx_buf[FRAME_SIZE];
static uint8_t spi_tx_buf[FRAME_SIZE];
static volatile uint8_t frame_done_flag = 0;

static void generate_frame(uint8_t* buf, uint32_t timebase_idx)
{
    for (int i = 0; i < FRAME_SIZE; i++) buf[i] = 0;

    buf[0] = 0xAA;
    buf[1] = 0x55;
    buf[2] = 0x00;
    buf[3] = (uint8_t)timebase_idx;

    uint16_t calc = crc16_calculate(buf, FRAME_SIZE - 2);
    buf[FRAME_SIZE - 2] = (uint8_t)calc;
    buf[FRAME_SIZE - 1] = (uint8_t)(calc >> 8);
}

static void dma2_stream2_init(void)
{
    DMA2_Stream2->CR = 0;
    while (DMA2_Stream2->CR & DMA_SxCR_EN) { }

    DMA2->LIFCR = DMA_LIFCR_CTCIF2 | DMA_LIFCR_CHTIF2 |
                   DMA_LIFCR_CTEIF2 | DMA_LIFCR_CDMEIF2 | DMA_LIFCR_CFEIF2;

    DMA2_Stream2->PAR  = (uint32_t)&SPI1->DR;
    DMA2_Stream2->M0AR = (uint32_t)spi_rx_buf;
    DMA2_Stream2->NDTR = FRAME_SIZE;

    DMA2_Stream2->CR = (3U << DMA_SxCR_CHSEL_Pos) |
                       DMA_SxCR_MINC |
                       DMA_SxCR_PSIZE_0 |
                       DMA_SxCR_MSIZE_0 |
                       DMA_SxCR_TCIE;
    NVIC_EnableIRQ(DMA2_Stream2_IRQn);
    NVIC_SetPriority(DMA2_Stream2_IRQn, 2);
}

static void dma2_stream3_init(void)
{
    DMA2_Stream3->CR = 0;
    while (DMA2_Stream3->CR & DMA_SxCR_EN) { }

    DMA2->LIFCR = DMA_LIFCR_CTCIF3 | DMA_LIFCR_CHTIF3 |
                   DMA_LIFCR_CTEIF3 | DMA_LIFCR_CDMEIF3 | DMA_LIFCR_CFEIF3;

    DMA2_Stream3->PAR  = (uint32_t)&SPI1->DR;
    DMA2_Stream3->M0AR = (uint32_t)spi_tx_buf;
    DMA2_Stream3->NDTR = FRAME_SIZE;

    DMA2_Stream3->CR = (3U << DMA_SxCR_CHSEL_Pos) |
                       DMA_SxCR_MINC |
                       DMA_SxCR_PSIZE_0 |
                       DMA_SxCR_MSIZE_0 |
                       DMA_SxCR_DIR_0;   // mem->periph
}

void spi1_slave_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_DMA2EN;

    // PA4 NSS (AF5), pull-up
    GPIOA->MODER &= ~(3U << 8);  GPIOA->MODER |=  (2U << 8);
    GPIOA->AFR[0] &= ~(0xFU << 16); GPIOA->AFR[0] |=  (5U << 16);
    GPIOA->PUPDR &= ~(3U << 8);  GPIOA->PUPDR |=  (1U << 8);

    // PA5 SCK (AF5)
    GPIOA->MODER &= ~(3U << 10); GPIOA->MODER |=  (2U << 10);
    GPIOA->AFR[0] &= ~(0xFU << 20); GPIOA->AFR[0] |=  (5U << 20);

    // PA6 MISO (AF5) - pull-up
    GPIOA->MODER &= ~(3U << 12); GPIOA->MODER |=  (2U << 12);
    GPIOA->AFR[0] &= ~(0xFU << 24); GPIOA->AFR[0] |=  (5U << 24);
    GPIOA->PUPDR &= ~(3U << 14); GPIOA->PUPDR |=  (1U << 14);  // pull-up MISO

    // PA7 MOSI (AF5)
    GPIOA->MODER &= ~(3U << 14); GPIOA->MODER |=  (2U << 14);
    GPIOA->AFR[0] &= ~(0xFU << 28); GPIOA->AFR[0] |=  (5U << 28);

    // PB0 DATA_READY output
    GPIOB->MODER &= ~(3U << 0);  GPIOB->MODER |=  (1U << 0);
    GPIOB->OTYPER &= ~(1U << 0); GPIOB->OSPEEDR |= (3U << 0);
    GPIOB->BSRR = (1U << 16);   // low

    // SPI1: slave, mode 0, 8-bit, hardware NSS
    SPI1->CR1 = 0; SPI1->CR2 = 0;
    SPI1->CR1 &= ~SPI_CR1_MSTR;
    SPI1->CR1 &= ~SPI_CR1_CPOL;
    SPI1->CR1 &= ~SPI_CR1_CPHA;
    SPI1->CR1 &= ~SPI_CR1_SSM;
    SPI1->CR1 &= ~SPI_CR1_DFF;
    SPI1->CR1 |=  (7U << SPI_CR1_BR_Pos);
    SPI1->CR1 |= SPI_CR1_SPE;

    SPI1->CR2 |= SPI_CR2_RXDMAEN | SPI_CR2_TXDMAEN;

    dma2_stream2_init();
    dma2_stream3_init();

    NVIC_EnableIRQ(SPI1_IRQn);
    NVIC_SetPriority(SPI1_IRQn, 1);
}

void spi1_slave_arm(uint32_t timebase_idx)
{
    generate_frame(spi_tx_buf, timebase_idx);

    // Stop DMA
    DMA2_Stream2->CR &= ~DMA_SxCR_EN;
    DMA2_Stream3->CR &= ~DMA_SxCR_EN;
    while (DMA2_Stream2->CR & DMA_SxCR_EN) { }
    while (DMA2_Stream3->CR & DMA_SxCR_EN) { }

    // Reset DMA pointers (CRITICAL: after transfer, M0AR points past buffer)
    DMA2_Stream2->M0AR = (uint32_t)spi_rx_buf;
    DMA2_Stream3->M0AR = (uint32_t)spi_tx_buf;
    DMA2_Stream2->NDTR = FRAME_SIZE;
    DMA2_Stream3->NDTR = FRAME_SIZE;

    DMA2->LIFCR = DMA_LIFCR_CTCIF2 | DMA_LIFCR_CHTIF2 |
                   DMA_LIFCR_CTEIF2 | DMA_LIFCR_CDMEIF2 | DMA_LIFCR_CFEIF2 |
                   DMA_LIFCR_CTCIF3 | DMA_LIFCR_CHTIF3 |
                   DMA_LIFCR_CTEIF3 | DMA_LIFCR_CDMEIF3 | DMA_LIFCR_CFEIF3;

    // Flush SPI residual
    SPI1->CR1 &= ~SPI_CR1_SPE;
    (void)SPI1->DR;
    (void)SPI1->SR;
    SPI1->CR1 |= SPI_CR1_SPE;

    frame_done_flag = 0;

    // Enable DMA streams
    DMA2_Stream2->CR |= DMA_SxCR_EN;
    DMA2_Stream3->CR |= DMA_SxCR_EN;

    // Delay: TX DMA membutuhkan waktu untuk memuat byte 0 ke DR
    for (volatile int i = 0; i < 10000; i++);

    GPIOB->BSRR = (1U << 0);   // PB0 high = frame ready
}

void spi1_slave_nss_low(void)
{
    // Master asserts NSS - do nothing
}

void spi1_slave_nss_high(void)
{
    // Master de-asserts NSS - frame complete
    DMA2_Stream2->CR &= ~DMA_SxCR_EN;
    DMA2_Stream3->CR &= ~DMA_SxCR_EN;
    GPIOB->BSRR = (1U << 16);   // PB0 low = frame done
    frame_done_flag = 1;
}

void DMA2_Stream2_IRQHandler(void)
{
    if (DMA2->LISR & DMA_LISR_TCIF2) {
        DMA2->LIFCR = DMA_LIFCR_CTCIF2;
        // 1036 byte received: stop TX DMA, frame done
        DMA2_Stream3->CR &= ~DMA_SxCR_EN;
        GPIOB->BSRR = (1U << 16);   // PB0 low
        frame_done_flag = 1;
    }
    if (DMA2->LISR & DMA_LISR_HTIF2)  { DMA2->LIFCR = DMA_LIFCR_CHTIF2; }
    if (DMA2->LISR & DMA_LISR_TEIF2)  { DMA2->LIFCR = DMA_LIFCR_CTEIF2; }
    if (DMA2->LISR & DMA_LISR_DMEIF2) { DMA2->LIFCR = DMA_LIFCR_CDMEIF2; }
    if (DMA2->LISR & DMA_LISR_FEIF2)  { DMA2->LIFCR = DMA_LIFCR_CFEIF2; }
}

void SPI1_IRQHandler(void)
{
    uint32_t sr = SPI1->SR;
    if (sr & SPI_SR_OVR)  { (void)SPI1->DR; (void)SPI1->SR; }
    if (sr & SPI_SR_MODF) { SPI1->CR1 |= SPI_CR1_SPE; }
}

uint8_t spi1_slave_frame_done(void) { return frame_done_flag; }
uint32_t spi1_slave_rx_count(void) { return FRAME_SIZE - DMA2_Stream2->NDTR; }