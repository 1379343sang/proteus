#include <REG52.H>
#include "dht11.h"

#define LCD_DATA P3
#define TEMP_MAX_INIT 30
#define LIGHT_MIN_INIT 50
#define DISPLAY_RTC 0
#define DISPLAY_SENSOR 1
#define ADC_TIMEOUT 60000
#define ADC_SAMPLE_COUNT 8
#define ADC_REVERSE_DATA_BITS 1

sbit FAN = P1^2;
sbit LAMP = P1^3;
sbit LCD_RS = P1^0;
sbit LCD_E  = P1^1;
sbit DS1302_RST  = P2^1;
sbit DS1302_SCLK = P2^2;
sbit DS1302_IO   = P2^3;
sbit KEY_MODE     = P2^4;
sbit KEY_TEMP_ADD = P1^4;
sbit KEY_TEMP_SUB = P1^5;
sbit KEY_LIGHT_ADD = P1^6;
sbit KEY_LIGHT_SUB = P2^0;
sbit ADC_EOC       = P2^5;
sbit ADC_START_ALE = P2^6;
sbit ADC_OE        = P2^7;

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

typedef struct
{
    unsigned char year;
    unsigned char month;
    unsigned char date;
    unsigned char hour;
    unsigned char min;
    unsigned char sec;
} ds1302_time_t;

unsigned char adc_last_raw = 0;

unsigned char ReverseByte(unsigned char dat)
{
    unsigned char i;
    unsigned char rev = 0;

    for (i = 0; i < 8; i++)
    {
        rev <<= 1;
        rev |= dat & 0x01;
        dat >>= 1;
    }

    return rev;
}

