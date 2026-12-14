#include "stm32f4xx.h"
#include "rcc.h"
#include "gpio.h"
#include "timer.h"
#include "adc_dma.h"
#include "spi_slave.h"

// ------------------------------------------------------------
// EXTI4 handler: NSS edge on PA4 (SPI1 Slave Select) — IGNORED
// ------------------------------------------------------------
void EXTI4_IRQHandler(void)
{
    if (EXTI->PR & (1U << 4)) {
        EXTI->PR = (1U << 4); // clear pending flag
        // Deliberately do NOT call nss_low/high; frame ends on RX DMA TC
    }
}

// ------------------------------------------------------------
// main
// ------------------------------------------------------------
int main(void)
{
    // 1. System clock 84 MHz + enable SYSCFG for EXTI
    rcc_init_sysclk();

    // 2. GPIOC: PC13 LED heartbeat
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    GPIOC->MODER &= ~(3U << 26);
    GPIOC->MODER |=  (1U << 26);
    GPIOC->OTYPER &= ~(1U << 13);
    GPIOC->OSPEEDR |= (3U << 26);
    GPIOC->BSRR = (1U << 29);  // PC13 high = LED off

    // 3. PB0: DATA_READY output (idle low)
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    gpio_init_pb0_out();
    gpio_set_pb0_low();   // idle low

    // 4. PA4: NSS edge detection (EXTI4) - only for clearing flags
    gpio_ini_pa4_nss_exti();

    // 5. TIM2 trigger (1 kHz update)
    tim2_init_trigger(83);

    // 6. ADC1 CH0 + DMA2 Stream0
    adc_dma_init();

    // 7. SPI1 slave init (hardware NSS, mode 0, 8-bit)
    spi1_slave_init();

    // 8. Pre-arm first frame (timebase_idx=6 => 1ms/div, 40kHz)
    spi1_slave_arm(6);

    // 9. Main loop: heartbeat + SPI state machine with timeout recovery
    // PB0 HIGH = frame ready / transfer in progress
    // PB0 LOW  = transfer complete (RX DMA TC fired), ready for next arm
    while (1) {
        // Heartbeat LED toggle PC13 every ~500ms
        GPIOC->ODR ^= (1U << 13);
        for (volatile int i = 0; i < 500000; i++);

        // Only re-arm when frame is COMPLETE (frame_done_flag = 1)
        // spi1_slave_arm() clears the flag internally
        if (spi1_slave_frame_done()) {
            spi1_slave_arm(6);
        }
        // If frame_done is NOT set, wait for next frame_done
    }
}