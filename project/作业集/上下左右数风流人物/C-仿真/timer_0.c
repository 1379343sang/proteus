#include<reg51.h>
#include<fun.h>
unsigned char idata key_T0=0;
unsigned char idata sec_flag=0;
void init_timer0()
{
	TL0 = 0x18;				//设置定时初始值
	TH0 = 0xFC;				//设置定时初始值 
	TMOD|=0X01;//设置为16位定时器
	ET0=1;//允许定时器0中断
	EA=1;//开启总中断
	TR0=1;//启动定时器0
}
void timer0() interrupt 1
{
	static unsigned int idata ms=0;
	key_T0++;
	ms++;
	if(ms>=1000)
	{
		ms=0;
		sec_flag=1;
	}
	TL0 = 0x18;				//设置定时初始值
	TH0 = 0xFC;				//设置定时初始值 		
}

