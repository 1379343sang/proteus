/* Portable control core: no LCD, delays or direct key reads. */
volatile unsigned char cycleEnabled = 0;
volatile unsigned char cyclePhase = 0; /* 0=off, 1=oxygen, 2=rest */
volatile unsigned int remainSeconds = 0;
volatile unsigned int cycleMs = 0;
unsigned int oxygenSeconds = 10;
unsigned int restSeconds = 20;
unsigned char selectedPeriod = 0; /* 0=oxygen time, 1=rest time */

void CycleStop(void)
{
    OXYGEN = 0;
    cycleEnabled = 0;
    cyclePhase = 0;
    remainSeconds = 0;
    cycleMs = 0;
}

/* Called in a critical section by main, after the switch key is pressed. */
void CycleToggle(void)
{
    if (cycleEnabled != 0)
    {
        CycleStop();
    }
    else if (waterState == 0)
    {
        cyclePhase = 1;
        remainSeconds = oxygenSeconds;
        cycleMs = 0;
        cycleEnabled = 1;
        OXYGEN = 1;
    }
}

/* Positive-only periods; adjusting during REST is also prohibited. */
void CycleAdjust(unsigned char increase)
{
    if (cycleEnabled != 0) return;
    if (selectedPeriod == 0)
    {
        if ((increase != 0) && (oxygenSeconds < 9999)) oxygenSeconds++;
        if ((increase == 0) && (oxygenSeconds > 1)) oxygenSeconds--;
    }
    else
    {
        if ((increase != 0) && (restSeconds < 9999)) restSeconds++;
        if ((increase == 0) && (restSeconds > 1)) restSeconds--;
    }
}

void CycleSelect(void)
{
    if (cycleEnabled == 0) selectedPeriod ^= 1;
}

/* Called once per millisecond after the latest water sample is processed. */
void CycleTick1ms(void)
{
    if (waterState != 0)
    {
        CycleStop();
        return;
    }
    if (cycleEnabled == 0) return;
    cycleMs++;
    if (cycleMs < 1000) return;
    cycleMs = 0;
    if (remainSeconds > 0) remainSeconds--;
    if (remainSeconds != 0) return;
    if (cyclePhase == 1)
    {
        OXYGEN = 0;
        cyclePhase = 2;
        remainSeconds = restSeconds;
    }
    else
    {
        cyclePhase = 1;
        remainSeconds = oxygenSeconds;
        OXYGEN = 1;
    }
}
