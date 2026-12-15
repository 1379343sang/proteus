#ifndef SEG_DISPLAY_H
#define SEG_DISPLAY_H

#include <stdint.h>

enum {
    SEG_DISPLAY_DIGITS = 4,
    SEG_DISPLAY_SEGMENTS = 8,
    SEG_DISPLAY_NO_DOT = SEG_DISPLAY_DIGITS
};

void SegDisplay_Init(void);
void SegDisplay_Show(const char text[SEG_DISPLAY_DIGITS], uint8_t dot_at);
void SegDisplay_ScanTick(void);

#endif
