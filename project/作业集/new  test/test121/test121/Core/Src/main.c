/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "OLED.h"
#include "DHT11.h"
#include "Delay.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define KEY_MODE_PIN GPIO_PIN_4
#define KEY_UP_PIN   GPIO_PIN_6
#define KEY_DOWN_PIN GPIO_PIN_7
#define KEY_SCREEN_PORT GPIOB
#define KEY_SCREEN_PIN GPIO_PIN_15
#define KEY_SELECT_PIN GPIO_PIN_11
#define KEY_INC_PIN GPIO_PIN_12
#define KEY_DEC_PIN GPIO_PIN_0

#define FAN_PORT GPIOB
#define FAN_PIN GPIO_PIN_10

#define LED1_PORT GPIOA
#define LED1_PIN GPIO_PIN_2
#define LED2_PORT GPIOA
#define LED2_PIN GPIO_PIN_3
#define LED3_PORT GPIOA
#define LED3_PIN GPIO_PIN_5

#define KEY_EVENT_MODE   0x01
#define KEY_EVENT_UP     0x02
#define KEY_EVENT_DOWN   0x04
#define KEY_EVENT_SCREEN 0x08
#define KEY_EVENT_SELECT 0x10
#define KEY_EVENT_INC    0x20
#define KEY_EVENT_DEC    0x40

#define BUZZER_PIN GPIO_PIN_1

#define KEY_SCAN_DEBOUNCE_MS 30
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
//DHT11_Data_TypeDef DHT11_Data;
uint8_t dht11_state;
uint8_t dht_valid = 0;
int temp=0;
int humi=0;
uint32_t last_dht_tick = 0;
volatile uint8_t key_events = 0;
uint8_t buzzer_on = 0;
uint8_t fan_on = 0;
uint8_t led_index = 0;
GPIO_PinState key_stable_state[7] = {
	GPIO_PIN_SET, GPIO_PIN_SET, GPIO_PIN_SET, GPIO_PIN_SET,
	GPIO_PIN_SET, GPIO_PIN_SET, GPIO_PIN_SET
};
GPIO_PinState key_raw_state[7] = {
	GPIO_PIN_SET, GPIO_PIN_SET, GPIO_PIN_SET, GPIO_PIN_SET,
	GPIO_PIN_SET, GPIO_PIN_SET, GPIO_PIN_SET
};
uint32_t key_last_tick[7] = {0, 0, 0, 0, 0, 0, 0};
uint8_t uart_rx_byte = 0;
uint32_t last_uart_upload_tick = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */
static void Key_Screen_ForcePullUp(void);
static void Small_LED_Update(void);
static void Fan_Update(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void User_Button_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};

	GPIO_InitStruct.Pin = KEY_MODE_PIN | KEY_UP_PIN | KEY_DOWN_PIN | KEY_SELECT_PIN | KEY_INC_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = KEY_SCREEN_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	HAL_GPIO_WritePin(KEY_SCREEN_PORT, KEY_SCREEN_PIN, GPIO_PIN_SET);
	HAL_GPIO_Init(KEY_SCREEN_PORT, &GPIO_InitStruct);
	HAL_GPIO_WritePin(KEY_SCREEN_PORT, KEY_SCREEN_PIN, GPIO_PIN_SET);
	Key_Screen_ForcePullUp();

	GPIO_InitStruct.Pin = KEY_DEC_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	__HAL_GPIO_EXTI_CLEAR_IT(KEY_DEC_PIN);
	__HAL_GPIO_EXTI_CLEAR_IT(KEY_MODE_PIN);
	__HAL_GPIO_EXTI_CLEAR_IT(KEY_UP_PIN);
	__HAL_GPIO_EXTI_CLEAR_IT(KEY_DOWN_PIN);
	__HAL_GPIO_EXTI_CLEAR_IT(KEY_SCREEN_PIN);
	__HAL_GPIO_EXTI_CLEAR_IT(KEY_SELECT_PIN);
	__HAL_GPIO_EXTI_CLEAR_IT(KEY_INC_PIN);

	HAL_NVIC_DisableIRQ(EXTI0_IRQn);
	HAL_NVIC_DisableIRQ(EXTI4_IRQn);
	HAL_NVIC_DisableIRQ(EXTI15_10_IRQn);
	HAL_NVIC_DisableIRQ(EXTI9_5_IRQn);
	key_events = 0;
	key_stable_state[0] = HAL_GPIO_ReadPin(GPIOA, KEY_MODE_PIN);
	key_stable_state[1] = HAL_GPIO_ReadPin(GPIOA, KEY_UP_PIN);
	key_stable_state[2] = HAL_GPIO_ReadPin(GPIOA, KEY_DOWN_PIN);
	key_stable_state[3] = HAL_GPIO_ReadPin(KEY_SCREEN_PORT, KEY_SCREEN_PIN);
	key_stable_state[4] = HAL_GPIO_ReadPin(GPIOA, KEY_SELECT_PIN);
	key_stable_state[5] = HAL_GPIO_ReadPin(GPIOA, KEY_INC_PIN);
	key_stable_state[6] = HAL_GPIO_ReadPin(GPIOB, KEY_DEC_PIN);
	for (uint8_t i = 0; i < 7; i++)
	{
		key_raw_state[i] = key_stable_state[i];
		key_last_tick[i] = HAL_GetTick();
	}

	GPIO_InitStruct.Pin = BUZZER_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	HAL_GPIO_WritePin(GPIOB, BUZZER_PIN, GPIO_PIN_SET);

	GPIO_InitStruct.Pin = FAN_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(FAN_PORT, &GPIO_InitStruct);
	Fan_Update();

	GPIO_InitStruct.Pin = LED1_PIN | LED2_PIN | LED3_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
	Small_LED_Update();
}

