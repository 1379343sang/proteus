#include <REG52.H>
#include "dht11.h"

#define LCD_DATA P3
#define ADC_TIMEOUT 60000
#define ADC_SAMPLE_COUNT 8
#define ADC_REVERSE_DATA_BITS 1
#define SEG_BLANK 10
#define SEG_ON 1
#define SEG_OFF 0
#define SEG_DWELL_US 600
#define DIG_ON 0
#define DIG_OFF 1

sbit LCD_RS = P1^0;
sbit LCD_E  = P1^1;

sbit SEG_A = P2^4;
sbit SEG_B = P2^1;
sbit SEG_C = P2^2;
sbit SEG_D = P2^3;
sbit SEG_E = P1^4;
sbit SEG_F = P1^5;
sbit SEG_G = P1^6;

sbit DIG_1 = P2^0;
sbit DIG_2 = P1^2;
sbit DIG_UNUSED = P1^3;

sbit ADC_EOC       = P2^5;
sbit ADC_START_ALE = P2^6;
sbit ADC_OE        = P2^7;

unsigned char adc_last_raw = 0;
unsigned char seg_buf[2] = {0, 0};
unsigned char seg_pos = 0;
unsigned char seg_bit = 0x01;
unsigned char display_mode = 0;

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
    if ((cmd == 0x01) || (cmd == 0x02))
    {
        DelayMs(2);
    }
    else
    {
        DelayUs(60);
    }
}

void LcdWriteData(unsigned char dat)
{
    LCD_RS = 1;
    LCD_DATA = dat;
    LCD_E = 1;
    DelayUs(5);
    LCD_E = 0;
    DelayUs(60);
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

void LcdInit(void)
{
    LCD_E = 0;
    DelayMs(20);
    LcdWriteCmd(0x38);
    LcdWriteCmd(0x0C);
    LcdWriteCmd(0x06);
    LcdWriteCmd(0x01);
}

unsigned char GetSegCode(unsigned char dat)
{
    switch (dat)
    {
        case 0:
            return 0x3F;
        case 1:
            return 0x06;
        case 2:
            return 0x5B;
        case 3:
            return 0x4F;
        case 4:
            return 0x66;
        case 5:
            return 0x6D;
        case 6:
            return 0x7D;
        case 7:
            return 0x07;
        case 8:
            return 0x7F;
        case 9:
            return 0x6F;
        default:
            return 0x00;
    }
}

void SegOutputCode(unsigned char seg_code)
{
    if (seg_code & 0x01) { SEG_A = SEG_ON; } else { SEG_A = SEG_OFF; }
    if (seg_code & 0x02) { SEG_B = SEG_ON; } else { SEG_B = SEG_OFF; }
    if (seg_code & 0x04) { SEG_C = SEG_ON; } else { SEG_C = SEG_OFF; }
    if (seg_code & 0x08) { SEG_D = SEG_ON; } else { SEG_D = SEG_OFF; }
    if (seg_code & 0x10) { SEG_E = SEG_ON; } else { SEG_E = SEG_OFF; }
    if (seg_code & 0x20) { SEG_F = SEG_ON; } else { SEG_F = SEG_OFF; }
    if (seg_code & 0x40) { SEG_G = SEG_ON; } else { SEG_G = SEG_OFF; }
}

void SegAllOff(void)
{
    SegOutputCode(0x00);
}

void DigitAllOff(void)
{
    DIG_1 = DIG_OFF;
    DIG_2 = DIG_OFF;
    DIG_UNUSED = DIG_OFF;
}

void DigitSelect(unsigned char pos)
{
    DigitAllOff();
    if (pos == 0)
    {
        DIG_1 = DIG_ON;
    }
    else
    {
        DIG_2 = DIG_ON;
    }
}

void SegResetScan(void)
{
    DigitAllOff();
    SegAllOff();
    seg_pos = 0;
    seg_bit = 0x01;
}

void SegScanOneDigit(void)
{
    unsigned char seg_code;
    unsigned char out_pos;
    unsigned char try_count = 0;

    do
    {
        out_pos = seg_pos;
        seg_code = GetSegCode(seg_buf[seg_pos]) & seg_bit;

        seg_bit <<= 1;
        if (seg_bit > 0x40)
        {
            seg_bit = 0x01;
            seg_pos++;
            if (seg_pos >= 2)
            {
                seg_pos = 0;
            }
        }

        try_count++;
    } while ((seg_code == 0) && (try_count < 14));

    DigitAllOff();
    SegAllOff();
    DelayUs(10);
    DigitSelect(out_pos);
    SegOutputCode(seg_code);
    DelayUs(SEG_DWELL_US);
    DigitAllOff();
    SegAllOff();

    if (seg_code == 0)
    {
        seg_bit = 0x01;
        seg_pos = 0;
    }
}

void SegScanTimes(unsigned char times)
{
    unsigned char i;

    for (i = 0; i < times; i++)
    {
        SegScanOneDigit();
    }
}

void UpdateSegBuffer(unsigned char temp, unsigned char humi, unsigned char light)
{
    unsigned char value;

    if (temp > 99)
    {
        temp = 99;
    }
    if (humi > 99)
    {
        humi = 99;
    }
    if (light > 99)
    {
        light = 99;
    }

    if (display_mode == 0)
    {
        value = temp;
    }
    else if (display_mode == 1)
    {
        value = humi;
    }
    else
    {
        value = light;
    }

    seg_buf[0] = value / 10;
    seg_buf[1] = value % 10;
    SegResetScan();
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
        SegScanTimes(2);
    }

    return (unsigned char)(sum / ADC_SAMPLE_COUNT);
}

