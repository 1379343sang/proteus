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

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define DISPLAY_TIME_MS      6000U
#define KEY_COUNT_STEP       15U
#define DISPLAY_SCAN_MS      5U
#define BUTTON_DEBOUNCE_MS   20U

#define SEG_GPIO_PORT        GPIOA
#define DIG_GPIO_PORT        GPIOA
#define TIMER_SEG_GPIO_PORT  GPIOB
#define TIMER_DIG_GPIO_PORT  GPIOB
#define KEY_GPIO_PORT        GPIOA
#define KEY_PIN              GPIO_PIN_11
#define RESET_KEY_GPIO_PORT  GPIOB
#define RESET_KEY_PIN        GPIO_PIN_10

#define SEG_ALL_PINS         (GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | \
                              GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6)
#define DIG_ALL_PINS         (GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10)
#define TIMER_SEG_ALL_PINS   (GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | \
                              GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6)
#define TIMER_DIG_ALL_PINS   (GPIO_PIN_7 | GPIO_PIN_8)

/* Common cathode: segment high = on, digit low = selected. */
#define DIGIT_ON_LEVEL       GPIO_PIN_RESET
#define DIGIT_OFF_LEVEL      GPIO_PIN_SET

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static const uint8_t seg_code[10] = {
  0x3F, /* 0: a b c d e f */
  0x06, /* 1: b c */
  0x5B, /* 2: a b d e g */
  0x4F, /* 3: a b c d g */
  0x66, /* 4: b c f g */
  0x6D, /* 5: a c d f g */
  0x7D, /* 6: a c d e f g */
  0x07, /* 7: a b c */
  0x7F, /* 8: a b c d e f g */
  0x6F  /* 9: a b c d f g */
};

static const uint16_t digit_pins[4] = {
  GPIO_PIN_7, GPIO_PIN_8, GPIO_PIN_9, GPIO_PIN_10
};

static const uint16_t timer_digit_pins[2] = {
  GPIO_PIN_7, GPIO_PIN_8
};

static volatile uint32_t key_count = 0;
static volatile uint32_t start_tick = 0;
static volatile uint8_t timer_started = 0;

static void Display_SetSegments(GPIO_TypeDef *gpio_port, uint8_t code)
{
  uint32_t set_pins = 0;
  uint32_t reset_pins = 0;
  uint32_t pin;

  for (uint8_t i = 0; i < 7; i++)
  {
    pin = (uint32_t)GPIO_PIN_0 << i;
    if ((code & (1U << i)) != 0U)
    {
      set_pins |= pin;
    }
    else
    {
      reset_pins |= pin;
    }
  }

  gpio_port->BSRR = set_pins | (reset_pins << 16U);
}

static uint8_t Display_GetDigitCode(uint32_t value, uint8_t index)
{
  uint8_t digits[4];

  if (value > 9999U)
  {
    value = 9999U;
  }

  digits[0] = (uint8_t)(value / 1000U);
  digits[1] = (uint8_t)((value / 100U) % 10U);
  digits[2] = (uint8_t)((value / 10U) % 10U);
  digits[3] = (uint8_t)(value % 10U);

  if ((index < 3U) && (digits[index] == 0U))
  {
    uint8_t has_higher_digit = 0U;
    for (uint8_t i = 0; i < index; i++)
    {
      if (digits[i] != 0U)
      {
        has_higher_digit = 1U;
      }
    }
    if (has_higher_digit == 0U)
    {
      return 0x00;
    }
  }

  return seg_code[digits[index]];
}

static uint8_t TimerDisplay_GetDigitCode(uint8_t index)
{
  uint32_t remain_sec = DISPLAY_TIME_MS / 1000U;

  if (timer_started != 0U)
  {
    uint32_t elapsed_sec = (HAL_GetTick() - start_tick) / 1000U;
    if (elapsed_sec < (DISPLAY_TIME_MS / 1000U))
    {
      remain_sec = (DISPLAY_TIME_MS / 1000U) - elapsed_sec;
    }
    else
    {
      remain_sec = 0;
    }
  }

  if (index == 0U)
  {
    return seg_code[remain_sec / 10U];
  }
  return seg_code[remain_sec % 10U];
}

