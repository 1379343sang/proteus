#include <REGX52.H>
#include <intrins.h>

typedef unsigned char u8;
typedef unsigned int u16;

sbit KEY_RUN  = P2^0;
sbit KEY_LU   = P2^1;   /* pattern: top + upper-left */
sbit KEY_RU   = P2^2;   /* pattern: top + upper-right */
sbit KEY_LD   = P2^3;   /* pattern: lower-left + bottom */
sbit KEY_RD   = P2^4;   /* pattern: lower-right + bottom */
sbit ADC_EOC       = P2^5;
sbit ADC_START_ALE = P2^6;
sbit ADC_OE        = P2^7;

#define DIGIT_COUNT       8
#define SCORE_DIGITS      3
#define PATTERN_COUNT     5
#define MOVE_TICK_MIN_MS  500
#define MOVE_TICK_MAX_MS  3000
#define ADC_TIMEOUT       60000
#define ADC_SAMPLE_COUNT  8
#define ADC_REVERSE_DATA_BITS 1
#define ADC_SAMPLE_INTERVAL_MS 200
#define ALARM_TIME_MS     1000
#define KEY_NONE          0xFF
#define PATTERN_EMPTY     0xFF
#define KEY_PRESSED_LEVEL 0

#define SEG_A             0x01
#define SEG_B             0x02
#define SEG_C             0x04
#define SEG_D             0x08
#define SEG_E             0x10
#define SEG_F             0x20
#define SEG_G             0x40
#define SEG_DP            0x80

u8 code NumTab[10] = {
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F,
    SEG_B | SEG_C,
    SEG_A | SEG_B | SEG_D | SEG_E | SEG_G,
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_G,
    SEG_B | SEG_C | SEG_F | SEG_G,
    SEG_A | SEG_C | SEG_D | SEG_F | SEG_G,
    SEG_A | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G,
    SEG_A | SEG_B | SEG_C,
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G,
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G
};

u8 code PatternTab[4] = {
    SEG_A | SEG_F,       /* upper-left corner */
    SEG_A | SEG_B,       /* upper-right corner */
    SEG_E | SEG_D,       /* lower-left corner */
    SEG_C | SEG_D        /* lower-right corner */
};

volatile u8 DisplayBuf[DIGIT_COUNT];
u8 PatternBuf[PATTERN_COUNT];
u16 Score = 0;
u8 RunFlag = 0;
u8 StartedOnce = 0;
volatile u8 AlarmFlag = 0;
volatile u16 AlarmMs = 0;
u16 RandSeed = 0xACE1;
u8 AdcLastRaw = 0;
volatile u16 MoveMs = 0;
volatile u16 MoveTickMs = 2000;
volatile u8 MoveFlag = 0;
volatile u16 AdcSampleMs = 0;
volatile u8 AdcSampleFlag = 0;
volatile u8 PressedKey = KEY_NONE;

void GameTick(void);
void UpdateDisplayBuf(void);

void Timer0Init(void)
{
    TMOD &= 0xF0;
    TMOD |= 0x01;
    TH0 = 0xFC;
    TL0 = 0x18;
    ET0 = 1;
    EA = 1;
    TR0 = 1;
}

u8 ReadKeyRaw(void)
{
    if (KEY_RUN == KEY_PRESSED_LEVEL)
    {
        return 0;
    }
    if (KEY_LU == KEY_PRESSED_LEVEL)
    {
        return 1;
    }
    if (KEY_RU == KEY_PRESSED_LEVEL)
    {
        return 2;
    }
    if (KEY_LD == KEY_PRESSED_LEVEL)
    {
        return 3;
    }
    if (KEY_RD == KEY_PRESSED_LEVEL)
    {
        return 4;
    }
    return KEY_NONE;
}

