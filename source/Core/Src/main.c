#include "main.h"
#include "DS18B20.h"
#include "Delay.h"
#include "SegDisplay.h"
#include "board_display.h"

#define KEY_DEBOUNCE_MS 15U
#define CONVERSION_TIMEOUT_MS 760U
#define CONVERSION_POLL_MS 5U
#define SENSOR_RETRY_MS 200U
#define THRESHOLD_MIN_C 0
#define THRESHOLD_MAX_C 50
#define HIGH_TONE_HZ 2000U
#define LOW_TONE_HZ 1000U
#define BUZZER_TIMER_HZ 1000000U

typedef enum {
    ALARM_WAIT, ALARM_ERROR, ALARM_NORMAL, ALARM_LOW, ALARM_HIGH
} AlarmState;

typedef enum {
    PAGE_TEMPERATURE, PAGE_UPPER_LIMIT, PAGE_LOWER_LIMIT
} DisplayPage;

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
    GPIO_PinState raw;
    GPIO_PinState stable;
    uint32_t changed_at;
} Button;

static Button page_key = {GPIOA, GPIO_PIN_4, GPIO_PIN_SET, GPIO_PIN_SET, 0};
static Button increase_key = {GPIOA, GPIO_PIN_6, GPIO_PIN_SET, GPIO_PIN_SET, 0};
static Button decrease_key = {GPIOA, GPIO_PIN_7, GPIO_PIN_SET, GPIO_PIN_SET, 0};

static DisplayPage display_page = PAGE_TEMPERATURE;

static int upper_limit = 30;
static int lower_limit = 20;
static int16_t temperature_raw;
static uint8_t sampled;
static uint8_t temperature_valid;

void SystemClock_Config(void);

static uint8_t Button_Pressed(Button *button, uint32_t now)
{
    GPIO_PinState state = HAL_GPIO_ReadPin(button->port, button->pin);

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

static void Button_Init(const Button *button)
{
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = button->pin;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(button->port, &gpio);
}

static uint8_t Buttons_Update(uint32_t now)
{
    uint8_t page = Button_Pressed(&page_key, now);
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
    if (next < (show_upper ? lower_limit : THRESHOLD_MIN_C) ||
        next > (show_upper ? THRESHOLD_MAX_C : upper_limit)) {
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
    if (temperature_raw < lower_limit * DS18B20_RAW_PER_C) {
        return ALARM_LOW;
    }
    if (temperature_raw > upper_limit * DS18B20_RAW_PER_C) {
        return ALARM_HIGH;
    }
    return ALARM_NORMAL;
}

static void Display_Update(AlarmState alarm)
{
    char text[SEG_DISPLAY_DIGITS] = {' ', ' ', ' ', ' '};
    uint8_t dot = SEG_DISPLAY_NO_DOT;

    if (display_page == PAGE_TEMPERATURE) {
        if (temperature_valid) {
            int raw = temperature_raw;
            int magnitude = raw < 0 ? -raw : raw;
            int tenths = (magnitude * 10 + DS18B20_RAW_PER_C / 2) / DS18B20_RAW_PER_C;
            int whole = tenths / 10;
            int column = 2;

            /* DP is a segment, so both -55.0 and 125.0 fit in four positions. */
            text[3] = (char)('0' + tenths % 10);
            dot = 2;
            do {
                text[column--] = (char)('0' + whole % 10);
                whole /= 10;
            } while (whole != 0);
            if (raw < 0 && column >= 0) {
                text[column] = '-';
            }
        } else {
            text[1] = alarm == ALARM_ERROR ? 'E' : '-';
            text[2] = alarm == ALARM_ERROR ? 'r' : '-';
            text[3] = alarm == ALARM_ERROR ? 'r' : '-';
        }
    } else {
        uint8_t show_upper = display_page == PAGE_UPPER_LIMIT;
        int limit = show_upper ? upper_limit : lower_limit;
        text[0] = show_upper ? 'H' : 'L';
        text[2] = (char)('0' + limit / 10);
        text[3] = (char)('0' + limit % 10);
        dot = 0;  /* The visible threshold is editable. */
    }
    SegDisplay_Show(text, dot);
}

static uint8_t Sensor_Update(uint32_t now)
{
    static uint32_t conversion_started;
    static uint32_t last_conversion_poll;
    static uint8_t fast_requested;
    static uint32_t last_failure;
    static uint8_t converting;
    int16_t reading;
    DS18B20_Result result;
    uint8_t changed;

    if (!converting) {
        if (sampled && !temperature_valid && now - last_failure < SENSOR_RETRY_MS) {
            return 0;
        }
        if (temperature_valid && !fast_requested) {
            DS18B20_EnableFastMode();
            fast_requested = 1;
        }
        result = DS18B20_StartConversion();
        if (result == DS18B20_OK) {
            conversion_started = HAL_GetTick();
            last_conversion_poll = conversion_started;
            converting = 1;
            return 0;
        }
        last_failure = HAL_GetTick();
    } else {
        uint32_t elapsed = now - conversion_started;
        if (elapsed < DS18B20_ConversionDelayMs()) {
            return 0;
        }
        if (elapsed < CONVERSION_TIMEOUT_MS) {
            if (now - last_conversion_poll < CONVERSION_POLL_MS) {
                return 0;
            }
            last_conversion_poll = now;
            if (!DS18B20_ConversionReady()) {
                return 0;
            }
        }
        converting = 0;
        result = DS18B20_ReadTemperature(&reading);
        if (result == DS18B20_OK) {
            changed = !temperature_valid || reading != temperature_raw;
            temperature_raw = reading;
            temperature_valid = 1;
            sampled = 1;
            return changed;
        }
        last_failure = HAL_GetTick();
    }

    changed = !sampled || temperature_valid;
    fast_requested = 0;
    temperature_valid = 0;
    sampled = 1;
    return changed;
}

static void UpdateOutputs(AlarmState *alarm)
{
    AlarmState next = GetAlarmState();

    if (next != *alarm) {
        *alarm = next;
        Buzzer_SetTone(next == ALARM_HIGH ? HIGH_TONE_HZ :
                       next == ALARM_LOW ? LOW_TONE_HZ : 0U);
    }
    Display_Update(next);
}

int main(void)
{
    AlarmState alarm = ALARM_WAIT;

    HAL_Init();
    SystemClock_Config();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    __HAL_RCC_GPIOC_CLK_ENABLE();

    Button_Init(&page_key);
    Button_Init(&increase_key);
    Button_Init(&decrease_key);
    Buzzer_Init();
    Delay_Init();
    DS18B20_Init();
    SegDisplay_Init();
    Display_Update(alarm);

    while (1) {
        if (Buttons_Update(HAL_GetTick())) {
            UpdateOutputs(&alarm);
        }
        if (Sensor_Update(HAL_GetTick())) {
            UpdateOutputs(&alarm);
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
