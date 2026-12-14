// main.c — entry point ESP32 (C)
// Calls C++ spi_master_init via extern "C"

#include <stdio.h>

extern void spi_master_init(void);

void app_main(void)
{
    printf("DSO ESP32 starting...\n");
    spi_master_init();
    printf("spi_master_init done, spi_task running on core 0\n");
}