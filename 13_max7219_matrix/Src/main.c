/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Prof. Paulo H. Langone
 * @brief          : MAX7219 SPI display driver (LED 8x8 matrix app)
 ******************************************************************************
 */
#include <stdbool.h>

#include "stm32f103x6.h"

/**
 * Definições e endereços
 */
#define WIDTH 		8		// Largura da matriz
#define HEIGHT 		8		// Altura da matriz

// Linhas são os endereços dos displays
#define ROW0		0x01	// Enderço da linha 0
#define ROW1		0x02	// Enderço da linha 1
#define ROW2		0x03	// Enderço da linha 2
#define ROW3		0x04	// Enderço da linha 3
#define ROW4		0x05	// Enderço da linha 4
#define ROW5		0x06	// Enderço da linha 5
#define ROW6		0x07	// Enderço da linha 6
#define ROW7		0x08	// Enderço da linha 7

// Colunas são os dados (segmentos)
#define COL0		0x80	// Código da coluna 0
#define COL1		0x40	// Código da coluna 1
#define COL2		0x20	// Código da coluna 2
#define COL3		0x10	// Código da coluna 3
#define COL4		0x08	// Código da coluna 4
#define COL5		0x04	// Código da coluna 5
#define COL6		0x02	// Código da coluna 6
#define COL7		0x01	// Código da coluna 7

#define DECODE_MODE	0x09	// Endereço do reg. decode mode
#define INTENSITY	0x0a	// Endereço do reg. intensity
#define SCAN_LIMIT	0x0b	// Endereçõ do reg. scan limit
#define SHUTDOWN	0x0c	// Endereço do reg. shutdown
#define DISP_TEST	0x0f	// Endereço do reg. display test

/**
 * Macros para habilitar/desabilitar CS (Lógica 0)
 */
#define slaveEnable()	GPIOA->BSRR |= GPIO_BSRR_BR4	// PA4 = 0
#define slaveDisable()	GPIOA->BSRR |= GPIO_BSRR_BS4	// PA4 = 1

/**
 * Protótipos de função
 */
void mcu_config(void);
void gpio_config(void);
void osc_init(void);
void spi1_init(void);
void spi1_write(uint8_t);
void max7219_config(void);
void max7219_clr_display(void);
void max7219_draw_pixel(uint8_t row, uint8_t col);
void max7219_draw_bitmap(uint8_t * bmp);
void delay_ms(uint32_t);

/**
 * Estrutura de dados max7219
 */
typedef union{
	struct{
		uint8_t data;
		uint8_t address;
	};
	uint16_t spi_frame;
} max7219_pkt;

/**
 * Bitmaps
 */
uint8_t L[WIDTH] =
{
		0b00000000,
		0b00000000,
		0b00000010,
		0b00000010,
		0b00000010,
		0b00000010,
		0b01111110,
		0b00000000,
};
uint8_t O[WIDTH] =
{
		0b00000000,
		0b00111100,
		0b01000010,
		0b01000010,
		0b01000010,
		0b01000010,
		0b00111100,
		0b00000000,
};
uint8_t V[WIDTH] =
{
		0b00000000,
		0b01110000,
		0b00001000,
		0b00000110,
		0b00000110,
		0b00001000,
		0b01110000,
		0b00000000,
};
uint8_t E[WIDTH] =
{
		0b00000000,
		0b00000000,
		0b01000010,
		0b01010010,
		0b01010010,
		0b01111110,
		0b00000000,
		0b00000000,
};
uint8_t Y[WIDTH] =
{
		0b00000000,
		0b01000000,
		0b00100000,
		0b00011110,
		0b00011110,
		0b00100000,
		0b01000000,
		0b00000000,
};
uint8_t U[WIDTH] =
{
		0b00000000,
		0b00000000,
		0b01111110,
		0b00000010,
		0b00000010,
		0b01111110,
		0b00000000,
		0b00000000,
};
uint8_t heart[WIDTH] =
{
		0b00100000,
		0b01110000,
		0b01111000,
		0b00111100,
		0b00111100,
		0b01111000,
		0b01110000,
		0b00100000,
};
uint8_t* phrase[8] = {L, O, V, E, Y, O, U, heart};


