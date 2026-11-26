#include "AT24C02.h"
#include "Delay.h"

#define AT24C02_SCL_PORT GPIOB
#define AT24C02_SCL_PIN  GPIO_PIN_10
#define AT24C02_SDA_PORT GPIOB
#define AT24C02_SDA_PIN  GPIO_PIN_11

#define AT24C02_DEFAULT_WRITE_ADDR 0xA4

#define AT24C02_ADDR_MARK  0x00
#define AT24C02_ADDR_TEMP  0x01
#define AT24C02_ADDR_HUMI  0x02
#define AT24C02_ADDR_LIGHT 0x03
#define AT24C02_ADDR_SUM   0x04

static uint8_t at24c02_write_addr = AT24C02_DEFAULT_WRITE_ADDR;
static uint8_t at24c02_read_addr = AT24C02_DEFAULT_WRITE_ADDR | 0x01;
static uint8_t at24c02_found = 0;

static uint8_t AT24C02_FindDevice(void);

static void AT24C02_SCL(uint8_t bit)
{
	HAL_GPIO_WritePin(AT24C02_SCL_PORT, AT24C02_SCL_PIN, bit ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void AT24C02_SDA(uint8_t bit)
{
	HAL_GPIO_WritePin(AT24C02_SDA_PORT, AT24C02_SDA_PIN, bit ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static uint8_t AT24C02_ReadSDA(void)
{
	return HAL_GPIO_ReadPin(AT24C02_SDA_PORT, AT24C02_SDA_PIN);
}

static void AT24C02_Delay(void)
{
	Delay_us(5);
}

void AT24C02_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};

	__HAL_RCC_GPIOB_CLK_ENABLE();

	GPIO_InitStruct.Pin = AT24C02_SCL_PIN | AT24C02_SDA_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	AT24C02_SCL(1);
	AT24C02_SDA(1);
	(void)AT24C02_FindDevice();
}

static void AT24C02_Start(void)
{
	AT24C02_SDA(1);
	AT24C02_SCL(1);
	AT24C02_Delay();
	AT24C02_SDA(0);
	AT24C02_Delay();
	AT24C02_SCL(0);
}

static void AT24C02_Stop(void)
{
	AT24C02_SDA(0);
	AT24C02_SCL(1);
	AT24C02_Delay();
	AT24C02_SDA(1);
	AT24C02_Delay();
}

static void AT24C02_SendByte(uint8_t byte)
{
	for (uint8_t i = 0; i < 8; i++)
	{
		AT24C02_SDA(byte & (0x80 >> i));
		AT24C02_Delay();
		AT24C02_SCL(1);
		AT24C02_Delay();
		AT24C02_SCL(0);
	}
}

static uint8_t AT24C02_ReceiveByte(void)
{
	uint8_t byte = 0;

	AT24C02_SDA(1);
	for (uint8_t i = 0; i < 8; i++)
	{
		AT24C02_SCL(1);
		AT24C02_Delay();
		if (AT24C02_ReadSDA())
		{
			byte |= (0x80 >> i);
		}
		AT24C02_SCL(0);
		AT24C02_Delay();
	}
	return byte;
}

static void AT24C02_SendAck(uint8_t ack)
{
	AT24C02_SDA(ack);
	AT24C02_Delay();
	AT24C02_SCL(1);
	AT24C02_Delay();
	AT24C02_SCL(0);
}

static uint8_t AT24C02_ReceiveAck(void)
{
	uint8_t ack;

	AT24C02_SDA(1);
	AT24C02_Delay();
	AT24C02_SCL(1);
	AT24C02_Delay();
	ack = AT24C02_ReadSDA();
	AT24C02_SCL(0);
	return ack;
}

static uint8_t AT24C02_Probe(uint8_t write_addr)
{
	AT24C02_Start();
	AT24C02_SendByte(write_addr);
	if (AT24C02_ReceiveAck())
	{
		AT24C02_Stop();
		return 0;
	}
	AT24C02_Stop();
	return 1;
}

static uint8_t AT24C02_FindDevice(void)
{
	for (uint8_t addr = 0xA0; addr <= 0xAE; addr += 2)
	{
		if (AT24C02_Probe(addr))
		{
			at24c02_write_addr = addr;
			at24c02_read_addr = addr | 0x01;
			at24c02_found = 1;
			return 1;
		}
	}

	at24c02_found = 0;
	return 0;
}

static uint8_t AT24C02_WaitReady(void)
{
	for (uint8_t i = 0; i < 30; i++)
	{
		if (AT24C02_Probe(at24c02_write_addr))
		{
			return 1;
		}
		HAL_Delay(1);
	}
	return 0;
}

static uint8_t AT24C02_WriteByteChecked(uint8_t addr, uint8_t data)
{
	if (!at24c02_found && !AT24C02_FindDevice())
	{
		return 0;
	}

	AT24C02_Start();
	AT24C02_SendByte(at24c02_write_addr);
	if (AT24C02_ReceiveAck())
	{
		AT24C02_Stop();
		at24c02_found = 0;
		return 0;
	}
	AT24C02_SendByte(addr);
	if (AT24C02_ReceiveAck())
	{
		AT24C02_Stop();
		return 0;
	}
	AT24C02_SendByte(data);
	if (AT24C02_ReceiveAck())
	{
		AT24C02_Stop();
		return 0;
	}
	AT24C02_Stop();
	if (!AT24C02_WaitReady())
	{
		return 0;
	}
	return AT24C02_ReadByte(addr) == data;
}

void AT24C02_WriteByte(uint8_t addr, uint8_t data)
{
	(void)AT24C02_WriteByteChecked(addr, data);
}

uint8_t AT24C02_ReadByte(uint8_t addr)
{
	uint8_t data;

	if (!at24c02_found && !AT24C02_FindDevice())
	{
		return 0xFF;
	}

	AT24C02_Start();
	AT24C02_SendByte(at24c02_write_addr);
	if (AT24C02_ReceiveAck())
	{
		AT24C02_Stop();
		at24c02_found = 0;
		return 0xFF;
	}
	AT24C02_SendByte(addr);
	if (AT24C02_ReceiveAck())
	{
		AT24C02_Stop();
		return 0xFF;
	}

	AT24C02_Start();
	AT24C02_SendByte(at24c02_read_addr);
	if (AT24C02_ReceiveAck())
	{
		AT24C02_Stop();
		return 0xFF;
	}
	data = AT24C02_ReceiveByte();
	AT24C02_SendAck(1);
	AT24C02_Stop();

	return data;
}

uint8_t AT24C02_LoadThresholds(uint8_t *temp, uint8_t *humi, uint8_t *light)
{
	uint8_t mark = AT24C02_ReadByte(AT24C02_ADDR_MARK);
	uint8_t saved_temp = AT24C02_ReadByte(AT24C02_ADDR_TEMP);
	uint8_t saved_humi = AT24C02_ReadByte(AT24C02_ADDR_HUMI);
	uint8_t saved_light = AT24C02_ReadByte(AT24C02_ADDR_LIGHT);
	uint8_t sum = AT24C02_ReadByte(AT24C02_ADDR_SUM);

	if (mark != AT24C02_MARK)
	{
		return 0;
	}
	if ((uint8_t)(saved_temp + saved_humi + saved_light) != sum)
	{
		return 0;
	}
	if (saved_temp > 100 || saved_humi > 100 || saved_light > 100)
	{
		return 0;
	}

	*temp = saved_temp;
	*humi = saved_humi;
	*light = saved_light;
	return 1;
}

void AT24C02_SaveThresholds(uint8_t temp, uint8_t humi, uint8_t light)
{
	if (!at24c02_found && !AT24C02_FindDevice())
	{
		return;
	}

	if (!AT24C02_WriteByteChecked(AT24C02_ADDR_MARK, AT24C02_MARK)) return;
	if (!AT24C02_WriteByteChecked(AT24C02_ADDR_TEMP, temp)) return;
	if (!AT24C02_WriteByteChecked(AT24C02_ADDR_HUMI, humi)) return;
	if (!AT24C02_WriteByteChecked(AT24C02_ADDR_LIGHT, light)) return;
	(void)AT24C02_WriteByteChecked(AT24C02_ADDR_SUM, (uint8_t)(temp + humi + light));
}
