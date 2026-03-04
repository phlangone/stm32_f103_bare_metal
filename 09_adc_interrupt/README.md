# 09 - ADC with Interrupt

Demonstrates analog-to-digital conversion using interrupts.

## Concepts

- ADC conversion interrupt
- NVIC configuration
- Event-driven firmware

## Hardware

STM32F103C8T6

Analog signal connected to an ADC channel.

## How it works

When the ADC conversion completes, an interrupt is generated and the firmware processes the result inside the interrupt handler.