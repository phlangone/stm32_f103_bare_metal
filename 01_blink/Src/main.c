/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Prof. Paulo H. Langone
 * @brief          : Blink PC13
 ******************************************************************************
 */

#include "stm32f103x6.h"

/**
 * Macros para blink (Lógica Invertida PC13 ligado ao catodo)
 */
#define ligaLED() 		GPIOC->ODR &= ~GPIO_ODR_ODR13
#define desligaLED()	GPIOC->ODR |= GPIO_ODR_ODR13

/**
 * Macros para blink com SET/RESET (Lógica Invertida PC13 ligado ao catodo)
 */
#define setLigaLED()		GPIOC->BSRR |= GPIO_BSRR_BR13
#define resetLigaLED()		GPIOC->BSRR |= GPIO_BSRR_BS13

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
		 * Bit mask
		 */
//		GPIOC->ODR |= GPIO_ODR_ODR13;
//		delay_ms(1000);
//		GPIOC->ODR &= ~GPIO_ODR_ODR13;
//		delay_ms(1000);

		/**
		 * Lógica XOR
		 */
		GPIOC->ODR ^= GPIO_ODR_ODR13;
		delay_ms(100);

		/**
		 * Utilizando macros
		 */
//		ligaLED();
//		delay_ms(1000);
//		desligaLED();
//		delay_ms(1000);

//		setLigaLED();
//		delay_ms(1000);
//		resetLigaLED();
//		delay_ms(1000);
	}
}

/**
 * Configuração dos periféricos do MCU
 */
void mcu_config(void)
{
	RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;	// Habilita o clock no PORT C
	GPIOC->CRH |= GPIO_CRH_MODE13;		// Seta os bits MODE13[1:0] (Clock de 50Mhz)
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
