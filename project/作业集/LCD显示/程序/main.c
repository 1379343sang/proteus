#include <REGX52.H>

#define LCD_DATA P3

sbit LCD_RS = P1^0;
sbit LCD_E  = P1^1;

sbit DS18B20_DQ  = P2^0;
sbit DS1302_RST  = P2^1;
sbit DS1302_SCLK = P2^2;
sbit DS1302_IO   = P2^3;

#define DS1302_SEC_W   0x80
#define DS1302_SEC_R   0x81
#define DS1302_MIN_W   0x82
#define DS1302_MIN_R   0x83
#define DS1302_HOUR_W  0x84
#define DS1302_HOUR_R  0x85
#define DS1302_DATE_W  0x86
#define DS1302_DATE_R  0x87
#define DS1302_MONTH_W 0x88
#define DS1302_MONTH_R 0x89
#define DS1302_YEAR_W  0x8C
#define DS1302_YEAR_R  0x8D
#define DS1302_WP_W    0x8E

#define DS18B20_SKIP_ROM        0xCC
#define DS18B20_CONVERT_T       0x44
#define DS18B20_READ_SCRATCHPAD 0xBE

#define DS18B20_RESET_LOW_US       700
#define DS18B20_RESET_WAIT_US      90
#define DS18B20_RESET_RELEASE_US   700
#define DS18B20_SLOT_US            150
#define DS18B20_WRITE1_LOW_US      6
#define DS18B20_WRITE0_LOW_US      120
#define DS18B20_READ_LOW_US        6
#define DS18B20_READ_SAMPLE_US     15
#define DS18B20_CONVERT_MS         1000
#define DS18B20_BYTE_WRITE_MS      10

typedef unsigned char u8;
typedef unsigned int u16;

typedef struct
{
    u8 year;
    u8 month;
    u8 date;
    u8 hour;
    u8 min;
    u8 sec;
} ds1302_time_t;

typedef struct
{
    u8 ok;
    u8 negative;
    u16 value10;
} ds18b20_temp_t;

void DelayUs(u16 us)
{
    u16 reload;

    while (us > 0)
    {
        if (us > 60000)
        {
            reload = 65536 - 60000;
            us -= 60000;
        }
        else
        {
            reload = 65536 - us;
            us = 0;
        }

        TMOD &= 0xF0;
        TMOD |= 0x01;
        TH0 = reload / 256;
        TL0 = reload % 256;
        TF0 = 0;
        TR0 = 1;
        while (TF0 == 0);
        TR0 = 0;
        TF0 = 0;
    }
}

void DelayMs(u16 ms)
{
    while (ms--)
    {
        DelayUs(1000);
    }
}

void LcdWriteCmd(u8 cmd)
{
    LCD_RS = 0;
    LCD_DATA = cmd;
    LCD_E = 1;
    DelayUs(5);
    LCD_E = 0;
    DelayMs(2);
}

void LcdWriteData(u8 dat)
{
    LCD_RS = 1;
    LCD_DATA = dat;
    LCD_E = 1;
    DelayUs(5);
    LCD_E = 0;
    DelayMs(2);
}

void LcdSetCursor(u8 row, u8 col)
{
    if (row == 0)
    {
        LcdWriteCmd(0x80 + col);
    }
    else
    {
        LcdWriteCmd(0xC0 + col);
    }
}

void LcdShowString(u8 row, u8 col, char *str)
{
    LcdSetCursor(row, col);
    while (*str != '\0')
    {
        LcdWriteData(*str++);
    }
}

void LcdShowDec2(u8 dat)
{
    LcdWriteData(dat / 10 + '0');
    LcdWriteData(dat % 10 + '0');
}

void LcdShowHex1(u8 dat)
{
    dat &= 0x0F;
    if (dat < 10)
    {
        LcdWriteData(dat + '0');
    }
    else
    {
        LcdWriteData(dat - 10 + 'A');
    }
}

void LcdShowHex2(u8 dat)
{
    LcdShowHex1(dat >> 4);
    LcdShowHex1(dat);
}

