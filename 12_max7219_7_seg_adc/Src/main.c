/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Prof. Paulo H. Langone
 * @brief          : MAX7219 SPI display driver (7 segments app with ADC)
 ******************************************************************************
 */
#include <stdbool.h>

#include "stm32f103x6.h"

/**
 * Definições e endereços
 */
#define NUM_DIG		8		// Número de digitos

#define DIG0		0x01	// Enderço do dígito 0
#define DIG1		0x02	// Enderço do dígito 1
#define DIG2		0x03	// Enderço do dígito 2
#define DIG3		0x04	// Enderço do dígito 3
#define DIG4		0x05	// Enderço do dígito 4
#define DIG5		0x06	// Enderço do dígito 5
#define DIG6		0x07	// Enderço do dígito 6
#define DIG7		0x08	// Enderço do dígito 7

#define DECODE_MODE	0x09	// Endereço do reg. decode mode
#define INTENSITY	0x0a	// Endereço do reg. intensity
#define SCAN_LIMIT	0x0b	// Endereçõ do reg. scan limit
#define SHUTDOWN	0x0c	// Endereço do reg. shutdown
#define DISP_TEST	0x0f	// Endereço do reg. display test

#define BLANK		0x0F	// Código para apagar os dígitos

/**
 * Macros para habilitar/desabilitar CS (Lógica 0)
 */
#define slaveEnable()	GPIOA->BSRR |= GPIO_BSRR_BR4	// PA4 = 0
#define slaveDisable()	GPIOA->BSRR |= GPIO_BSRR_BS4	// PA4 = 1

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
void spi1_init(void);
void spi1_write(uint8_t);
void max7219_config(void);
void max7219_clr_display(void);
void max7219_wr_digit(uint8_t digit, uint8_t data);
void adc_init(void);
void delay_ms(uint32_t);

/**
 * Variáveis Globais
 */
uint32_t adc;
char buff[50];
bool eoc_flag = false;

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
 * @brief Vetor de interrupção do ADC1 e ADC2
 */
void ADC1_2_IRQHandler(void)
{
	uint16_t adc_irq = ADC1->DR;		// Copia os dados para a variável adc
	adc += adc_irq;
	eoc_flag = true;	// Sinaliza
}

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

    /* Loop forever */
	for(;;)
	{
		/**
		 * Faz a média aritmética de 50 amostras
		 */
		for(uint8_t i = 0; i < 50; i++)
		{
			adcRead();
		}adc /= 50;

		if(eoc_flag)
		{
			max7219_wr_digit(DIG0, (uint8_t)(adc % 10));
			max7219_wr_digit(DIG1, (uint8_t)((adc / 10) % 10));
			max7219_wr_digit(DIG2, (uint8_t)((adc / 100) % 10));
			max7219_wr_digit(DIG3, (uint8_t)((adc / 1000) % 10));
		}

		// Outras funcionalidades poderiam ser executadas durante a conversão AD

		delay_ms(100);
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

	adc_init();			// Inicialização do ADC

	__enable_irq();		// Habilita interrupção global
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

	/**
	 * Configuração das GPIOs para ADC
	 * PA0 - Input Analog
	 */
	GPIOA->CRL &= ~(GPIO_CRL_MODE0_1 | GPIO_CRL_MODE0_0);		// PA0 Analog Input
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
	pkt.spi_frame = (DECODE_MODE << 8) | 0xff; 	// 0xff - todos os dígitos code B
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
	for(uint8_t i = DIG0; i <= NUM_DIG; i++)
	{
		max7219_wr_digit(i, BLANK);
	}
}

/**
 * @brief Escreve um valor (0-9) no display
 * @param uint8_t digit Digito no qual o valor será escrito
 * @param uint8_t data	Valor que será escrito no digito
 */
void max7219_wr_digit(uint8_t digit, uint8_t data)
{
	max7219_pkt pkt;

	pkt.spi_frame = ((digit << 8) | data);
	slaveEnable();
	spi1_write(pkt.address);
	spi1_write(pkt.data);
	slaveDisable();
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
