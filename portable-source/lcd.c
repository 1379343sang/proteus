#include "lcd.h"
#include "stm32f10x.h"

#define LCD_DATA_MASK       0x00FFU
#define LCD_CS1_PIN         8U
#define LCD_CS2_PIN         9U
#define LCD_RS_PIN          10U
#define LCD_RW_PIN          11U
#define LCD_E_PIN           12U
#define LCD_ERROR_RANGE_RPM 15L
#define LCD_SPEED_GRAPH_MAX_RPM 70L
#define LCD_GRAPH_TOP_Y     16U
#define LCD_GRAPH_BOTTOM_Y  63U
#define LCD_GRAPH_PAGES     6U

static const uint8_t g_glyph_huan[32] = {
  0x00,0x14,0x64,0x84,0x64,0x3C,0x10,0x0E,0xC8,0x08,0x28,0x18,0x00,0x00,0x00,0x00,
  0x00,0x08,0x06,0x01,0x06,0x10,0x08,0x06,0x01,0x06,0x08,0x10,0x00,0x00,0x00,0x00
};

static const uint8_t g_glyph_ying[32] = {
  0x00,0x22,0xE4,0x00,0xFC,0x04,0x82,0x00,0xFC,0x04,0x04,0xFC,0x00,0x00,0x00,0x00,
  0x00,0x10,0x0F,0x10,0x13,0x11,0x10,0x10,0x1F,0x10,0x12,0x13,0x00,0x00,0x00,0x00
};

static const uint8_t g_glyph_jin[32] = {
  0x00,0x20,0x22,0xE4,0x80,0x88,0xFE,0x88,0x88,0xFE,0x88,0x80,0x00,0x00,0x00,0x00,
  0x00,0x10,0x08,0x07,0x08,0x14,0x13,0x10,0x10,0x17,0x10,0x10,0x00,0x00,0x00,0x00
};

static const uint8_t g_glyph_ru[32] = {
  0x00,0x00,0x00,0x02,0x02,0xE4,0x18,0xE0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x10,0x08,0x04,0x03,0x00,0x00,0x00,0x03,0x04,0x08,0x10,0x00,0x00,0x00,0x00
};

static const uint8_t g_glyph_xi[32] = {
  0x00,0x00,0x04,0x24,0xB4,0xAC,0x64,0x62,0x22,0x12,0x82,0x00,0x00,0x00,0x00,0x00,
  0x00,0x10,0x09,0x05,0x01,0x11,0x1F,0x01,0x01,0x05,0x09,0x13,0x00,0x00,0x00,0x00
};

static const uint8_t g_glyph_tong[32] = {
  0x00,0x30,0xA8,0x66,0x10,0x00,0xC8,0xA8,0x9A,0x8C,0xA8,0xC8,0x00,0x00,0x00,0x00,
  0x00,0x09,0x09,0x05,0x05,0x10,0x08,0x07,0x00,0x0F,0x10,0x19,0x00,0x00,0x00,0x00
};

static uint8_t g_graph_page[LCD_GRAPH_PAGES][128];
static uint8_t g_graph_x = 0U;
static uint8_t g_last_graph_y = LCD_GRAPH_BOTTOM_Y;

static void LCD_SetPageColumn(uint8_t page, uint8_t x);

