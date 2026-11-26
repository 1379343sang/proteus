#include "sys.h"
#include "delay.h"
#include "usart.h"
/************************************************
 ALIENTEK 精英板STM32F103开发板实验0-1
 Template工程模板-新建工程章节使用-HAL库版本
 技术支持：www.openedv.com
 淘宝店铺： http://eboard.taobao.com 
 关注微信公众平台微信号："正点原子"，免费获取STM32资料。
 广州市星翼电子科技有限公司  
 作者：正点原子 @ALIENTEK
************************************************/


/***注意：本工程和教程中的新建工程3.3小节对应***/

#define SEG_GPIO_PINS          (GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6)
#define DIGIT1_PIN             GPIO_PIN_7
#define DIGIT2_PIN             GPIO_PIN_8
#define DIGIT3_PIN             GPIO_PIN_9
#define DIGIT4_PIN             GPIO_PIN_10
#define DIGIT_GPIO_PINS        (DIGIT1_PIN|DIGIT2_PIN|DIGIT3_PIN|DIGIT4_PIN)
#define KEY_PIN                GPIO_PIN_11

#define DIGIT_ON               GPIO_PIN_RESET
#define DIGIT_OFF              GPIO_PIN_SET
#define KEY_DEBOUNCE_MS        20
#define ONE_MINUTE_MS          14400
#define DISPLAY_MAX_VALUE      9999

static volatile u32 g_key_count = 0;
static volatile u32 g_last_key_tick = 0;
static volatile u8 g_test_finished = 0;
static volatile u16 g_display_value = 0;
static u32 g_start_tick = 0;

static const u8 g_seg_code[10] = {
	0x3F,
	0x06,
	0x5B,
	0x4F,
	0x66,
	0x6D,
	0x7D,
	0x07,
	0x7F,
	0x6F
};

static void GPIO_SevenSeg_Key_Init(void)
{
	GPIO_InitTypeDef GPIO_Initure;
	
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_AFIO_CLK_ENABLE();
	
	GPIO_Initure.Pin=SEG_GPIO_PINS|DIGIT_GPIO_PINS;
	GPIO_Initure.Mode=GPIO_MODE_OUTPUT_PP;
	GPIO_Initure.Pull=GPIO_NOPULL;
	GPIO_Initure.Speed=GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(GPIOA,&GPIO_Initure);
	
	HAL_GPIO_WritePin(GPIOA,DIGIT_GPIO_PINS,DIGIT_OFF);
	HAL_GPIO_WritePin(GPIOA,SEG_GPIO_PINS,GPIO_PIN_RESET);
	
	GPIO_Initure.Pin=KEY_PIN;
	GPIO_Initure.Mode=GPIO_MODE_IT_FALLING;
	GPIO_Initure.Pull=GPIO_PULLUP;
	HAL_GPIO_Init(GPIOA,&GPIO_Initure);
	
	HAL_NVIC_SetPriority(EXTI15_10_IRQn,2,0);
	HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

static void SevenSeg_SetSegments(u8 num)
{
	u8 code;
	
	if(num>9)num=0;
	code=g_seg_code[num];
	
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_0,(code&0x01)?GPIO_PIN_SET:GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_1,(code&0x02)?GPIO_PIN_SET:GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_2,(code&0x04)?GPIO_PIN_SET:GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_3,(code&0x08)?GPIO_PIN_SET:GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,(code&0x10)?GPIO_PIN_SET:GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_5,(code&0x20)?GPIO_PIN_SET:GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_6,(code&0x40)?GPIO_PIN_SET:GPIO_PIN_RESET);
}

static void SevenSeg_Scan(u16 value)
{
	static u8 scan_pos = 0;
	u8 digit[4];
	u16 show_value;
	
	show_value=value;
	if(show_value>DISPLAY_MAX_VALUE)show_value=DISPLAY_MAX_VALUE;
	
	digit[0]=show_value/1000;
	digit[1]=(show_value/100)%10;
	digit[2]=(show_value/10)%10;
	digit[3]=show_value%10;
	
	HAL_GPIO_WritePin(GPIOA,DIGIT_GPIO_PINS,DIGIT_OFF);
	SevenSeg_SetSegments(digit[scan_pos]);
	
	if(scan_pos==0)
	{
		HAL_GPIO_WritePin(GPIOA,DIGIT1_PIN,DIGIT_ON);
	}
	else if(scan_pos==1)
	{
		HAL_GPIO_WritePin(GPIOA,DIGIT2_PIN,DIGIT_ON);
	}
	else if(scan_pos==2)
	{
		HAL_GPIO_WritePin(GPIOA,DIGIT3_PIN,DIGIT_ON);
	}
	else
	{
		HAL_GPIO_WritePin(GPIOA,DIGIT4_PIN,DIGIT_ON);
	}
	
	scan_pos++;
	if(scan_pos>=4)scan_pos=0;
}

static void Update_Display_Count(void)
{
	if(g_key_count>DISPLAY_MAX_VALUE)
	{
		g_display_value=DISPLAY_MAX_VALUE;
	}
	else
	{
		g_display_value=(u16)g_key_count;
	}
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	u32 now;
	
	if(GPIO_Pin!=KEY_PIN)return;
	
	now=HAL_GetTick();
	if(g_test_finished || now-g_start_tick>=ONE_MINUTE_MS)
	{
		g_test_finished=1;
		return;
	}
	
	if(now-g_last_key_tick>=KEY_DEBOUNCE_MS)
	{
		g_last_key_tick=now;
		g_key_count++;
		Update_Display_Count();
	}
}

int main(void)
{
	u32 last_scan_tick;
	
	HAL_Init();
	Stm32_Clock_Init(RCC_PLL_MUL9);
	delay_init(72);
	GPIO_SevenSeg_Key_Init();
	Update_Display_Count();
	g_start_tick=HAL_GetTick();
	last_scan_tick=HAL_GetTick();
	
	while(1)
	{
		if(HAL_GetTick()-last_scan_tick>=2)
		{
			last_scan_tick=HAL_GetTick();
			SevenSeg_Scan(g_display_value);
		}
		
		if(g_test_finished==0 && HAL_GetTick()-g_start_tick>=ONE_MINUTE_MS)
		{
			g_test_finished=1;
		}
	}
}