static uint8_t Get_Key_Events(void)
{
	uint8_t events;

	__disable_irq();
	events = key_events;
	key_events = 0;
	__enable_irq();

	return events;
}

static void Add_Key_Event(uint8_t event)
{
	key_events |= event;
}

static void Small_LED_Update(void)
{
	HAL_GPIO_WritePin(LED1_PORT, LED1_PIN, (led_index == 1) ? GPIO_PIN_RESET : GPIO_PIN_SET);
	HAL_GPIO_WritePin(LED2_PORT, LED2_PIN, (led_index == 2) ? GPIO_PIN_RESET : GPIO_PIN_SET);
	HAL_GPIO_WritePin(LED3_PORT, LED3_PIN, (led_index == 3) ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

static void Fan_Update(void)
{
	HAL_GPIO_WritePin(FAN_PORT, FAN_PIN, fan_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void Display_Fan_State(void)
{
	OLED_ShowString(1, 1, fan_on ? "Fan:ON          " : "Fan:OFF         ");
}

static void Key_Screen_ForcePullUp(void)
{
	__HAL_RCC_GPIOB_CLK_ENABLE();
	GPIOB->BSRR = KEY_SCREEN_PIN;
	GPIOB->CRH &= ~(0x0FU << 28);
	GPIOB->CRH |=  (0x08U << 28);
	GPIOB->BSRR = KEY_SCREEN_PIN;
}

static void UART_AddKeyEvent(uint8_t rx)
{
	switch (rx)
	{
		case '1': Add_Key_Event(KEY_EVENT_UP); break;
		case '2': Add_Key_Event(KEY_EVENT_DOWN); break;
		default: break;
	}
}

static void UART_Upload_Task(void)
{
	char tx_buf[32];
	uint8_t len;

	if (HAL_GetTick() - last_uart_upload_tick < 1000)
	{
		return;
	}
	last_uart_upload_tick = HAL_GetTick();

	len = (uint8_t)snprintf(tx_buf, sizeof(tx_buf), "T:%03dC H:%03d%%\r\n", temp, humi);
	HAL_UART_Transmit(&huart1, (uint8_t *)tx_buf, len, 50);
}

static void Button_Record(uint8_t index, uint8_t event, GPIO_PinState state, uint32_t now)
{
	if (state != key_raw_state[index])
	{
		key_raw_state[index] = state;
		key_last_tick[index] = now;
		return;
	}

	if (now - key_last_tick[index] < KEY_SCAN_DEBOUNCE_MS)
	{
		return;
	}

	if (state != key_stable_state[index])
	{
		GPIO_PinState old_state = key_stable_state[index];
		key_stable_state[index] = state;
		if (old_state == GPIO_PIN_SET && state == GPIO_PIN_RESET)
		{
			Add_Key_Event(event);
		}
	}
}

static void Button_Scan_Task(void)
{
	uint32_t now = HAL_GetTick();

	Button_Record(0, KEY_EVENT_MODE, HAL_GPIO_ReadPin(GPIOA, KEY_MODE_PIN), now);
	Button_Record(1, KEY_EVENT_UP, HAL_GPIO_ReadPin(GPIOA, KEY_UP_PIN), now);
	Button_Record(2, KEY_EVENT_DOWN, HAL_GPIO_ReadPin(GPIOA, KEY_DOWN_PIN), now);
	Button_Record(3, KEY_EVENT_SCREEN, HAL_GPIO_ReadPin(KEY_SCREEN_PORT, KEY_SCREEN_PIN), now);
	Button_Record(4, KEY_EVENT_SELECT, HAL_GPIO_ReadPin(GPIOA, KEY_SELECT_PIN), now);
	Button_Record(5, KEY_EVENT_INC, HAL_GPIO_ReadPin(GPIOA, KEY_INC_PIN), now);
	Button_Record(6, KEY_EVENT_DEC, HAL_GPIO_ReadPin(GPIOB, KEY_DEC_PIN), now);
}

static void Buzzer_Update(void)
{
	HAL_GPIO_WritePin(GPIOB, BUZZER_PIN, buzzer_on ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

static void Display_DHT11_Data(void)
{
	OLED_ShowString(2, 1, "Humi:");
	OLED_ShowNum(2, 6, humi, 3);
	OLED_ShowString(2, 9, "%       ");
	OLED_ShowString(3, 1, "Temp:");
	OLED_ShowNum(3, 6, temp, 3);
	OLED_ShowString(3, 9, "C       ");
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
	uint8_t events = 0;
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  Delay_Init();
  OLED_Init();
	OLED_Clear();
	HAL_UART_Receive_IT(&huart1, &uart_rx_byte, 1);
	User_Button_Init();
	Display_Fan_State();
	dht11_state = DHT11_Init();
	dht_valid = 0;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		Button_Scan_Task();

		if (HAL_GetTick() - last_dht_tick >= 1500)
		{
			last_dht_tick = HAL_GetTick();
			dht11_state = DHT11_Read_Data(&temp,&humi);
			dht_valid = (dht11_state == 0);
			if (dht_valid)
			{
				Display_DHT11_Data();
			}
		}

		events = Get_Key_Events();
		if (events & KEY_EVENT_UP)
		{
			buzzer_on = !buzzer_on;
		}
		if (events & KEY_EVENT_DOWN)
		{
			fan_on = !fan_on;
			Fan_Update();
			Display_Fan_State();
		}
		if (events & KEY_EVENT_MODE)
		{
			led_index++;
			if (led_index > 3)
			{
				led_index = 1;
			}
			Small_LED_Update();
		}

		Buzzer_Update();
		UART_Upload_Task();
		
		HAL_Delay(1);
		
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOA, LED1_PIN|LED2_PIN|LED3_PIN, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10|GPIO_PIN_11, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8|GPIO_PIN_9, GPIO_PIN_SET);

  /*Configure GPIO pin : PA1 */
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PA2 PA3 PA5 */
  GPIO_InitStruct.Pin = LED1_PIN|LED2_PIN|LED3_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PA4 PA7
                           PA11 PA12 */
  GPIO_InitStruct.Pin = GPIO_PIN_4|GPIO_PIN_7
                          |GPIO_PIN_11|GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PB0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PB1 */
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : PB10 PB8 PB9 */
  GPIO_InitStruct.Pin = GPIO_PIN_10|GPIO_PIN_8|GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PB11 */
  GPIO_InitStruct.Pin = GPIO_PIN_11;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  GPIO_InitStruct.Pin = GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_SET);
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_SET);
  Key_Screen_ForcePullUp();

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if (huart->Instance == USART1)
	{
		UART_AddKeyEvent(uart_rx_byte);
		HAL_UART_Receive_IT(&huart1, &uart_rx_byte, 1);
	}
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */v
void assert_failed(uint8_t *file, uint32_t line)Äã  
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
