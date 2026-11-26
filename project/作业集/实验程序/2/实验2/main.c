#include <REGX52.H>

typedef unsigned char u8;
typedef unsigned int u16;

#define INITIAL_SECONDS 3600
#define DEBUG_STEP_SECONDS 300

sbit BUZZER = P1^0;
sbit MIN_TENS_SEL = P1^1;
sbit MIN_ONES_SEL = P1^2;
sbit SEC_TENS_SEL = P1^3;
sbit SEC_ONES_SEL = P1^4;
sbit DEBUG_KEY = P1^5;
sbit PAUSE_KEY = P1^6;

u8 code NixieTable[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66,
    0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

volatile u16 remainSeconds = INITIAL_SECONDS;
volatile u16 msCount = 0;
volatile u16 buzzerCount = 0;
volatile bit paused = 0;
volatile bit alarmOn = 0;
volatile bit tick1ms = 0;

u8 scanIndex = 0;
u8 debugKeyCount = 0;
u8 pauseKeyCount = 0;
bit debugKeyPressed = 0;
bit pauseKeyPressed = 0;

void Timer0_Init(void);
void Display_Scan(void);
void Keys_Scan(void);
void Select_All_Off(void);
void Set_Minute_Segments(u8 codeValue);
void Set_Second_Segments(u8 codeValue);
void Countdown_OneSecond(void);
void Debug_Key_Action(void);
void Pause_Key_Action(void);

void main(void)
{
    P1 = 0xFF;
    P2 = 0x00;
    P3 = 0x00;
    BUZZER = 0;

    Timer0_Init();

    while (1)
    {
        if (tick1ms)
        {
            tick1ms = 0;
            Display_Scan();
            Keys_Scan();
        }
    }
}

void Timer0_Init(void)
{
    TMOD &= 0xF0;
    TMOD |= 0x01;
    TH0 = 0xFC;
    TL0 = 0x18;
    TF0 = 0;
    TR0 = 1;
    ET0 = 1;
    EA = 1;
}

void Timer0_ISR(void) interrupt 1
{
    TH0 = 0xFC;
    TL0 = 0x18;
    tick1ms = 1;

    if (!paused && !alarmOn)
    {
        msCount++;
        if (msCount >= 1000)
        {
            msCount = 0;
            Countdown_OneSecond();
        }
    }

    if (alarmOn)
    {
        buzzerCount++;
        if (buzzerCount < 200)
        {
            BUZZER = 1;
        }
        else if (buzzerCount < 400)
        {
            BUZZER = 0;
        }
        else
        {
            buzzerCount = 0;
        }
    }
    else
    {
        BUZZER = 0;
        buzzerCount = 0;
    }
}

void Countdown_OneSecond(void)
{
    if (remainSeconds > 0)
    {
        remainSeconds--;
        if (remainSeconds == 0)
        {
            alarmOn = 1;
            paused = 0;
        }
    }
}

void Select_All_Off(void)
{
    MIN_TENS_SEL = 1;
    MIN_ONES_SEL = 1;
    SEC_TENS_SEL = 1;
    SEC_ONES_SEL = 1;
}

void Set_Minute_Segments(u8 codeValue)
{
    P2_0 = codeValue & 0x01;
    P2_1 = (codeValue >> 1) & 0x01;
    P2_2 = (codeValue >> 2) & 0x01;
    P2_3 = (codeValue >> 3) & 0x01;
    P2_4 = (codeValue >> 4) & 0x01;
    P2_5 = (codeValue >> 5) & 0x01;
    P2_6 = (codeValue >> 6) & 0x01;
}

void Set_Second_Segments(u8 codeValue)
{
    P3_0 = codeValue & 0x01;
    P3_1 = (codeValue >> 1) & 0x01;
    P3_2 = (codeValue >> 2) & 0x01;
    P3_3 = (codeValue >> 3) & 0x01;
    P3_4 = (codeValue >> 4) & 0x01;
    P3_5 = (codeValue >> 5) & 0x01;
    P3_6 = (codeValue >> 6) & 0x01;
}

void Display_Scan(void)
{
    u16 currentSeconds;
    u8 minute;
    u8 second;

    EA = 0;
    currentSeconds = remainSeconds;
    EA = 1;

    minute = currentSeconds / 60;
    second = currentSeconds % 60;

    Select_All_Off();

    switch (scanIndex)
    {
        case 0:
            Set_Minute_Segments(NixieTable[minute / 10]);
            Set_Second_Segments(0x00);
            MIN_TENS_SEL = 0;
            break;
        case 1:
            Set_Minute_Segments(NixieTable[minute % 10]);
            Set_Second_Segments(0x00);
            MIN_ONES_SEL = 0;
            break;
        case 2:
            Set_Minute_Segments(0x00);
            Set_Second_Segments(NixieTable[second / 10]);
            SEC_TENS_SEL = 0;
            break;
        default:
            Set_Minute_Segments(0x00);
            Set_Second_Segments(NixieTable[second % 10]);
            SEC_ONES_SEL = 0;
            break;
    }

    scanIndex++;
    if (scanIndex >= 4)
    {
        scanIndex = 0;
    }
}

void Keys_Scan(void)
{
    if (DEBUG_KEY == 0)
    {
        if (debugKeyCount < 20)
        {
            debugKeyCount++;
        }
        else if (!debugKeyPressed)
        {
            debugKeyPressed = 1;
            Debug_Key_Action();
        }
    }
    else
    {
        debugKeyCount = 0;
        debugKeyPressed = 0;
    }

    if (PAUSE_KEY == 0)
    {
        if (pauseKeyCount < 20)
        {
            pauseKeyCount++;
        }
        else if (!pauseKeyPressed)
        {
            pauseKeyPressed = 1;
            Pause_Key_Action();
        }
    }
    else
    {
        pauseKeyCount = 0;
        pauseKeyPressed = 0;
    }
}

void Debug_Key_Action(void)
{
    EA = 0;

    if (remainSeconds > DEBUG_STEP_SECONDS)
    {
        remainSeconds -= DEBUG_STEP_SECONDS;
    }
    else
    {
        remainSeconds = 0;
        alarmOn = 1;
        paused = 0;
    }

    msCount = 0;
    EA = 1;
}

void Pause_Key_Action(void)
{
    if (!alarmOn)
    {
        paused = !paused;
        msCount = 0;
    }
}
