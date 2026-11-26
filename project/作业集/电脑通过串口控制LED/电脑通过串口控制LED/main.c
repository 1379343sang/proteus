#include <REGX52.H>
#include "Delay.h"
#include "UART.h"


sbit ModeKey=P2^4;

#define UART_CMD        0x55
#define UART_REPLY      0x41
#define MODE_INTERRUPT  0
#define MODE_QUERY      1

unsigned char UART_Mode=MODE_INTERRUPT;

void UART_HandleByte(unsigned char Byte)
{
	if(Byte==UART_CMD)
	{
		UART_SendByte(UART_REPLY);
	}
}

void Key_Scan()
{
	ModeKey=1;
	if(ModeKey==0)
	{
		Delay(20);
		if(ModeKey==0)
		{
			UART_Mode=!UART_Mode;
			ES=(UART_Mode==MODE_INTERRUPT);
			while(ModeKey==0);
			Delay(20);
		}
	}
}

void UART_Poll()
{
	unsigned char Byte;

	if(RI==1)
	{
		Byte=SBUF;
		RI=0;
		UART_HandleByte(Byte);
	}
}

void main()
{
	UART_Init();
	ModeKey=1;
	ES=1;

	while(1)
	{
		Key_Scan();
		if(UART_Mode==MODE_QUERY)
		{
			UART_Poll();
		}
	}
}

void UART_Routine() interrupt 4
{
	unsigned char Byte;

	if(RI==1)
	{
		Byte=SBUF;
		RI=0;

		if(UART_Mode==MODE_INTERRUPT)
		{
			UART_HandleByte(Byte);
		}
	}
}



