# 07 - USART1 with Interrupts

Example demonstrating UART communication using interrupts.

## Concepts

- NVIC configuration
- Interrupt-driven communication
- USART RX interrupt

## Hardware

STM32F103C8T6

USART1 connected to a serial terminal.

## How it works

Incoming data triggers a USART interrupt, allowing the firmware to process received characters without continuous polling.