void DelayUs(unsigned int us)
{
    unsigned int reload;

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

void DelayMs(unsigned int ms)
{
    while (ms--)
    {
        DelayUs(1000);
    }
}

void LcdWriteCmd(unsigned char cmd)
{
    LCD_RS = 0;
    LCD_DATA = cmd;
    LCD_E = 1;
    DelayUs(5);
    LCD_E = 0;
    DelayMs(2);
}

void LcdWriteData(unsigned char dat)
{
    LCD_RS = 1;
    LCD_DATA = dat;
    LCD_E = 1;
    DelayUs(5);
    LCD_E = 0;
    DelayMs(2);
}

void LcdSetCursor(unsigned char row, unsigned char col)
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

void LcdShowString(unsigned char row, unsigned char col, unsigned char *str)
{
    LcdSetCursor(row, col);
    while (*str != '\0')
    {
        LcdWriteData(*str++);
    }
}

void LcdShowDec3(unsigned char dat)
{
    LcdWriteData(dat / 100 + '0');
    LcdWriteData(dat / 10 % 10 + '0');
    LcdWriteData(dat % 10 + '0');
}

void LcdShowDec2(unsigned char dat)
{
    LcdWriteData(dat / 10 + '0');
    LcdWriteData(dat % 10 + '0');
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
    unsigned char i;

    for (i = 0; i < 3; i++);
}

unsigned char DecToBcd(unsigned char dat)
{
    return (dat / 10 * 16) + (dat % 10);
}

unsigned char BcdToDec(unsigned char dat)
{
    return (dat / 16 * 10) + (dat % 16);
}

void DS1302_WriteByte(unsigned char dat)
{
    unsigned char i;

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

unsigned char DS1302_ReadByte(void)
{
    unsigned char i;
    unsigned char dat = 0;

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

void DS1302_WriteReg(unsigned char addr, unsigned char dat)
{
    DS1302_RST = 0;
    DS1302_SCLK = 0;
    DS1302_RST = 1;
    DS1302_WriteByte(addr);
    DS1302_WriteByte(dat);
    DS1302_RST = 0;
}

unsigned char DS1302_ReadReg(unsigned char addr)
{
    unsigned char dat;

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
    unsigned char sec;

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

void ShowRtcTime(ds1302_time_t time)
{
    LcdSetCursor(0, 0);
    LcdShowString(0, 0, "20");
    LcdShowDec2(time.year);
    LcdWriteData('-');
    LcdShowDec2(time.month);
    LcdWriteData('-');
    LcdShowDec2(time.date);
    LcdShowString(0, 10, "      ");

    LcdSetCursor(1, 0);
    LcdShowDec2(time.hour);
    LcdWriteData(':');
    LcdShowDec2(time.min);
    LcdWriteData(':');
    LcdShowDec2(time.sec);
    LcdShowString(1, 8, "        ");
}

unsigned char KeyModePressed(void)
{
    if (KEY_MODE == 0)
    {
        DelayMs(20);
        if (KEY_MODE == 0)
        {
            while (KEY_MODE == 0);
            DelayMs(20);
            return 1;
        }
    }

    return 0;
}

unsigned char KeyTempAddPressed(void)
{
    if (KEY_TEMP_ADD == 0)
    {
        DelayMs(20);
        if (KEY_TEMP_ADD == 0)
        {
            while (KEY_TEMP_ADD == 0);
            DelayMs(20);
            return 1;
        }
    }

    return 0;
}

unsigned char KeyTempSubPressed(void)
{
    if (KEY_TEMP_SUB == 0)
    {
        DelayMs(20);
        if (KEY_TEMP_SUB == 0)
        {
            while (KEY_TEMP_SUB == 0);
            DelayMs(20);
            return 1;
        }
    }

    return 0;
}

unsigned char KeyLightAddPressed(void)
{
    if (KEY_LIGHT_ADD == 0)
    {
        DelayMs(20);
        if (KEY_LIGHT_ADD == 0)
        {
            while (KEY_LIGHT_ADD == 0);
            DelayMs(20);
            return 1;
        }
    }

    return 0;
}

unsigned char KeyLightSubPressed(void)
{
    if (KEY_LIGHT_SUB == 0)
    {
        DelayMs(20);
        if (KEY_LIGHT_SUB == 0)
        {
            while (KEY_LIGHT_SUB == 0);
            DelayMs(20);
            return 1;
        }
    }

    return 0;
}

unsigned char ADC0808_ReadRawOnce(void)
{
    unsigned char dat;
    unsigned int timeout;

    P0 = 0xFF;
    ADC_OE = 0;

    ADC_START_ALE = 0;
    DelayUs(10);
    ADC_START_ALE = 1;
    DelayUs(10);
    ADC_START_ALE = 0;

    timeout = ADC_TIMEOUT;
    while ((ADC_EOC == 1) && (timeout > 0))
    {
        timeout--;
    }
    if (timeout == 0)
    {
        return adc_last_raw;
    }

    timeout = ADC_TIMEOUT;
    while ((ADC_EOC == 0) && (timeout > 0))
    {
        timeout--;
    }
    if (timeout == 0)
    {
        return adc_last_raw;
    }

    ADC_OE = 1;
    DelayUs(10);
    dat = P0;
    ADC_OE = 0;

#if ADC_REVERSE_DATA_BITS
    dat = ReverseByte(dat);
#endif

    adc_last_raw = dat;

    return dat;
}

unsigned char ADC0808_ReadRaw(void)
{
    unsigned char i;
    unsigned int sum = 0;

    for (i = 0; i < ADC_SAMPLE_COUNT; i++)
    {
        sum += ADC0808_ReadRawOnce();
        DelayMs(2);
    }

    return (unsigned char)(sum / ADC_SAMPLE_COUNT);
}

unsigned char ReadLightValue(void)
{
    unsigned char raw;

    raw = ADC0808_ReadRaw();

    return (unsigned char)(((unsigned int)raw * 100 + 128) / 256);
}

void ShowSensorData(dht11_t dht11, unsigned char light, unsigned char temp_threshold, unsigned char light_threshold)
{
    LcdSetCursor(0, 0);
    LcdShowString(0, 0, "T:");
    LcdShowDec3(dht11.temp_i);
    LcdWriteData('/');
    LcdShowDec3(temp_threshold);
    LcdWriteData(' ');
    LcdWriteData('H');
    LcdWriteData(':');
    LcdShowDec3(dht11.humi_i);
    LcdWriteData(' ');

    LcdSetCursor(1, 0);
    LcdShowString(1, 0, "L:");
    LcdShowDec3(light);
    LcdWriteData('/');
    LcdShowDec3(light_threshold);

    if (!dht11.ok)
    {
        LcdShowString(1, 10, "E:");
        LcdWriteData(dht11.err / 10 + '0');
        LcdWriteData(dht11.err % 10 + '0');
        LcdWriteData(' ');
        LcdWriteData(' ');
    }
    else
    {
        LcdShowString(1, 9, "       ");
    }
}

void UpdateOutputs(dht11_t dht11, unsigned char light, unsigned char temp_threshold, unsigned char light_threshold)
{
    if (dht11.ok && (dht11.temp_i > temp_threshold))
    {
        FAN = 1;
    }
    else
    {
        FAN = 0;
    }

    if (light < light_threshold)
    {
        LAMP = 1;
    }
    else
    {
        LAMP = 0;
    }
}

void main(void)
{
    ds1302_time_t time;
    dht11_t dht11;
    unsigned char mode = DISPLAY_RTC;
    unsigned char light = 0;
    unsigned char refresh_count = 5;
    unsigned char sensor_count = 20;
    unsigned char temp_threshold = TEMP_MAX_INIT;
    unsigned char light_threshold = LIGHT_MIN_INIT;

    FAN = 0;
    LAMP = 0;
    KEY_MODE = 1;
    KEY_TEMP_ADD = 1;
    KEY_TEMP_SUB = 1;
    KEY_LIGHT_ADD = 1;
    KEY_LIGHT_SUB = 1;
    ADC_START_ALE = 0;
    ADC_OE = 0;
    P0 = 0xFF;
    LcdInit();
    DS1302_Init();

    /*
     * If the DS1302 time is wrong, remove the comment below,
     * burn and run once, then comment it again and burn once more.
     */
    /* DS1302_SetTimeOnce(); */

    LcdShowString(0, 0, "DS1302 RTC");
    LcdShowString(1, 0, "P21 P22 P23");
    DelayMs(1000);
    LcdWriteCmd(0x01);

    while (1)
    {
        if (KeyModePressed())
        {
            if (mode == DISPLAY_RTC)
            {
                mode = DISPLAY_SENSOR;
            }
            else
            {
                mode = DISPLAY_RTC;
            }
            LcdWriteCmd(0x01);
            refresh_count = 20;
            sensor_count = 20;
        }

        if (KeyTempAddPressed())
        {
            if (temp_threshold < 99)
            {
                temp_threshold++;
            }
            if (mode != DISPLAY_SENSOR)
            {
                LcdWriteCmd(0x01);
            }
            mode = DISPLAY_SENSOR;
            refresh_count = 20;
            sensor_count = 20;
        }

        if (KeyTempSubPressed())
        {
            if (temp_threshold > 0)
            {
                temp_threshold--;
            }
            if (mode != DISPLAY_SENSOR)
            {
                LcdWriteCmd(0x01);
            }
            mode = DISPLAY_SENSOR;
            refresh_count = 20;
            sensor_count = 20;
        }

        if (KeyLightAddPressed())
        {
            if (light_threshold < 100)
            {
                light_threshold++;
            }
            if (mode != DISPLAY_SENSOR)
            {
                LcdWriteCmd(0x01);
            }
            mode = DISPLAY_SENSOR;
            refresh_count = 20;
            sensor_count = 20;
        }

        if (KeyLightSubPressed())
        {
            if (light_threshold > 0)
            {
                light_threshold--;
            }
            if (mode != DISPLAY_SENSOR)
            {
                LcdWriteCmd(0x01);
            }
            mode = DISPLAY_SENSOR;
            refresh_count = 20;
            sensor_count = 20;
        }

        if (sensor_count >= 20)
        {
            dht11 = DHT11_receive();
            light = ReadLightValue();
            UpdateOutputs(dht11, light, temp_threshold, light_threshold);
            sensor_count = 0;

            if (mode == DISPLAY_SENSOR)
            {
                ShowSensorData(dht11, light, temp_threshold, light_threshold);
                refresh_count = 0;
            }
        }

        if (mode == DISPLAY_RTC)
        {
            if (refresh_count >= 5)
            {
                DS1302_ReadTime(&time);
                ShowRtcTime(time);
                refresh_count = 0;
            }
        }

        refresh_count++;
        sensor_count++;
        DelayMs(100);
    }
}
