/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Prof. Paulo H. Langone
 * @brief          : LED toggle with button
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
 * Macros auxiliares
 */
#define BTN_PRESSED !(GPIOB->IDR & GPIO_IDR_IDR0)
#define BTN_RELEASED (GPIOB->IDR | GPIO_IDR_IDR0)

/**
 * Protótipos de função
 */
void mcu_config(void);
void delay_ms(uint32_t miliseconds);


/**
 * Função principal;
 */
int main(void)
{
	mcu_config();

	uint8_t aux = 0;

    /* Loop forever */
	for(;;)
	{
		if(BTN_PRESSED && aux == 0)
		{
			delay_ms(80);

			if(BTN_PRESSED)
			{
				GPIOC->ODR ^= GPIO_ODR_ODR13;
				aux = 1;
			}

		}

		if(BTN_RELEASED && aux == 1)
		{
			aux = 0;
		}
	}
}

/**
 * Configuração dos periféricos do MCU
 */
void mcu_config(void)
{
	RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;						// Habilita o clock no PORT B

	/**
	 * Configura PB0 como input High Z
	 * MODE 0 		---> 00
	 * CFN0 [1:0] 	---> 01
	 */
	GPIOB->CRL &= ~GPIO_CRL_MODE0;	// Limpa os bits MODE0[1:0] (Input mode)
	GPIOB->CRL |= GPIO_CRL_CNF0_0;	// Seta o bit CFN0[0]
	GPIOB->CRL &= ~GPIO_CRL_CNF0_1;	// Limpa o bit CFN0[1]

	/**
	 * Configura PC13 como output push-pull 50MHz
	 */
	RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;	// Habilita o clock no PORT C
	GPIOC->CRH |= GPIO_CRH_MODE13;		// Seta os bits MODE13[1:0] (Output mode, 50MHz)
	GPIOC->CRH &= ~GPIO_CRH_CNF13;		// Limpa os bits CFN13[1:0] (Push-Pull Output)
}

/**
 * Rotina de delay com base em milisegundos
 */
void delay_ms(uint32_t miliseconds)
{
	uint32_t Ticks = miliseconds;

	Ticks *= 1000;
	SysTick->LOAD = Ticks;
	SysTick->VAL = 0;
	SysTick->CTRL = SysTick_CTRL_ENABLE_Msk;

	while(!(SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk));
	SysTick->CTRL = 0;
}
