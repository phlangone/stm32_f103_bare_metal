/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Prof. Paulo H. Langone
 * @brief          : Escrita em PORT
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
void delay_ms(uint32_t miliseconds);


/**
 * Função principal;
 */
int main(void)
{
	mcu_config();

    /* Loop forever */
	for(;;)
	{
		/**
		 * Alterna o PORT entre 0x55 e 0xaa
		 */
		GPIOA->ODR = (GPIOA->IDR & 0x0000ff00) | 0x0055;
		delay_ms(500);
		GPIOA->ODR = (GPIOA->IDR & 0x0000ff00) | 0x00aa;
		delay_ms(500);
	}
}

/**
 * Configuração dos periféricos do MCU
 */
void mcu_config(void)
{
	AFIO->MAPR |= AFIO_MAPR_SWJ_CFG_JTAGDISABLE;	// Desabilita JTAG

	RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;				// Habilita o clock no PORT A
	GPIOA->CRL = 0x33333333;						// PORTA Output 50MHz push-pull (CNFx[1:0] = 00 / MODEx[1:0} = 11)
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
