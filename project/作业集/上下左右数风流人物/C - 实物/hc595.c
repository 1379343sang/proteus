#include<reg51.h>
#include"fun.h"
sbit clk=P0^5;//输出信号的时钟控制端
sbit output=P0^6;//输出刷新
sbit oe=P2^7;//输出刷新
sbit dat1=P0^4;//输出信号的数据端
sbit dat2=P0^7;//输出信号的数据端 

void delay(unsigned char i)		   
{
 	while(i--);
}
void hc_col(unsigned char data1[16][2])//595驱动
{
	unsigned char i,row,col;
	oe=0;
	for(row=0;row<8;row++)
	{	
		output=0;
		for(col=2;col>0;col--) 
		{
			for(i=0;i<8;i++)
			{
				clk=0;
//				dat1=(data1[row][col-1]&(0x80>>i));  //上面的595
				if((data1[row][col-1]&(0x01<<i))==0)dat1=1;
				else dat1=0;
//				dat2=(data1[row+8][col-1]&(0x80>>i));//下面的595
				if((data1[row+8][col-1]&(0x01<<i))==0)dat2=1;
				else dat2=0;
				hc_row(100);
				clk=1;
//				delay(10);
			}
		}
		output=1;
		hc_row(row);
		delay(200);
		hc_row(100);
	}
	oe=1;
					
}