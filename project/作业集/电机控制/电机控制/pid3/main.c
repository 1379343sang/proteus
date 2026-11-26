#include "stm32f10x.h"
#include "lcd.h"
#include <stdlib.h>

#define LED_PIN                 3U
#define KEY_PIN                 12U
#define BUZZER_PIN              1U

#define LONG_PRESS_MS           2000U
#define WELCOME_TIME_MS         3000U
#define BUZZER_TIME_MS          1000U
#define BEEP_ON_MS              200U
#define BEEP_OFF_MS             200U
#define CONTROL_PERIOD_MS       100U
#define LCD_PERIOD_MS           300U
#define TELEMETRY_PERIOD_MS     1000U

#define PWM_PERIOD              799U
#define ENCODER_PPR             88.0f
#define MOTOR_NO_LOAD_RPM       360.0f
#define PID_KP                  10.0f
#define PID_KI                  18.0f
#define PID_KD                  0.0f
#define PID_INTEGRAL_LIMIT      120.0f
#define MOTOR_MIN_DUTY          0U
#define SPEED_DEADBAND_RPM      1.0f
#define SPEED_REACHED_BAND      2.0f
#define SPEED_REACHED_COUNT     5U
#define SHORT_PRESS_MAX_MS      800U

typedef enum
{
  SYSTEM_OFF = 0,
  SYSTEM_WELCOME,
  SYSTEM_RUNNING
} SystemState;

static volatile uint32_t g_ms = 0U;
static volatile int32_t g_encoder_count = 0;
static volatile char g_uart_line[32];
static volatile uint8_t g_uart_line_index = 0U;
static volatile uint8_t g_uart_line_ready = 0U;

static SystemState g_system_state = SYSTEM_OFF;
static uint32_t g_welcome_start_ms = 0U;
static uint32_t g_buzzer_start_ms = 0U;
static uint8_t g_buzzer_active = 0U;

static float g_target_rpm = 0.0f;
static float g_actual_rpm = 0.0f;
static float g_control_rpm = 0.0f;
static float g_pid_integral = 0.0f;
static float g_pid_last_error = 0.0f;
static float g_motor_duty = 0.0f;
static float g_pid_kp = PID_KP;
static float g_pid_ki = PID_KI;
static float g_pid_kd = PID_KD;
static uint8_t g_speed_command_received = 0U;
static uint8_t g_buzzer_muted = 0U;
static uint8_t g_beep_remaining = 0U;
static uint8_t g_beep_output_on = 0U;
static uint32_t g_beep_last_ms = 0U;
static uint8_t g_speed_reached_done = 0U;
static uint8_t g_speed_reached_count = 0U;
static volatile uint8_t g_key_power_on_request = 0U;
static volatile uint8_t g_key_power_off_request = 0U;
static volatile uint8_t g_key_mute_request = 0U;

static void Key_TimerTask(void);

void SystemInit(void)
{
}

static float AbsFloat(float value)
{
  return (value < 0.0f) ? -value : value;
}

static float ClampFloat(float value, float min_value, float max_value)
{
  if (value < min_value)
  {
    return min_value;
  }
  if (value > max_value)
  {
    return max_value;
  }
  return value;
}

static void GPIO_ConfigOutput(GPIO_TypeDef *port, uint8_t pin)
{
  volatile uint32_t *config_reg;
  uint8_t shift;

  if (pin < 8U)
  {
    config_reg = &port->CRL;
    shift = (uint8_t)(pin * 4U);
  }
  else
  {
    config_reg = &port->CRH;
    shift = (uint8_t)((pin - 8U) * 4U);
  }

  *config_reg &= ~(0x0FU << shift);
  *config_reg |=  (0x03U << shift);
}

