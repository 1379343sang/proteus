#ifndef LCD_H
#define LCD_H

#include <stdint.h>

void LCD_Init(void);
void LCD_Clear(void);
void LCD_ShowWelcome(void);
void LCD_ShowRunPage(void);
void LCD_UpdateSpeed(int32_t set_rpm, int32_t actual_rpm);
void LCD_DrawSpeedPoint(int32_t set_rpm, int32_t actual_rpm);

#endif
