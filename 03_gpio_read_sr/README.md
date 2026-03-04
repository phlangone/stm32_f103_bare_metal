# 03 - GPIO Read using Status Register

Demonstrates reading GPIO input values directly from the port status register.

## Concepts

- Direct register access
- GPIO input data register (IDR)
- Low-level hardware interaction

## Hardware

STM32F103C8T6 microcontroller.

## How it works

The program accesses the GPIO input data register directly to determine the state of an input pin, illustrating register-level interaction with the hardware.