static void GPIO_ConfigAfOutput(GPIO_TypeDef *port, uint8_t pin)
{
  volatile uint32_t *config_reg;
  uint8_t shift;

  if (pin < 8U)
  {
    config_reg = &port->CRL;
    shift = (uint8_t)(pin * 4U);
  }
  else
  {
    config_reg = &port->CRH;
    shift = (uint8_t)((pin - 8U) * 4U);
  }

  *config_reg &= ~(0x0FU << shift);
  *config_reg |=  (0x0BU << shift);
}

static void GPIO_ConfigInputPullUp(GPIO_TypeDef *port, uint8_t pin)
{
  volatile uint32_t *config_reg;
  uint8_t shift;

  if (pin < 8U)
  {
    config_reg = &port->CRL;
    shift = (uint8_t)(pin * 4U);
  }
  else
  {
    config_reg = &port->CRH;
    shift = (uint8_t)((pin - 8U) * 4U);
  }

  *config_reg &= ~(0x0FU << shift);
  *config_reg |=  (0x08U << shift);
  port->ODR |= (1U << pin);
}

static void GPIO_WritePin(GPIO_TypeDef *port, uint8_t pin, uint8_t state)
{
  if (state)
  {
    port->BSRR = (1U << pin);
  }
  else
  {
    port->BRR = (1U << pin);
  }
}

static uint8_t GPIO_ReadPin(GPIO_TypeDef *port, uint8_t pin)
{
  return ((port->IDR & (1U << pin)) != 0U) ? 1U : 0U;
}

static void Board_Init(void)
{
  RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN;

  GPIO_ConfigOutput(GPIOA, LED_PIN);
  GPIO_ConfigOutput(GPIOB, BUZZER_PIN);
  GPIO_ConfigInputPullUp(GPIOA, KEY_PIN);
  GPIO_ConfigInputPullUp(GPIOB, 6U);
  GPIO_ConfigInputPullUp(GPIOB, 7U);
  GPIO_ConfigAfOutput(GPIOB, 10U);
  GPIO_ConfigAfOutput(GPIOB, 11U);

  GPIO_WritePin(GPIOA, LED_PIN, 1U);
  GPIO_WritePin(GPIOB, BUZZER_PIN, 0U);
}

static void TIM3_1ms_Init(void)
{
  RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

  TIM3->CR1 = 0U;
  TIM3->PSC = 800U - 1U;
  TIM3->ARR = 10U - 1U;
  TIM3->CNT = 0U;
  TIM3->SR = 0U;
  TIM3->EGR = TIM_EGR_UG;
  TIM3->SR = 0U;
  TIM3->DIER = TIM_DIER_UIE;
  NVIC_EnableIRQ(TIM3_IRQn);
  TIM3->CR1 = TIM_CR1_CEN;
}

static void TIM3_ServiceTick(void)
{
}

static void TIM2_PWM_Init(void)
{
  RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

  AFIO->MAPR &= ~AFIO_MAPR_TIM2_REMAP;
  AFIO->MAPR |= AFIO_MAPR_TIM2_REMAP_FULLREMAP;

  TIM2->PSC = 0U;
  TIM2->ARR = PWM_PERIOD;
  TIM2->CCR3 = 0U;
  TIM2->CCR4 = 0U;
  TIM2->CCMR2 = (6U << 4U) | TIM_CCMR2_OC3PE | (6U << 12U) | TIM_CCMR2_OC4PE;
  TIM2->CCER = TIM_CCER_CC3E | TIM_CCER_CC4E;
  TIM2->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
  TIM2->EGR = TIM_EGR_UG;
}

static void USART1_Init_9600(void)
{
  RCC->APB2ENR |= RCC_APB2ENR_USART1EN | RCC_APB2ENR_IOPAEN;

  GPIO_ConfigAfOutput(GPIOA, 9U);
  GPIO_ConfigInputPullUp(GPIOA, 10U);

  USART1->BRR = 0x0341U;
  USART1->CR1 = USART_CR1_RE | USART_CR1_TE | USART_CR1_RXNEIE | USART_CR1_UE;
  NVIC_EnableIRQ(USART1_IRQn);
}