void LcdShowTempValue(ds18b20_temp_t temp)
{
    u16 integer;
    u8 decimal;

    if (!temp.ok)
    {
        LcdWriteData('E');
        LcdWriteData('R');
        LcdWriteData('R');
        LcdWriteData(' ');
        LcdWriteData(' ');
        return;
    }

    integer = temp.value10 / 10;
    decimal = temp.value10 % 10;

    if (temp.negative)
    {
        LcdWriteData('-');
        if (integer >= 10)
        {
            LcdWriteData(integer / 10 % 10 + '0');
            LcdWriteData(integer % 10 + '0');
        }
        else
        {
            LcdWriteData(integer + '0');
        }
    }
    else if (integer >= 100)
    {
        LcdWriteData(integer / 100 + '0');
        LcdWriteData(integer / 10 % 10 + '0');
        LcdWriteData(integer % 10 + '0');
    }
    else if (integer >= 10)
    {
        LcdWriteData(' ');
        LcdWriteData(integer / 10 + '0');
        LcdWriteData(integer % 10 + '0');
    }
    else
    {
        LcdWriteData(' ');
        LcdWriteData(' ');
        LcdWriteData(integer + '0');
    }

    LcdWriteData('.');
    LcdWriteData(decimal + '0');

    if ((!temp.negative && integer < 100) || (temp.negative && integer < 10))
    {
        LcdWriteData(' ');
    }
}

void LcdInit(void)
{
    LCD_E = 0;
    DelayMs(20);
    LcdWriteCmd(0x38);
    LcdWriteCmd(0x0C);
    LcdWriteCmd(0x06);
    LcdWriteCmd(0x01);
}

void DS1302_Delay(void)
{
    u8 i;

    for (i = 0; i < 3; i++);
}

u8 DecToBcd(u8 dat)
{
    return (dat / 10 * 16) + (dat % 10);
}

u8 BcdToDec(u8 dat)
{
    return (dat / 16 * 10) + (dat % 16);
}

void DS1302_WriteByte(u8 dat)
{
    u8 i;

    for (i = 0; i < 8; i++)
    {
        DS1302_IO = dat & 0x01;
        DS1302_Delay();
        DS1302_SCLK = 1;
        DS1302_Delay();
        DS1302_SCLK = 0;
        dat >>= 1;
    }
}

u8 DS1302_ReadByte(void)
{
    u8 i;
    u8 dat = 0;

    DS1302_IO = 1;

    for (i = 0; i < 8; i++)
    {
        dat >>= 1;
        if (DS1302_IO)
        {
            dat |= 0x80;
        }
        DS1302_SCLK = 1;
        DS1302_Delay();
        DS1302_SCLK = 0;
        DS1302_Delay();
    }

    return dat;
}

void DS1302_WriteReg(u8 addr, u8 dat)
{
    DS1302_RST = 0;
    DS1302_SCLK = 0;
    DS1302_RST = 1;
    DS1302_WriteByte(addr);
    DS1302_WriteByte(dat);
    DS1302_RST = 0;
}

u8 DS1302_ReadReg(u8 addr)
{
    u8 dat;

    DS1302_RST = 0;
    DS1302_SCLK = 0;
    DS1302_RST = 1;
    DS1302_WriteByte(addr);
    dat = DS1302_ReadByte();
    DS1302_RST = 0;
    DS1302_IO = 1;

    return dat;
}

void DS1302_Init(void)
{
    u8 sec;

    DS1302_RST = 0;
    DS1302_SCLK = 0;
    DS1302_IO = 1;

    sec = DS1302_ReadReg(DS1302_SEC_R);
    if (sec & 0x80)
    {
        DS1302_WriteReg(DS1302_WP_W, 0x00);
        DS1302_WriteReg(DS1302_SEC_W, sec & 0x7F);
        DS1302_WriteReg(DS1302_WP_W, 0x80);
    }
}

void DS1302_SetTimeOnce(void)
{
    DS1302_WriteReg(DS1302_WP_W, 0x00);
    DS1302_WriteReg(DS1302_SEC_W, DecToBcd(0));
    DS1302_WriteReg(DS1302_MIN_W, DecToBcd(42));
    DS1302_WriteReg(DS1302_HOUR_W, DecToBcd(15));
    DS1302_WriteReg(DS1302_DATE_W, DecToBcd(2));
    DS1302_WriteReg(DS1302_MONTH_W, DecToBcd(7));
    DS1302_WriteReg(DS1302_YEAR_W, DecToBcd(26));
    DS1302_WriteReg(DS1302_WP_W, 0x80);
}