static uint8_t LCD_Font5x7(char ch, uint8_t col)
{
  static const uint8_t digits[10][5] = {
    {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39},
    {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}
  };
  static const uint8_t letters[26][5] = {
    {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36},
    {0x3E,0x41,0x41,0x41,0x22}, {0x7F,0x41,0x41,0x22,0x1C},
    {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01},
    {0x3E,0x41,0x49,0x49,0x7A}, {0x7F,0x08,0x08,0x08,0x7F},
    {0x00,0x41,0x7F,0x41,0x00}, {0x20,0x40,0x41,0x3F,0x01},
    {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40},
    {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F},
    {0x3E,0x41,0x41,0x41,0x3E}, {0x7F,0x09,0x09,0x09,0x06},
    {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7F,0x01,0x01},
    {0x3F,0x40,0x40,0x40,0x3F}, {0x1F,0x20,0x40,0x20,0x1F},
    {0x3F,0x40,0x38,0x40,0x3F}, {0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}
  };

  if (ch >= '0' && ch <= '9')
  {
    return digits[ch - '0'][col];
  }
  if (ch >= 'a' && ch <= 'z')
  {
    ch = (char)(ch - 'a' + 'A');
  }
  if (ch >= 'A' && ch <= 'Z')
  {
    return letters[ch - 'A'][col];
  }

  switch (ch)
  {
    case '+': return (uint8_t[]){0x08,0x08,0x3E,0x08,0x08}[col];
    case '-': return 0x08U;
    case ':': return (col == 1U || col == 2U) ? 0x36U : 0x00U;
    case ' ': return 0x00U;
    default: return 0x00U;
  }
}

static void LCD_Delay(void)
{
  volatile uint32_t i;

  for (i = 0U; i < 80U; i++)
  {
  }
}

static void LCD_ConfigOutputPin(uint8_t pin)
{
  volatile uint32_t *config_reg;
  uint8_t shift;

  if (pin < 8U)
  {
    config_reg = &GPIOC->CRL;
    shift = (uint8_t)(pin * 4U);
  }
  else
  {
    config_reg = &GPIOC->CRH;
    shift = (uint8_t)((pin - 8U) * 4U);
  }

  *config_reg &= ~(0x0FU << shift);
  *config_reg |=  (0x03U << shift);
}

static void LCD_WritePin(uint8_t pin, uint8_t state)
{
  if (state)
  {
    GPIOC->BSRR = (1U << pin);
  }
  else
  {
    GPIOC->BRR = (1U << pin);
  }
}

static void LCD_WriteDataBus(uint8_t data)
{
  GPIOC->ODR = (GPIOC->ODR & ~LCD_DATA_MASK) | data;
}

static void LCD_SelectChip(uint8_t chip)
{
  LCD_WritePin(LCD_CS1_PIN, chip == 1U);
  LCD_WritePin(LCD_CS2_PIN, chip == 0U);
}

static void LCD_WriteByte(uint8_t chip, uint8_t is_data, uint8_t value)
{
  LCD_SelectChip(chip);
  LCD_WritePin(LCD_RS_PIN, is_data);
  LCD_WritePin(LCD_RW_PIN, 0U);
  LCD_WriteDataBus(value);

  LCD_WritePin(LCD_E_PIN, 1U);
  LCD_Delay();
  LCD_WritePin(LCD_E_PIN, 0U);
  LCD_Delay();
}

static void LCD_WriteCommand(uint8_t chip, uint8_t command)
{
  LCD_WriteByte(chip, 0U, command);
}

static void LCD_WriteDisplayData(uint8_t chip, uint8_t data)
{
  LCD_WriteByte(chip, 1U, data);
}

static void LCD_WriteAt(uint8_t page, uint8_t x, uint8_t data)
{
  uint8_t chip = (x < 64U) ? 0U : 1U;

  LCD_SetPageColumn(page, x);
  LCD_WriteDisplayData(chip, data);
}

static void LCD_SetPageColumn(uint8_t page, uint8_t x)
{
  uint8_t chip = (x < 64U) ? 0U : 1U;
  uint8_t column = (uint8_t)(x % 64U);

  LCD_WriteCommand(chip, (uint8_t)(0xB8U | (page & 0x07U)));
  LCD_WriteCommand(chip, (uint8_t)(0x40U | column));
}

static void LCD_DrawChinese16(uint8_t x, uint8_t page, const uint8_t glyph[32])
{
  uint8_t row;
  uint8_t col;

  for (row = 0U; row < 2U; row++)
  {
    LCD_SetPageColumn((uint8_t)(page + row), x);
    for (col = 0U; col < 16U; col++)
    {
      uint8_t chip = ((x + col) < 64U) ? 0U : 1U;
      if ((x + col) == 64U)
      {
        LCD_SetPageColumn((uint8_t)(page + row), (uint8_t)(x + col));
      }
      LCD_WriteDisplayData(chip, glyph[row * 16U + col]);
    }
  }
}

