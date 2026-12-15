#ifndef BOARD_DISPLAY_H
#define BOARD_DISPLAY_H

#include "main.h"

/* Four-digit common-anode display wired directly in the Proteus schematic. */
#define BOARD_RELEASE_SWD 1

/* Logic levels at MCU outputs, after accounting for external drivers. */
#define SEGMENT_ON_LEVEL GPIO_PIN_RESET
#define DIGIT_ON_LEVEL GPIO_PIN_SET

/* Port and pin pairs. Keep the order A B C D E F G DP and left to right. */
#define BOARD_SEGMENT_PINS \
    {GPIOB, GPIO_PIN_2},  {GPIOB, GPIO_PIN_3}, \
    {GPIOB, GPIO_PIN_4},  {GPIOB, GPIO_PIN_5}, \
    {GPIOB, GPIO_PIN_6},  {GPIOB, GPIO_PIN_7}, \
    {GPIOB, GPIO_PIN_13}, {GPIOB, GPIO_PIN_14}
#define BOARD_DIGIT_PINS \
    {GPIOA, GPIO_PIN_13}, {GPIOA, GPIO_PIN_14}, \
    {GPIOA, GPIO_PIN_9},  {GPIOA, GPIO_PIN_10}

#endif
