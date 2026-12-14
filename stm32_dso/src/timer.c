#include "stm32f4xx.h"
#include "timer.h"

// TIM2 CR1 bits
#define CR1_CEN             (1U << 0)    // Counter enable
#define CR1_ARPE            (1U << 7)    // ARR preload enable

// TIM2 CR2: MMS[2:0] at bits 6:4. MMS=100 -> TRGO = update event
// bit4=0, bit5=0, bit6=1 -> (4U << 4) = 0x40
#define CR2_MMS_UPDATE      (4U << 4)

// Timer clock = 84MHz (APB1 timer clock)
#define TIMER_CLK_HZ        (84000000U)

// Init TIM2 for ADC trigger
// PSC=0, ARR=target, ARPE on, TRGO=update event
void tim2_init_trigger(uint32_t arr_value)
{
    TIM2->PSC = 0;
    TIM2->ARR = arr_value;
    TIM2->CR1 |= CR1_ARPE;          // ARR preload enable
    TIM2->CR2 &= ~(0x7U << 4);      // clear MMS
    TIM2->CR2 |= CR2_MMS_UPDATE;    // MMS=100, TRGO on update
    TIM2->CR1 |= CR1_CEN;           // start counter
}

// Get timer counter clock (84MHz)
uint32_t tim2_get_freq(void)
{
    return TIMER_CLK_HZ;
}

// Calculate ARR from timebase (us)
// TIM2 is 32-bit, so ARR max is huge; only reject if overflow 32-bit
int tim2_calc_arr(uint32_t timebase_us, uint32_t* out_arr)
{
    // ARR+1 = timebase_us * (84MHz / 1e6) = timebase_us * 84
    uint64_t arr_calc = (uint64_t)timebase_us * 84U;
    if (arr_calc > 0x100000000ULL) {
        return -1;  // overflow 32-bit
    }
    *out_arr = (uint32_t)(arr_calc - 1ULL);
    return 0;
}

// Duration per sample (us) for 400-sample window
uint32_t tim2_sample_time(void)
{
    // 10 div * 40 samples/div = 400 samples
    return 2500000U / 400U;
}

// Set PSC and ARR
void tim2_set_psc_arr(uint32_t psc, uint32_t arr)
{
    TIM2->PSC = psc;
    TIM2->ARR = arr;
}

// Toggle PA6 for debug
void timer_toggle_debug_pin(void)
{
    GPIOA->ODR ^= (1U << 6);
}