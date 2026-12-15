#include "main.h"
#include "Delay.h"
#include "DHT11.h"

uint8_t DHT11_Buf[5];
uint8_t DHT11_Width[40];
uint8_t DHT11_BitIndex;

void DHT11_Rst(void)//起始信号函数
{
	DHT11_Mode(out);// 设置推挽输出模式
	DHT11_LOW;//引脚输出低电平
	Delay_ms(20);// 输出时间20ms 
	DHT11_HIGH;// 引脚输出高电平
	Delay_us(4);// Proteus 72MHz设置下的补偿值
}

void DHT11_Mode(int mode)//设置输出模式函数 
{
	GPIO_InitTypeDef GPIO_InitStruct ;//GPIO结构体
	if(mode == out)//设置推挽输出模式
	{
		HAL_GPIO_WritePin(DHT11_GPIO_PORT, DHT11_GPIO_PIN, GPIO_PIN_SET);
		GPIO_InitStruct.Pin = DHT11_GPIO_PIN;
		GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
		GPIO_InitStruct.Pull = GPIO_PULLUP;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
	}
	else//设置输入模式
	{
		HAL_GPIO_WritePin(DHT11_GPIO_PORT, DHT11_GPIO_PIN, GPIO_PIN_SET);
		GPIO_InitStruct.Pin = DHT11_GPIO_PIN;
		GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
		GPIO_InitStruct.Pull = GPIO_PULLUP;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
	}
	HAL_GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStruct);//初始化GPIO
}

int DHT11_Check(void)//反馈检测函数函数
{
	int retry =0;
	DHT11_Mode(in);//设置输入模式
	while(HAL_GPIO_ReadPin(DHT11_GPIO_PORT, DHT11_GPIO_PIN)&&retry<100)
	{
		retry++;
		Delay_us(1);
	}
	if(retry>=100) return 1;
	retry =0;
	while(!HAL_GPIO_ReadPin(DHT11_GPIO_PORT,DHT11_GPIO_PIN)&&retry<100)
	{
		retry++;
		Delay_us(1);
	}
	if(retry>=100) return 1;
	retry =0;
	while(HAL_GPIO_ReadPin(DHT11_GPIO_PORT,DHT11_GPIO_PIN)&&retry<100)
	{
		retry++;
		Delay_us(1);
	}
	if(retry>=100) return 1;
	return 0;
}

int DHT11_Read_Bit(void)//读取位函数
{
	uint32_t timeout = 0;
	uint32_t start = 0;
	uint32_t high_us = 0;
	uint32_t ticks_per_us = SystemCoreClock / 1000000U;

	timeout = DWT->CYCCNT;
	while(!HAL_GPIO_ReadPin(DHT11_GPIO_PORT, DHT11_GPIO_PIN))
	{
		if((DWT->CYCCNT - timeout) > 150U * ticks_per_us) return -1;
	}

	start = DWT->CYCCNT;
	while(HAL_GPIO_ReadPin(DHT11_GPIO_PORT, DHT11_GPIO_PIN))
	{
		if((DWT->CYCCNT - start) > 150U * ticks_per_us) break;
	}

	high_us = (DWT->CYCCNT - start) / ticks_per_us;
	if(DHT11_BitIndex < 40) DHT11_Width[DHT11_BitIndex++] = (high_us > 255) ? 255 : high_us;
	if(high_us > 5) return 1;
	else return 0;
}
int DHT11_Read_Byte(void)//组合函数
{
	int data=0;
	int bit=0;
	for(int i=0;i<8;i++)//循环8次读取8位
	{
		bit=DHT11_Read_Bit();
		if(bit<0) return -1;
		data<<=1;//移位操作
		data|=bit;//逻辑或求和 
	}
	return data;//返回8位整形
}

int DHT11_Read_Data(int *temp,int *humi)//信息输出函数
{
	uint8_t *buf = DHT11_Buf;//创建数组
	int data=0;
	DHT11_BitIndex = 0;
	DHT11_Rst();//起始信号函数
	if(DHT11_Check()!=0) return 1;//无反馈则失败返回1
	for(int i=0;i<5;i++)
	{
		data=DHT11_Read_Byte();//分批读取温湿度高八位低八位，与校验值
		if(data<0) return 2;//读取位超时返回2
		buf[i]=(uint8_t)data;
	}
	if((uint8_t)(buf[0]+buf[1]+buf[2]+buf[3])!=buf[4]) return 3;//校验失败返回3
	*humi=buf[0];//写入湿度
	*temp=buf[2];//写入温度
	return 0;
}
int DHT11_Init (void)//DHT11初始化函数
{
	DHT11_Mode(out);
	DHT11_HIGH;
	return 0;
}

