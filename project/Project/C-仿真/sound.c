//#include<reg51.h>
//#include<string.h>
//#include"fun.h"
//void UART_Init(void)		//9600bps@11.0592MHz
//{
////	SCON = 0x50;		//8位数据,可变波特率
////	TMOD |= 0x20;		//设定定时器1为8位自动重装方式
////	TL1 = 0xFD;		//设定定时初值
////	TH1 = 0xFD;		//设定定时器重装值
////	ET1 = 0;		//禁止定时器1中断
////	TR1 = 1;		//启动定时器1
////	ES = 1;
////	EA = 1;
//
//	//设置波特率 9600
//	TR1=1;//启动定时器1
//	TMOD=0X20;//8位自动重装载
//	TL1=0xFD;
//	TH1=0xFD;
//	
//	//设置串口
//	SM0=0;
//	SM1=1;//8位数据通信
////	REN=1;//允许接收
//	RI=0;
//	TI=0;
//	//串口中断设置
////	ES=1;//打开串口中断
//	EA=1;//打开单片机总中断	
//}
//
////---uart send a byte
//void UART_SendData(unsigned char  dat )
//{
//	SBUF = dat;
//	while(TI == 0);
//	TI = 0;
////	ES=1;
//}
//
////---uart send string
//void UART_SendString(char *s)
//{
//	while (*s)              
//	{
//		UART_SendData(*s++);
//	}
//}
//
//
/////---snr9816tts
//void snr9816tts_say_sentence(unsigned char  *sentence, unsigned char  len)
//{
//	unsigned int dat_len=0;
//	//head byte
//	UART_SendData(0xFD);
//	//length byte
//	dat_len = len+1;
//	UART_SendData(dat_len>>8);
//	UART_SendData(dat_len);
//	//cmd byte
//	UART_SendData(0x01);
//	//para byte
//	UART_SendData(0x01);
//	UART_SendString((char *)sentence);
//}
#include<reg51.h>
#include<string.h>
#include<fun.h>
unsigned char recv;
void UART_Init(void)
{
	//设置波特率 9600
	PCON |= 0x80;		//使能波特率倍速位SMOD

	TR1=1;//启动定时器1
	TMOD=0X20;//8位自动重装载
//	TL1=0xFD;
//	TH1=0xFD;
	TL1 = 0xFF;			//设置定时初始值
	TH1 = 0xFF;			//设置定时重载值

	//设置串口
	SM0=0;
	SM1=1;//8位数据通信
	REN=1;//允许接收
	RI=0;
	TI=0;
	//串口中断设置
	ES=1;//打开串口中断
	EA=1;//打开单片机总中断	
}
//void UART_SendData(unsigned char send)//发送单个数据
//{
//	SBUF=send;
//	while(TI!=1);
//	TI=0;
//	ES=1;
//}
//void UART_SendString(char *s)
//{
//	unsigned char len=strlen(s)-1;
//	unsigned char i;
//	for(i=0;i<len;i++)
//	UART_SendData(s[i]);
//	
//}
void UART_SendData(unsigned char  dat )
{
	SBUF = dat;
	while(TI == 0);
	TI = 0;
	ES=1;
}

//---uart send string
void UART_SendString(char *s)
{
	while (*s)              
	{
		UART_SendData(*s++);
	}
}
void snr9816tts_say_sentence(unsigned char  *sentence, unsigned char  len)
{
	unsigned int dat_len=0;
	//head byte
	UART_SendData(0xFD);
	//length byte
	dat_len = len+2;
	UART_SendData(dat_len>>8);
	UART_SendData(dat_len);
	//cmd byte
	UART_SendData(0x01);
	//para byte
	UART_SendData(0x01);
	UART_SendString((char *)sentence);
}
//void uart_sendarr(unsigned char *send,unsigned char num)//发送多个数据
//{
//	unsigned char i;
//
//	for(i=0;i<num;i++)
//	{
//		uart_send(send[i]);
//	}
//		
//}
//void recv_buf(unsigned char a)
//{
//	static unsigned char num,buf[10];
//	buf[num]=a;
//	if(buf[0]==0xa0)//数据头
//	{
//		num++;
//		if(num>4)//需要发送5个字节的数据
//		{
//			num=0;
//			if(buf[4]==0x0a)//数据尾
//			{
//				P0=0X0A;//填写内容	
//			}else //数据尾不正确
//			{
//				buf[0]=0;
//				num=0;
//			}
//		}
//	}else//数据头不正确
//	{
//		buf[0]=0;
//		num=0;
//	}		
//}
/*
interrupt 0: 外部中断0
interrupt 1：定时/计数器0
interrupt 2：外部中断1
interrupt 3: 定时/计数器1
interrupt 4：串口中断
*/
void uart()interrupt 4//串口中断
{	
    if(RI)
	{
		RI=0;
//		recv=SBUF;
//		recv_buf(recv);
	}
	
}