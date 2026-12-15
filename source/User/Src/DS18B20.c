#include "DS18B20.h"
#include "main.h"

/* The DS18B20 DQ net connects to PA1 in the schematic. */
#define DS18B20_DQ_PORT GPIOA
#define DS18B20_DQ_PIN GPIO_PIN_1
#define DS18B20_DQ_CLK_ENABLE() __HAL_RCC_GPIOA_CLK_ENABLE()

#define DS18B20_SKIP_ROM 0xCCU
#define DS18B20_CONVERT_T 0x44U
#define DS18B20_READ_SCRATCHPAD 0xBEU
#define DS18B20_WRITE_SCRATCHPAD 0x4EU
#define DS18B20_CONFIG_9_BIT 0x1FU

/* PA1 is in CRL at bits 7:4. Drive low in output mode and switch
   to input with weak pull-up for reads. The external resistor also pulls up DQ. */
#define DQ_MODE_MASK (0xFU << 4)
#define DQ_LOW() do { \
    DS18B20_DQ_PORT->BSRR = (uint32_t)DS18B20_DQ_PIN << 16; \
    DS18B20_DQ_PORT->CRL = (DS18B20_DQ_PORT->CRL & ~DQ_MODE_MASK) | (0x6U << 4); \
} while (0)
#define DQ_RELEASE() do { \
    DS18B20_DQ_PORT->CRL = (DS18B20_DQ_PORT->CRL & ~DQ_MODE_MASK) | (0x8U << 4); \
    DS18B20_DQ_PORT->BSRR = DS18B20_DQ_PIN; \
} while (0)
#define DQ_HIGH() ((DS18B20_DQ_PORT->IDR & DS18B20_DQ_PIN) != 0U)

/* Try the native clock first. Some VSM CPU configurations scale the
   instruction clock relative to the simulated OneWire device. */
static const uint8_t timing_dividers[] = {1, 8, 4, 16};
static const uint8_t read_low_widths[] = {3, 6, 2};
typedef struct {
    uint8_t one_low;
    uint8_t zero_low;
    uint8_t slot;
} WriteTiming;

static const WriteTiming write_timings[] = {
    {6, 64, 150}, {10, 78, 160}, {12, 92, 180}
};
static uint8_t timing_index;
static uint8_t read_width_index;
static uint8_t write_timing_index;
static uint16_t last_received_word;
static uint8_t verified_config = 0x7FU;
static uint8_t verified_high_alarm;
static uint8_t verified_low_alarm;
static uint8_t verified_phase = 1;
static uint8_t phase_locked;

/* Early samples follow the datasheet window. Later samples accommodate VSM
   model timing; every candidate still needs a valid scratchpad CRC. */
enum { READ_SAMPLE_COUNT = 7, SCRATCHPAD_SIZE = 9 };
static const uint8_t read_sample_at[READ_SAMPLE_COUNT] = {11, 14, 18, 23, 30, 40, 52};
static uint32_t ticks_per_us;

static void OneWire_SelectTiming(void)
{
    ticks_per_us = SystemCoreClock / (1000000U * timing_dividers[timing_index]);
    if (ticks_per_us == 0U) {
        ticks_per_us = 1U;
    }
}

static DS18B20_Result OneWire_Retry(DS18B20_Result error)
{
    phase_locked = 0;
    if (error == DS18B20_BUS) {
        return error;
    }
    if (error == DS18B20_NO_REPLY) {
        read_width_index = 0;
        if (++write_timing_index < sizeof(write_timings) / sizeof(write_timings[0])) {
            return error;
        }
    }
    if (error == DS18B20_CRC || error == DS18B20_DATA) {
        if (++read_width_index < sizeof(read_low_widths)) {
            return error;
        }
        read_width_index = 0;
        if (++write_timing_index < sizeof(write_timings) / sizeof(write_timings[0])) {
            return error;
        }
    }
    read_width_index = 0;
    write_timing_index = 0;
    if (++timing_index == sizeof(timing_dividers)) {
        timing_index = 0;
    }
    OneWire_SelectTiming();
    return error;
}

static void OneWire_WaitUntil(uint32_t start, uint32_t cycles)
{
    while ((uint32_t)(DWT->CYCCNT - start) < cycles) {
    }
}

static void OneWire_Delay(uint32_t us)
{
    OneWire_WaitUntil(DWT->CYCCNT, us * ticks_per_us);
}

void DS18B20_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    DS18B20_DQ_CLK_ENABLE();
    HAL_GPIO_WritePin(DS18B20_DQ_PORT, DS18B20_DQ_PIN, GPIO_PIN_SET);
    gpio.Pin = DS18B20_DQ_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(DS18B20_DQ_PORT, &gpio);
    OneWire_SelectTiming();
}

