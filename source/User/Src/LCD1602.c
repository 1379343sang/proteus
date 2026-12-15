#include "LCD1602.h"
#include "main.h"
#include "Delay.h"

#define LCD_RS GPIO_PIN_2
#define LCD_E  GPIO_PIN_3
#define LCD_LOW_DATA (GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7)
#define LCD_MID_DATA (GPIO_PIN_13 | GPIO_PIN_14)
#define LCD_HIGH_DATA (GPIO_PIN_13 | GPIO_PIN_14)

/* D0-D3: PB4-PB7; D4-D5: PB13-PB14; D6-D7: PA13-PA14. */
static void LcdWriteByte(GPIO_PinState rs, uint8_t value)
{
    uint32_t data_b = ((uint32_t)(value & 0x0FU) << 4) |
                      ((uint32_t)(value & 0x30U) << 9);
    uint32_t data_a = (uint32_t)(value & 0xC0U) << 7;

    HAL_GPIO_WritePin(GPIOB, LCD_RS, rs);
    HAL_GPIO_WritePin(GPIOB, LCD_LOW_DATA | LCD_MID_DATA, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, LCD_HIGH_DATA, GPIO_PIN_RESET);
    if (data_b != 0U) {
        HAL_GPIO_WritePin(GPIOB, data_b, GPIO_PIN_SET);
    }
    if (data_a != 0U) {
        HAL_GPIO_WritePin(GPIOA, data_a, GPIO_PIN_SET);
    }

    /* Keep the bus stable before E, then leave time for the write to complete. */
    Delay_us(10);
    HAL_GPIO_WritePin(GPIOB, LCD_E, GPIO_PIN_SET);
    Delay_us(15);
    HAL_GPIO_WritePin(GPIOB, LCD_E, GPIO_PIN_RESET);
    /* Use the HAL tick for the write recovery time in Proteus. */
    HAL_Delay(2);
}

void LcdInit(void)
{
    GPIO_InitTypeDef gpio = {0};

    gpio.Pin = LCD_RS | LCD_E | LCD_LOW_DATA | LCD_MID_DATA;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_WritePin(GPIOB, gpio.Pin, GPIO_PIN_RESET);
    HAL_GPIO_Init(GPIOB, &gpio);
    gpio.Pin = LCD_HIGH_DATA;
    HAL_GPIO_WritePin(GPIOA, gpio.Pin, GPIO_PIN_RESET);
    HAL_GPIO_Init(GPIOA, &gpio);

    /* R/W is grounded; wait for the controller after power-up and clear. */
    HAL_Delay(50);
    LcdWriteByte(GPIO_PIN_RESET, 0x30);
    HAL_Delay(5);
    LcdWriteByte(GPIO_PIN_RESET, 0x30);
    Delay_us(200);
    LcdWriteByte(GPIO_PIN_RESET, 0x30);
    LcdWriteByte(GPIO_PIN_RESET, 0x38);
    LcdWriteByte(GPIO_PIN_RESET, 0x08);
    LcdWriteByte(GPIO_PIN_RESET, 0x01);
    HAL_Delay(3);
    LcdWriteByte(GPIO_PIN_RESET, 0x06);
    LcdWriteByte(GPIO_PIN_RESET, 0x0E);  /* Display and underline cursor on. */
}

void LcdSetCursor(uint8_t row, uint8_t col)
{
    uint8_t row_address = row == 0 ? 0x80 : 0xC0;
    LcdWriteByte(GPIO_PIN_RESET, row_address + col);
}

void LcdWriteAt(uint8_t row, uint8_t col, const char *text)
{
    LcdSetCursor(row, col);
    while (col < 16 && *text != '\0') {
        LcdWriteByte(GPIO_PIN_SET, (uint8_t)*text++);
        ++col;
    }
}