static void Encoder_EXTI_Init(void)
{
  AFIO->EXTICR[1] &= ~((0x0FU << 8U) | (0x0FU << 12U));
  AFIO->EXTICR[1] |=  ((0x01U << 8U) | (0x01U << 12U));

  EXTI->IMR |= (1U << 6U) | (1U << 7U);
  EXTI->RTSR |= (1U << 6U) | (1U << 7U);
  EXTI->FTSR |= (1U << 6U) | (1U << 7U);

  NVIC_EnableIRQ(EXTI9_5_IRQn);
}

static void USART1_SendChar(char ch)
{
  while ((USART1->SR & USART_SR_TXE) == 0U)
  {
  }
  USART1->DR = (uint16_t)ch;
}

static void USART1_SendString(const char *text)
{
  while (*text != '\0')
  {
    USART1_SendChar(*text++);
  }
}

static void USART1_HandleReceivedChar(char ch)
{
  if (ch == '\r' || ch == '\n')
  {
    if (g_uart_line_index > 0U)
    {
      g_uart_line[g_uart_line_index] = '\0';
      g_uart_line_index = 0U;
      g_uart_line_ready = 1U;
    }
  }
  else if (g_uart_line_index < sizeof(g_uart_line) - 1U)
  {
    g_uart_line[g_uart_line_index++] = ch;
  }
}

static void USART1_PollReceive(void)
{
  uint32_t sr = USART1->SR;

  if ((sr & USART_SR_ORE) != 0U)
  {
    (void)USART1->DR;
  }

  if ((sr & USART_SR_RXNE) != 0U)
  {
    USART1_HandleReceivedChar((char)(USART1->DR & 0xFFU));
  }
}

static void IntToString(int32_t value, char *buffer)
{
  char temp[12];
  uint8_t i = 0U;
  uint8_t j = 0U;
  uint32_t abs_value;

  if (value < 0)
  {
    buffer[j++] = '-';
    abs_value = (uint32_t)(-value);
  }
  else
  {
    buffer[j++] = '+';
    abs_value = (uint32_t)value;
  }

  do
  {
    temp[i++] = (char)('0' + (abs_value % 10U));
    abs_value /= 10U;
  } while (abs_value > 0U);

  while (i > 0U)
  {
    buffer[j++] = temp[--i];
  }
  buffer[j] = '\0';
}

static uint8_t IsSpace(char ch)
{
  return (ch == ' ' || ch == '\t') ? 1U : 0U;
}

static uint8_t IsDigit(char ch)
{
  return (ch >= '0' && ch <= '9') ? 1U : 0U;
}

static uint8_t ParsePositiveFloat(const char *text, float *value)
{
  uint8_t i = 0U;
  uint8_t dot_seen = 0U;
  uint8_t digit_seen = 0U;
  float result = 0.0f;
  float decimal = 0.1f;

  while (IsSpace(text[i]))
  {
    i++;
  }

  if (text[i] == '+')
  {
    i++;
  }

  while (text[i] != '\0')
  {
    if (IsDigit(text[i]))
    {
      digit_seen = 1U;
      if (dot_seen)
      {
        result += (float)(text[i] - '0') * decimal;
        decimal *= 0.1f;
      }
      else
      {
        result = result * 10.0f + (float)(text[i] - '0');
      }
    }
    else if (text[i] == '.' && !dot_seen)
    {
      dot_seen = 1U;
    }
    else if (IsSpace(text[i]))
    {
      while (IsSpace(text[i]))
      {
        i++;
      }
      if (text[i] != '\0')
      {
        return 0U;
      }
      break;
    }
    else
    {
      return 0U;
    }
    i++;
  }

  if (!digit_seen)
  {
    return 0U;
  }

  *value = result;
  return 1U;
}