/* The data line is pulled high externally while PA1 is an input. */
static DS18B20_Result OneWire_Reset(void)
{
    uint32_t irq_state;
    uint8_t present;

    if (!DQ_HIGH()) {
        return DS18B20_BUS;
    }
    DQ_LOW();
    OneWire_Delay(500);
    irq_state = __get_PRIMASK();
    __disable_irq();
    DQ_RELEASE();
    OneWire_Delay(70);
    present = !DQ_HIGH();
    __set_PRIMASK(irq_state);
    OneWire_Delay(410);
    /* A mistimed post-reset check can land inside the presence pulse. */
    if (!DQ_HIGH() || !present) {
        return DS18B20_NO_DEVICE;
    }
    return DS18B20_OK;
}

static void OneWire_WriteByte(uint8_t value)
{
    uint8_t bit;

    for (bit = 0; bit < 8; ++bit) {
        const WriteTiming *timing = &write_timings[write_timing_index];
        uint32_t low_us = value & 1U ? timing->one_low : timing->zero_low;
        uint32_t irq_state = __get_PRIMASK();
        uint32_t start;

        __disable_irq();
        start = DWT->CYCCNT;
        DQ_LOW();
        OneWire_WaitUntil(start, low_us * ticks_per_us);
        DQ_RELEASE();
        __set_PRIMASK(irq_state);
        OneWire_WaitUntil(start, timing->slot * ticks_per_us);
        value >>= 1;
    }
}

static uint8_t OneWire_ReadSlot(void)
{
    uint32_t irq_state = __get_PRIMASK();
    uint32_t start;
    uint8_t index;
    uint8_t samples = 0;

    __disable_irq();
    start = DWT->CYCCNT;
    DQ_LOW();
    OneWire_WaitUntil(start, read_low_widths[read_width_index] * ticks_per_us);
    DQ_RELEASE();
    for (index = 0; index < READ_SAMPLE_COUNT; ++index) {
        OneWire_WaitUntil(start, read_sample_at[index] * ticks_per_us);
        samples |= (uint8_t)(DQ_HIGH() << index);
    }
    __set_PRIMASK(irq_state);
    OneWire_WaitUntil(start, 150U * ticks_per_us);
    return samples;
}

static DS18B20_Result OneWire_ReadScratchpads(
    uint8_t frames[READ_SAMPLE_COUNT][SCRATCHPAD_SIZE])
{
    uint8_t byte;
    DS18B20_Result result = OneWire_Reset();

    if (result != DS18B20_OK) {
        return result;
    }
    OneWire_WriteByte(DS18B20_SKIP_ROM);
    OneWire_WriteByte(DS18B20_READ_SCRATCHPAD);

    for (byte = 0; byte < SCRATCHPAD_SIZE; ++byte) {
        uint8_t bit;
        for (bit = 0; bit < 8; ++bit) {
            uint8_t samples = OneWire_ReadSlot();
            uint8_t index;
            for (index = 0; index < READ_SAMPLE_COUNT; ++index) {
                if (samples & (1U << index)) {
                    frames[index][byte] |= (uint8_t)(1U << bit);
                }
            }
        }
    }
    return DS18B20_OK;
}

static uint8_t ScratchpadCrc(const uint8_t *data, uint8_t length)
{
    uint8_t crc = 0;
    uint8_t index;

    for (index = 0; index < length; ++index) {
        uint8_t bit;
        crc ^= data[index];
        for (bit = 0; bit < 8; ++bit) {
            crc = (crc & 1U) ? (uint8_t)((crc >> 1) ^ 0x8CU) : (uint8_t)(crc >> 1);
        }
    }
    return crc;
}

DS18B20_Result DS18B20_StartConversion(void)
{
    DS18B20_Result result = OneWire_Reset();
    if (result != DS18B20_OK) {
        return OneWire_Retry(result);
    }
    OneWire_WriteByte(DS18B20_SKIP_ROM);
    OneWire_WriteByte(DS18B20_CONVERT_T);
    return DS18B20_OK;
}

static uint16_t ScratchpadWord(const uint8_t *scratchpad)
{
    return (uint16_t)(((uint16_t)scratchpad[1] << 8) | scratchpad[0]);
}

static DS18B20_Result DecodeTemperature(const uint8_t *scratchpad, int16_t *reading)
{
    uint16_t value;
    int raw;
    uint8_t resolution;

    if (ScratchpadCrc(scratchpad, SCRATCHPAD_SIZE - 1) != scratchpad[SCRATCHPAD_SIZE - 1]) {
        return DS18B20_CRC;
    }
    if ((scratchpad[4] & 0x9FU) != 0x1FU) {
        return DS18B20_DATA;
    }

    /* Low-resolution readings leave the corresponding low bits undefined. */
    resolution = (scratchpad[4] >> 5) & 0x03U;
    value = ScratchpadWord(scratchpad);
    value &= (uint16_t)~((1U << (3U - resolution)) - 1U);
    raw = value;
    if (value & 0x8000U) {
        raw -= 65536;
    }
    if (raw < -55 * DS18B20_RAW_PER_C || raw > 125 * DS18B20_RAW_PER_C) {
        return DS18B20_DATA;
    }
    *reading = (int16_t)raw;
    return DS18B20_OK;
}

