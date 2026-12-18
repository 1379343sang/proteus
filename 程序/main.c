#include <reg51.h>
#include "matrix.h"

#define FOSC_HZ 12000000UL
#define TIMER0_RELOAD (65536UL - FOSC_HZ / 12000UL)
#define SCROLL_FRAMES 12
#define CENTER_FRAMES 32
#define PAUSE_FRAMES 100
#define DIGIT_SPACING 2

/* Daniel Hepper's font8x8_basic, public domain VGA glyphs.
 * Transposed into columns. Bit 0 is the top pixel.
 * https://github.com/dhepper/font8x8/blob/master/font8x8_basic.h
 */
static unsigned char code digit_columns[] = {
    0x00, 0x27, 0x67, 0x45, 0x45, 0x7D, 0x39, 0x00, 0x00, 0x00,  /* 5 */
    0x3E, 0x7F, 0x71, 0x59, 0x4D, 0x7F, 0x3E, 0x00, 0x00, 0x00,  /* 0 */
    0x00, 0x22, 0x63, 0x49, 0x49, 0x7F, 0x36, 0x00, 0x00, 0x00,  /* 3 */
    0x18, 0x1C, 0x16, 0x53, 0x7F, 0x7F, 0x50, 0x00  /* 4 */
};

static unsigned char scan_row;
static unsigned char next_column;
static unsigned char center_column = MATRIX_WIDTH;
static unsigned char frames_left = 1;

static void advance_scroll(void)
{
    unsigned char column = 0;

    if (next_column < sizeof(digit_columns)) {
        column = digit_columns[next_column];
    }
    matrix_shift_left(column);
    ++next_column;

    if (next_column == sizeof(digit_columns) + MATRIX_WIDTH) {
        next_column = 0;
        center_column = MATRIX_WIDTH;
        frames_left = PAUSE_FRAMES;
    } else if (next_column == center_column && next_column <= sizeof(digit_columns)) {
        /* Hold the full glyph in the eight-column window briefly. */
        frames_left = CENTER_FRAMES;
        center_column += MATRIX_WIDTH + DIGIT_SPACING;
    } else {
        frames_left = SCROLL_FRAMES;
    }
}

void timer0_isr(void) interrupt 1
{
    TH0 = (unsigned char)(TIMER0_RELOAD >> 8);
    TL0 = (unsigned char)TIMER0_RELOAD;

    if (scan_row == 0 && --frames_left == 0) {
        advance_scroll();
    }
    matrix_scan(scan_row);
    scan_row = (scan_row + 1) & (MATRIX_ROWS - 1);
}

void main(void)
{
    matrix_init();
    TMOD = (TMOD & 0xF0) | 0x01;
    TH0 = (unsigned char)(TIMER0_RELOAD >> 8);
    TL0 = (unsigned char)TIMER0_RELOAD;
    TF0 = 0;
    ET0 = 1;
    EA = 1;
    TR0 = 1;

    for (;;) {
        /* Timer 0 handles scanning and scrolling. */
    }
}
