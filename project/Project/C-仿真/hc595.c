#include<reg51.h>
#include"fun.h"
sbit clk=P0^5;//输出信号的时钟控制端
sbit output=P0^6;//输出刷新
//sbit oe=P0^6;//输出刷新
sbit dat1=P0^4;//上半屏两片595级联数据端
sbit dat2=P0^7;//下半屏两片595级联数据端

void delay(unsigned char i)		   
{
 	while(i--);
}
void hc_col(unsigned char idata data1[16][2])//595驱动
{
	unsigned char i,row,col;
//	oe=0;
	for(row=0;row<8;row++)
	{	
		output=0;
		for(col=2;col>0;col--)
		{
			for(i=0;i<8;i++)
			{
				clk=0;
				dat1=data1[row][col-1]&(0x01<<i);  //上半屏：第一片595级联第三片595
				dat2=data1[row+8][col-1]&(0x01<<i);//下半屏：第二片595级联第四片595
				clk=1;
			}
		}
		output=1;
		hc_row(row);
		delay(200);
		hc_row(100);
	}
//	oe=1;
					
}

