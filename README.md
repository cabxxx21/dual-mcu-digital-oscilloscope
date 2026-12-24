# Dual-MCU Digital Storage Oscilloscope

## Project Structure

```text
dso/
├── esp32_dso/
│   ├── main/
│   │   ├── CMakeLists.txt
│   │   ├── main.c
│   │   ├── protocol.h
│   │   └── spi_master.cpp
│   ├── CMakeLists.txt
│   ├── sdkconfig
│   └── build/
│
├── stm32_dso/
│   ├── cmsis/
│   │   ├── core/
│   │   └── device/
│   ├── include/
│   │   ├── adc_dma.h
│   │   ├── gpio.h
│   │   ├── rcc.h
│   │   ├── spi_slave.h
│   │   └── timer.h
│   ├── ld/
│   │   └── linker.ld
│   ├── src/
│   │   ├── adc_dma.c
│   │   ├── gpio.c
│   │   ├── main.c
│   │   ├── rcc.c
│   │   ├── spi_slave.c
│   │   ├── startup_stm32f401xc.s
│   │   ├── system_stm32f4xx.c
│   │   └── timer.c
│   ├── arm-toolchain.cmake
│   ├── CMakeLists.txt
│   └── build/
│
├── shared/
│   └── protocol.h
│
├── oc/
│   ├── dbg.cfg
│   ├── dso_prompt_revisi2.txt
│   ├── esp_phase_now.md
│   ├── flash_log.txt
│   └── stm_phase_now.md
│
└── README.md
```
