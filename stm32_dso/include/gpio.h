#ifndef GPIO_H
#define GPIO_H

// GPIO config for STM32F401RCT6 (RM0368 section 9)

typedef enum {
    GPIO_MODE_INPUT = 0,
    GPIO_MODE_OUTPUT = 1,
    GPIO_MODE_AF = 2,          // Alternate function
    GPIO_MODE_ANALOG = 3
} gpio_mode_t;

typedef enum {
    GPIO_SPEED_LOW = 0,        // 2 MHz
    GPIO_SPEED_MEDIUM = 1,     // 12 MHz
    GPIO_SPEED_HIGH = 2,       // 25 MHz
    GPIO_SPEED_VERY_HIGH = 3   // 50 MHz
} gpio_speed_t;

typedef enum {
    GPIO_OT_PUSH_PULL = 0,
    GPIO_OT_OPEN_DRAIN = 1
} gpio_output_type_t;

typedef enum {
    GPIO_NOPULL = 0,
    GPIO_PULLUP = 1,
    GPIO_PULLDOWN = 2
} gpio_pull_t;

typedef struct {
    uint8_t pin;
    uint8_t port;
    gpio_mode_t mode;
    gpio_speed_t speed;
    gpio_output_type_t output_type;
    gpio_pull_t pull;
    uint8_t af_number;
} gpio_config_t;

// DSO pin mapping:
// PA0: ADC analog in
// PA4: NSS (SPI1 slave, EXTI4 for DATA_READY)
// PA5: SCK (SPI1 AF5)
// PA6: MISO (SPI1 AF5, also LED)
// PA7: MOSI (SPI1 AF5)
// PB0: DATA_READY output

void gpio_ini_pa0_adc_input(void);
void gpio_ini_pa4_nss_exti(void);
void gpio_ini_pa5_sp1_sck_af5(void);
void gpio_init_spi1_miso(void);
void gpio_init_spi1_mosi(void);
void gpio_init_pb0_out(void);
void gpio_set_pa6_high(void);
void gpio_set_pa6_low(void);
void gpio_toggle_pa6(void);
void gpio_set_pb0_high(void);
void gpio_set_pb0_low(void);
void gpio_config(const gpio_config_t* cfg);

static inline void gpio_set_high(volatile uint32_t* odr) {
    *odr |= 1U;
}

static inline void gpio_set_low(volatile uint32_t* odr) {
    *odr &= ~(1U);
}

#endif /* GPIO_H */