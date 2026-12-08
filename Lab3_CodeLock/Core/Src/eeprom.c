#include "eeprom.h"
#include "i2c.h"
#define EEPROM_ADDR 0xAEu /* MCP79411 EEPROM: 7-bit 0x57, HAL left shifted */
#define EEPROM_SIZE 128u
#define PAGE_SIZE 8u
bool eeprom_read(uint8_t address, uint8_t *data, uint8_t size)
{
    if (!data || !size || (unsigned)address + size > EEPROM_SIZE) return false;
    return HAL_I2C_Mem_Read(&hi2c1, EEPROM_ADDR, address, I2C_MEMADD_SIZE_8BIT,
                            data, size, 100) == HAL_OK;
}
bool eeprom_write(uint8_t address, const uint8_t *data, uint8_t size)
{
    if (!data || !size || (unsigned)address + size > EEPROM_SIZE) return false;
    while (size) {
        uint8_t count = PAGE_SIZE - (address % PAGE_SIZE);
        if (count > size) count = size;
        if (HAL_I2C_Mem_Write(&hi2c1, EEPROM_ADDR, address, I2C_MEMADD_SIZE_8BIT,
                              (uint8_t *)data, count, 100) != HAL_OK) return false;
        HAL_Delay(6); /* MCP79411 tWC <= 5 ms; finish page before next transaction */
        if (HAL_I2C_IsDeviceReady(&hi2c1, EEPROM_ADDR, 20, 10) != HAL_OK) return false;
        address += count; data += count; size -= count;
    }
    return true;
}
