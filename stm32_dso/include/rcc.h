#ifndef RCC_H
#define RCC_H

// Black Pill default HSE: 25MHz
#ifndef HSE_VALUE
#define HSE_VALUE  (25000000U)
#endif

// PLL params (RM0368)
#define PLLM_VALUE          (25U)
#define PLLN_VALUE          (336U)
#define PLLP_VALUE          (4U)
#define PLLQ_VALUE          (4U)

// VCO constraints check
#define VCO_INPUT_MIN_HZ    (1000000U)
#define VCO_INPUT_MAX_HZ    (2000000U)
#define VCO_OUTPUT_MIN_HZ   (192000000U)
#define VCO_OUTPUT_MAX_HZ   (432000000U)

// Target clock
#define SYSCLK_TARGET_HZ    (84000000U)

// Prescaler defines
#define RCC_CFGR_HPRE_SYSCLK_DIV1   (0x0U << 4)
#define RCC_CFGR_HPRE_SYSCLK_DIV2   (0x8U << 4)
#define RCC_CFGR_HPRE_SYSCLK_DIV4   (0x9U << 4)
#define RCC_CFGR_HPRE_SYSCLK_DIV8   (0xAU << 4)
#define RCC_CFGR_HPRE_SYSCLK_DIV16  (0xBU << 4)

#define RCC_CFGR_PPRE1_HCLK_DIV1    (0x0U << 10)
#define RCC_CFGR_PPRE1_HCLK_DIV2    (0x8U << 10)
#define RCC_CFGR_PPRE1_HCLK_DIV4    (0x9U << 10)
#define RCC_CFGR_PPRE1_HCLK_DIV8    (0xAU << 10)
#define RCC_CFGR_PPRE1_HCLK_DIV16   (0xBU << 10)

#define RCC_CFGR_PPRE2_HCLK_DIV1    (0x0U << 13)
#define RCC_CFGR_PPRE2_HCLK_DIV2    (0x8U << 13)
#define RCC_CFGR_PPRE2_HCLK_DIV4    (0x9U << 13)
#define RCC_CFGR_PPRE2_HCLK_DIV8    (0xAU << 13)
#define RCC_CFGR_PPRE2_HCLK_DIV16   (0xBU << 13)

typedef struct {
    uint32_t hse_freq;
    uint32_t sysclk_freq;
    uint32_t ahb_freq;
    uint32_t apb1_freq;
    uint32_t apb2_freq;
} rcc_clocks_t;

void rcc_init_sysclk(void);
rcc_clocks_t rcc_get_clocks(void);

// Compile-time assert
_Static_assert((VCO_INPUT_MIN_HZ >= 1000000) && (VCO_INPUT_MAX_HZ <= 2000000),
               "VCO input must be 1-2 MHz");

#endif /* RCC_H */