static void LCD_DrawChar(uint8_t x, uint8_t page, char ch)
{
  uint8_t col;

  LCD_SetPageColumn(page, x);
  for (col = 0U; col < 5U; col++)
  {
    uint8_t chip = ((x + col) < 64U) ? 0U : 1U;
    if ((x + col) == 64U)
    {
      LCD_SetPageColumn(page, (uint8_t)(x + col));
    }
    LCD_WriteDisplayData(chip, LCD_Font5x7(ch, col));
  }
  LCD_WriteDisplayData((x + 5U < 64U) ? 0U : 1U, 0x00U);
}

static void LCD_DrawString(uint8_t x, uint8_t page, const char *text)
{
  while (*text != '\0' && x < 122U)
  {
    LCD_DrawChar(x, page, *text++);
    x = (uint8_t)(x + 6U);
  }
}

static void LCD_ClearRowArea(uint8_t page, uint8_t x_start, uint8_t x_end)
{
  uint8_t x;

  for (x = x_start; x < x_end; x++)
  {
    LCD_WriteAt(page, x, 0x00U);
  }
}

static void LCD_IntToText(int32_t value, char *buffer)
{
  char temp[12];
  uint8_t i = 0U;
  uint8_t j = 0U;
  uint32_t abs_value;

  if (value < 0)
  {
    buffer[j++] = '-';
    abs_value = (uint32_t)(-value);
  }
  else
  {
    buffer[j++] = '+';
    abs_value = (uint32_t)value;
  }

  do
  {
    temp[i++] = (char)('0' + (abs_value % 10U));
    abs_value /= 10U;
  } while (abs_value > 0U);

  while (i > 0U)
  {
    buffer[j++] = temp[--i];
  }
  buffer[j] = '\0';
}

static uint8_t LCD_ErrorToGraphY(int32_t error)
{
  int32_t value = error;

  if (value > LCD_ERROR_RANGE_RPM)
  {
    value = LCD_ERROR_RANGE_RPM;
  }
  else if (value < -LCD_ERROR_RANGE_RPM)
  {
    value = -LCD_ERROR_RANGE_RPM;
  }

  return (uint8_t)(47L - (value * 15L) / LCD_ERROR_RANGE_RPM);
}

static uint8_t LCD_SpeedToGraphY(int32_t rpm)
{
  int32_t value = rpm;
  int32_t y;

  if (value < 0)
  {
    value = -value;
  }
  if (value > LCD_SPEED_GRAPH_MAX_RPM)
  {
    value = LCD_SPEED_GRAPH_MAX_RPM;
  }

  y = (int32_t)LCD_GRAPH_BOTTOM_Y -
      (value * (int32_t)(LCD_GRAPH_BOTTOM_Y - LCD_GRAPH_TOP_Y)) / LCD_SPEED_GRAPH_MAX_RPM;

  if (y < (int32_t)LCD_GRAPH_TOP_Y)
  {
    y = (int32_t)LCD_GRAPH_TOP_Y;
  }
  else if (y > (int32_t)LCD_GRAPH_BOTTOM_Y)
  {
    y = (int32_t)LCD_GRAPH_BOTTOM_Y;
  }

  return (uint8_t)y;
}

static void LCD_GraphSetPixel(uint8_t x, uint8_t y)
{
  if (y >= LCD_GRAPH_TOP_Y && y <= LCD_GRAPH_BOTTOM_Y)
  {
    g_graph_page[(y - LCD_GRAPH_TOP_Y) / 8U][x] |= (uint8_t)(1U << ((y - LCD_GRAPH_TOP_Y) % 8U));
  }
}

static void LCD_GraphDrawVerticalLine(uint8_t x, uint8_t y1, uint8_t y2)
{
  uint8_t y;
  uint8_t start = y1;
  uint8_t end = y2;

  if (start > end)
  {
    start = y2;
    end = y1;
  }

  for (y = start; y <= end; y++)
  {
    LCD_GraphSetPixel(x, y);
  }
}

