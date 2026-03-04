/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Prof. Paulo H. Langone
 * @brief          : SPI raw
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2024 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */

#include "stm32f103x6.h"

/**
 * Macros para habilitar/desabilitar CS (Lógica 0)
 */
#define slaveEnable()	GPIOA->BSRR |= GPIO_BSRR_BR4	// PA4 = 0
#define slaveDisable()	GPIOC->BSRR |= GPIO_BSRR_BS4	// PA4 = 1

/**
 * Protótipos de função
 */
void mcu_config(void);
void gpio_config(void);
void osc_init(void);
void spi1_init(void);
void spi1_write(uint8_t);
void delay_ms(uint32_t);

/**
 * Função principal;
 */
int main(void)
{
	// Configuração de hardware
	mcu_config();

    /* Loop forever */
	for(;;)
	{
		for(uint8_t c = 'A'; c <= 'Z'; c++)
		{
			slaveEnable();
			spi1_write(c);
			slaveDisable();
		}
	}
}

/**
 * @brief Configuração dos periféricos do MCU
 */
void mcu_config(void)
{
	gpio_config();		// Configuração das GPIOs

	osc_init();			// Configuração do oscilador (CLK)

	spi1_init();		// Inicializa perfiférico SPI
}

/**
 * @brief Configuração das GPIOs
 */
void gpio_config(void)
{
	/**
	 * Configuração dos AFIOs para SPI
	 */
	RCC->APB2ENR |= (RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN);	// Habilita o clock do PORTA
	GPIOA->CRL = 0xb4b34444;									// PA7(MOSI) PA6(MISO) PA5(SCLK) PA4(NSS)
	slaveDisable();												// Desabilita slave
}

/**
 * @brief Configuração de clock
 */
void osc_init(void)
{
	/**
	 * Configuração do oscilador
	 */
	RCC->CR |= RCC_CR_HSEON;									// Liga o oscilador HSE - 8MHz
	while(!(RCC->CR & RCC_CR_HSERDY));							// Aguarda a estabilização do HSE
	RCC->CFGR = (RCC->CFGR & ~(RCC_CFGR_SW)) | RCC_CFGR_SW_HSE;	// Remove config anterior e seta SYSCLK para HSE

	/**
	 * Configuração do barramento AHB
	 */
	RCC->CFGR &= ~(RCC_CFGR_HPRE);								// Remove config. anteior do AHB prescaler
	RCC->CFGR |= RCC_CFGR_HPRE_DIV1;							// Define prescaler do AHB para 1

	/**
	 * Configuração do barramento APB1
	 */
	RCC->CFGR &= ~(RCC_CFGR_PPRE1);								// Remove config. anteior do APB1 prescaler
	RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;							// Define prescaler do APB1 para 2

	/**
	 * Configuração do barramento APB2
	 */
	RCC->CFGR &= ~(RCC_CFGR_PPRE2);								// Remove config. anteior do APB2 prescaler
	RCC->CFGR |= RCC_CFGR_PPRE2_DIV1;							// Define prescaler do APB2 para 1

	/**
	 * Configuração do Wait State da Flash
	 */
	FLASH->ACR &= ~(FLASH_ACR_LATENCY);							// Remove config. anteior Wait State
	FLASH->ACR |= FLASH_ACR_LATENCY_2;							// Define latencia da Flash para 2 Wait State

	/**
	 * Configuração do PLL
	 */
	RCC->CFGR &= ~(RCC_CFGR_PLLMULL);							// Remove config. anterior
	RCC->CFGR |= RCC_CFGR_PLLMULL9;								// Define PLL x9 (72MHz)
	RCC->CFGR |= RCC_CFGR_PLLSRC;								// Define HSE como fonte de clock para o PLL
	RCC->CFGR &= ~(RCC_CFGR_PLLXTPRE);							// Remove config. anterior
	RCC->CFGR |= RCC_CFGR_PLLXTPRE_HSE;							// Sem divisão do HSE
	RCC->CR |= RCC_CR_PLLON;									// Liga o PLL CLK
	while(!(RCC->CR & RCC_CR_PLLRDY));							// Aguarda a estabilização do PLL CLK
	RCC->CFGR = (RCC->CFGR & ~(RCC_CFGR_SW)) | RCC_CFGR_SW_PLL;	// Remove config anterior e seta SYSCLK para PLL
}

/**
 * @brief Inicialização do periférico SPI
 */
void spi1_init(void)
{
	RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;		// Habilita o clock do periférico SPI
	SPI1->CR1 = 0x37c;						// CPOL e CPHA = 0; MSTR = 1; BR = 3; SPE = 1; LSB = 0; SSI e SSM = 1;
	(void)SPI1->SR;							// Limpa o status realizando uma leitura
}

/**
 * @brief Escreve um dado no barramento SPI, de maneira unidirecional
 * @param uint8_t data dado que será escrito
 */
void spi1_write(uint8_t data)
{
	while(!(SPI1->SR & SPI_SR_TXE));		// Aguarda o buffer TX estar livre
	SPI1->DR = data;							// Escreve o dado no buffer TX
	while(!(SPI1->SR & SPI_SR_TXE));		// Aguarda o dado sair do buffer TX

	while(!(SPI1->SR & SPI_SR_BSY));		// Aguarda o fim da transmissão (BUSY = 1);
	(void) SPI1->DR;						// Limpa o flag OVR, pelo fato de não estar lendo MISO
	(void) SPI1->SR;
}

/**
 * @brief Rotina de delay com base em milisegundos
 * @param uint32_t miliseconds Tempo em milisegundos
 */
void delay_ms(uint32_t miliseconds)
{
	uint32_t Ticks = miliseconds;

	Ticks *= (9 * 1000);					// Ajuste (8MHz -> 72Mhz), ajuste de 9x
	SysTick->LOAD = Ticks;
	SysTick->VAL = 0;
	SysTick->CTRL = SysTick_CTRL_ENABLE_Msk;

	while(!(SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk));
	SysTick->CTRL = 0;
}
