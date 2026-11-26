#ifndef __AT24C02_H
#define __AT24C02_H

#include "main.h"

#define AT24C02_MARK 0x5A

void AT24C02_Init(void);
uint8_t AT24C02_ReadByte(uint8_t addr);
void AT24C02_WriteByte(uint8_t addr, uint8_t data);
uint8_t AT24C02_LoadThresholds(uint8_t *temp, uint8_t *humi, uint8_t *light);
void AT24C02_SaveThresholds(uint8_t temp, uint8_t humi, uint8_t light);

#endif
