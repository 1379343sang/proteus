#include<reg51.h>
#include<string.h>
#include"fun.h"
sbit key_mode=P2^0;
sbit key_q=P2^1;
sbit key_s=P2^2;
sbit key_jing=P2^3;
unsigned char key_val=0;

void key_mode_fun()
{
	static unsigned char key_step=0,cnt=0;
	switch(key_step)
	{
		case 0:
		{
			if(key_mode==0)
			{
				cnt++;
			}else
			{
				cnt=0;
			}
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
		default:
		{
			cnt=0;
			key_step=0;
		}break;
	}
}
void key_s_fun()
{
	static unsigned char key_step=0,cnt=0;
	switch(key_step)
	{
		case 0:
		{
			if(key_s==0)
			{
				cnt++;
			}else
			{
				cnt=0;
			}
			if(cnt>5){cnt=0;key_step++;}
		}break;
		case 1:
		{
			if(key_s==1)
			{
				cnt=0;
				key_val=2;
				key_step=0;	
			}	
		}break;
		default:
		{
			cnt=0;
			key_step=0;
		}break;
	}

}
void key_q_fun()
{
	static unsigned char key_step=0,cnt=0;
	switch(key_step)
	{
		case 0:
		{
			if(key_q==0)
			{
				cnt++;
			}else
			{
				cnt=0;
			}
			if(cnt>5){cnt=0;key_step++;}
		}break;
		case 1:
		{
			if(key_q==1)
			{
				cnt=0;
				key_val=3;
				key_step=0;	
			}	
		}break;
		default:
		{
			cnt=0;
			key_step=0;
		}break;
	}

}
void key_jing_fun()
{
	static unsigned char key_step=0,cnt=0;
	switch(key_step)
	{
		case 0:
		{
			if(key_jing==0)
			{
				cnt++;
			}else
			{
				cnt=0;
			}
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
		default:
		{
			cnt=0;
			key_step=0;
		}break;
	}
}
void key_fun()
{
	key_mode_fun();
	key_q_fun();
	key_s_fun();
	key_jing_fun();
}