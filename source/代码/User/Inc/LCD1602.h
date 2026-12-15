#ifndef LCD1602_H
#define LCD1602_H

#include <stdint.h>

void LcdInit(void);
void LcdSetCursor(uint8_t row, uint8_t col);
void LcdWriteAt(uint8_t row, uint8_t col, const char *text);

#endif
