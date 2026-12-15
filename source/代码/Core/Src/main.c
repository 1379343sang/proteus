#include "main.h"
#include "DHT11.h"
#include "Delay.h"
#include "LCD1602.h"

#define KEY_DEBOUNCE_MS 30U
/* Set to 0 for a physical DHT11 (1 s warm-up, more than 2 s between reads). */
#define PROTEUS_FAST_REFRESH 1
#if PROTEUS_FAST_REFRESH
#define SENSOR_WARMUP_MS 1U
#define SAMPLE_INTERVAL_MS 200U
#else
#define SENSOR_WARMUP_MS 1000U
#define SAMPLE_INTERVAL_MS 2001U
#endif
#define TEMP_MIN_C 0
#define TEMP_MAX_C 50
#define HIGH_TONE_HZ 2000U
#define LOW_TONE_HZ 1000U
#define BUZZER_TIMER_HZ 1000000U

typedef enum {
    ALARM_WAIT, ALARM_ERROR, ALARM_NORMAL, ALARM_LOW, ALARM_HIGH
} AlarmState;

typedef struct {
    uint16_t pin;
    GPIO_PinState raw;
    GPIO_PinState stable;
    uint32_t changed_at;
} Button;

static Button select_key = {GPIO_PIN_4, GPIO_PIN_SET, GPIO_PIN_SET, 0};
static Button increase_key = {GPIO_PIN_6, GPIO_PIN_SET, GPIO_PIN_SET, 0};
static Button decrease_key = {GPIO_PIN_7, GPIO_PIN_SET, GPIO_PIN_SET, 0};

static int upper_limit = 30;
static int lower_limit = 20;
static int temperature;
static uint8_t select_upper = 1;
static uint8_t sampled;
static uint8_t temperature_valid;

void SystemClock_Config(void);

static uint8_t Button_Pressed(Button *button, uint32_t now)
{
    GPIO_PinState state = HAL_GPIO_ReadPin(GPIOA, button->pin);

    if (state != button->raw) {
        button->raw = state;
        button->changed_at = now;
    }
    if (state != button->stable && now - button->changed_at >= KEY_DEBOUNCE_MS) {
        button->stable = state;
        return state == GPIO_PIN_RESET;
    }
    return 0;
}

static uint8_t Buttons_Update(uint32_t now)
{
    uint8_t select = Button_Pressed(&select_key, now);
    uint8_t increase = Button_Pressed(&increase_key, now);
    uint8_t decrease = Button_Pressed(&decrease_key, now);
    int *limit;
    int next;

    if (select) {
        select_upper = !select_upper;
    }
    limit = select_upper ? &upper_limit : &lower_limit;
    next = *limit + increase - decrease;
    /* Clamp the selected limit to the sensor range and the other limit. */
    if (next != *limit &&
        next >= (select_upper ? lower_limit : TEMP_MIN_C) &&
        next <= (select_upper ? TEMP_MAX_C : upper_limit)) {
        *limit = next;
        return 1;
    }
    return select;
}

static void Buzzer_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    uint32_t timer_clock = HAL_RCC_GetPCLK1Freq();

    if ((RCC->CFGR & RCC_CFGR_PPRE1) >= RCC_CFGR_PPRE1_DIV2) {
        timer_clock *= 2U;
    }
    __HAL_RCC_TIM3_CLK_ENABLE();
    /* PB1 is TIM3_CH4 with no remap. The existing PNP stage is active low. */
    TIM3->PSC = timer_clock / BUZZER_TIMER_HZ - 1U;
    TIM3->ARR = BUZZER_TIMER_HZ / LOW_TONE_HZ - 1U;
    TIM3->CCR4 = 0;
    TIM3->CCMR2 = TIM_CCMR2_OC4M_2 | TIM_CCMR2_OC4M_1 | TIM_CCMR2_OC4PE;
    TIM3->CCER = TIM_CCER_CC4P | TIM_CCER_CC4E;
    TIM3->CR1 = TIM_CR1_ARPE;
    TIM3->EGR = TIM_EGR_UG;
    TIM3->CR1 |= TIM_CR1_CEN;

    gpio.Pin = GPIO_PIN_1;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &gpio);
}

