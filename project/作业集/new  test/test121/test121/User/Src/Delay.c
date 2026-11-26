#include "Delay.h"

void Delay_Init(void)
{
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CYCCNT = 0;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

void Delay_us(uint32_t us)
{
	uint32_t start = DWT->CYCCNT;
	uint32_t ticks = (SystemCoreClock / 1000000U) * us;

	while ((DWT->CYCCNT - start) < ticks);
}

void Delay_ms(uint32_t ms)
{
	HAL_Delay(ms);
}