static void AcceptScratchpad(const uint8_t *frame, uint8_t phase)
{
    verified_high_alarm = frame[2];
    verified_low_alarm = frame[3];
    verified_config = frame[4];
    verified_phase = phase;
    phase_locked = 1;
}

DS18B20_Result DS18B20_ReadTemperature(int16_t *temperature_raw)
{
    static const uint8_t sample_order[READ_SAMPLE_COUNT] = {1, 0, 2, 3, 4, 5, 6};
    uint8_t first[READ_SAMPLE_COUNT][SCRATCHPAD_SIZE] = {{0}};
    uint8_t second[READ_SAMPLE_COUNT][SCRATCHPAD_SIZE] = {{0}};
    uint8_t valid = 0;
    uint8_t bus_replied = 0;
    uint8_t index;
    DS18B20_Result failure = DS18B20_CRC;
    DS18B20_Result result = OneWire_ReadScratchpads(first);

    if (result != DS18B20_OK) {
        return OneWire_Retry(result);
    }
    last_received_word = ScratchpadWord(first[sample_order[0]]);
    /* A phase previously confirmed twice only needs a fresh CRC-valid frame. */
    if (phase_locked && DecodeTemperature(first[verified_phase], temperature_raw) == DS18B20_OK) {
        AcceptScratchpad(first[verified_phase], verified_phase);
        return DS18B20_OK;
    }
    for (index = 0; index < READ_SAMPLE_COUNT; ++index) {
        int16_t reading;
        uint8_t byte;
        for (byte = 0; byte < SCRATCHPAD_SIZE; ++byte) {
            bus_replied |= first[index][byte] != 0xFFU;
        }
        result = DecodeTemperature(first[index], &reading);
        if (result == DS18B20_OK) {
            valid |= (uint8_t)(1U << index);
        } else if (result == DS18B20_DATA) {
            failure = result;
        }
    }
    if (valid == 0U) {
        return OneWire_Retry(bus_replied ? failure : DS18B20_NO_REPLY);
    }

    /* Confirm a phase with a second independent read of the same conversion. */
    result = OneWire_ReadScratchpads(second);
    if (result != DS18B20_OK) {
        return OneWire_Retry(result);
    }
    for (index = 0; index < READ_SAMPLE_COUNT; ++index) {
        uint8_t phase = sample_order[index];
        int16_t reading;
        if ((valid & (1U << phase)) &&
            DecodeTemperature(second[phase], &reading) == DS18B20_OK &&
            ScratchpadWord(first[phase]) == ScratchpadWord(second[phase])) {
            *temperature_raw = reading;
            AcceptScratchpad(second[phase], phase);
            return DS18B20_OK;
        }
    }
    return OneWire_Retry(DS18B20_CRC);
}

uint16_t DS18B20_LastReceivedWord(void)
{
    return last_received_word;
}

void DS18B20_EnableFastMode(void)
{
    uint8_t frames[READ_SAMPLE_COUNT][SCRATCHPAD_SIZE] = {{0}};
    int16_t ignored;

    if (verified_config == DS18B20_CONFIG_9_BIT || OneWire_Reset() != DS18B20_OK) {
        return;
    }
    OneWire_WriteByte(DS18B20_SKIP_ROM);
    OneWire_WriteByte(DS18B20_WRITE_SCRATCHPAD);
    OneWire_WriteByte(verified_high_alarm);
    OneWire_WriteByte(verified_low_alarm);
    OneWire_WriteByte(DS18B20_CONFIG_9_BIT);

    /* Keep the original conversion delay if the new setting cannot be verified. */
    if (OneWire_ReadScratchpads(frames) == DS18B20_OK &&
        DecodeTemperature(frames[verified_phase], &ignored) == DS18B20_OK &&
        frames[verified_phase][4] == DS18B20_CONFIG_9_BIT) {
        verified_config = DS18B20_CONFIG_9_BIT;
    }
}

uint16_t DS18B20_ConversionDelayMs(void)
{
    static const uint16_t delay_ms[] = {102, 190, 378, 752};
    return delay_ms[(verified_config >> 5) & 3U];
}

uint8_t DS18B20_ConversionReady(void)
{
    /* With VCC supplied separately, the DS18B20 returns 0 while converting. */
    return (OneWire_ReadSlot() & (1U << verified_phase)) != 0U;
}
