/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Prof. Paulo H. Langone
 * @brief          : Utilização da USART1 com recebimento por interrupção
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
#include <string.h>
#include <stdio.h>

#include "stm32f103x6.h"

/**
 * Macros para blink (Lógica Invertida PC13 ligado ao catodo)
 */
#define ligaLED() 		GPIOC->ODR &= ~GPIO_ODR_ODR13
#define desligaLED()	GPIOC->ODR |= GPIO_ODR_ODR13

/**
 * Tamanho máximo do buffer RX
 */
#define USART1_BUFF_SIZE 255

/**
 * Protótipos de função
 */
void mcu_config(void);
void osc_init(void);
void usart1_init(void);
void usart1_write_chr(char chr);
void usart1_write_str(char* str);
uint8_t usart1_read_str(char* rcv_buff);
void usart1_rx_handler(char* rx_buff, uint16_t buff_size);
void delay_ms(uint32_t miliseconds);

/**
 * Estrutura de recebimento de dados pela USART
 */
typedef struct{
	char rx_buff[USART1_BUFF_SIZE];			// Buffer de recepção
	uint16_t rx_index;						// Indíce do buffer
	void (*rx_callback)(char*, uint16_t);	// Ponteiro para função de callback
}usart_context;

/**
 * Variáveis Globais
 */
usart_context usart1_ctx;

/**
 * Vetor de interrupção da USART1
 */
void USART1_IRQHandler(void)
{
	if(USART1->SR & USART_SR_RXNE)									// Verifica se algum dado foi recebido pela USART1
	{
		char data = USART1->DR;										// Armazena o dado em data

		if(usart1_ctx.rx_index < USART1_BUFF_SIZE - 1)				// Verifica se o buffer não está cheio
		{
			if(data == '\n' || data == '\r')						// Verifica se há caractere de controle
			{
				usart1_ctx.rx_buff[usart1_ctx.rx_index] = '\0';		// Se há, insere o caractere de terminação da string

				if(usart1_ctx.rx_callback != NULL)					// Verifica se a função de callback foi instanciada
				{
					usart1_ctx.rx_callback(usart1_ctx.rx_buff,		// Se sim, chama a função de callback
										   usart1_ctx.rx_index);
				}

				usart1_ctx.rx_index = 0;							// Zera o índice do buffer, para permitir a próxima leitura
			}
			else
			{
				usart1_ctx.rx_buff[usart1_ctx.rx_index++] = data;	// Senão, carrega o valor de data para o buffer e incrementa o índice
			}
		}
	}
	else
	{
		usart1_ctx.rx_index = 0;									// Zera o índice do buffer, para permitir a próxima leitura
	}
}

/**
 * Função principal;
 */
int main(void)
{
	// Configuração de hardware
	mcu_config();

	// Hello World
	usart1_write_str("Hello World!\r\n");

    /* Loop forever */
	for(;;)
	{
	}
}

/**
 * @brief Configuração dos periféricos do MCU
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

	/**
	 * USART1 config
	 */
	usart1_init();

	/**
	 * Habilita interrupção global
	 */
	__enable_irq();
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
	 * Configuração dos AFIOs
	 */
	// Habilita CLK para GPIOA, USART1 e Função Alternativa
	RCC->APB2ENR |= RCC_APB2ENR_USART1EN | RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN;
	// PA9 Output 50MHz push-pull
	GPIOA->CRH |= GPIO_CRH_MODE9_1 | GPIO_CRH_MODE9_0 | GPIO_CRH_CNF9_1;
	GPIOA->CRH &= ~(GPIO_CRH_CNF9_0);
	// PA10 Floating input
	GPIOA->CRH &= ~(GPIO_CRH_MODE10_1 | GPIO_CRH_MODE10_0);
	GPIOA->CRH |= GPIO_CRH_CNF10_0;

	/**
	 * Configuração da USART1
	 * Baud Rate = Fck / (16*USARTDIV) (Consultar tabela 192 do RM)
	 */
	USART1->BRR = (0x1D4C);											// 9600 bps
	USART1->CR1 |= USART_CR1_UE | USART_CR1_TE | USART_CR1_RE; 		// Habilita USART1, TX e RX

	/**
	 * Configura interrupção da USART1
	 */
	USART1->CR1 |= USART_CR1_RXNEIE;								// Habilita interrupção na recepção
	NVIC_SetPriority(USART1_IRQn, 1);								// Seta prioridade da interrupção da USART para o nível 1
	NVIC_EnableIRQ(USART1_IRQn);									// Habilita NVIC (Nested Vectored Interupt Controler) da USART1

	/**
	 * Configura estrutura de recebimento de dados
	 */
	usart1_ctx.rx_index = 0;										// Inicia índice do buffer RX
	usart1_ctx.rx_callback = usart1_rx_handler;						// Informa a função de callback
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
 * Função de callback para recebimento de dados pela USART1
 */
void usart1_rx_handler(char* rx_buff, uint16_t buff_size)
{
	if(buff_size > 1)																// Verifica se o buffer tem ao menos 2 caracteres
	{
		if(strncmp(rx_buff, "ligar", strlen("ligar")) == 0)							// Comparação com o comando ligar
		{
			ligaLED();																// Liga o LED PC13
			usart1_write_str("LED Ligado!\r\n");									// Depuração
		}
		else if(strncmp(rx_buff, "desligar", strlen("desligar")) == 0)				// Comparação com o comando desligar
		{
			desligaLED();															// Desliga LED
			usart1_write_str("LED desligado!\r\n");									// Depuração
		}
		else																		// Se não houver um comando reconhecido
		{
			char err[255];
			snprintf(err, sizeof(err), "Comando %s nao reconhecido\r\n", rx_buff);	// Imprime aviso de erro
			usart1_write_str(err);
		}
	}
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