static void SendTelemetry(void)
{
  char text[14];
  int32_t display_actual;

  if (g_target_rpm < -0.5f)
  {
    display_actual = -(int32_t)g_control_rpm;
  }
  else
  {
    display_actual = (int32_t)g_control_rpm;
  }

  USART1_SendString("REF:");
  IntToString((int32_t)g_target_rpm, text);
  USART1_SendString(text);
  USART1_SendString(" SPD:");
  IntToString(display_actual, text);
  USART1_SendString(text);
  USART1_SendString("\r\n");
}

static uint8_t Key_IsPressed(void)
{
  return (GPIO_ReadPin(GPIOA, KEY_PIN) == 0U) ? 1U : 0U;
}

static void Buzzer_Start(void)
{
  if (g_buzzer_muted)
  {
    return;
  }
  g_buzzer_active = 1U;
  g_buzzer_start_ms = g_ms;
  GPIO_WritePin(GPIOB, BUZZER_PIN, 1U);
}

static void Buzzer_BeepTimes(uint8_t times)
{
  if (g_buzzer_muted || times == 0U)
  {
    return;
  }

  g_buzzer_active = 0U;
  g_beep_remaining = times;
  g_beep_output_on = 1U;
  g_beep_last_ms = g_ms;
  GPIO_WritePin(GPIOB, BUZZER_PIN, 1U);
}

static void Buzzer_Mute(void)
{
  g_buzzer_muted = 1U;
  g_buzzer_active = 0U;
  g_beep_remaining = 0U;
  g_beep_output_on = 0U;
  GPIO_WritePin(GPIOB, BUZZER_PIN, 0U);
}

static void Buzzer_Task(void)
{
  if (g_buzzer_active && (g_ms - g_buzzer_start_ms >= BUZZER_TIME_MS))
  {
    g_buzzer_active = 0U;
    GPIO_WritePin(GPIOB, BUZZER_PIN, 0U);
  }

  if (g_beep_remaining > 0U)
  {
    if (g_beep_output_on)
    {
      if (g_ms - g_beep_last_ms >= BEEP_ON_MS)
      {
        g_beep_output_on = 0U;
        g_beep_last_ms = g_ms;
        GPIO_WritePin(GPIOB, BUZZER_PIN, 0U);
      }
    }
    else if (g_ms - g_beep_last_ms >= BEEP_OFF_MS)
    {
      g_beep_remaining--;
      if (g_beep_remaining > 0U)
      {
        g_beep_output_on = 1U;
        g_beep_last_ms = g_ms;
        GPIO_WritePin(GPIOB, BUZZER_PIN, 1U);
      }
    }
  }
}

static void Motor_Stop(void)
{
  TIM2->CCR3 = 0U;
  TIM2->CCR4 = 0U;
  g_motor_duty = 0.0f;
}

static void System_PowerOff(void)
{
  g_system_state = SYSTEM_OFF;
  g_target_rpm = 0.0f;
  g_actual_rpm = 0.0f;
  g_pid_integral = 0.0f;
  g_pid_last_error = 0.0f;
  g_speed_command_received = 0U;
  g_speed_reached_done = 0U;
  g_speed_reached_count = 0U;
  g_buzzer_active = 0U;
  g_beep_remaining = 0U;
  g_beep_output_on = 0U;
  Motor_Stop();
  GPIO_WritePin(GPIOA, LED_PIN, 1U);
  GPIO_WritePin(GPIOB, BUZZER_PIN, 0U);
  LCD_Clear();
}

static float Motor_GetStartDuty(int32_t target_rpm)
{
  float abs_target = AbsFloat((float)target_rpm);
  float start_duty = abs_target * (float)PWM_PERIOD / MOTOR_NO_LOAD_RPM;

  return ClampFloat(start_duty, 0.0f, (float)PWM_PERIOD);
}

static void PID_ResetForNewTarget(int32_t target_rpm)
{
  float error;
  float base_duty;
  float wanted_integral;

  g_pid_last_error = 0.0f;

  if (target_rpm == 0 || g_pid_ki <= 0.0f)
  {
    g_pid_integral = 0.0f;
    return;
  }

  error = AbsFloat((float)target_rpm) - g_control_rpm;
  base_duty = Motor_GetStartDuty(target_rpm);

  wanted_integral = (g_motor_duty - base_duty - g_pid_kp * error) / g_pid_ki;
  g_pid_integral = ClampFloat(wanted_integral, -PID_INTEGRAL_LIMIT, PID_INTEGRAL_LIMIT);
}

