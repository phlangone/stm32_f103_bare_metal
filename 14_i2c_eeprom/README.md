# 14 - I2C EEPROM

Example showing how to communicate with an external EEPROM using I2C.

## Concepts

- I2C peripheral configuration
- Memory read/write operations
- Serial bus communication

## Hardware

STM32F103C8T6  
External I2C EEPROM

I2C pins:

SCL  
SDA

## How it works

The firmware sends read and write commands through the I2C bus to store and retrieve data from the EEPROM.