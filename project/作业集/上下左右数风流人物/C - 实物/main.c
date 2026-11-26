#include<reg51.h>
#include<string.h>
#include "stdio.h"
#include"fun.h"

unsigned char mode=1,sp=3;
bit jing=0;
void main()
{
	init_timer0();
	hc_row(0);
	while(1)
	{	
		if(key_T0>20)
		{
			key_T0=0;
			key_fun();//扫描按键
		}
		disp_fun();//显示
		switch(key_val)
		{
			case 1://显示1
			{
				key_val=0;
				mode=1;
			}break;
			case 2://显示2
			{	key_val=0;
				mode=2;
			}break;
			case 3://显示3
			{
					key_val=0;
				mode=3;
			}break;
			case 4://显示4
			{
					key_val=0;
				mode=4;
			}break;
		}
	
		if(jing==0)
		{
			switch(mode)//模式
			{
				case 1:
				{
					move_up(sp);
				}break;
				case 2:
				{
					move_dn(sp);
				}break;
				case 3:
				{
					move_left(sp);
				}break;
				case 4:
				{
					move_right(sp);
					
				}break;
			}
		}
		

	}
}
