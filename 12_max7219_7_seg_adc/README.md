# 12 - MAX7219 Display with ADC

Displays ADC measurement values on a 7-segment display controlled by MAX7219.

## Concepts

- ADC data acquisition
- SPI communication
- Display output

## Hardware

STM32F103C8T6  
MAX7219  
7-segment display  
Analog sensor

## How it works

The firmware reads an analog value using the ADC and sends the result to the MAX7219 driver to be displayed.