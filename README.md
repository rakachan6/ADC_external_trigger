# ADC_external_trigger

Firmware for the STM32F411CEU6 that samples two 12-bit ADC channels on a TIM3 trigger, stores the samples via DMA, and reports them over USART1.

## How it works

1. Each TIM3 update event generates an internal `TRGO` signal that triggers ADC1.
2. ADC1 samples `IN0` and `IN1` in sequence. DMA (`DMA2_Stream0`) writes the pair to a circular buffer holding two 16-bit values.
3. When DMA finishes transferring the pair, `HAL_ADC_ConvCpltCallback` increments an event counter. The main loop detects the change, copies the samples, and starts an interrupt-driven USART1 transfer.

With a 25 MHz HSE, TIM3 runs at 100 MHz. The prescaler (`PSC = 9999`) and auto-reload value (`ARR = 4999`) give a trigger rate of `100,000,000 / (10,000 × 5,000) = 2 Hz`, or one sample pair every 500 ms.

## Wiring and serial output

| STM32 pin | Function | Connection |
| --- | --- | --- |
| `PA0` | ADC1_IN0 | First analog signal |
| `PA1` | ADC1_IN1 | Second analog signal |
| `PA9` | USART1_TX | RX on a 3.3 V logic USB-to-UART adapter |
| `PA13` | SWDIO | ST-Link SWDIO |
| `PA14` | SWCLK | ST-Link SWCLK |
| `GND` | Common ground | Grounds of the signal sources, USB-to-UART adapter, and ST-Link |

Open the USB-to-UART serial port at **115200 baud, 8N1, with flow control disabled**. The output shows both raw ADC readings and the lost-block counter.

```text
ADC data1 = 1024
ADC data2 = 2048
Lost block = 0
```

The ADC readings range from 0 to 4095. The firmware increments `Lost block` if a new DMA completion occurs while it copies the samples, if USART1 is busy, or if the UART transfer fails to start.

## Build

Install CMake 3.22 or later, Ninja, and the GNU Arm Embedded Toolchain (`arm-none-eabi-gcc` and `arm-none-eabi-g++`). Make sure they are on `PATH`. To edit the peripheral configuration, open [ADC_external_trigger.ioc](ADC_external_trigger.ioc) in STM32CubeMX.

Run these commands from the project root.

```sh
cmake --preset Debug
cmake --build --preset Debug
```

The Debug build produces `build/Debug/ADC_external_trigger.elf`. Use the `Release` preset in both commands to build `build/Release/ADC_external_trigger.elf`.

## Flash and debug

Connect the ST-Link over SWD and power the board. With OpenOCD installed, run this command from the project root.

```sh
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
  -c "program build/Debug/ADC_external_trigger.elf verify reset exit"
```

For VS Code debugging, install **Cortex-Debug** and make sure `openocd` and `arm-none-eabi-gdb` are on `PATH`. With the local VS Code configuration, `Ctrl+Shift+B` builds the Debug preset and `F5` launches **STM32F411 (ST-Link, OpenOCD)** and stops at `main`.

Git ignores `.vscode/` and `debug/`. In a fresh clone, use the build commands in VS Code's integrated terminal and configure Cortex-Debug with the Debug ELF and the OpenOCD configuration files shown above.

## Project structure

| Path | Contents |
| --- | --- |
| [`App/App/App.c`](App/App/App.c) | ADC and DMA setup at runtime, TIM3 startup, sample processing, and USART1 output |
| [`App/ADC/ADC.c`](App/ADC/ADC.c) | ADC conversion completion callback |
| [`Core/`](Core/) | STM32CubeMX-generated peripheral initialization and interrupt handlers |
| [`Drivers/`](Drivers/) | STM32 HAL and CMSIS |
| [`libs/printf/`](libs/printf/) | Formatting library used for USART1 output |
| [`CMakePresets.json`](CMakePresets.json) | Debug and Release build presets |
