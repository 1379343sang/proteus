#include <reg51.h>
#include "matrix.h"

/* Match the crystal frequency configured for the AT89C51. */
#define FOSC_HZ 24000000UL
#define TIMER0_RELOAD (65536UL - FOSC_HZ / 12000UL)
#define SCROLL_BASE_FRAMES 7
#define PAUSE_FRAMES 100
#define DEBOUNCE_FRAMES 3

sbit mode_key = P3^4;

/* Each byte holds one column, with bit 0 at the top. */
static unsigned char code text_columns[] = {
    0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x00, 0x00,  /* U+4E00 */
    0x00, 0x80, 0x89, 0x89, 0xF9, 0x9F, 0x89, 0x89, 0x89, 0xF9, 0x81, 0x80, 0x00, 0x00, 0x00,  /* U+4E94 */
    0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x00, 0x00,  /* U+4E00 */
    0x08, 0x08, 0x08, 0xFF, 0x08, 0x08, 0x08, 0x00  /* U+5341 */
};
static unsigned char code heart_columns[] = {
    0x06, 0x1F, 0x3F, 0x7E, 0x7E, 0x3F, 0x1F, 0x06
};

static unsigned char scan_row;
static unsigned char next_column;
static unsigned char frames_left = 1;
static unsigned char key_count;
static bit key_released = 1;
static bit show_heart;
static bit scroll_extra_frame;

static bit pressed(void)
{
    if (mode_key == key_released) {
        key_count = 0;
        return 0;
    }
    if (++key_count < DEBOUNCE_FRAMES) {
        return 0;
    }
    key_count = 0;
    key_released = mode_key;
    return !key_released;
}

static void advance_scroll(void)
{
    unsigned char column = 0;
    unsigned char width;

    if (show_heart) {
        width = sizeof(heart_columns);
        if (next_column < width) {
            column = heart_columns[next_column];
        }
    } else {
        width = sizeof(text_columns);
        if (next_column < width) {
            column = text_columns[next_column];
        }
    }

    matrix_shift_left(column);
    ++next_column;
    if (next_column == width + MATRIX_WIDTH) {
        next_column = 0;
        frames_left = PAUSE_FRAMES;
    } else {
        /* Alternate 7 and 8 full scans to average 60 ms per column. */
        frames_left = scroll_extra_frame ? SCROLL_BASE_FRAMES + 1 : SCROLL_BASE_FRAMES;
        scroll_extra_frame = !scroll_extra_frame;
    }
}

void timer0_isr(void) interrupt 1
{
    TH0 = (unsigned char)(TIMER0_RELOAD >> 8);
    TL0 = (unsigned char)TIMER0_RELOAD;

    if (scan_row == 0) {
        if (pressed()) {
            show_heart = !show_heart;
            matrix_clear();
            next_column = 0;
            scroll_extra_frame = 0;
            frames_left = 1;
        }
        if (--frames_left == 0) {
            advance_scroll();
        }
    }
    matrix_scan(scan_row);
    scan_row = (scan_row + 1) & (MATRIX_ROWS - 1);
}

void main(void)
{
    matrix_init();
    mode_key = 1;

    TMOD = (TMOD & 0xF0) | 0x01;
    TH0 = (unsigned char)(TIMER0_RELOAD >> 8);
    TL0 = (unsigned char)TIMER0_RELOAD;
    TF0 = 0;
    ET0 = 1;
    EA = 1;
    TR0 = 1;

    for (;;) {
        /* Timer 0 handles scanning, scrolling and the mode key. */
    }
}
