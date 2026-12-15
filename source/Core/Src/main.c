#include "main.h"
#include "DS18B20.h"
#include "Delay.h"
#include "LCD1602.h"

#define KEY_DEBOUNCE_MS 30U
#define CONVERSION_TIMEOUT_MS 760U
#define CONVERSION_POLL_MS 10U
#define SENSOR_RETRY_MS 200U
#define THRESHOLD_MIN_C 0
#define THRESHOLD_MAX_C 50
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
static int16_t temperature_raw;
static uint8_t select_upper = 1;
static uint8_t sampled;
static uint8_t temperature_valid;
static DS18B20_Result sensor_error;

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
        next >= (select_upper ? lower_limit : THRESHOLD_MIN_C) &&
        next <= (select_upper ? THRESHOLD_MAX_C : upper_limit)) {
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
    if (temperature_raw < lower_limit * DS18B20_RAW_PER_C) {
        return ALARM_LOW;
    }
    if (temperature_raw > upper_limit * DS18B20_RAW_PER_C) {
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

/* Use a fixed five-character field for values from -55.0 to 125.0. */
static void DisplayTemperature(void)
{
    char text[] = " --.-";

    if (temperature_valid) {
        int raw = temperature_raw;
        int magnitude = raw < 0 ? -raw : raw;
        int tenths = (magnitude * 10 + DS18B20_RAW_PER_C / 2) / DS18B20_RAW_PER_C;
        int degrees = tenths / 10;

        text[4] = (char)('0' + tenths % 10);
        text[3] = '.';
        text[2] = (char)('0' + degrees % 10);
        if (degrees >= 10) {
            text[1] = (char)('0' + degrees / 10 % 10);
            text[0] = raw < 0 ? '-' : ' ';
        } else {
            text[1] = raw < 0 ? '-' : ' ';
            text[0] = ' ';
        }
        if (degrees >= 100) {
            text[0] = (char)('0' + degrees / 100);
        }
    }
    LcdWriteAt(0, 5, text);
}

static void Display_Update(AlarmState alarm)
{
    static const char status[][5] = {"WAIT", "ERR ", "OK  ", "LOW ", "HIGH"};
    static const char errors[][5] = {"ERR ", "BUS ", "NODQ", "CRC ", "DATA", "READ"};
    static uint8_t initialized;
    static uint8_t shown_selection;
    static int16_t shown_temperature;
    static uint8_t shown_valid;
    static uint16_t shown_word;
    static int shown_upper;
    static int shown_lower;
    static AlarmState shown_alarm;
    static DS18B20_Result shown_error;
    uint16_t received_word = DS18B20_LastReceivedWord();
    uint8_t show_raw = alarm == ALARM_ERROR &&
                       (sensor_error == DS18B20_CRC || sensor_error == DS18B20_NO_REPLY);
    uint8_t was_raw = shown_error == DS18B20_CRC || shown_error == DS18B20_NO_REPLY;

    if (!initialized) {
        LcdWriteAt(0, 0, "TEMP:     C");
        LcdWriteAt(1, 1, "MAX:");
        LcdWriteAt(1, 9, "MIN:");
    }
    if (show_raw) {
        if (!was_raw || received_word != shown_word) {
            static const char hex[] = "0123456789ABCDEF";
            char field[] = "RAW:0000   ";
            field[4] = hex[(received_word >> 12) & 0x0FU];
            field[5] = hex[(received_word >> 8) & 0x0FU];
            field[6] = hex[(received_word >> 4) & 0x0FU];
            field[7] = hex[received_word & 0x0FU];
            LcdWriteAt(0, 0, field);
            shown_word = received_word;
        }
    } else if (!initialized || temperature_valid != shown_valid ||
               was_raw ||
               (temperature_valid && temperature_raw != shown_temperature)) {
        if (was_raw) {
            LcdWriteAt(0, 0, "TEMP:     C");
        }
        DisplayTemperature();
    }
    shown_temperature = temperature_raw;
    shown_valid = temperature_valid;
    if (!initialized || alarm != shown_alarm || sensor_error != shown_error) {
        LcdWriteAt(0, 12, alarm == ALARM_ERROR ? errors[sensor_error] : status[alarm]);
        shown_alarm = alarm;
        shown_error = sensor_error;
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
    uint16_t previous_word = DS18B20_LastReceivedWord();

    if (!converting) {
        if (sampled && !temperature_valid && now - last_failure < SENSOR_RETRY_MS) {
            return 0;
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
            sensor_error = DS18B20_OK;
            temperature_raw = reading;
            temperature_valid = 1;
            sampled = 1;
            if (!fast_requested) {
                DS18B20_EnableFastMode();
                fast_requested = 1;
            }
            return changed;
        }
        last_failure = HAL_GetTick();
    }

    changed = !sampled || temperature_valid || result != sensor_error ||
              (result == DS18B20_CRC && previous_word != DS18B20_LastReceivedWord());
    sensor_error = result;
    fast_requested = 0;
    temperature_valid = 0;
    sampled = 1;
    return changed;
}

int main(void)
{
    GPIO_InitTypeDef gpio = {0};
    AlarmState alarm = ALARM_WAIT;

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
    DS18B20_Init();
    LcdInit();
    Display_Update(alarm);

    while (1) {
        uint32_t now = HAL_GetTick();
        uint8_t refresh = Buttons_Update(now);
        AlarmState next;

        refresh |= Sensor_Update(now);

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
