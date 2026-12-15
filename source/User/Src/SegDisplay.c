#include "SegDisplay.h"
#include "board_display.h"

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
} DisplayPin;

static const DisplayPin segment_pins[] = { BOARD_SEGMENT_PINS };
static const DisplayPin digit_pins[] = { BOARD_DIGIT_PINS };

#define SEGMENT_OFF_LEVEL (SEGMENT_ON_LEVEL == GPIO_PIN_SET ? GPIO_PIN_RESET : GPIO_PIN_SET)
#define DIGIT_OFF_LEVEL (DIGIT_ON_LEVEL == GPIO_PIN_SET ? GPIO_PIN_RESET : GPIO_PIN_SET)

enum {
    A = 0x01, B = 0x02, C = 0x04, D = 0x08,
    E = 0x10, F = 0x20, G = 0x40, DP = 0x80
};

static volatile uint32_t frame[SEG_DISPLAY_DIGITS];
static volatile uint8_t scanning;
static uint8_t active_digit = SEG_DISPLAY_DIGITS;
static uint8_t next_digit;

static uint8_t Encode(char ch)
{
    static const uint8_t numbers[10] = {
        A|B|C|D|E|F, B|C, A|B|D|E|G, A|B|C|D|G, B|C|F|G,
        A|C|D|F|G, A|C|D|E|F|G, A|B|C, A|B|C|D|E|F|G, A|B|C|D|F|G
    };
    if (ch >= '0' && ch <= '9') {
        return numbers[ch - '0'];
    }
    switch (ch) {
        case '-': return G;
        case 'E': return A|D|E|F|G;
        case 'H': return B|C|E|F|G;
        case 'L': return D|E|F;
        case 'r': return E|G;
        default:  return 0;
    }
}

static void InitOutput(const DisplayPin *pin, GPIO_PinState inactive)
{
    GPIO_InitTypeDef gpio = {0};

    HAL_GPIO_WritePin(pin->port, pin->pin, inactive);
    gpio.Pin = pin->pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(pin->port, &gpio);
}

void SegDisplay_Init(void)
{
    uint8_t index;

    /* Disable every digit before configuring the shared segment bus. */
    for (index = 0; index < SEG_DISPLAY_DIGITS; ++index) {
        InitOutput(&digit_pins[index], DIGIT_OFF_LEVEL);
    }
    for (index = 0; index < SEG_DISPLAY_SEGMENTS; ++index) {
        InitOutput(&segment_pins[index], SEGMENT_OFF_LEVEL);
    }
    scanning = 1;
}

void SegDisplay_Show(const char text[SEG_DISPLAY_DIGITS], uint8_t dot_at)
{
    uint32_t encoded[SEG_DISPLAY_DIGITS];
    uint8_t index;
    uint32_t irq_state;

    for (index = 0; index < SEG_DISPLAY_DIGITS; ++index) {
        uint8_t pattern = Encode(text[index]);
        uint8_t segment;
        uint32_t bus = 0;

        if (index == dot_at) {
            pattern |= DP;
        }
        for (segment = 0; segment < SEG_DISPLAY_SEGMENTS; ++segment) {
            GPIO_PinState level = (pattern & (1U << segment)) ?
                                   SEGMENT_ON_LEVEL : SEGMENT_OFF_LEVEL;
            uint32_t pin = segment_pins[segment].pin;
            bus |= level == GPIO_PIN_SET ? pin : pin << 16;
        }
        encoded[index] = pattern ? bus : 0;
    }

    /* Publish the complete set of segment patterns to the tick handler. */
    irq_state = __get_PRIMASK();
    __disable_irq();
    for (index = 0; index < SEG_DISPLAY_DIGITS; ++index) {
        frame[index] = encoded[index];
    }
    __set_PRIMASK(irq_state);
}

void SegDisplay_ScanTick(void)
{
    uint32_t bus;

    if (!scanning) {
        return;
    }
    if (active_digit < SEG_DISPLAY_DIGITS) {
        HAL_GPIO_WritePin(digit_pins[active_digit].port,
                          digit_pins[active_digit].pin, DIGIT_OFF_LEVEL);
        active_digit = SEG_DISPLAY_DIGITS;
    }
    bus = frame[next_digit];
    if (bus != 0U) {
        /* Every shared segment output is on GPIOB in this pin map. */
        GPIOB->BSRR = bus;
        HAL_GPIO_WritePin(digit_pins[next_digit].port, digit_pins[next_digit].pin, DIGIT_ON_LEVEL);
        active_digit = next_digit;
    }
    if (++next_digit == SEG_DISPLAY_DIGITS) {
        next_digit = 0;
    }
}
