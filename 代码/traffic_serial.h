#ifndef TRAFFIC_SERIAL_H
#define TRAFFIC_SERIAL_H

#include <reg52.h>

#define CMD_START 'R'
#define CMD_PAUSE 'P'
#define CMD_STOP  'S'

/* Timer 1 mode 2, SMOD=0: 9600 baud at 11.0592 MHz (8 data bits, no parity). */
static void init_uart(unsigned char control)
{
    PCON &= 0x7f;
    TMOD = (TMOD & 0x0f) | 0x20;
    TH1 = TL1 = 0xfd;
    SCON = control;
    TR1 = 1;
}

#endif
