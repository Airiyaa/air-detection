# STM32 DHT11 USART Demo

This project reads temperature and humidity from the onboard DHT11 sensor on the green STM32 board, then prints the result through USART1.

## Hardware

- MCU: STM32F103RCT6
- Sensor: onboard DHT11
- DHT11 DATA: PB9
- Serial output: USART1
  - TXD1: PA9
  - RXD1: PA10
- Baud rate: 115200, 8 data bits, no parity, 1 stop bit

The DHT11 pin mapping was checked from `STM32开发板.PDF`: net `DHT11` connects to U9 pin 62, which is PB9 on STM32F103RCT6.

## Project Layout

```text
MDK-ARM/
  Project.uvprojx          Keil MDK project
User/
  main.c                   Main loop: read DHT11 and print through USART1
  dht11.c/.h               DHT11 driver, DATA = PB9
  bsp_usart.c/.h           USART1 print and UART4 helper functions
  stm32f10x_*.c/.h         Interrupt/config/system files
Libraries/
  CMSIS/                   Minimal CMSIS files used by the project
  STM32F10x_StdPeriph...   Minimal STM32 standard peripheral library files
bin/
  STM3210E-EVAL.hex        Built hex from the verified local build
docs/
  serial-test-output.txt   Example serial output
```

## Build

1. Open `MDK-ARM/Project.uvprojx` in Keil MDK 5.
2. Select target `STM3210E-EVAL`.
3. Build the project.

Verified local build result:

```text
0 Error(s), 0 Warning(s)
Program Size: Code=4730 RO-data=358 RW-data=4 ZI-data=1100
FromELF: creating hex file...
```

## Run

1. Download the program to the green STM32 board.
2. Open a serial assistant on USART1 with `115200 8N1`.
3. Reset the board.

Expected output:

```text
STM32 DHT11 Ready
DHT11 T:26C H:55%
DHT11 T:26C H:56%
```

If the serial output shows `DHT11 timeout error`, check whether the board's DHT11 data net is really connected to PB9 and whether the sensor is powered.

