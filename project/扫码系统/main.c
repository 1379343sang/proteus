#include <REG52.H>

/* 12 MHz crystal, standard 12T timer mode; Proteus must match. */
#define FOSC_HZ 12000000UL
#define TIMER_CLOCK_DIV 12UL
#define T2_RELOAD (65536UL - FOSC_HZ / TIMER_CLOCK_DIV / 1000UL)
#define WATER_LOW_LEVEL 1
#define CONFIRM_SAMPLES 20
#define LCD_DATA P3

sbit LCD_RS = P1^0;
sbit LCD_E = P1^1;
sbit BUZZER = P1^2;       /* moved from P1.0 to avoid LCD conflict */
sbit LAMP = P1^3;         /* same pin and active-high logic as reference */
sbit OXYGEN = P2^2;       /* HIGH=start, LOW=stop; old RTC clock must be removed */
sbit WATER_IN = P2^1;     /* 0 = normal, 1 = low water */

/* ADD=P1.4, SUB=P1.5, SELECT=P2.4, SWITCH=P1.6, P2.0 reserved. */
sbit KEY_MODE = P2^4;
sbit KEY_TEMP_ADD = P1^4;
sbit KEY_TEMP_SUB = P1^5;
sbit KEY_LIGHT_ADD = P1^6;
sbit KEY_LIGHT_SUB = P2^0;

volatile unsigned char waterState = 2; /* 2 = checking, 0 = normal, 1 = low */
unsigned char candidate = 2;
unsigned char stableCount = 0;
unsigned char sampleMs = 0;
unsigned int buzzerCount = 0;

/* Timer0 is reserved for the reused LCD delay routines. */
void DelayUs(unsigned int us)
{
    unsigned int reload;
    unsigned int chunk;
    while (us != 0)
    {
        chunk = (us > 1000) ? 1000 : us;
        reload = 65536UL - ((FOSC_HZ / TIMER_CLOCK_DIV) * chunk / 1000000UL);
        TMOD = (TMOD & 0xF0) | 0x01;
        TR0 = 0;
        TH0 = reload >> 8;
        TL0 = reload & 0xFF;
        TF0 = 0;
        TR0 = 1;
        while (TF0 == 0);
        TR0 = 0;
        TF0 = 0;
        us -= chunk;
    }
}

