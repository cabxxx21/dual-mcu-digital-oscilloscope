#include "stm32f4xx.h"
#include "rcc.h"

// Black Pill default HSE: 25MHz
#ifndef HSE_VALUE
#define HSE_VALUE  (25000000U)
#endif

// PLL parameter values
#define PLLM_VALUE          (25U)
#define PLLN_VALUE          (336U)
#define PLLP_VALUE          (4U)
#define PLLQ_VALUE          (4U)

// Init system clock for STM32F401RCT6
// HSE 25MHz + PLL -> SYSCLK 84MHz
void rcc_init_sysclk(void)
{
    // Enable HSE
    RCC->CR |= RCC_CR_HSEON;

    // Wait HSE ready
    while ((RCC->CR & RCC_CR_HSERDY) == 0) { }

    // Configure PLL: use header macros for correct bit positions
    RCC->PLLCFGR = (PLLM_VALUE << RCC_PLLCFGR_PLLM_Pos)
                 | (PLLN_VALUE << RCC_PLLCFGR_PLLN_Pos)
                 | (1U << RCC_PLLCFGR_PLLP_Pos)  // PLLP = /4
                 | RCC_PLLCFGR_PLLSRC            // HSE as PLL input
                 | (PLLQ_VALUE << RCC_PLLCFGR_PLLQ_Pos);

    // Enable PLL
    RCC->CR |= RCC_CR_PLLON;

    // Wait PLL lock
    while ((RCC->CR & RCC_CR_PLLRDY) == 0) { }

    // Flash 2WS + prefetch + I+D cache
    FLASH->ACR |= FLASH_ACR_LATENCY_2WS;
    FLASH->ACR |= FLASH_ACR_PRFTEN;
    FLASH->ACR |= FLASH_ACR_ICEN;
    FLASH->ACR |= FLASH_ACR_DCEN;

    // Switch SYSCLK to PLL
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_PLL;

    // Wait switch complete
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) { }

    // AHB/APB prescaler: /1, /2, /1
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
    RCC->CFGR |= RCC_CFGR_PPRE1_2;

    // Enable GPIOA and DMA2 clocks
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;

    // Enable SYSCFG clock (needed for EXTI line mapping)
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;

    // Enable TIM2 clock (APB1)
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
}

rcc_clocks_t rcc_get_clocks(void)
{
    rcc_clocks_t clk;
    clk.hse_freq = HSE_VALUE;

    uint32_t sws = RCC->CFGR & RCC_CFGR_SWS;
    if (sws == RCC_CFGR_SWS_PLL) {
        clk.sysclk_freq = SYSCLK_TARGET_HZ;
    } else if (sws == RCC_CFGR_SWS_HSE) {
        clk.sysclk_freq = HSE_VALUE;
    } else {
        clk.sysclk_freq = 16000000;  // HSI fallback
    }

    uint32_t hpre = (RCC->CFGR & RCC_CFGR_HPRE) >> 4;
    if (hpre >= 8) {
        clk.ahb_freq = clk.sysclk_freq >> (hpre - 7);
    }

    uint32_t ppre1 = (RCC->CFGR & RCC_CFGR_PPRE1) >> 10;
    if (ppre1 >= 8) {
        clk.apb1_freq = clk.ahb_freq >> (ppre1 - 7);
    } else {
        clk.apb1_freq = clk.ahb_freq >> ppre1;
    }

    uint32_t ppre2 = (RCC->CFGR & RCC_CFGR_PPRE2) >> 13;
    if (ppre2 >= 8) {
        clk.apb2_freq = clk.ahb_freq >> (ppre2 - 7);
    } else {
        clk.apb2_freq = clk.ahb_freq >> ppre2;
    }

    return clk;
}