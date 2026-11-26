#include "stm32f10x.h"
#include "main.h"
#include "key.h"
#include "sys.h" 
#include "delay.h"
#include "user_io.h"
#include "bsp_lcd1602.h"

CreatByte rekayFlag;

#define rekey0 rekayFlag.bits.b0
#define rekey1 rekayFlag.bits.b1
#define rekey2 rekayFlag.bits.b2
#define rekey3 rekayFlag.bits.b3

void KEY_Init(void) //IO初始化
{
	GPIO_InitTypeDef GPIO_InitStructure;
	// 上拉输入
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_AFIO, ENABLE);
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE); //禁用jtag，不然写入程序和程序执行都会受影响

	GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_11 | GPIO_Pin_12;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
}



void KeyProcess(void)
{
    if (!KEY_ENTER)
	{
		delay_ms(20);
		if(!KEY_ENTER && !rekey0)
		{
			rekey0 = 1;
			startFlag = ~startFlag; //启停
		}
	}
	else
	{
		rekey0 = 0;
	}

    if (!KEY_SET)
	{
		delay_ms(20);
		if(!KEY_SET && !rekey1)
		{
			rekey1 = 1;
			setFlag++;
			if (setFlag > 3)
			{
				setFlag = 0;
			}
			if (setFlag != 0)
			{
				Display_SetPid();
			}
		}
	}
	else
	{
		rekey1 = 0;
	}

    if (!KEY_ADD)
	{
		delay_ms(180);
		if(!KEY_ADD && !rekey2)
		{
			// rekey2 = 1;
			if (setFlag == 1)
			{
				if (kp < 9999)
				{
					kp++;
				}
			}
			else if (setFlag == 2)
			{
				if (ki < 9999)
				{
					ki++;
				}
			}
			else if (setFlag == 3)
			{
				if (kd < 9999)
				{
					kd++;
				}
			}
			if (setFlag != 0)
			{
				Display_SetPid();
			}
		}
	}
	else
	{
		rekey2 = 0;
	}
    
	if (!KEY_SUB)
	{
		delay_ms(180);
		if(!KEY_SUB && !rekey3)
		{
			// rekey3 = 1;
			if (setFlag == 1)
			{
				if (kp > 0)
				{
					kp--;
				}
			}
			else if (setFlag == 2)
			{
				if (ki > 0)
				{
					ki--;
				}
			}
			else if (setFlag == 3)
			{
				if (kd > 0)
				{
					kd--;
				}
			}
			if (setFlag != 0)
			{
				Display_SetPid();
			}
		}
	}
	else
	{
		rekey3 = 0;
	}
}
