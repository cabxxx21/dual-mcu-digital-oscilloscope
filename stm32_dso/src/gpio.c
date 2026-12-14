#include "stm32f4xx.h"
#include "gpio.h"

void gpio_ini_pa0_adc_input(void)
{
    GPIOA->MODER |= GPIO_MODE_ANALOG;
    GPIOA->PUPDR &= ~(0x3U << 0);
}

void gpio_ini_pa4_nss_exti(void)
{
    // PA4: NSS (AF5), pull-up, EXTI4 for edge detection
    GPIOA->MODER &= ~(0x3U << 8);
    GPIOA->MODER |= (GPIO_MODE_AF << 8);
    GPIOA->OTYPER &= ~(1U << 4);
    GPIOA->OSPEEDR &= ~(0x3U << 10);
    GPIOA->OSPEEDR |= (GPIO_SPEED_MEDIUM << 10);
    GPIOA->PUPDR &= ~(0x3U << 12);
    GPIOA->PUPDR |= (1U << 8);  // pull-up for clean idle

    // AF5 for SPI1
    GPIOA->AFR[0] &= ~(0xFU << 16);
    GPIOA->AFR[0] |= (0x5U << 16);

    // Map EXTI4 to PA4: EXTICR[1] bits 3:0 = 0x0 (PA4)
    SYSCFG->EXTICR[1] &= ~(0xFU << 0);

    // Enable EXTI4 interrupt on both edges
    EXTI->IMR |= (1U << 4);
    EXTI->RTSR |= (1U << 4);
    EXTI->FTSR |= (1U << 4);
    EXTI->PR = (1U << 4);    // clear any pending
    NVIC_EnableIRQ(EXTI4_IRQn);
    NVIC_SetPriority(EXTI4_IRQn, 2);
}

void gpio_ini_pa5_sp1_sck_af5(void)
{
    GPIOA->MODER &= ~(0x3U << 10);
    GPIOA->MODER |= (GPIO_MODE_AF << 10);
    GPIOA->OTYPER &= ~(1U << 5);
    GPIOA->OSPEEDR &= ~(0x3U << 12);
    GPIOA->OSPEEDR |= (GPIO_SPEED_MEDIUM << 12);
    GPIOA->PUPDR &= ~(0x3U << 12);
    GPIOA->AFR[0] &= ~(0xFU << 20);
    GPIOA->AFR[0] |= (0x5U << 20);
}

void gpio_init_spi1_miso(void)
{
    GPIOA->MODER &= ~(0x3U << 12);
    GPIOA->MODER |= (GPIO_MODE_AF << 12);
    GPIOA->OTYPER &= ~(1U << 6);
    GPIOA->OSPEEDR &= ~(0x3U << 14);
    GPIOA->OSPEEDR |= (GPIO_SPEED_MEDIUM << 14);
    GPIOA->PUPDR &= ~(0x3U << 14);
    GPIOA->AFR[0] &= ~(0xFU << 24);
    GPIOA->AFR[0] |= (0x5U << 24);
}

void gpio_init_spi1_mosi(void)
{
    GPIOA->MODER &= ~(0x3U << 14);
    GPIOA->MODER |= (GPIO_MODE_AF << 14);
    GPIOA->OTYPER &= ~(1U << 7);
    GPIOA->OSPEEDR &= ~(0x3U << 16);
    GPIOA->OSPEEDR |= (GPIO_SPEED_MEDIUM << 16);
    GPIOA->PUPDR &= ~(0x3U << 16);
    GPIOA->AFR[0] &= ~(0xFU << 28);
    GPIOA->AFR[0] |= (0x5U << 28);
}

void gpio_init_pb0_out(void)
{
    GPIOB->MODER &= ~(0x3U << 0);
    GPIOB->MODER |= (GPIO_MODE_OUTPUT);
    GPIOB->OTYPER &= ~(1U << 0);
    GPIOB->OSPEEDR &= ~(0x3U << 0);
    GPIOB->OSPEEDR |= (GPIO_SPEED_MEDIUM << 0);
    GPIOB->PUPDR &= ~(0x3U << 0);
}

void gpio_set_pa6_high(void)
{
    GPIOA->BSRR = (1U << 6);
}

void gpio_set_pa6_low(void)
{
    GPIOA->BSRR = (1U << (6 + 16));
}

void gpio_toggle_pa6(void)
{
    GPIOA->ODR ^= (1U << 6);
}

void gpio_set_pb0_high(void)
{
    GPIOB->BSRR = (1U << 0);
}

void gpio_set_pb0_low(void)
{
    GPIOB->BSRR = (1U << (0 + 16));
}

// Generic GPIO config from struct (unchanged)
void gpio_config(const gpio_config_t* cfg)
{
    volatile uint32_t* moder_reg;
    volatile uint32_t* otyp_reg;
    volatile uint32_t* ospeed_reg;
    volatile uint32_t* pudr_reg;
    volatile uint32_t* afr_reg;
    uint8_t pin = cfg->pin;
    uint8_t port = cfg->port;

    if (port == 0) {
        moder_reg = &GPIOA->MODER;
        otyp_reg = &GPIOA->OTYPER;
        ospeed_reg = &GPIOA->OSPEEDR;
        pudr_reg = &GPIOA->PUPDR;
        afr_reg = (pin < 8) ? &GPIOA->AFR[0] : &GPIOA->AFR[1];
    } else if (port == 1) {
        moder_reg = &GPIOB->MODER;
        otyp_reg = &GPIOB->OTYPER;
        ospeed_reg = &GPIOB->OSPEEDR;
        pudr_reg = &GPIOB->PUPDR;
        afr_reg = (pin < 8) ? &GPIOB->AFR[0] : &GPIOB->AFR[1];
    } else {
        return;
    }

    uint32_t mode_val;
    if (cfg->mode == GPIO_MODE_INPUT) {
        mode_val = 0x0U;
    } else if (cfg->mode == GPIO_MODE_OUTPUT) {
        mode_val = GPIO_MODE_OUTPUT << (pin * 2);
    } else if (cfg->mode == GPIO_MODE_AF) {
        mode_val = GPIO_MODE_AF << (pin * 2);
    } else {
        mode_val = GPIO_MODE_ANALOG << (pin * 2);
    }
    *moder_reg = (*moder_reg & ~(0x3U << (pin * 2))) | mode_val;

    if (cfg->mode == GPIO_MODE_OUTPUT || cfg->mode == GPIO_MODE_AF) {
        if (cfg->output_type == GPIO_OT_PUSH_PULL) {
            *otyp_reg &= ~(1U << pin);
        } else {
            *otyp_reg |= (1U << pin);
        }
    }

    *ospeed_reg = (*ospeed_reg & ~(0x3U << (pin * 2))) |
                  ((uint32_t)cfg->speed << (pin * 2));

    *pudr_reg = (*pudr_reg & ~(0x3U << (pin * 2))) |
                ((uint32_t)cfg->pull << (pin * 2));

    if (cfg->mode == GPIO_MODE_AF) {
        uint8_t af_offset = (pin % 8) * 4;
        *afr_reg = (*afr_reg & ~(0xFU << af_offset)) |
                   ((uint32_t)cfg->af_number << af_offset);
    }
}