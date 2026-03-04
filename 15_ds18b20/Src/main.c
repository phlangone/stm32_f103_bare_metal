/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Prof. Paulo H. Langone
 * @brief          : Utilização da USART1 com recebimento por interrupção
 ******************************************************************************
 */
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>

#include "stm32f103x6.h"

/**
 * Macros auxiliares
 */
#define DS18B20_DDR_OUT GPIOB->CRL |= (GPIO_CRL_MODE0_1 | GPIO_CRL_MODE0_0)
#define DS18B20_DDR_IN	GPIOB->CRL &= ~(GPIO_CRL_MODE0_1 | GPIO_CRL_MODE0_0)
#define DS18B20_HIGH	GPIOB->ODR |= GPIO_ODR_ODR0
#define DS18B20_LOW		GPIOB->ODR &= ~GPIO_ODR_ODR0

/**
 * Comandos DS18B20
 */
#define SEARCH_ROM 		0xF0
#define READ_ROM 		0x33
#define MATCH_ROM 		0x55
#define SKIP_ROM 		0xCC
#define ALARM_SEARCH 	0xEC

#define CONVERT_T 		0x44
#define W_SCRACTHPAD 	0x4E
#define R_SCRACTHPAD 	0xBE
#define C_SCRACTHPAD 	0x48
#define RECALL_EE 		0xB8
#define R_PWRSPLY 		0xB4

/**
 * Tamanho máximo do buffer RX
 */
#define USART1_BUFF_SIZE 255

/**
 * Protótipos de função
 */
void mcu_config(void);
void osc_init(void);
bool ds18b20_init_com(void);
void ds18b20_config(void);
void ds18b20_write(uint8_t data);
uint8_t ds18b20_read(void);
uint16_t ds18b20_read_temp(void);
void usart1_init(void);
void usart1_write_chr(char chr);
void usart1_write_str(char* str);
void delay_ms(uint32_t miliseconds);
void delay_us(uint32_t microseconds);

/**
 * Variáveis globais
 */
double temp;
char buff[50];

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
		temp = ds18b20_read_temp();
		temp *= 0.0625;
		snprintf(buff, sizeof(buff), "Temperatura: %.1f\r\n", temp);
		usart1_write_str(buff);
		delay_ms(5000);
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
	RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;	// Habilita o clock no PORT B

	/**
	 * USART1 config
	 */
	usart1_init();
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
 *
 */
void ds18b20_config(void)
{
	/**
	 * O scratch pad não será alterado nesta aplicação
	 */
}

/**
 * @brief
 * @return
 */
uint16_t ds18b20_read_temp(void)
{
	uint16_t temp = 0;

	if(!ds18b20_init_com())			// Inicializa comunicação
		return 0;

	ds18b20_write(SKIP_ROM);		// Comando SKIP ROM
	ds18b20_write(CONVERT_T);		// Comando CONVERT T

	if(!ds18b20_init_com())			// Inicializa comunicação
		return 0;

	ds18b20_write(SKIP_ROM);		// Comando SKIP ROM
	ds18b20_write(R_SCRACTHPAD);	// Comando READ SCRACTHOPAD

	temp = ds18b20_read();			// Lê Tl
	temp |= ds18b20_read() << 8;	// Lê Th

	return temp;					// Retorna temperatura
}
/**
 * @brief Sequência de inicialização de comunicação
 * @return
 */
bool ds18b20_init_com(void)
{
	uint16_t time = 0;					// Variável para armazenar contagem de tempo

	DS18B20_DDR_OUT;					// Configura pino como saída
	DS18B20_HIGH;						// Seta nível lógico baixo no barramento
	delay_us(5);
	DS18B20_LOW;
	delay_us(750);						// Aguarda Tx time (480~960)

	DS18B20_HIGH;						// Seta nível lógico alto no barramento
	DS18B20_DDR_IN;						// Configura pino como entrada

	while(GPIOB->IDR & GPIO_IDR_IDR0)	// Enquanto o barramento estiver alto
	{
		time++;							// Incrementa o tempo a cada 1us
		if(time > 60) return false;		// Se o barramento ficar alto por mais de 60us retorna falso
		delay_us(1);
	}
	time = 480 - time;					// Calcula a diferença do tempo Rx para o time acumulado
	delay_us(time);						// Aguarda time (Pulso de presença)
	DS18B20_DDR_IN;						// Configura pino como entrada
	DS18B20_HIGH;						// Seta nível lógico alto no barramento
	return true;
}

/**
 * @brief Escreve um byte no sensor
 * @param uint8_t data: byte que será escrito
 */
void ds18b20_write(uint8_t data)
{
	DS18B20_DDR_OUT;				// Configura pino como saída

	for(uint8_t i = 0; i < 8; i++)	// Itera por 8 bits
	{
		DS18B20_LOW;				// Seta nível lógico 0 no barramento
		delay_us(10);

		if(data & 0x01)				// Se o bit da iteração for 1
		{
			//delay_us(15);			// Aguarda 15us em nível baixo
			DS18B20_HIGH;			// Seta o pino para nível alto
		}
		else						// Se o bit da iteração for 0
		{
			//delay_us(60);			// Aguarda 60us em nível baixo
			DS18B20_LOW;			// Seta o pino para nível alto
		}

		data >>= 1;					// Próximo bit
		delay_us(50);
		DS18B20_HIGH;
	}
}

/**
 * @brief Lê um byte escrito pelo sensor
 * @return uint8_t data: byte que foi lido
 */
uint8_t ds18b20_read(void)
{
	uint8_t data = 0;

	DS18B20_DDR_OUT;				// Configura pino como saída
	DS18B20_HIGH;					// Seta o pino para nível alto
	delay_us(2);					// Aguarda 2us

	for(uint8_t i = 0; i < 8; i++)		// Itera por 8 bits
	{
		DS18B20_LOW;					// Seta nível lógico 0 no barramento
		delay_us(1);					// Aguarda 1us
		DS18B20_HIGH;					// Seta o pino para nível alto
		DS18B20_DDR_IN;					// Libera o barramento
		delay_us(5);

		data >>= 1;						// Próximo bit

		if(GPIOB->IDR & GPIO_IDR_IDR0)	// Se o bit da iteração for 1
		{
			data |= 0x80;				// Seta MSB
		}

		delay_us(55);					// Aguarda 55us
		DS18B20_DDR_OUT;				// Configura pino como saída
		DS18B20_HIGH;					// Seta o pino para nível alto
	}
	return data;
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

/**
 * @brief Rotina de delay com base em microsegundos
 * @param uint32_t microseconds Tempo em microsegundos
 */
void delay_us(uint32_t microseconds)
{
	SysTick->LOAD = 9 * microseconds;
	SysTick->VAL = 0;
	SysTick->CTRL = SysTick_CTRL_ENABLE_Msk;

	while(!(SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk));
	SysTick->CTRL = 0;
}