void Timer0Isr(void) interrupt 1
{
    static u8 pos = 0;
    static u8 keyDiv = 0;
    static u8 lastRaw = KEY_NONE;
    static u8 stableKey = KEY_NONE;
    static u8 sameCount = 0;
    u8 raw;

    TH0 = 0xFC;
    TL0 = 0x18;

    P3 = 0xFF;
    if (AlarmFlag != 0)
    {
        P1 = DisplayBuf[pos] | SEG_DP;
    }
    else
    {
        P1 = DisplayBuf[pos];
    }
    P3 = ~(0x01 << pos);

    pos++;
    if (pos >= DIGIT_COUNT)
    {
        pos = 0;
    }

    MoveMs++;
    if (MoveMs >= MoveTickMs)
    {
        MoveMs = 0;
        MoveFlag = 1;
    }

    AdcSampleMs++;
    if (AdcSampleMs >= ADC_SAMPLE_INTERVAL_MS)
    {
        AdcSampleMs = 0;
        AdcSampleFlag = 1;
    }

    if (AlarmMs > 0)
    {
        AlarmMs--;
        if (AlarmMs == 0)
        {
            AlarmFlag = 0;
        }
    }

    keyDiv++;
    if (keyDiv >= 10)
    {
        keyDiv = 0;
        raw = ReadKeyRaw();
        if (raw == lastRaw)
        {
            if (sameCount < 3)
            {
                sameCount++;
            }
        }
        else
        {
            lastRaw = raw;
            sameCount = 0;
        }

        if (sameCount >= 2 && raw != stableKey)
        {
            stableKey = raw;
            if (stableKey != KEY_NONE && PressedKey == KEY_NONE)
            {
                PressedKey = stableKey;
            }
        }
    }
}

u8 ReverseByte(u8 dat)
{
    u8 i;
    u8 rev = 0;

    for (i = 0; i < 8; i++)
    {
        rev <<= 1;
        rev |= dat & 0x01;
        dat >>= 1;
    }

    return rev;
}

void AdcDelayUs(u16 us)
{
    while (us--)
    {
        _nop_();
        _nop_();
    }
}

u8 ADC0808_ReadRawOnce(void)
{
    u8 dat;
    u16 timeout;

    P0 = 0xFF;
    ADC_OE = 0;

    ADC_START_ALE = 0;
    AdcDelayUs(10);
    ADC_START_ALE = 1;
    AdcDelayUs(10);
    ADC_START_ALE = 0;

    timeout = ADC_TIMEOUT;
    while ((ADC_EOC == 1) && (timeout > 0))
    {
        timeout--;
    }
    if (timeout == 0)
    {
        return AdcLastRaw;
    }

    timeout = ADC_TIMEOUT;
    while ((ADC_EOC == 0) && (timeout > 0))
    {
        timeout--;
    }
    if (timeout == 0)
    {
        return AdcLastRaw;
    }

    ADC_OE = 1;
    AdcDelayUs(10);
    dat = P0;
    ADC_OE = 0;

#if ADC_REVERSE_DATA_BITS
    dat = ReverseByte(dat);
#endif

    AdcLastRaw = dat;

    return dat;
}

u8 ADC0808_ReadRaw(void)
{
    u8 i;
    u16 sum = 0;

    for (i = 0; i < ADC_SAMPLE_COUNT; i++)
    {
        sum += ADC0808_ReadRawOnce();
    }

    return (u8)(sum / ADC_SAMPLE_COUNT);
}

void UpdateMoveSpeedFromAdc(void)
{
    u8 raw;
    u16 tick;

    raw = ADC0808_ReadRaw();
    tick = MOVE_TICK_MIN_MS +
           (u16)(((unsigned long)raw * (MOVE_TICK_MAX_MS - MOVE_TICK_MIN_MS) + 127) / 255);

    EA = 0;
    MoveTickMs = tick;
    EA = 1;
}

void Alarm(void)
{
    Score = 0;
    EA = 0;
    AlarmFlag = 1;
    AlarmMs = ALARM_TIME_MS;
    RunFlag = 0;
    EA = 1;
    P1 |= SEG_DP;
    UpdateDisplayBuf();
}

void ClearDisplayBuf(void)
{
    u8 i;

    for (i = 0; i < DIGIT_COUNT; i++)
    {
        DisplayBuf[i] = 0x00;
    }
}

u8 MakeRandomPattern(void)
{
    RandSeed ^= ((u16)TH0 << 8) | TL0;
    if ((RandSeed & 0x0001) != 0)
    {
        RandSeed = (RandSeed >> 1) ^ 0xB400;
    }
    else
    {
        RandSeed >>= 1;
    }
    if (RandSeed == 0)
    {
        RandSeed = 0xACE1;
    }

    return (u8)(RandSeed & 0x03);
}