static void Motor_SetDuty(float duty_value)
{
  uint16_t duty;

  if (AbsFloat(g_target_rpm) < 0.5f)
  {
    Motor_Stop();
    return;
  }

  g_motor_duty = ClampFloat(duty_value, 0.0f, (float)PWM_PERIOD);
  duty = (uint16_t)g_motor_duty;

#if MOTOR_MIN_DUTY > 0U
  if (duty > 0U && duty < MOTOR_MIN_DUTY)
  {
    duty = MOTOR_MIN_DUTY;
  }
#endif

  if (g_target_rpm > 0.0f)
  {
    TIM2->CCR4 = 0U;
    TIM2->CCR3 = duty;
  }
  else
  {
    TIM2->CCR3 = 0U;
    TIM2->CCR4 = duty;
  }
}

static void ParseSpeedCommand(const char *line)
{
  uint8_t i = 1U;
  int32_t value = 0;
  int8_t sign = 1;
  char text[14];

  if (line[0] == '+')
  {
    sign = 1;
  }
  else if (line[0] == '-')
  {
    sign = -1;
  }
  else
  {
    return;
  }

  if (line[1] == '\0')
  {
    return;
  }

  while (line[i] != '\0')
  {
    if (line[i] < '0' || line[i] > '9')
    {
      return;
    }
    value = value * 10 + (int32_t)(line[i] - '0');
    i++;
  }

  if (value == 0)
  {
    g_target_rpm = 0.0f;
    g_motor_duty = 0.0f;
    PID_ResetForNewTarget(0);
    Motor_Stop();
    g_speed_reached_done = 0U;
    g_speed_reached_count = 0U;
  }
  else
  {
    g_target_rpm = (float)(sign * value);
    if (g_motor_duty < Motor_GetStartDuty(sign * value))
    {
      g_motor_duty = Motor_GetStartDuty(sign * value);
    }
    PID_ResetForNewTarget(sign * value);
    g_speed_reached_done = 0U;
    g_speed_reached_count = 0U;
  }
  g_speed_command_received = 1U;
  LCD_UpdateSpeed((int32_t)g_target_rpm, (int32_t)g_control_rpm);

  USART1_SendString("SPDOK:");
  IntToString((int32_t)g_target_rpm, text);
  USART1_SendString(text);
  USART1_SendString("\r\n");
}

static void ParsePidCommand(const char *line)
{
  char id = line[0];
  uint8_t i = 1U;
  float value = 0.0f;

  if (id >= 'a' && id <= 'z')
  {
    id = (char)(id - 'a' + 'A');
  }

  if (id != 'P' && id != 'I' && id != 'D')
  {
    USART1_SendString("UNKNOWN\r\n");
    return;
  }

  while (IsSpace(line[i]))
  {
    i++;
  }

  if (!ParsePositiveFloat(&line[i], &value))
  {
    USART1_SendString("BAD CMD\r\n");
    return;
  }

  if (id == 'P')
  {
    g_pid_kp = value;
  }
  else if (id == 'I')
  {
    g_pid_ki = value;
    g_pid_integral = 0.0f;
  }
  else
  {
    g_pid_kd = value;
  }

  USART1_SendString("TUNE:");
  USART1_SendChar(id);
  USART1_SendString("\r\n");
}

static void ProcessUartLineIfReady(void)
{
  char line[32];
  uint8_t i;

  if (!g_uart_line_ready)
  {
    return;
  }

  for (i = 0U; i < sizeof(line); i++)
  {
    line[i] = (char)g_uart_line[i];
    if (line[i] == '\0')
    {
      break;
    }
  }
  g_uart_line_ready = 0U;

  if (g_system_state == SYSTEM_OFF)
  {
    return;
  }

  if (line[0] == '+' || line[0] == '-')
  {
    ParseSpeedCommand(line);
  }
  else
  {
    ParsePidCommand(line);
  }
}

