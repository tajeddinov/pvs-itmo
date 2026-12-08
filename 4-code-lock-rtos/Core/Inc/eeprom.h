#ifndef EEPROM_H
#define EEPROM_H
#include <stdbool.h>
#include <stdint.h>
bool eeprom_read(uint8_t address, uint8_t *data, uint8_t size);
bool eeprom_write(uint8_t address, const uint8_t *data, uint8_t size);
#endif