static void Display_Refresh(void)
{
  static uint32_t last_scan_tick = 0;
  static uint8_t current_scan = 0;
  uint32_t now = HAL_GetTick();

  if ((now - last_scan_tick) < DISPLAY_SCAN_MS)
  {
    return;
  }
  last_scan_tick = now;

  HAL_GPIO_WritePin(DIG_GPIO_PORT, DIG_ALL_PINS, DIGIT_OFF_LEVEL);
  HAL_GPIO_WritePin(TIMER_DIG_GPIO_PORT, TIMER_DIG_ALL_PINS, DIGIT_OFF_LEVEL);

  if (current_scan < 4U)
  {
    Display_SetSegments(SEG_GPIO_PORT, Display_GetDigitCode(key_count, current_scan));
    HAL_GPIO_WritePin(DIG_GPIO_PORT, digit_pins[current_scan], DIGIT_ON_LEVEL);
  }
  else
  {
    uint8_t timer_digit = current_scan - 4U;
    Display_SetSegments(TIMER_SEG_GPIO_PORT, TimerDisplay_GetDigitCode(timer_digit));
    HAL_GPIO_WritePin(TIMER_DIG_GPIO_PORT, timer_digit_pins[timer_digit], DIGIT_ON_LEVEL);
  }

  current_scan++;
  if (current_scan >= 6U)
  {
    current_scan = 0;
  }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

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
  /* USER CODE BEGIN 2 */
  start_tick = 0;
  timer_started = 0;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    Display_Refresh();
    __WFI();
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSEState = RCC_HSE_OFF;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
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
  __HAL_RCC_AFIO_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* Free PB3 and PB4 for GPIO while keeping SWD debug enabled. */
  __HAL_AFIO_REMAP_SWJ_NOJTAG();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, SEG_ALL_PINS, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOA, DIG_ALL_PINS, DIGIT_OFF_LEVEL);
  HAL_GPIO_WritePin(GPIOB, TIMER_SEG_ALL_PINS, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOB, TIMER_DIG_ALL_PINS, DIGIT_OFF_LEVEL);

  /*Configure GPIO pins : PA0 PA1 PA2 PA3 PA4 PA5 PA6 */
  GPIO_InitStruct.Pin = SEG_ALL_PINS;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PA7 PA8 PA9 PA10 */
  GPIO_InitStruct.Pin = DIG_ALL_PINS;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PA11 */
  GPIO_InitStruct.Pin = KEY_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(KEY_GPIO_PORT, &GPIO_InitStruct);

  /*Configure GPIO pins : PB0 PB1 PB2 PB3 PB4 PB5 PB6 */
  GPIO_InitStruct.Pin = TIMER_SEG_ALL_PINS;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : PB7 PB8 */
  GPIO_InitStruct.Pin = TIMER_DIG_ALL_PINS;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PB10 */
  GPIO_InitStruct.Pin = RESET_KEY_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(RESET_KEY_GPIO_PORT, &GPIO_InitStruct);

  /* EXTI interrupt init */
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 2, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  static uint32_t last_press_tick = 0;
  static uint32_t last_reset_tick = 0;
  uint32_t now = HAL_GetTick();

  if (GPIO_Pin == RESET_KEY_PIN)
  {
    if ((now - last_reset_tick) < BUTTON_DEBOUNCE_MS)
    {
      return;
    }
    last_reset_tick = now;

    if (HAL_GPIO_ReadPin(RESET_KEY_GPIO_PORT, RESET_KEY_PIN) == GPIO_PIN_RESET)
    {
      key_count = 0;
      start_tick = 0;
      timer_started = 0;
    }
    return;
  }

  if (GPIO_Pin != KEY_PIN)
  {
    return;
  }

  if (timer_started == 0U)
  {
    start_tick = now;
    timer_started = 1U;
  }

  if ((now - start_tick) >= DISPLAY_TIME_MS)
  {
    return;
  }

  if ((now - last_press_tick) < BUTTON_DEBOUNCE_MS)
  {
    return;
  }
  last_press_tick = now;

  if (HAL_GPIO_ReadPin(KEY_GPIO_PORT, KEY_PIN) == GPIO_PIN_RESET)
  {
    key_count += KEY_COUNT_STEP;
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
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
