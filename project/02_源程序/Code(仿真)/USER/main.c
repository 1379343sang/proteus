#include "main.h"
#include "user_io.h"
#include "delay.h"
#include "sys.h"
#include "adc.h"
#include "math.h"
#include <stdio.h>
#include "timer.h"
#include "key.h"
#include "bsp_lcd1602.h"
#include "bsp_clkconfig.h"
#include "pid.h"
#include "usart.h"	

CreatByte Flag;
char dis0[16];

int16_t kp = 120; // Proportional gain
int16_t ki = 4; // Integral gain
int16_t kd = 1700; // Derivative gain

int16_t setTemp = 0; //设置温度放大10倍
int16_t nowTemp = 0; //当前温度放大10倍

static PID_State_Def PID_StateStorage;
PID_State_Def *PID_State = &PID_StateStorage;
volatile uint8_t uartReportFlag = 0;
volatile uint16_t buzzerTimeMs = 0;

uint8_t setFlag = 0; //设置标志

int main(void)
{
    static uint8_t tempReachedLatched = 0;
    static int16_t lastSetTemp = 0;
	// 使用8MHz外部高速晶振HSE，PLL 9倍频得到72MHz系统时钟
    HSE_SetSysClock(RCC_PLLMul_9); //8MHz HSE x 9 = 72MHz
    SystemCoreClockUpdate(); //同步CMSIS核心时钟变量

	NVIC_Configuration();

    Flag.Byte = 0;
    
    USER_IO_Init(); // 初始化硬件接口
	
	KEY_Init();

    Adc_Init();
	LCD_GPIO_Init(); // 初始化lcd引脚
	LCD_Init();		 // 初始化lcd屏幕

	LCD_DispStr(4, 0, "Welcome!");

    delay_ms(1000);

	LCD_Clear();

	setTemp = 0.2441 * (float)Get_Adc_Average(1, 2) - 199; //设置温度范围30~80摄氏度
    lastSetTemp = setTemp;

	nowTemp = 10 * 100 * 3.3 * (float)Get_Adc_Average(0, 2)/4096;

	Set_PID_Parameter();

	Display_Temp();

    TIM3_Int_Init(1000-1,72-1); //TIM3时钟72MHz，保持1ms定时
	uart_init(2400);

    while(1)
    {
        if (refreshFlag == 1) //刷新数据
        {
            refreshFlag = 0;

			setTemp = 0.2441 * (float)Get_Adc_Average(1, 1) - 199; //设置温度范围30~80摄氏度

            if (setTemp != lastSetTemp)
            {
                lastSetTemp = setTemp;
                tempReachedLatched = 0;
            }

			nowTemp = 10 * 100 * 3.3 * (float)Get_Adc_Average(0, 1)/4096;

			PID_State->target = (float)setTemp/10;
			PID_State->actual = (float)nowTemp/10;

            if (setFlag == 0) //非设置状态
			{
				Display_Temp();
			}

			if (startFlag == 1) //启动加热
			{
				LED_ON;
				// printf("%d\r\n", nowTemp);
				PID_Iterate(PID_State);

                if ((nowTemp >= setTemp) && (tempReachedLatched == 0))
                {
                    tempReachedLatched = 1;
                    buzzerTimeMs = 3000;
                    BUZZER_ON;
                }
			}
			else
			{
				LED_OFF; 
				PID_State->last_error = 0;
                PID_State->previous_error = 0;
                PID_State->output = 0;
			}
        }

        if (uartReportFlag != 0)
        {
            uartReportFlag = 0;
            UART_ReportTemperature();
        }

        KeyProcess();
    }
}

void Set_PID_Parameter(void)
{
    PID_State->actual = (float)nowTemp/10;
    PID_State->target = (float)setTemp/10;
    PID_State->integral = 0;
    PID_State->last_error = 0;
    PID_State->previous_error = 0;
    PID_State->output = 0;
}  

void UART_ReportTemperature(void)
{
    int16_t actualAbs = (nowTemp < 0) ? -nowTemp : nowTemp;
    int16_t setAbs = (setTemp < 0) ? -setTemp : setTemp;

    printf("Actual=%s%d.%dC, Set=%s%d.%dC\r\n",
           (nowTemp < 0) ? "-" : "", actualAbs / 10, actualAbs % 10,
           (setTemp < 0) ? "-" : "", setAbs / 10, setAbs % 10);
}

void Display_Temp(void)
{	LCD_DispStr(0, 0, " Set-T    Now-T ");

	// sprintf(dis0, " %7.2f", PID_State->output);
	// LCD_DispStr(0, 0, dis0);

	sprintf(dis0, " %02d.%1d", setTemp/10, setTemp%10);
	LCD_DispStr(0, 1, dis0);
	LCD_DispOneChar(5, 1, 0xdf);
	LCD_DispOneChar(6, 1, 'C');

	sprintf(dis0, "   %02d.%1d", nowTemp/10, nowTemp%10);
	LCD_DispStr(7, 1, dis0);
	LCD_DispOneChar(14, 1, 0xdf);
	LCD_DispOneChar(15, 1, 'C');
}

void Display_SetPid(void)
{
	if (setFlag == 1)
	{
		LCD_DispStr(1, 0, "Kp<  Ki   Kd  ");
	}
	else if (setFlag == 2)
	{
		LCD_DispStr(1, 0, "Kp   Ki<  Kd  ");
	}
	else if (setFlag == 3)
	{
		LCD_DispStr(1, 0, "Kp   Ki   Kd< ");
	}
	sprintf(dis0, "%04d %04d %04d ", kp, ki, kd);
	
	LCD_DispStr(1, 1, dis0);
}
