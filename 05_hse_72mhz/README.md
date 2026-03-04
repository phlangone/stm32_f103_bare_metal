# 05 - System Clock Configuration (HSE 72 MHz)

Example showing how to configure the STM32 system clock using the external oscillator.

## Concepts

- RCC configuration
- PLL setup
- System clock initialization

## Hardware

STM32F103C8T6 microcontroller.

External high-speed crystal oscillator (HSE).

## How it works

The firmware configures the RCC registers to enable the external oscillator and configure the PLL so that the system runs at 72 MHz.