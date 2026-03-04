# 02 - GPIO Read

Example demonstrating how to read a digital input pin.

## Concepts

- GPIO input configuration
- Reading digital signals
- Polling inputs

## Hardware

Microcontroller: STM32F103C8T6

A push button or digital signal connected to a GPIO input pin.

## How it works

The firmware configures a GPIO pin as input and continuously reads its state. The read value can be used to control other peripherals or logic in the application.