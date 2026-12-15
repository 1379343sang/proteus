#include "main.h"
#include "DHT11.h"
#include "Delay.h"
#include "SegDisplay.h"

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
typedef enum {
    PAGE_TEMPERATURE, PAGE_UPPER_LIMIT, PAGE_LOWER_LIMIT
} DisplayPage;

static DisplayPage display_page = PAGE_TEMPERATURE;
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
    uint8_t page = Button_Pressed(&select_key, now);
    int adjustment = Button_Pressed(&increase_key, now) - Button_Pressed(&decrease_key, now);
    uint8_t show_upper;
    int *limit;
    int next;

    /* A page change takes priority if another button becomes stable at the same time. */
    if (page) {
        display_page = display_page == PAGE_LOWER_LIMIT ? PAGE_TEMPERATURE :
                       (DisplayPage)(display_page + 1);
        return 1;
    }

    if (display_page == PAGE_TEMPERATURE || adjustment == 0) {
        return 0;
    }
    show_upper = display_page == PAGE_UPPER_LIMIT;
    limit = show_upper ? &upper_limit : &lower_limit;
    next = *limit + adjustment;
    if (next < (show_upper ? lower_limit : TEMP_MIN_C) ||
        next > (show_upper ? TEMP_MAX_C : upper_limit)) {
        return 0;
    }
    *limit = next;
    return 1;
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

static void Display_Update(AlarmState alarm)
{
    char text[SEG_DISPLAY_DIGITS] = {' ', ' ', ' ', ' '};
    uint8_t dot = SEG_DISPLAY_NO_DOT;
    int value;

    if (display_page == PAGE_TEMPERATURE) {
        if (!temperature_valid) {
            text[1] = alarm == ALARM_ERROR ? 'E' : '-';
            text[2] = alarm == ALARM_ERROR ? 'r' : '-';
            text[3] = alarm == ALARM_ERROR ? 'r' : '-';
            SegDisplay_Show(text, dot);
            return;
        }
        value = temperature;
    } else {
        uint8_t upper = display_page == PAGE_UPPER_LIMIT;
        text[0] = upper ? 'H' : 'L';
        dot = 0;  /* The displayed threshold is editable. */
        value = upper ? upper_limit : lower_limit;
    }
    text[2] = (char)('0' + value / 10);
    text[3] = (char)('0' + value % 10);
    SegDisplay_Show(text, dot);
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
    SegDisplay_Init();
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
