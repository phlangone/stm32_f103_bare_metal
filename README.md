# STM32 Bare-Metal Examples

Collection of embedded firmware examples developed for the **STM32F103C8T6** microcontroller using **bare-metal programming in C**.

The purpose of this repository is to explore low-level microcontroller programming concepts such as GPIO manipulation, clock configuration, interrupt handling and communication protocols without relying on high-level frameworks.

Each project focuses on a specific peripheral or embedded systems concept.

---

# Hardware Platform

Microcontroller: **STM32F103C8T6 (ARM Cortex-M3)**  
Typical board: **Blue Pill**

External modules used in some examples:

- MAX7219 LED driver
- 7-segment displays
- LED matrix
- I2C EEPROM
- DS18B20 temperature sensor

---

# Development Environment

- STM32CubeIDE
- GNU Arm Embedded Toolchain
- ST-Link debugger

Language: **C**

Programming style: **Bare-metal register-level programming**

---

# Project List

| Project | Description |
|-------|-------------|
| 01_blink | Basic LED blinking using GPIO |
| 02_gpio_read | Reading a digital input pin |
| 03_gpio_read_sr | Reading GPIO using status registers |
| 04_port | Manipulating an entire GPIO port |
| 05_hse_72mhz | System clock configuration using external oscillator |
| 06_usart1 | Serial communication using USART1 |
| 07_usart1_interrupt | UART communication using interrupts |
| 08_adc | Basic analog-to-digital conversion |
| 09_adc_interrupt | ADC sampling using interrupts |
| 10_spi | SPI communication example |
| 11_max7219_7_seg | Driving a 7-segment display using MAX7219 |
| 12_max7219_7_seg_adc | Displaying ADC readings on a 7-segment display |
| 13_max7219_matrix | Controlling an LED matrix using MAX7219 |
| 14_i2c_eeprom | Interfacing with an external EEPROM over I2C |
| 15_ds18b20 | Reading temperature from DS18B20 using OneWire |

---

# Repository Structure
```text
project/
├── Inc/                 # Header files
├── Src/                 # Main firmware source files
├── Startup/             # Startup code and interrupt vector table
└── STM32F103C8TX_FLASH.ld   # Linker script
```

# Learning Objectives

This repository demonstrates practical use of:

- GPIO configuration
- Register-level programming
- System clock configuration
- Interrupt handling
- UART communication
- SPI communication
- I2C communication
- ADC sampling
- Sensor interfacing
- External driver IC integration

---

# Author

Paulo Henrique Langone  
Embedded Systems / Industrial Electronics

---

# Credits
Based on STM32 Bare Metal Course from WRkits and Daniel Quispe.
