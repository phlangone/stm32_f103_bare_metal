/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Prof. Paulo H. Langone
 * @brief          : Set/Reset LED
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
 * Macros para blink com SET/RESET (Lógica 0)
 */
#define ligaLED()		GPIOC->BSRR |= GPIO_BSRR_BR13
#define desligaLED()	GPIOC->BSRR |= GPIO_BSRR_BS13

/**
 * Macros auxiliares para os botões
 */
#define BTN_SET_PRESSED 	!(GPIOB->IDR & GPIO_IDR_IDR0)
#define BTN_RST_PRESSED 	!(GPIOB->IDR & GPIO_IDR_IDR1)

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
		if(BTN_SET_PRESSED)
		{
			ligaLED();
		}
		else if(BTN_RST_PRESSED)
		{
			desligaLED();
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
	 * Configura PB0 e PB1 como input High Z
	 * MODE1 / MODE 0 			---> 00
	 * CFN1[1:0] / CFN0 [1:0] 	---> 01
	 */
	GPIOB->CRL &= ~(GPIO_CRL_MODE1 | GPIO_CRL_MODE0);	// Limpa os bits MODE0[1:0] e MODE1[1:0] (Input mode)
	GPIOB->CRL |= (GPIO_CRL_CNF1_0 | GPIO_CRL_CNF0_0);	// Seta os bit CFN0[0] e CFN1[0]
	GPIOB->CRL &= ~(GPIO_CRL_CNF1_1 | GPIO_CRL_CNF0_1);	// Limpa os bit CFN0[1] e CFN1[1]

	/**
	 * Configura PC13 como output push-pull 50MHz
	 */
	RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;						// Habilita o clock no PORT C
	GPIOC->CRH |= GPIO_CRH_MODE13;							// Seta os bits MODE13[1:0] (Output mode, 50MHz)
	GPIOC->CRH &= ~GPIO_CRH_CNF13;							// Limpa os bits CFN13[1:0] (Push-Pull Output)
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