static void Control_Task(void)
{
  static uint32_t last_control_ms = 0U;
  static uint32_t last_lcd_ms = 0U;
  static int32_t last_encoder_count = 0;
  int32_t count;
  int32_t delta;
  float error;
  float derivative;
  float base_duty;
  float output_duty;
  uint32_t elapsed_ms;
  float dt;

  elapsed_ms = g_ms - last_control_ms;
  if (g_system_state != SYSTEM_RUNNING || elapsed_ms < CONTROL_PERIOD_MS)
  {
    return;
  }
  last_control_ms = g_ms;
  dt = (float)elapsed_ms / 1000.0f;

  __disable_irq();
  count = g_encoder_count;
  __enable_irq();

  delta = count - last_encoder_count;
  last_encoder_count = count;
  g_actual_rpm = ((float)delta * 60000.0f) / (ENCODER_PPR * (float)elapsed_ms);
  g_control_rpm = AbsFloat(g_actual_rpm);

  if (AbsFloat(g_target_rpm) < 0.5f)
  {
    g_pid_integral = 0.0f;
    g_pid_last_error = 0.0f;
    Motor_Stop();
  }
  else
  {
    error = AbsFloat(g_target_rpm) - g_control_rpm;

    if (AbsFloat(error) <= SPEED_DEADBAND_RPM)
    {
      error = 0.0f;
    }

    g_pid_integral = ClampFloat(g_pid_integral + error * dt, -PID_INTEGRAL_LIMIT, PID_INTEGRAL_LIMIT);
    derivative = (error - g_pid_last_error) / dt;
    base_duty = Motor_GetStartDuty((int32_t)g_target_rpm);
    output_duty = base_duty + g_pid_kp * error + g_pid_ki * g_pid_integral + g_pid_kd * derivative;

    g_pid_last_error = error;
    Motor_SetDuty(output_duty);

    if (!g_speed_reached_done && g_control_rpm >= AbsFloat(g_target_rpm))
    {
      g_speed_reached_done = 1U;
      g_speed_reached_count = 1U;
      if (g_speed_reached_count == 1U)
      {
        Buzzer_BeepTimes(3U);
      }
    }
    else if (!g_speed_reached_done)
    {
      g_speed_reached_count = 0U;
    }
  }

  if (g_speed_command_received && (g_ms - last_lcd_ms >= LCD_PERIOD_MS))
  {
    last_lcd_ms = g_ms;
    LCD_UpdateSpeed((int32_t)g_target_rpm, (int32_t)g_control_rpm);
    LCD_DrawSpeedPoint((int32_t)AbsFloat(g_target_rpm), (int32_t)g_control_rpm);
  }
}

static void Telemetry_Task(void)
{
  static uint32_t last_send_ms = 0U;

  if (g_system_state != SYSTEM_RUNNING || (g_ms - last_send_ms < TELEMETRY_PERIOD_MS))
  {
    return;
  }
  last_send_ms = g_ms;
  SendTelemetry();
}

static void Key_Task(void)
{
  if (g_key_power_off_request)
  {
    g_key_power_off_request = 0U;
    System_PowerOff();
    return;
  }

  if (g_key_power_on_request)
  {
    g_key_power_on_request = 0U;
    if (g_system_state == SYSTEM_OFF)
    {
      g_system_state = SYSTEM_WELCOME;
      g_welcome_start_ms = g_ms;
      GPIO_WritePin(GPIOA, LED_PIN, 0U);
      Buzzer_Start();
      LCD_ShowWelcome();
      USART1_SendString("POWER READY\r\n");
    }
    return;
  }

  if (g_key_mute_request)
  {
    g_key_mute_request = 0U;
    if (g_system_state != SYSTEM_OFF)
    {
      Buzzer_Mute();
    }
  }
}

