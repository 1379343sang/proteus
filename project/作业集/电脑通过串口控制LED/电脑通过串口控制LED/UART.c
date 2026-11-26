#include <REGX52.H>

void UART_Init()
{
	SCON=0x50;      // Serial mode 1, REN enabled
	PCON &= 0x7F;   // SMOD=0
	TMOD &= 0x0F;
	TMOD |= 0x20;   // Timer1 mode 2, 8-bit auto reload
	TL1=0xF4;       // 2400bps @ 11.0592MHz
	TH1=0xF4;
	ET1=0;
	TR1=1;
	EA=1;
	ES=1;
}

void UART_SendByte(unsigned char Byte)
{
	SBUF=Byte;
	while(TI==0);
	TI=0;
}
