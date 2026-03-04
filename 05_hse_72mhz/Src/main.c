/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Prof. Paulo H. Langone
 * @brief          : Configuração para oscilador de alta com PLL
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
 * Protótipos de função
 */
void mcu_config(void);
void osc_init(void);
void delay_ms(uint32_t miliseconds);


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
		/**
		 * Blink PC13
		 */
		GPIOC->ODR ^= GPIO_ODR_ODR13;
		delay_ms(1000);
	}
}

/**
 * Configuração dos periféricos do MCU
 */
void mcu_config(void)
{

	// Inicia configuração do oscilador
	osc_init();

	/**
	 * Configuração de GPIO
	 */
	RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;	// Habilita o clock no PORT C
	GPIOC->CRH |= GPIO_CRH_MODE13;		// Seta os bits MODE13[1:0] (Clock de 50Mhz)
	GPIOC->CRH &= ~GPIO_CRH_CNF13;		// Limpa os bits CFN13[1:0] (Push-Pull Output)
}

/**
 * Configuração de clock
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
 * Rotina de delay com base em milisegundos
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
