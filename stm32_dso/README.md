## STM32F401RCT6 Bare-Metal Boilerplate

Minimalist bare-metal C project template for **STM32F401RCT6** using CMSIS and CMake (no HAL/LL).

## Project Structure

```text
.
├── cmsis
│   ├── core
│   └── device
├── include
├── ld
├── src
│   ├── main.c
│   ├── startup_stm32f401xc.s
│   └── system_stm32f4xx.c
├── arm-toolchain.cmake
├── CMakeLists.txt
└── README.md
```

## Prerequisites

* `arm-none-eabi-gcc` & `arm-none-eabi-newlib`
* `cmake` (3.15+)
* Flashing tool (`stlink` / `openocd`)

## Build & Flash

```bash
# Configure and build
cmake -B build -DCMAKE_TOOLCHAIN_FILE=arm-toolchain.cmake
cmake --build build

# Flash to MCU
cmake --build build --target flash
```

## Credits

* CMSIS headers and startup files provided by **ARM** and **STMicroelectronics**.

