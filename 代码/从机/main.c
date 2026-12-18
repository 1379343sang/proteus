#include "../traffic_serial.h"

typedef unsigned char uchar;
typedef unsigned int uint;

#define EAST_WEST 0
#define NORTH_SOUTH 1

#define GREEN_SECONDS 30
#define YELLOW_SECONDS 5
#define TICKS_PER_SECOND 400
#define HALF_SECOND 200
#define DEBOUNCE_TICKS 8

#define GREEN_EW  0x01
#define YELLOW_EW 0x04
#define RED_EW    0x08
#define GREEN_NS  0x80
#define YELLOW_NS 0x20
#define RED_NS    0x40

#define STOPPED 0
#define RUNNING 1
#define PAUSED  2

/* W0/W1 select the east-west pair. W2/W3 select the north-south pair. */
uchar code digit_select[] = {0xfe, 0xfd, 0xfb, 0xf7};
uchar code segments[] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d,
                         0x7d, 0x07, 0x7f, 0x6f};

uchar data mode;
uchar data direction;
bit yellow_phase;
uchar data seconds_left;
uint data second_ticks;
uchar data shown[2];
uchar data paused_digits[4];
uchar data digit_index;

static void receive_command(void)
{
    uchar command;

    if (!RI)
        return;
    command = SBUF;
    RI = 0;

    if (command == CMD_STOP)
    {
        mode = STOPPED;
        P2 = 0;
    }
    else if (command == CMD_START)
    {
        if (mode == STOPPED)
        {
            direction = NORTH_SOUTH;
            yellow_phase = 0;
            seconds_left = GREEN_SECONDS;
            second_ticks = 0;
            digit_index = 0;
        }
        mode = RUNNING;
    }
    else if (command == CMD_PAUSE && mode == RUNNING)
    {
        /* Snapshot the four digits from the last published frame. */
        paused_digits[0] = shown[EAST_WEST] / 10;
        paused_digits[1] = shown[EAST_WEST] % 10;
        paused_digits[2] = shown[NORTH_SOUTH] / 10;
        paused_digits[3] = shown[NORTH_SOUTH] % 10;
        mode = PAUSED;
    }
}

static void update_countdown(void)
{
    /* Change both displayed numbers at the same scan-frame boundary. */
    if (++second_ticks < TICKS_PER_SECOND || digit_index != 0)
        return;

    second_ticks -= TICKS_PER_SECOND;
    if (--seconds_left != 0)
        return;

    if (yellow_phase)
    {
        yellow_phase = 0;
        direction ^= 1;
        seconds_left = GREEN_SECONDS;
    }
    else
    {
        yellow_phase = 1;
        seconds_left = YELLOW_SECONDS;
    }
}

static void publish_frame(void)
{
    uchar lights;

    lights = (direction == NORTH_SOUTH) ? RED_EW : RED_NS;
    shown[direction] = seconds_left;
    if (yellow_phase)
    {
        shown[direction ^ 1] = seconds_left;
        if (second_ticks < HALF_SECOND)
            lights |= (direction == NORTH_SOUTH) ? YELLOW_NS : YELLOW_EW;
    }
    else
    {
        shown[direction ^ 1] = seconds_left + YELLOW_SECONDS;
        lights |= (direction == NORTH_SOUTH) ? GREEN_NS : GREEN_EW;
    }
    P2 = lights;
}

static void wait_half_slot(void)
{
    while (!TF2)
        ;
    TF2 = 0;
}

void main(void)
{
    uchar seconds, digit;

    P0 = 0;
    P1 = 0xff;
    P2 = 0;
    init_uart(0x50);             /* UART mode 1, receive enabled. */

    /* AT89C52, 11.0592 MHz: 1152 machine cycles per 1.25 ms half-slot. */
    T2CON = 0;
    RCAP2H = TH2 = 0xfb;
    RCAP2L = TL2 = 0x80;
    TR2 = 1;

    for (;;)
    {
        wait_half_slot();
        receive_command();
        if (mode == RUNNING)
        {
            update_countdown();
            if (digit_index == 0)
                publish_frame();
        }

        /* Disable all commons before changing the shared segment lines. */
        P1 = 0xff;
        if (mode == STOPPED)
            P0 = 0;
        else if (mode == PAUSED)
            P0 = segments[paused_digits[digit_index]];
        else
        {
            seconds = shown[digit_index >> 1];
            digit = (digit_index & 1) ? seconds % 10 : seconds / 10;
            P0 = segments[digit];
        }
        wait_half_slot();
        if (mode != STOPPED)
        {
            P1 = digit_select[digit_index];
            digit_index = (digit_index + 1) & 3;
        }
        receive_command();
    }
}
