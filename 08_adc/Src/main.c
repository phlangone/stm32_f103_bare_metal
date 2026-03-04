/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Prof. Paulo H. Langone
 * @brief          : Utilização do conversor AD
 ******************************************************************************
 */
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include "stm32f103x6.h"

/**
 * Macros para blink (Lógica Invertida PC13 ligado ao catodo)
 */
#define ligaLED() 		GPIOC->ODR &= ~GPIO_ODR_ODR13
#define desligaLED()	GPIOC->ODR |= GPIO_ODR_ODR13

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
uint16_t adc_read(void);
void delay_ms(uint32_t miliseconds);


/**
 * Variáveis Globais
 */
uint16_t adc;
char buff[50];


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
		adc = adc_read();
		snprintf(buff, sizeof(buff), "Leitura do ADC1: %d\r\n", adc);
		usart1_write_str(buff);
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
	RCC->CFGR |= RCC_CFGR_ADCPRE_DIV6;		// Máx CLK = 14MHz; 72MHz (Fclk) / 6 = 12MHz (OK!)
	RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;		// Habilita CLK no ADC1

	/**
	 * Tempo de amostragem
	 * Tconv (1.17us para 72MHz)
	 * Tconv = Tempo de amostragem + 12.5 ciclos de clock do ADC (12.5 * 1/12000000 = 1.05us)
	 * Ou seja, para um ADCCLK de 12MHz, o tempo de amostragem deve ser de 0.12us
	 * Ciclos de amostragem = Tempo de amostragem / Tempo de 1 ciclo
	 * Ciclos de amostragem = 0.12us / 0.083us = 1,44 (aprox 1.5)
	 */
	ADC1->SMPR2 &= ~(ADC_SMPR2_SMP0_2 | ADC_SMPR2_SMP0_1 | ADC_SMPR2_SMP0_0);	// Ajusta tempo de amostragem para 1.5 ciclos
	ADC1->CR2 |= ADC_CR2_ADON;													// Acorda o ADC1
}

/**
 * @brief Realiza a leitura do canal 0 do ADC1
 */
uint16_t adc_read(void)
{
	uint16_t adc;
	ADC1->CR2 |= ADC_CR2_ADON;
	while(!(ADC1->SR & ADC_SR_EOC));
	return adc = ADC1->DR;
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
