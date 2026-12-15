#include <reg51.h>
#include "matrix.h"

sbit row_a = P0^0;
sbit row_b = P0^1;
sbit row_c = P0^2;
sbit row_enable = P0^3;
sbit shift_data = P0^4;
sbit shift_clock = P0^5;
sbit latch_clock = P0^6;

/* Each row has a left and right byte. Bit 7 is the leftmost pixel. */
static unsigned char frame[MATRIX_ROWS][2];

void matrix_init(void)
{
    row_enable = 0;
    row_a = 0;
    row_b = 0;
    row_c = 0;
    shift_data = 0;
    shift_clock = 0;
    latch_clock = 0;
}

void matrix_clear(void)
{
    unsigned char row;

    for (row = 0; row < MATRIX_ROWS; ++row) {
        frame[row][0] = 0;
        frame[row][1] = 0;
    }
}

void matrix_shift_left(unsigned char column)
{
    unsigned char row;

    for (row = 0; row < MATRIX_ROWS; ++row) {
        frame[row][0] = (frame[row][0] << 1) | (frame[row][1] >> 7);
        frame[row][1] = (frame[row][1] << 1) | (column & 1);
        column >>= 1;
    }
}

static void shift_byte(unsigned char pixels)
{
    unsigned char bit_index;

    /* Send LSB first so Q0 receives bit 7 and drives the leftmost LED. */
    for (bit_index = 0; bit_index < 8; ++bit_index) {
        shift_clock = 0;
        shift_data = (pixels & 1) != 0;
        shift_clock = 1;
        pixels >>= 1;
    }
}

void matrix_scan(unsigned char row)
{
    /* Blank during the latch and row-address change. Send U4 first. */
    row_enable = 0;
    latch_clock = 0;
    shift_byte(frame[row][1]);
    shift_byte(frame[row][0]);
    latch_clock = 1;

    row_a = (row & 1) != 0;
    row_b = (row & 2) != 0;
    row_c = (row & 4) != 0;
    row_enable = 1;
}
