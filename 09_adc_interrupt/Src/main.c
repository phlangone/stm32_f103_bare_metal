/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Prof. Paulo H. Langone
 * @brief          : Utilização do ADC com interrupção EOC para fazer um multímetro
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
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "stm32f103x6.h"

/**
 * Macros para blink (Lógica Invertida PC13 ligado ao catodo)
 */
#define ligaLED() 		GPIOC->ODR &= ~GPIO_ODR_ODR13
#define desligaLED()	GPIOC->ODR |= GPIO_ODR_ODR13

/**
 * Macro para leitura do ADC
 */
#define adcRead() 		ADC1->CR2 |= ADC_CR2_ADON

/**
 * Protótipos de função
 */
void mcu_config(void);
void gpio_config(void);
void osc_init(void);
void usart1_init(void);
void usart1_write_chr(char chr);
void usart1_write_str(char* str);
void adc_init(void);
void delay_ms(uint32_t miliseconds);


/**
 * Variáveis Globais
 */
uint16_t adc;
float voltage;
char buff[50];
bool eoc_flag = false;

/**
 * @brief Vetor de interrupção do ADC1 e ADC2
 */
void ADC1_2_IRQHandler(void)
{
	adc = ADC1->DR;		// Copia os dados para a variável adc
	eoc_flag = true;	// Sinaliza
}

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
		adcRead();

		if(eoc_flag)
		{
			voltage = (float)adc * 3.3 / 4096;

			snprintf(buff, sizeof(buff), "Tensao: %.2f\r\n", voltage);
			usart1_write_str(buff);
		}

		// Outras funcionalidades poderiam ser executadas durante a conversão AD

		delay_ms(500);
	}
}

/**
 * @brief Configuração dos periféricos do MCU
 */
void mcu_config(void)
{
	gpio_config();		// Configuração das GPIOs

	osc_init();			// Configuração do oscilador (CLK)

	usart1_init();		// Inicialização da USART1

	adc_init();			// Inicialização do ADC

	__enable_irq();		// Habilita interrupção global
}

/**
 * @brief Configuração das GPIOs
 */
void gpio_config(void)
{
	/**
	 * Configuração de GPIO para LED Built-In
	 */
	RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;												// Habilita o clock no PORT C
	GPIOC->CRH |= GPIO_CRH_MODE13;													// Seta os bits MODE13[1:0] (Clock de 50Mhz)
	GPIOC->CRH &= ~GPIO_CRH_CNF13;													// Limpa os bits CFN13[1:0] (Push-Pull Output)

	/**
	 * Configuração dos AFIOs para USART1
	 */
	RCC->APB2ENR |= RCC_APB2ENR_USART1EN | RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN; // Habilita CLK para GPIOA, USART1 e Função Alternativa
	GPIOA->CRH |= GPIO_CRH_MODE9_1 | GPIO_CRH_MODE9_0 | GPIO_CRH_CNF9_1;			// PA9 Output 50MHz push-pull
	GPIOA->CRH &= ~(GPIO_CRH_CNF9_0);
	GPIOA->CRH &= ~(GPIO_CRH_MODE10_1 | GPIO_CRH_MODE10_0);							// PA10 Floating input
	GPIOA->CRH |= GPIO_CRH_CNF10_0;

	/**
	 * Configuração das GPIOs para ADC
	 * PA0 - Input Analog
	 */
	RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;												// Habilita o clock no PORTA
	GPIOA->CRL &= ~(GPIO_CRL_MODE0_1 | GPIO_CRL_MODE0_0);							// PA0 Analog Input
	GPIOA->CRL &= ~(GPIO_CRL_CNF0_1 | GPIO_CRL_CNF0_0);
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
 * @brief Configuração do periférico USART1
 */
void usart1_init()
{
	/**
	 * Configuração da USART1
	 * Baud Rate = Fck / (16*USARTDIV) (Consultar tabela 192 do RM)
	 */
	USART1->BRR = (0x1D4C);											// 9600 bps
	USART1->CR1 |= USART_CR1_UE | USART_CR1_TE | USART_CR1_RE; 		// Habilita USART1, TX e RX
}

/**
 * @brief Escreve um caractere no canal serial
 * @param uint8_t chr caractere que será escrito
 */
void usart1_write_chr(char chr)
{
	USART1->DR = chr;						// Carrega o valor no registrador de dados
	while(!(USART1->SR & USART_SR_TXE));	// Aguarda o dado ser transferido para o Shift Register
}

/**
 * @brief Escreve uma string no canal serial
 */
void usart1_write_str(char* str)
{
	while(*str != '\0')						// Enquanto não chegar ao final da string
	{
		usart1_write_chr(*str);				// Escreve o caractere relativo ao endereço da iteração
		str++;								// Incrementa o ponteiro
	}
}

/**
 * @brief Inicialização do ADC
 */
void adc_init(void)
{
	/**
	 * Configurações de CLK do ADC
	 */
	RCC->CFGR |= RCC_CFGR_ADCPRE_DIV6;											// Máx CLK = 14MHz; 72MHz (Fclk) / 6 = 12MHz (OK!)
	RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;											// Habilita CLK no ADC1

	/**
	 * Configura interrupção EOC
	 */
	ADC1->CR1 |= ADC_CR1_EOCIE;													// Habilita interrupção por EOC (End of Conversion)
	NVIC_SetPriority(ADC1_2_IRQn, 2);											// Seta prioridade da interrupção do ADC para o nível 2
	NVIC_EnableIRQ(ADC1_2_IRQn);												// Habilita NVIC (Nested Vectored Interupt Controler) do ADC1

	/**
	 * Tempo de amostragem e wake-up
	 */
	ADC1->SMPR2 &= ~(ADC_SMPR2_SMP0_2 | ADC_SMPR2_SMP0_1 | ADC_SMPR2_SMP0_0);	// Ajusta tempo de amostragem para 1.5 ciclos
	ADC1->CR2 |= ADC_CR2_ADON;													// Acorda o ADC1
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
