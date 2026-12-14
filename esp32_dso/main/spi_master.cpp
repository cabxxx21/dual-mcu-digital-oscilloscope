#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "protocol.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"

#define CS_PIN    GPIO_NUM_27
#define DRDY_PIN  GPIO_NUM_25
#define SPI_HOST  SPI2_HOST
#define DMA_CH    1

static spi_device_handle_t spi_handle = NULL;
static SemaphoreHandle_t   drdy_sem   = NULL;

static const char* TAG = "spi_master";

static void IRAM_ATTR drdy_isr_handler(void* arg)
{
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR((SemaphoreHandle_t)arg, &woken);
    if (woken) portYIELD_FROM_ISR();
}

static void spi_bus_init(void)
{
    spi_bus_config_t buscfg = {};
    buscfg.miso_io_num     = GPIO_NUM_26;
    buscfg.mosi_io_num     = GPIO_NUM_13;
    buscfg.sclk_io_num     = GPIO_NUM_14;
    buscfg.quadwp_io_num   = GPIO_NUM_NC;
    buscfg.quadhd_io_num   = GPIO_NUM_NC;
    buscfg.max_transfer_sz = FRAME_SIZE;

    spi_bus_initialize(SPI_HOST, &buscfg, DMA_CH);
}

static void spi_device_init(void)
{
    spi_device_interface_config_t devcfg = {};
    devcfg.clock_speed_hz = 50000;
    devcfg.mode           = 0;
    devcfg.spics_io_num   = CS_PIN;
    devcfg.queue_size     = 4;

    spi_bus_add_device(SPI_HOST, &devcfg, &spi_handle);
}

static void drdy_init(void)
{
    gpio_config_t io = {};
    io.pin_bit_mask = (1ULL << DRDY_PIN);
    io.mode         = GPIO_MODE_INPUT;
    io.pull_up_en   = GPIO_PULLUP_DISABLE;
    io.pull_down_en = GPIO_PULLDOWN_ENABLE;
    io.intr_type    = GPIO_INTR_POSEDGE;
    gpio_config(&io);

    drdy_sem = xSemaphoreCreateBinary();
    gpio_install_isr_service(0);
    gpio_isr_handler_add(DRDY_PIN, drdy_isr_handler, drdy_sem);
}

static esp_err_t spi_send_command(uint8_t cmd_code, uint16_t arg, uint8_t seq)
{
    command_t cmd = {};
    cmd.magic    = 0xC3;
    cmd.cmd_code = cmd_code;
    cmd.arg      = arg;
    cmd.seq      = seq;
    cmd.crc16    = crc16_calculate((const uint8_t*)&cmd, 6);

    spi_transaction_t t = {};
    t.length    = 8 * 8;
    t.tx_buffer = &cmd;

    return spi_device_transmit(spi_handle, &t);
}

static esp_err_t spi_read_frame(frame_t* frame)
{
    spi_transaction_t t = {};
    t.length    = FRAME_SIZE * 8;
    t.rx_buffer = frame;

    return spi_device_transmit(spi_handle, &t);
}

static void spi_task(void* arg)
{
    uint32_t frame_count = 0;
    while (1) {
        // Tunggu DATA_READY HIGH
        if (gpio_get_level(DRDY_PIN) == 0) {
            if (xSemaphoreTake(drdy_sem, pdMS_TO_TICKS(5000)) != pdTRUE) {
                ESP_LOGW(TAG, "DATA_READY timeout (5s)");
                continue;
            }
        }

        // Drain semaphore lama (jika terlewat)
        while (xSemaphoreTake(drdy_sem, 0) == pdTRUE) { }

        // Double-check level HIGH sebelum baca
        if (gpio_get_level(DRDY_PIN) == 0) {
            ESP_LOGW(TAG, "DATA_READY turun sebelum baca, skip");
            continue;
        }

        frame_t frame;
        esp_err_t ret = spi_read_frame(&frame);
        if (ret == ESP_OK) {
            if (frame_validate_crc(&frame)) {
                frame_count++;
                ESP_LOGI(TAG, "Frame #%lu OK: sync=%02X%02X tb=%u fc=%u trig=%u ack=%u CRC=%04X samples[0]=%u",
                         frame_count, frame.sync0, frame.sync1, frame.timebase,
                         frame.frame_counter, frame.trig_idx, frame.cmd_ack, frame.crc16, frame.samples[0]);
            } else {
                uint8_t* b = (uint8_t*)&frame;
                ESP_LOGE(TAG, "CRC FAIL! sync=%02X%02X (expected sync=AA55)", b[0], b[1]);
                ESP_LOGI(TAG, "RX: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",
                         b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7],
                         b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]);
                ESP_LOGI(TAG, "Last 4: %02X %02X %02X %02X  | expected CRC: %04X",
                         b[1032], b[1033], b[1034], b[1035],
                         crc16_calculate(b, FRAME_SIZE - 2));
            }
        } else {
            ESP_LOGE(TAG, "SPI read error: %s", esp_err_to_name(ret));
        }
    }
}

extern "C" void spi_master_init(void)
{
    spi_bus_init();
    spi_device_init();
    drdy_init();

    xTaskCreatePinnedToCore(spi_task, "spi_task", 4096, NULL, 5, NULL, 0);
}

extern "C" esp_err_t spi_master_send_command(uint8_t cmd, uint16_t arg, uint8_t seq)
{
    return spi_send_command(cmd, arg, seq);
}