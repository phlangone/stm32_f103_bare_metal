/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Prof. Paulo H. Langone
 * @brief          : MAX7219 SPI display driver (LED 8x8 matrix app)
 ******************************************************************************
 */

#include "stm32f103x6.h"

/**
 * Macros auxiliares
 */
#define I2C_START 		I2C1->CR1 |= I2C_CR1_START
#define I2C_STOP  		I2C1->CR1 |= I2C_CR1_STOP
#define I2C_BUSY  		I2C1->SR2 & I2C_SR2_BUSY

#define ligaLED() 		GPIOC->BSRR |= GPIO_BSRR_BR13
#define desligaLED()	GPIOC->BSRR |= GPIO_BSRR_BS13

#define WRITE		0
#define READ		1
#define SLAVE_ADDR 	0x50

/**
 * Protótipos de função
 */
void mcu_config(void);
void gpio_config(void);
void i2c_init(void);
void i2c_write(uint8_t slaveAddr, uint16_t slaveRegister, uint8_t data);
uint8_t i2c_read(uint8_t slaveAddr, uint16_t slaveRegister);
void delay_ms(uint32_t);

/**
 * Variáveis globais
 */
uint8_t r_byte = 0;

/**
 * Função principal;
 */
int main(void)
{
	// Configuração de hardware
	mcu_config();

	i2c_write(SLAVE_ADDR, 0x1234, 0xaa);
	delay_ms(100);
	r_byte = i2c_read(SLAVE_ADDR, 0x1234);

    /* Loop forever */
	for(;;)
	{
		if(r_byte == 0xaa)	// Se o dado foi escrito corretamente -> piscada curta
		{
			ligaLED();
			delay_ms(35);
			desligaLED();
			delay_ms(1000);
		}
		else				// Se o dado foi escrito incorretamente -> piscada longa
		{
			ligaLED();
			delay_ms(500);
			desligaLED();
			delay_ms(500);
		}
	}
}

/**
 * @brief Configuração dos periféricos do MCU
 */
void mcu_config(void)
{
	gpio_config();		// Configuração das GPIOs

	i2c_init();			// Inicializa perfiférico SPI
}

/**
 * @brief Configuração das GPIOs
 */
void gpio_config(void)
{
	/**
	 * Configuração dos AFIOs para SPI
	 */
	RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;		// Habilita o clock do PORTB
	GPIOB->CRL |= GPIO_CRL_CNF6;			// PB6 (SCL) AF Output 50MHz open drain
	GPIOB->CRL |= GPIO_CRL_MODE6;
	GPIOB->CRL |= GPIO_CRL_CNF7;			// PB7 (SDA) AF Output 50MHz open drain
	GPIOB->CRL |= GPIO_CRL_MODE7;

	RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;		// Habilita o clock no PORT C
	GPIOC->CRH |= GPIO_CRH_MODE13;			// Seta os bits MODE13[1:0] (Clock de 50Mhz)
	GPIOC->CRH &= ~GPIO_CRH_CNF13;			// Limpa os bits CFN13[1:0] (Push-Pull Output)

	desligaLED();
}

/**
 * @brief Inicialização do periférico SPI
 */
void i2c_init(void)
{
	RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;		// Habilita o clock do periférico SPI7
	I2C1->CR1 |= I2C_CR1_SWRST;				// Reseta o módulo I2C
	I2C1->CR1 &= ~I2C_CR1_SWRST;			// Libera o módulo I2C do Reset
	I2C1->CR2  = I2C_CR2_FREQ_3;			// Mesmo clock do barramento APB1 - 8MHz
	I2C1->CCR |= 40;						// SM, CCR = 40 (0x28) (5000ns / 125ns)
	I2C1->TRISE |= 9;						// Max SCL rise time + 1 (1000ns (SM) / 125ns (Tpclk) + 1
	I2C1->CR1 |= I2C_CR1_PE;				// Habilita o módulo I2C
}

/**
 * @brief Lê um byte, via I2C, do registrador de um slave
 * @param uint8_t - slaveAddr Endereço do slave
 * @param uint16_t - slaveRegister Endereço do registrador interno do slave
 */
uint8_t i2c_read(uint8_t slaveAddr, uint16_t slaveRegister)
{
	while(I2C_BUSY);							// Aguarda o barramento estar livre
	I2C_START;									// Envia start bit
	while(!(I2C1->SR1 & I2C_SR1_SB));			// Aguarda start flag

	I2C1->DR = (slaveAddr << 1);				// Escreve o endereço do slave e a operação (W)
	while(!(I2C1->SR1 & I2C_SR1_ADDR));			// Aguarda ACK
	(void)I2C1->SR2;							// Limpa flag ADDR

	I2C1->DR = (uint8_t)(slaveRegister >> 8);	// Envia slave register address high byte
	while(!(I2C1->SR1 & I2C_SR1_TXE));			// Aguarda envio do byte
	I2C1->DR = (uint8_t)slaveRegister;			// Envia slave register address low byte
	while(!(I2C1->SR1 & I2C_SR1_TXE));			// Aguarda envio do byte

	I2C_START;									// Restart bit
	while(!(I2C1->SR1 & I2C_SR1_SB));

	I2C1->DR = ((slaveAddr << 1) | READ);		// Escreve o endereço do slave e a operação (R)
	while(!(I2C1->SR1 & I2C_SR1_ADDR));			// Aguarda ACK
	(void)I2C1->SR2;							// Limpa flag ADDR

	I2C_STOP;									// Envia stop bit

	while(!(I2C1->SR1 & I2C_SR1_RXNE));			// Aguarda o dado estar disponível no RX buffer
	return I2C1->DR;
}

/**
 * @brief Escreve um byte, via I2C, no registrador de um slave
 * @param uint8_t - slaveAddr Endereço do slave
 * @param uint16_t - slaveRegister Endereço do registrador interno do slave
 * @param uint8_t - data Dado que será escrito
 */
void i2c_write(uint8_t slaveAddr, uint16_t slaveRegister, uint8_t data)
{
	while(I2C_BUSY);							// Aguarda o barramento estar livre
	I2C_START;									// Envia start bit
	while(!(I2C1->SR1 & I2C_SR1_SB));			// Aguarda start flag

	I2C1->DR = (slaveAddr << 1);				// Escreve o endereço do slave e a operação (W)
	while(!(I2C1->SR1 & I2C_SR1_ADDR));			// Aguarda ACK
	(void)I2C1->SR2;							// Limpa flag ADDR

	I2C1->DR = (uint8_t)(slaveRegister >> 8);	// Envia slave register address high byte
	while(!(I2C1->SR1 & I2C_SR1_TXE));			// Aguarda envio do byte
	I2C1->DR = (uint8_t)slaveRegister;			// Envia slave register address low byte
	while(!(I2C1->SR1 & I2C_SR1_TXE));			// Aguarda envio do byte

	I2C1->DR = data;							// Envia o dado
	while(!(I2C1->SR1 & I2C_SR1_TXE));			// Aguarda envio do byte

	I2C_STOP;									// Envia stop bit

	delay_ms(5);								// Agurda
}

/**
 * @brief Rotina de delay com base em milisegundos
 * @param uint32_t miliseconds Tempo em milisegundos
 */
void delay_ms(uint32_t miliseconds)
{
	uint32_t Ticks = miliseconds;

	Ticks *= (1 * 1000);
	SysTick->LOAD = Ticks;
	SysTick->VAL = 0;
	SysTick->CTRL = SysTick_CTRL_ENABLE_Msk;

	while(!(SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk));
	SysTick->CTRL = 0;
}
