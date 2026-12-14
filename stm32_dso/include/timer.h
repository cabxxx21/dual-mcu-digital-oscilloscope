#ifndef TIMER_H
#define TIMER_H

// TIM2 trigger API for STM32F401 (RM0368 section 70)
// Use TIM2 struct from stm32f4xx.h, no manual register map.

// Init TIM2 for ADC trigger
// PSC=0, ARR=target, ARPE on, TRGO=update event (MMS=100, CR2 bits 6:4)
void tim2_init_trigger(uint32_t arr_value);

// Get timer counter clock (84MHz)
uint32_t tim2_get_freq(void);

// Calc ARR from timebase (us)
int tim2_calc_arr(uint32_t timebase_us, uint32_t* out_arr);

// Sample duration (us) for 400-sample window
uint32_t tim2_sample_time(void);

// Set PSC and ARR
void tim2_set_psc_arr(uint32_t psc, uint32_t arr);

// Toggle PA6 for debug
void timer_toggle_debug_pin(void);

#endif /* TIMER_H */