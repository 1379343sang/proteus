#include<reg51.h>
#include<string.h>
#include "stdio.h"
#include"fun.h"

unsigned char mode=3,sp=2,show_mode=0;
unsigned char time_hour=16,time_min=0,time_sec=0;

void add_minute()
{
	time_min++;
	if(time_min>=60)
	{
		time_min=0;
		time_hour++;
		if(time_hour>=24)time_hour=0;
	}
}

void main()
{
	init_timer0();
	init_uart();

	hc_row(0);
	init_chinese_window();
	while(1)
	{	
		if(key_T0>20)
		{
			key_T0=0;
			key_fun();//扫描按键
		}

		if(sec_flag)
		{
			sec_flag=0;
			time_sec++;
			if(time_sec>=60)
			{
				time_sec=0;
				add_minute();
			}
		}

		disp_fun();//显示
		switch(key_val)
		{
			case 1://切换左右移动方向
			{
				key_val=0;
				if(mode==3)mode=4;
				else mode=3;
			}break;
			case 2://小时加1
			{
				key_val=0;
				time_hour++;
				if(time_hour>=24)time_hour=0;
				time_sec=0;
				
			}break;
			case 3://分钟加1
			{
				key_val=0;
				add_minute();
				time_sec=0;
				
			}break;
			case 4://切换汉字/时间显示
			{
				key_val=0;
				show_mode=!show_mode;
				clear_disp();
				if(show_mode)reset_time_window();
				else init_chinese_window();
			}break;
			default:key_val=0;break;
		}
	
		if(show_mode==0)
		{
			switch(mode)//模式
			{
				case 3:
				{
					move_left(sp);
				}break;
				case 4:
				{
					move_right(sp);
				}break;
			}
		}else
		{
			show_time(time_hour,time_min,mode);
		}
	}
}