static void Buzzer_SetTone(uint32_t frequency)
{
    if (frequency == 0U) {
        TIM3->CCR4 = 0;
    } else {
        uint32_t period = BUZZER_TIMER_HZ / frequency;
        TIM3->ARR = period - 1U;
        TIM3->CCR4 = period / 2U;
    }
    /* Apply both buffered registers together at the start of a new period. */
    TIM3->EGR = TIM_EGR_UG;
}

static AlarmState GetAlarmState(void)
{
    if (!sampled) {
        return ALARM_WAIT;
    }
    if (!temperature_valid) {
        return ALARM_ERROR;
    }
    if (temperature < lower_limit) {
        return ALARM_LOW;
    }
    if (temperature > upper_limit) {
        return ALARM_HIGH;
    }
    return ALARM_NORMAL;
}

static void DisplayDigits(uint8_t row, uint8_t column, int value)
{
    char digits[] = "--";

    if (value >= 0) {
        digits[0] = (char)('0' + value / 10);
        digits[1] = (char)('0' + value % 10);
    }
    LcdWriteAt(row, column, digits);
}

static void Display_Update(AlarmState alarm)
{
    static const char status[][5] = {"WAIT", "ERR ", "OK  ", "LOW ", "HIGH"};
    static uint8_t initialized;
    static uint8_t shown_selection;
    static int shown_temperature;
    static int shown_upper;
    static int shown_lower;
    static AlarmState shown_alarm;
    int current = temperature_valid ? temperature : -1;

    if (!initialized) {
        LcdWriteAt(0, 0, "TEMP:-- C");
        LcdWriteAt(1, 1, "MAX:");
        LcdWriteAt(1, 9, "MIN:");
    }
    if (!initialized || current != shown_temperature) {
        DisplayDigits(0, 5, current);
        shown_temperature = current;
    }
    if (!initialized || alarm != shown_alarm) {
        LcdWriteAt(0, 12, status[alarm]);
        shown_alarm = alarm;
    }
    if (!initialized || upper_limit != shown_upper) {
        DisplayDigits(1, 5, upper_limit);
        shown_upper = upper_limit;
    }
    if (!initialized || lower_limit != shown_lower) {
        DisplayDigits(1, 13, lower_limit);
        shown_lower = lower_limit;
    }
    if (!initialized || select_upper != shown_selection) {
        LcdWriteAt(1, 0, select_upper ? ">" : " ");
        LcdWriteAt(1, 8, select_upper ? " " : ">");
        shown_selection = select_upper;
    }
    /* Restore the cursor to the selected threshold after writing a field. */
    LcdSetCursor(1, select_upper ? 6 : 14);
    initialized = 1;
}

int main(void)
{
    GPIO_InitTypeDef gpio = {0};
    AlarmState alarm = ALARM_WAIT;
    uint32_t sensor_started_at;
    uint32_t last_sample = 0;
    int humidity;

    HAL_Init();
    SystemClock_Config();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    gpio.Pin = select_key.pin | increase_key.pin | decrease_key.pin;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &gpio);
    Buzzer_Init();
    Delay_Init();
    DHT11_Init();
    sensor_started_at = HAL_GetTick();
    LcdInit();
    Display_Update(alarm);

    while (1) {
        uint32_t now = HAL_GetTick();
        uint8_t refresh = Buttons_Update(now);
        AlarmState next;

        /* First reading after warm-up; later readings on the sample schedule. */
        uint8_t sample_due = sampled ? now - last_sample >= SAMPLE_INTERVAL_MS :
                                       now - sensor_started_at >= SENSOR_WARMUP_MS;
        if (sample_due) {
            int reading;
            uint8_t valid;

            last_sample = now;
            valid = (DHT11_Read_Data(&reading, &humidity) == 0) &&
                    reading >= TEMP_MIN_C && reading <= TEMP_MAX_C;
            if (valid && reading != temperature) {
                temperature = reading;
                refresh = 1;
            }
            temperature_valid = valid;
            sampled = 1;
        }

        next = GetAlarmState();
        if (next != alarm) {
            alarm = next;
            Buzzer_SetTone(alarm == ALARM_HIGH ? HIGH_TONE_HZ :
                           alarm == ALARM_LOW ? LOW_TONE_HZ : 0U);
            refresh = 1;
        }
        if (refresh) {
            Display_Update(alarm);
        }
        HAL_Delay(1);
    }
}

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

void Error_Handler(void)
{
    __disable_irq();
    while (1) {
    }
}