u8 MakeRandomPatternExcept(u8 lastPattern)
{
    u8 pattern;

    pattern = MakeRandomPattern();
    if (lastPattern < 4 && pattern == lastPattern)
    {
        pattern++;
        pattern &= 0x03;
    }

    return pattern;
}

void InitPatterns(void)
{
    u8 i;

    for (i = 0; i < PATTERN_COUNT; i++)
    {
        PatternBuf[i] = PATTERN_EMPTY;
    }
    PatternBuf[0] = MakeRandomPattern();
}

void MovePatterns(void)
{
    u8 i;

    for (i = PATTERN_COUNT - 1; i > 0; i--)
    {
        PatternBuf[i] = PatternBuf[i - 1];
    }
    PatternBuf[0] = MakeRandomPatternExcept(PatternBuf[1]);
}

void ClearRightPattern(void)
{
    PatternBuf[PATTERN_COUNT - 1] = PATTERN_EMPTY;
}

void UpdateDisplayBuf(void)
{
    u16 value;
    u8 i;

    if (StartedOnce == 0)
    {
        ClearDisplayBuf();
        return;
    }

    value = Score % 1000;
    DisplayBuf[0] = NumTab[value / 100];
    DisplayBuf[1] = NumTab[(value / 10) % 10];
    DisplayBuf[2] = NumTab[value % 10];

    for (i = 0; i < PATTERN_COUNT; i++)
    {
        if (PatternBuf[i] == PATTERN_EMPTY)
        {
            DisplayBuf[SCORE_DIGITS + i] = 0x00;
        }
        else
        {
            DisplayBuf[SCORE_DIGITS + i] = PatternTab[PatternBuf[i] & 0x03];
        }
    }
}

u8 GetKeyPress(void)
{
    u8 key;

    if (PressedKey == KEY_NONE)
    {
        return KEY_NONE;
    }

    EA = 0;
    key = PressedKey;
    PressedKey = KEY_NONE;
    EA = 1;

    return key;
}

void ResetMoveTimer(void)
{
    EA = 0;
    MoveMs = 0;
    MoveFlag = 0;
    EA = 1;
}

void HandleKey(u8 key)
{
    u8 rightPattern;

    if (key == KEY_NONE)
    {
        return;
    }

    if (key == 0)
    {
        AlarmFlag = 0;
        AlarmMs = 0;
        RunFlag = !RunFlag;
        ResetMoveTimer();
        if (RunFlag != 0 && StartedOnce == 0)
        {
            InitPatterns();
            StartedOnce = 1;
            UpdateDisplayBuf();
        }
        return;
    }

    if (RunFlag == 0)
    {
        return;
    }

    rightPattern = PatternBuf[PATTERN_COUNT - 1];
    if (rightPattern == PATTERN_EMPTY)
    {
        return;
    }

    if (key == (rightPattern & 0x03) + 1)
    {
        Score++;
        if (Score >= 1000)
        {
            Score = 0;
        }
        ClearRightPattern();
    }
    else
    {
        Alarm();
    }
}

void GameTick(void)
{
    if (RunFlag == 0)
    {
        return;
    }

    MovePatterns();
}

void InitSystem(void)
{
    P1 = 0x00;
    P2 = 0xFF;
    P3 = 0xFF;
    P0 = 0xFF;
    ADC_START_ALE = 0;
    ADC_OE = 0;

    ClearDisplayBuf();
    Timer0Init();
}

void main(void)
{
    u8 key;

    InitSystem();

    while (1)
    {
        RandSeed++;

        key = GetKeyPress();
        if (key != KEY_NONE)
        {
            HandleKey(key);
            UpdateDisplayBuf();
        }

        if (MoveFlag != 0)
        {
            MoveFlag = 0;
            GameTick();
            UpdateDisplayBuf();
        }

        if (AdcSampleFlag != 0)
        {
            AdcSampleFlag = 0;
            UpdateMoveSpeedFromAdc();
        }
    }
}