void DelayMs(unsigned int ms)
{
    while (ms--) DelayUs(1000);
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

void LcdInit(void)
{
    LCD_E = 0;
    DelayMs(20);
    LcdWriteCmd(0x38);
    LcdWriteCmd(0x0C);
    LcdWriteCmd(0x06);
    LcdWriteCmd(0x01);
}

#include "cycle_control.h"

volatile unsigned char keyEvents = 0;
unsigned char keyCount[4] = {0, 0, 0, 0};
unsigned char keyDown = 0;

void KeysScan(void)
{
    unsigned char i;
    unsigned char mask;
    unsigned char raw = 0;
    if (KEY_TEMP_ADD == 0) raw |= 1;
    if (KEY_TEMP_SUB == 0) raw |= 2;
    if (KEY_MODE == 0) raw |= 4;
    if (KEY_LIGHT_ADD == 0) raw |= 8;
    mask = 1;
    for (i = 0; i < 4; i++)
    {
        if (((raw ^ keyDown) & mask) != 0)
        {
            keyCount[i]++;
            if (keyCount[i] >= 3)
            {
                keyCount[i] = 0;
                keyDown ^= mask;
                /* Only switch events are accepted while enabled. */
                if ((keyDown & mask) && ((cycleEnabled == 0) || (mask == 8)))
                    keyEvents |= mask;
            }
        }
        else keyCount[i] = 0;
        mask <<= 1;
    }
}

void ShowSeconds(unsigned int seconds)
{
    LcdWriteData(seconds / 1000 + '0');
    LcdWriteData(seconds / 100 % 10 + '0');
    LcdWriteData(seconds / 10 % 10 + '0');
    LcdWriteData(seconds % 10 + '0');
}

void Timer2_Init(void)
{
    T2CON = 0;
    RCAP2H = T2_RELOAD >> 8;
    RCAP2L = T2_RELOAD & 0xFF;
    TH2 = RCAP2H;
    TL2 = RCAP2L;
    TF2 = 0;
    ET2 = 1;
    TR2 = 1;
    EA = 1;
}

void Timer2_ISR(void) interrupt 5
{
    unsigned char raw;
    TF2 = 0;
    sampleMs++;
    if (sampleMs >= 10)
    {
        sampleMs = 0;
        raw = (WATER_IN == WATER_LOW_LEVEL) ? 1 : 0;
        if (raw != candidate)
        {
            candidate = raw;
            stableCount = 1;
        }
        else if (stableCount < CONFIRM_SAMPLES) stableCount++;
        if (stableCount >= CONFIRM_SAMPLES) waterState = candidate;
        KeysScan();
    }
    CycleTick1ms();
    if (waterState == 1)
    {
        LAMP = 1;
        BUZZER = (buzzerCount < 200) ? 1 : 0;
        buzzerCount++;
        if (buzzerCount >= 400) buzzerCount = 0;
    }
    else
    {
        LAMP = 0;
        BUZZER = 0;
        buzzerCount = 0;
    }
}

void main(void)
{
    unsigned char events;
    unsigned char state;
    unsigned char enabled;
    unsigned char phase;
    unsigned char selected;
    unsigned char lastState = 255;
    unsigned char lastEnabled = 255;
    unsigned char lastMode = 255;
    unsigned char mode;
    unsigned int seconds;
    unsigned int lastSeconds = 65535;
    EA = 0;
    CycleStop();
    LAMP = 0;
    BUZZER = 0;
    LCD_RS = 0;
    LCD_E = 0;
    KEY_MODE = 1;
    KEY_TEMP_ADD = 1;
    KEY_TEMP_SUB = 1;
    KEY_LIGHT_ADD = 1;
    KEY_LIGHT_SUB = 1;
    WATER_IN = 1;
    LcdInit();
    Timer2_Init();
    while (1)
    {
        /* Protect shared 16-bit values and switch/start interlock from ISR. */
        EA = 0;
        events = keyEvents;
        keyEvents = 0;
        /* Switch has priority; simultaneous setting events are ignored. */
        if (events & 8) CycleToggle();
        else
        {
            if (events & 4) CycleSelect();
            if ((events & 3) == 1) CycleAdjust(1);
            if ((events & 3) == 2) CycleAdjust(0);
        }
        state = waterState;
        enabled = cycleEnabled;
        phase = cyclePhase;
        selected = selectedPeriod;
        if (enabled != 0) seconds = remainSeconds;
        else seconds = (selected == 0) ? oxygenSeconds : restSeconds;
        EA = 1;
        if (enabled != 0) mode = phase;
        else mode = (selected == 0) ? 3 : 4;
        if ((state != lastState) || (enabled != lastEnabled))
        {
            if (state == 0) LcdShowString(0, 0, "W:OK  A:0 SW:");
            else if (state == 1) LcdShowString(0, 0, "W:LOW A:1 SW:");
            else LcdShowString(0, 0, "W:CHK A:0 SW:");
            if (enabled != 0) LcdShowString(0, 12, "ON  ");
            else LcdShowString(0, 12, "OFF ");
            lastState = state;
            lastEnabled = enabled;
        }
        if ((mode != lastMode) || (seconds != lastSeconds))
        {
            if (mode == 1) LcdShowString(1, 0, "RUN ");
            else if (mode == 2) LcdShowString(1, 0, "REST");
            else if (mode == 3) LcdShowString(1, 0, "ON: ");
            else LcdShowString(1, 0, "OFF:");
            ShowSeconds(seconds);
            if (mode == 1) LcdShowString(1, 8, "s O2:ON ");
            else LcdShowString(1, 8, "s O2:OFF");
            lastMode = mode;
            lastSeconds = seconds;
        }
    }
}
