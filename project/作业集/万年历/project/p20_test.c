#include <REG52.H>

sbit P20_OUT = P2^0;
sbit LED = P1^3;

void DelayUs(unsigned int us)
{
    unsigned int reload;

    while (us > 0)
    {
        if (us > 60000)
        {
            reload = 65536 - 60000;
            us -= 60000;
        }
        else
        {
            reload = 65536 - us;
            us = 0;
        }

        TMOD &= 0xF0;
        TMOD |= 0x01;
        TH0 = reload / 256;
        TL0 = reload % 256;
        TF0 = 0;
        TR0 = 1;
        while (TF0 == 0);
        TR0 = 0;
        TF0 = 0;
    }
}

void DelayMs(unsigned int ms)
{
    while (ms--)
    {
        DelayUs(1000);
    }
}

void main(void)
{
    LED = 0;

    while (1)
    {
        P20_OUT = 0;
        DelayMs(500);
        P20_OUT = 1;
        DelayMs(500);
    }
}
