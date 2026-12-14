cmake_minimum_required(VERSION 3.16)
project(STM32_Baremetal C ASM)

set(CMAKE_C_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CPU_FLAGS -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb)
set(LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/ld/linker.ld)

add_executable(file.elf
    src/main.c
    src/rcc.c
    src/gpio.c
    src/timer.c
    src/adc_dma.c
    src/spi_slave.c
    src/system_stm32f4xx.c
    src/startup_stm32f401xc.s
)

target_compile_definitions(file.elf PRIVATE
    STM32F401xC
)

target_include_directories(file.elf PRIVATE
    include
    src
    cmsis/core
    cmsis/device
    ../shared
)

target_compile_options(file.elf PRIVATE
    ${CPU_FLAGS}
    -Wall
    -g3
    -Og
    -ffunction-sections
    -fdata-sections
)

target_link_options(file.elf PRIVATE
    ${CPU_FLAGS}
    -T${LINKER_SCRIPT}
    --specs=nano.specs
    --specs=nosys.specs
    -Wl,--gc-sections
    -Wl,-Map=${CMAKE_BINARY_DIR}/file.map
)

add_custom_command(TARGET file.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:file.elf> ${CMAKE_BINARY_DIR}/file.bin
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:file.elf>
)

add_custom_target(flash
    COMMAND openocd
        -f interface/stlink.cfg
        -f target/stm32f4x.cfg
        -c "program $<TARGET_FILE:file.elf> verify reset exit"
    DEPENDS file.elf
    COMMENT "Flashing STM32F401RCT6 via OpenOCD + ST-Link"
)