static void Key_TimerTask(void)
{
  static uint8_t ready_for_press = 0U;
  static uint8_t pressing = 0U;
  static uint8_t long_press_done = 0U;
  static uint32_t press_start_ms = 0U;
  static uint32_t release_start_ms = 0U;
  uint8_t was_ready_for_press;

  if (Key_IsPressed())
  {
    release_start_ms = 0U;

    if (!pressing)
    {
      pressing = 1U;
      long_press_done = 0U;
      press_start_ms = g_ms;
    }

    if (!long_press_done && (g_ms - press_start_ms >= LONG_PRESS_MS))
    {
      was_ready_for_press = ready_for_press;
      long_press_done = 1U;
      ready_for_press = 0U;

      if (g_system_state == SYSTEM_OFF)
      {
        if (was_ready_for_press)
        {
          g_key_power_on_request = 1U;
        }
      }
      else
      {
        g_key_power_off_request = 1U;
      }
    }
    return;
  }

  if (pressing)
  {
    if (!long_press_done && g_system_state != SYSTEM_OFF &&
        (g_ms - press_start_ms <= SHORT_PRESS_MAX_MS))
    {
      g_key_mute_request = 1U;
    }
    pressing = 0U;
    long_press_done = 0U;
  }

  if (!ready_for_press)
  {
    if (release_start_ms == 0U)
    {
      release_start_ms = g_ms;
    }
    if (g_ms - release_start_ms >= 200U)
    {
      ready_for_press = 1U;
    }
  }
}

static void Welcome_Task(void)
{
  if (g_system_state == SYSTEM_WELCOME && (g_ms - g_welcome_start_ms >= WELCOME_TIME_MS))
  {
    g_system_state = SYSTEM_RUNNING;
    LCD_ShowRunPage();
    USART1_SendString("MOTOR CTRL 9600\r\n");
  }
}

int main(void)
{
  Board_Init();
  TIM3_1ms_Init();
  TIM2_PWM_Init();
  USART1_Init_9600();
  Encoder_EXTI_Init();
  LCD_Init();
  LCD_Clear();

  while (1)
  {
    TIM3_ServiceTick();
    USART1_PollReceive();
    Key_Task();
    Buzzer_Task();
    Welcome_Task();
    ProcessUartLineIfReady();
    Control_Task();
    Telemetry_Task();
  }
}

void EXTI9_5_IRQHandler(void)
{
  static uint8_t last_ab = 0U;

  if ((EXTI->PR & ((1U << 6U) | (1U << 7U))) != 0U)
  {
    uint8_t a = GPIO_ReadPin(GPIOB, 6U);
    uint8_t b = GPIO_ReadPin(GPIOB, 7U);
    uint8_t ab = (uint8_t)((a << 1U) | b);
    uint8_t transition = (uint8_t)((last_ab << 2U) | ab);

    if (transition == 0x01U || transition == 0x07U || transition == 0x0EU || transition == 0x08U)
    {
      g_encoder_count++;
    }
    else if (transition == 0x02U || transition == 0x04U || transition == 0x0DU || transition == 0x0BU)
    {
      g_encoder_count--;
    }

    last_ab = ab;
    EXTI->PR = (1U << 6U) | (1U << 7U);
  }
}

void TIM3_IRQHandler(void)
{
  if ((TIM3->SR & TIM_SR_UIF) != 0U)
  {
    TIM3->SR &= ~TIM_SR_UIF;
    g_ms++;
    Key_TimerTask();
  }
}

void USART1_IRQHandler(void)
{
  uint32_t sr = USART1->SR;

  if ((sr & USART_SR_ORE) != 0U)
  {
    (void)USART1->DR;
  }

  if ((sr & USART_SR_RXNE) != 0U)
  {
    USART1_HandleReceivedChar((char)(USART1->DR & 0xFFU));
  }
}
