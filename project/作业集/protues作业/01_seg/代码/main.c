#include "reg51.h"
#define uchar unsigned char
#define uint unsigned int

uchar seg[]={0xc0,0xf9,0xa4,0xb0,0x99,0x92,0x82,0xf8,0x80,0x90};
uchar buf[]={1,4,2,9,0,6,2,0};
uchar wei[]={0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80};

void delay(uint t)
{
    uint i,j;
    for(i=0;i<t;i++)
    {
        for(j=0;j<120;j++);
    }
}
void disp()
{
    uchar i;
    for(i=0;i<8;i++)
    {
        P0=seg[buf[i]];
        P2=wei[i];
        delay(5);
			  P2=0x00;
    }
}
void main()
{
    while(1)
    {
        disp();
    }
}