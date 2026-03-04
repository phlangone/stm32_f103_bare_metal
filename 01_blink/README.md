# 01 - Blink

Basic LED blinking example using the STM32F103C8T6 microcontroller.

## Concepts

- GPIO configuration
- Digital output control
- Basic firmware structure

## Hardware

Microcontroller: STM32F103C8T6 (Blue Pill)

A LED is connected to a GPIO output pin.

## How it works

The firmware configures a GPIO pin as output and periodically toggles its state using a software delay loop, producing a blinking LED.

## Files

- `Src/main.c` – application entry point
- `Inc/` – header files
- `Startup/` – startup code and vector table