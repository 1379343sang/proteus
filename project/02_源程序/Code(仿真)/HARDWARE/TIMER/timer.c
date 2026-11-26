#include "timer.h"
#include "user_io.h"
#include "main.h"
#include "bsp_lcd1602.h"
//////////////////////////////////////////////////////////////////////////////////	 
//本程序只供学习使用，未经作者许可，不得用于其它任何用途
//Mini STM32开发板
//通用定时器 驱动代码			   
//正点原子@ALIENTEK
//技术论坛:www.openedv.com
//修改日期:2010/12/03
//版本：V1.0
//版权所有，盗版必究。
//Copyright(C) 正点原子 2009-2019
//All rights reserved
////////////////////////////////////////////////////////////////////////////////// 	  
 
void TIM3_Int_Init(u16 arr,u16 psc)
{
  TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE); //时钟使能

	TIM_TimeBaseStructure.TIM_Period = arr; //设置在下一个更新事件装入活动的自动重装载寄存器周期的值	 计数到5000为500ms
	TIM_TimeBaseStructure.TIM_Prescaler =psc; //设置用来作为TIMx时钟频率除数的预分频值  10Khz的计数频率  
	TIM_TimeBaseStructure.TIM_ClockDivision = 0; //设置时钟分割:TDTS = Tck_tim
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  //TIM向上计数模式
	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure); //根据TIM_TimeBaseInitStruct中指定的参数初始化TIMx的时间基数单位
 
//**All notes can be deleted and modified**//
	NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;  //TIM3中断
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;  //先占优先级0级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;  //从优先级3级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE; //IRQ通道被使能
	NVIC_Init(&NVIC_InitStructure);  //根据NVIC_InitStruct中指定的参数初始化外设NVIC寄存器

    // 开启计数器中断
    TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE);

	TIM_Cmd(TIM3, ENABLE);  //使能TIMx外设
}

//10ms一次
void TIM3_IRQHandler(void)   //TIM3中断
{
	static unsigned int time1ms = 0;
    static unsigned int PWMCnt = 0;
    static unsigned int reportTimeMs = 0;

	if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET) //检查指定的TIM中断发生与否:TIM 中断源 
	{
		TIM_ClearITPendingBit(TIM3, TIM_IT_Update);  //清除TIMx的中断待处理位:TIM 中断源 
		time1ms++;
		if (time1ms >= 100) // 100ms
		{
			time1ms = 0;
			refreshFlag = 1;
		}

        reportTimeMs++;
        if (reportTimeMs >= 3000)
        {
            reportTimeMs = 0;
            uartReportFlag = 1;
        }

        if (buzzerTimeMs > 0)
        {
            buzzerTimeMs--;
            if (buzzerTimeMs == 0)
            {
                BUZZER_OFF;
            }
        }

		if (startFlag == 1)
		{
			if (PWMCnt < 1000)
			{
				PWMCnt++;
			}
			else
			{
				PWMCnt = 1; // 一个周期结束
			}

			if (PWMCnt > 0 && PWMCnt <= PID_State->output) // 占空比调节
			{
				RELAY_HEAT_ON;
			}
			else if ((PWMCnt > PID_State->output)) // 关闭时间段
			{
				RELAY_HEAT_OFF;
			}
			else
			{
				RELAY_HEAT_OFF;
			}
		}
		else
		{
			RELAY_HEAT_OFF;
		}
	}
}



