#ifndef DS18B20_H
#define DS18B20_H

#include <stdint.h>

#define DS18B20_RAW_PER_C 16

typedef enum {
    DS18B20_OK,
    DS18B20_BUS,
    DS18B20_NO_DEVICE,
    DS18B20_CRC,
    DS18B20_DATA,
    DS18B20_NO_REPLY
} DS18B20_Result;

void DS18B20_Init(void);
DS18B20_Result DS18B20_StartConversion(void);
/* Produces a verified sample in units of 1/16 C on success. */
DS18B20_Result DS18B20_ReadTemperature(int16_t *temperature_raw);
uint16_t DS18B20_LastReceivedWord(void);
/* Call after the first verified measurement. Configures the scratchpad only. */
void DS18B20_EnableFastMode(void);
uint16_t DS18B20_ConversionDelayMs(void);
uint8_t DS18B20_ConversionReady(void);

#endif