unsigned char ReadLightValue(void)
{
    unsigned char raw;

    raw = ADC0808_ReadRaw();

    return (unsigned char)(((unsigned int)raw * 100 + 128) / 256);
}

void ShowSensorData(dht11_t dht11, unsigned char light)
{
    LcdSetCursor(0, 0);
    LcdShowString(0, 0, "T:");
    LcdShowDec3(dht11.temp_i);
    LcdShowString(0, 5, " H:");
    LcdShowDec3(dht11.humi_i);
    LcdShowString(0, 11, "     ");

    LcdSetCursor(1, 0);
    LcdShowString(1, 0, "L:");
    LcdShowDec3(light);
    LcdShowString(1, 5, "           ");

    if (!dht11.ok)
    {
        LcdShowString(1, 9, "E:");
        LcdWriteData(dht11.err / 10 + '0');
        LcdWriteData(dht11.err % 10 + '0');
    }
}

void main(void)
{
    dht11_t dht11;
    unsigned char temp = 0;
    unsigned char humi = 0;
    unsigned char light = 0;
    unsigned int sensor_count = 6000;
    unsigned int display_count = 0;

    ADC_START_ALE = 0;
    ADC_OE = 0;
    P0 = 0xFF;
    SegAllOff();
    DigitAllOff();
    UpdateSegBuffer(temp, humi, light);

    LcdInit();
    LcdShowString(0, 0, "T:000 H:000");
    LcdShowString(1, 0, "L:000");

    while (1)
    {
        SegScanOneDigit();
        sensor_count++;
        display_count++;

        if (display_count >= 6000)
        {
            display_count = 0;
            display_mode++;
            if (display_mode >= 3)
            {
                display_mode = 0;
            }
            UpdateSegBuffer(temp, humi, light);
        }

        if (sensor_count >= 6000)
        {
            sensor_count = 0;
            SegScanTimes(10);
            dht11 = DHT11_receive();
            SegScanTimes(10);
            light = ReadLightValue();
            SegScanTimes(10);

            if (dht11.ok)
            {
                temp = dht11.temp_i;
                humi = dht11.humi_i;
            }

            UpdateSegBuffer(temp, humi, light);
            ShowSensorData(dht11, light);
            SegScanTimes(10);
        }
    }
}
