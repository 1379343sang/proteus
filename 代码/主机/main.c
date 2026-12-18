#include "../traffic_serial.h"

typedef unsigned char uchar;

#define KEY_START 0x10
#define KEY_PAUSE 0x20
#define KEY_STOP  0x40
#define KEY_MASK (KEY_START | KEY_PAUSE | KEY_STOP)
#define DEBOUNCE_TICKS 8

uchar data stable_keys;
uchar data key_samples[3];

static uchar pressed_keys(void)
{
    uchar raw, mask, index, pressed;

    /* P1.4 starts, P1.5 pauses, and P1.6 stops. All are active low. */
    raw = (uchar)~P1 & KEY_MASK;
    mask = KEY_START;
    pressed = 0;
    for (index = 0; index < sizeof(key_samples); ++index)
    {
        if ((raw & mask) == (stable_keys & mask))
            key_samples[index] = 0;
        else if (++key_samples[index] == DEBOUNCE_TICKS)
        {
            stable_keys ^= mask;
            pressed |= stable_keys & mask;
            key_samples[index] = 0;
        }
        mask <<= 1;
    }
    return pressed;
}

static void send_command(uchar command)
{
    TI = 0;
    SBUF = command;
    while (!TI)
        ;
    TI = 0;
}

void main(void)
{
    uchar pressed;

    P1 = 0xff;
    init_uart(0x40);             /* UART mode 1, transmit only. */

    /* Timer 2 gives a 2.5 ms key sample at 11.0592 MHz. */
    T2CON = 0;
    RCAP2H = TH2 = 0xf7;
    RCAP2L = TL2 = 0x00;
    TR2 = 1;

    for (;;)
    {
        while (!TF2)
            ;
        TF2 = 0;
        pressed = pressed_keys();
        if (pressed & KEY_STOP)
            send_command(CMD_STOP);
        else if (pressed & KEY_START)
            send_command(CMD_START);
        else if (pressed & KEY_PAUSE)
            send_command(CMD_PAUSE);
    }
}
