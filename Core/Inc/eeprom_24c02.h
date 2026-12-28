#ifndef __EEPROM_24C02_H
#define __EEPROM_24C02_H

#include <stdint.h>

void EEPROM_Init(void);
uint8_t EEPROM_ReadBytes(uint8_t addr, uint8_t *buf, uint8_t len);
uint8_t EEPROM_WriteBytes(uint8_t addr, const uint8_t *buf, uint8_t len);

#endif
