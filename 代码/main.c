#include <reg52.h>

typedef unsigned char uchar;
typedef unsigned int uint;

#define EAST_WEST 0
#define NORTH_SOUTH 1

#define GREEN_SECONDS 30
#define YELLOW_SECONDS 5
#define TICKS_PER_SECOND 400
#define HALF_SECOND 200
#define DEBOUNCE_TICKS 8

#define KEY_START 0x10
#define KEY_PAUSE 0x20
#define KEY_STOP  0x40
#define KEY_MASK (KEY_START | KEY_PAUSE | KEY_STOP)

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

uchar data stable_keys;
uchar data key_samples[3];

static void scan_keys(void)
{
    uchar raw, mask, index, pressed;

    /* P1.4 starts, P1.5 pauses and P1.6 stops. All are active low. */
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

    if (pressed & KEY_STOP)
    {
        mode = STOPPED;
        P2 = 0;
    }
    else if (pressed & KEY_START)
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
    else if ((pressed & KEY_PAUSE) && mode == RUNNING)
    {
        /* Capture the four digits of the last displayed frame. */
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

    /* AT89C52, 11.0592 MHz: 1152 machine cycles per 1.25 ms half-slot. */
    T2CON = 0;
    RCAP2H = TH2 = 0xfb;
    RCAP2L = TL2 = 0x80;
    TR2 = 1;

    for (;;)
    {
        wait_half_slot();
        scan_keys();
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
    }
}