static void LCD_FlushGraphColumn(uint8_t x)
{
  uint8_t row;

  for (row = 0U; row < LCD_GRAPH_PAGES; row++)
  {
    LCD_WriteAt((uint8_t)(2U + row), x, g_graph_page[row][x]);
  }
}

void LCD_Init(void)
{
  uint8_t pin;

  RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;

  for (pin = 0U; pin <= 12U; pin++)
  {
    LCD_ConfigOutputPin(pin);
  }

  GPIOC->ODR &= ~(LCD_DATA_MASK | (1U << LCD_CS1_PIN) | (1U << LCD_CS2_PIN) |
                  (1U << LCD_RS_PIN) | (1U << LCD_RW_PIN) | (1U << LCD_E_PIN));

  LCD_Delay();
  LCD_WriteCommand(0U, 0x3FU);
  LCD_WriteCommand(1U, 0x3FU);
  LCD_WriteCommand(0U, 0xC0U);
  LCD_WriteCommand(1U, 0xC0U);
}

void LCD_Clear(void)
{
  uint8_t page;
  uint8_t chip;
  uint8_t col;

  for (page = 0U; page < 8U; page++)
  {
    for (chip = 0U; chip < 2U; chip++)
    {
      LCD_WriteCommand(chip, (uint8_t)(0xB8U | page));
      LCD_WriteCommand(chip, 0x40U);
      for (col = 0U; col < 64U; col++)
      {
        LCD_WriteDisplayData(chip, 0x00U);
      }
    }
  }
}

void LCD_ShowWelcome(void)
{
  uint8_t x = 16U;
  uint8_t page = 3U;

  LCD_Clear();
  LCD_DrawChinese16(x, page, g_glyph_huan);
  LCD_DrawChinese16((uint8_t)(x + 16U), page, g_glyph_ying);
  LCD_DrawChinese16((uint8_t)(x + 32U), page, g_glyph_jin);
  LCD_DrawChinese16((uint8_t)(x + 48U), page, g_glyph_ru);
  LCD_DrawChinese16((uint8_t)(x + 64U), page, g_glyph_xi);
  LCD_DrawChinese16((uint8_t)(x + 80U), page, g_glyph_tong);
}

void LCD_ShowRunPage(void)
{
  uint8_t row;
  uint8_t x;

  LCD_Clear();
  LCD_DrawString(0U, 0U, "REF:");

  for (row = 0U; row < LCD_GRAPH_PAGES; row++)
  {
    for (x = 0U; x < 128U; x++)
    {
      g_graph_page[row][x] = 0x00U;
    }
  }
  g_graph_x = 0U;
  g_last_graph_y = LCD_GRAPH_BOTTOM_Y;

  for (x = 0U; x < 128U; x++)
  {
    LCD_FlushGraphColumn(x);
  }
}

void LCD_UpdateSpeed(int32_t set_rpm, int32_t actual_rpm)
{
  char text[14];

  LCD_ClearRowArea(0U, 30U, 100U);

  LCD_IntToText(set_rpm, text);
  LCD_DrawString(30U, 0U, text);
  (void)actual_rpm;
}

void LCD_DrawSpeedPoint(int32_t set_rpm, int32_t actual_rpm)
{
  uint8_t row;
  int32_t error = actual_rpm - set_rpm;
  uint8_t act_y = LCD_SpeedToGraphY(actual_rpm);
  uint8_t old_error_y = LCD_ErrorToGraphY(error);

  for (row = 0U; row < LCD_GRAPH_PAGES; row++)
  {
    g_graph_page[row][g_graph_x] = 0x00U;
  }

  LCD_GraphDrawVerticalLine(g_graph_x, g_last_graph_y, act_y);
  g_last_graph_y = act_y;
  (void)old_error_y;
  (void)error;

  LCD_FlushGraphColumn(g_graph_x);
  g_graph_x = (uint8_t)((g_graph_x + 1U) % 128U);
}
