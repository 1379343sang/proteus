#include<reg51.h>
#include<string.h>
#include"fun.h"
sbit key_mode=P3^4;
sbit key_q=P3^5;
sbit key_s=P3^6;
sbit key_jing=P3^7;
unsigned char key_val=0;

void key_mode_fun()
{
	static unsigned char key_step=0,cnt=0;
	switch(key_step)
	{
		case 0:
		{
			if(key_mode==0)cnt++;
			else cnt=0;
			if(cnt>5){cnt=0;key_step++;}
		}break;
		case 1:
		{
			if(key_mode==1)
			{
				cnt=0;
				key_val=1;
				key_step=0;
			}
		}break;
		default:{cnt=0;key_step=0;}break;
	}
}

void key_q_fun()
{
	static unsigned char key_step=0,cnt=0;
	switch(key_step)
	{
		case 0:
		{
			if(key_q==0)cnt++;
			else cnt=0;
			if(cnt>5){cnt=0;key_step++;}
		}break;
		case 1:
		{
			if(key_q==1)
			{
				cnt=0;
				key_val=2;
				key_step=0;
			}
		}break;
		default:{cnt=0;key_step=0;}break;
	}
}

void key_s_fun()
{
	static unsigned char key_step=0,cnt=0;
	switch(key_step)
	{
		case 0:
		{
			if(key_s==0)cnt++;
			else cnt=0;
			if(cnt>5){cnt=0;key_step++;}
		}break;
		case 1:
		{
			if(key_s==1)
			{
				cnt=0;
				key_val=3;
				key_step=0;
			}
		}break;
		default:{cnt=0;key_step=0;}break;
	}
}

void key_jing_fun()
{
	static unsigned char key_step=0,cnt=0;
	switch(key_step)
	{
		case 0:
		{
			if(key_jing==0)cnt++;
			else cnt=0;
			if(cnt>5){cnt=0;key_step++;}
		}break;
		case 1:
		{
			if(key_jing==1)
			{
				cnt=0;
				key_val=4;
				key_step=0;
			}
		}break;
		default:{cnt=0;key_step=0;}break;
	}
}

void key_fun()
{
	if(key_val==0)key_mode_fun();
	if(key_val==0)key_q_fun();
	if(key_val==0)key_s_fun();
	if(key_val==0)key_jing_fun();
}

void init_uart()
{
	PCON&=0x7F;
	TMOD&=0x0F;
	TMOD|=0x20;
	TL1=0xF3;
	TH1=0xF3;
	TR1=1;
	SCON=0x50;
	RI=0;
	TI=0;
	ES=1;
	EA=1;
}

void uart() interrupt 4
{
	unsigned char dat;
	if(RI)
	{
		RI=0;
		dat=SBUF;
		if((dat>='1')&&(dat<='4'))key_val=dat-'0';
		else if((dat>=1)&&(dat<=4))key_val=dat;
	}
	if(TI)TI=0;
}