/**
 * Função principal;
 */
int main(void)
{
	// Configuração de hardware
	mcu_config();

	// Aguarda inicialização dos periféricos
	delay_ms(100);

	// Configuração do driver MAX7219
	max7219_config();

	// Aguarda configuração do MAX7219
	delay_ms(100);

	// Limpa a matriz
	max7219_clr_display();

    /* Loop forever */
	for(;;)
	{
		for(uint8_t i = 0; i < HEIGHT; i++)
		{
			max7219_draw_bitmap(phrase[i]);
			delay_ms(1000);
		}
		max7219_clr_display();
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
	RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;	// Habilita o clock do PORTA
	GPIOA->CRL = 0xb4b34444;			// PA7 (MOSI) PA6 (MISO) PA5 (SCK) PA4 (CS)
	slaveDisable();						// Desabilita slave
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
	SPI1->DR = data;						// Escreve o dado no buffer TX
	while(!(SPI1->SR & SPI_SR_TXE));		// Aguarda o dado sair do buffer TX
	while((SPI1->SR & SPI_SR_BSY));			// Aguarda o fim da transmissão (BUSY = 0);
	(void) SPI1->DR;						// Limpa o flag OVR, pelo fato de não estar lendo MISO
	(void) SPI1->SR;

}

/**
 * @brief Configuração do driver MAX7219
 */
void max7219_config(void)
{
	// Cria objeto pkt do tipo max7219_pkt
	max7219_pkt pkt;

	// Rotina de teste
	pkt.spi_frame = (DISP_TEST << 8) | 0x01;
	slaveEnable();
	spi1_write(pkt.address);
	spi1_write(pkt.data);
	slaveDisable();
	delay_ms(500);
	pkt.spi_frame = (DISP_TEST << 8) | 0x00;
	slaveEnable();
	spi1_write(pkt.address);
	spi1_write(pkt.data);
	slaveDisable();
	delay_ms(500);

	// Decode mode
	pkt.spi_frame = (DECODE_MODE << 8) | 0x00; 	// 0x00 - sem codificação
	slaveEnable();
	spi1_write(pkt.address);
	spi1_write(pkt.data);
	slaveDisable();

	// Intensity
	pkt.spi_frame = (INTENSITY << 8) | 0x0F;	// 0x0F - PWM de intensidade 31/32 ciclos
	slaveEnable();
	spi1_write(pkt.address);
	spi1_write(pkt.data);
	slaveDisable();

	// Scan Limit
	pkt.spi_frame = (SCAN_LIMIT << 8) | 0x07;	// 0x07 - Scan de todos os 8 digitos
	slaveEnable();
	spi1_write(pkt.address);
	spi1_write(pkt.data);
	slaveDisable();

	// Normal Operation
	pkt.spi_frame = (SHUTDOWN << 8) | 0x01;		// 0x01 - Normal operation (acorda o chip)
	slaveEnable();
	spi1_write(pkt.address);
	spi1_write(pkt.data);
	slaveDisable();

	max7219_clr_display();						// Limpa display
}

/**
 * @brief Limpa um dígito do display
 */
void max7219_clr_display(void)
{
	for(uint8_t row = ROW0; row <= HEIGHT; row++)
	{
		max7219_draw_pixel(row, 0x00);
	}
}

/**
 * @brief Desenha um pixel no display
 * @param uint8_t row Linha
 * @param uint8_t col Coluna
 */
void max7219_draw_pixel(uint8_t row, uint8_t col)
{
	max7219_pkt pkt;

	pkt.spi_frame = ((row << 8) | col);
	slaveEnable();
	spi1_write(pkt.address);
	spi1_write(pkt.data);
	slaveDisable();
}

/**
 * @brief Desenha bitmap no display
 * @param uint8_t * bmp Bitmap
 */
void max7219_draw_bitmap(uint8_t * bmp)
{
	for(uint8_t row = ROW0; row <= HEIGHT; row++)
	{
		max7219_draw_pixel(row, bmp[row-1]);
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
