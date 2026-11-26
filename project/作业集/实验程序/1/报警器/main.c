#include <REGX52.H>

typedef unsigned char u8;
typedef unsigned int u16;

sbit SWITCH = P3^2;

void Delay500ms(void)
{
    u16 i;
    u8 j;

    /*
     * 12MHz crystal: 8051 machine cycle is about 1us.
     * This software delay is close to 0.5s in a simple Keil C51 build.
     */
    for (i = 0; i < 500; i++)
    {
        for (j = 0; j < 120; j++);
    }
}

void main(void)
{
    u8 ledIndex = 0;

    P1 = 0x00;
    SWITCH = 1;

    while (1)
    {
        P1 = 0x01 << ledIndex;
        Delay500ms();

        if (SWITCH == 1)
        {
            ledIndex++;
            if (ledIndex >= 8)
            {
                ledIndex = 0;
            }
        }
        else
        {
            if (ledIndex == 0)
            {
                ledIndex = 7;
            }
            else
            {
                ledIndex--;
            }
        }
    }
}