void DS1302_ReadTime(ds1302_time_t *time)
{
    time->sec = BcdToDec(DS1302_ReadReg(DS1302_SEC_R) & 0x7F);
    time->min = BcdToDec(DS1302_ReadReg(DS1302_MIN_R) & 0x7F);
    time->hour = BcdToDec(DS1302_ReadReg(DS1302_HOUR_R) & 0x3F);
    time->date = BcdToDec(DS1302_ReadReg(DS1302_DATE_R) & 0x3F);
    time->month = BcdToDec(DS1302_ReadReg(DS1302_MONTH_R) & 0x1F);
    time->year = BcdToDec(DS1302_ReadReg(DS1302_YEAR_R));
}

void delay_18B20(u16 i)
{
    for (; i > 0; i--);
}

void Init_DS18B20(void)
{
    u8 x = 0;

    DS18B20_DQ = 1;
    delay_18B20(8);
    DS18B20_DQ = 0;
    delay_18B20(80);
    DS18B20_DQ = 1;
    delay_18B20(14);
    x = DS18B20_DQ;
    delay_18B20(20);
}

u8 ReadOneChar(void)
{
    u8 i;
    u8 dat = 0;

    for (i = 8; i > 0; i--)
    {
        DS18B20_DQ = 0;
        dat >>= 1;
        DS18B20_DQ = 1;
        if (DS18B20_DQ)
        {
            dat |= 0x80;
        }
        delay_18B20(4);
    }

    return dat;
}

void WriteOneChar(u8 dat)
{
    u8 i;

    for (i = 8; i > 0; i--)
    {
        DS18B20_DQ = 0;
        DS18B20_DQ = dat & 0x01;
        if (DS18B20_DQ)
        {
            delay_18B20(1);
            DS18B20_DQ = 1;
        }
        else
        {
            delay_18B20(5);
            DS18B20_DQ = 1;
        }
        dat >>= 1;
    }
}

u8 ReadTemperature(void)
{
    u8 a = 0;
    u8 b = 0;
    u16 temp = 0;

    Init_DS18B20();
    WriteOneChar(0xCC);
    WriteOneChar(0x44);
    delay_18B20(100);

    Init_DS18B20();
    WriteOneChar(0xCC);
    WriteOneChar(0xBE);
    delay_18B20(100);

    a = ReadOneChar();
    b = ReadOneChar();
    temp = ((b * 256 + a) >> 4);

    return (u8)temp;
}

void ShowDateTemperature(ds1302_time_t time, u8 temp)
{
    LcdSetCursor(0, 0);
    LcdShowDec2(time.year);
    LcdWriteData('-');
    LcdShowDec2(time.month);
    LcdWriteData('-');
    LcdShowDec2(time.date);
    LcdWriteData(' ');
    LcdWriteData('T');
    LcdWriteData(':');
    LcdWriteData(temp / 100 + '0');
    LcdWriteData(temp / 10 % 10 + '0');
    LcdWriteData(temp % 10 + '0');
    LcdWriteData('C');
    LcdWriteData(' ');
}

void ShowRtcTime(ds1302_time_t time)
{
    LcdSetCursor(1, 0);
    LcdShowDec2(time.hour);
    LcdWriteData(':');
    LcdShowDec2(time.min);
    LcdWriteData(':');
    LcdShowDec2(time.sec);
    LcdShowString(1, 8, "        ");
}

void main(void)
{
    ds1302_time_t time;
    u8 readtemp = 0;

    DS18B20_DQ = 1;
    LcdInit();
    DS1302_Init();

    /*
     * If the DS1302 time is wrong, remove the comment below,
     * burn and run once, then comment it again and burn once more.
     */
    /* DS1302_SetTimeOnce(); */

    LcdShowString(0, 0, "RTC TEMP");
    LcdShowString(1, 0, "DS18B20 P20");
    DelayMs(1000);
    LcdWriteCmd(0x01);

    while (1)
    {
        DS1302_ReadTime(&time);
        readtemp = ReadTemperature();
        ShowDateTemperature(time, readtemp);
        ShowRtcTime(time);
        DelayMs(300);
    }
}
