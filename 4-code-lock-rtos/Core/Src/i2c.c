/**
 * @file    i2c.c
 * @brief   Настройка I2C1 (аналог файла, создаваемого STM32CubeMX).
 *
 * I2C1: PB8 - SCL, PB9 - SDA, 400 кГц. OLED, EEPROM MCP79411 и
 * расширитель PCA9538 используются через опрос в главном цикле.
 * Перед инициализацией периферии восстанавливаем шину после оборванной
 * транзакции, если ведомое устройство удерживает SDA в нуле.
 */
#include "i2c.h"

I2C_HandleTypeDef hi2c1;

static void recover_bus(void)
{
    GPIO_InitTypeDef init = {0};
    __HAL_RCC_GPIOB_CLK_ENABLE();
    init.Pin = GPIO_PIN_8 | GPIO_PIN_9;
    init.Mode = GPIO_MODE_OUTPUT_OD;
    init.Pull = GPIO_PULLUP;
    init.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &init);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8 | GPIO_PIN_9, GPIO_PIN_SET);
    for (unsigned i=0; i<18 && !HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_9); i++) {
        HAL_GPIO_WritePin(GPIOB,GPIO_PIN_8,GPIO_PIN_RESET);
        for (volatile unsigned j=0;j<1000;j++) __NOP();
        HAL_GPIO_WritePin(GPIOB,GPIO_PIN_8,GPIO_PIN_SET);
        for (volatile unsigned j=0;j<1000;j++) __NOP();
    }
    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_9,GPIO_PIN_RESET);
    for (volatile unsigned j=0;j<1000;j++) __NOP();
    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_8,GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_9,GPIO_PIN_SET);
}
void MX_I2C1_Init(void)
{
    recover_bus();
    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 400000;
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
        Error_Handler();
    }
}

void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c)
{
    GPIO_InitTypeDef init = {0};

    if (hi2c->Instance != I2C1) {
        return;
    }
    __HAL_RCC_GPIOB_CLK_ENABLE();
    init.Pin = GPIO_PIN_8 | GPIO_PIN_9;
    init.Mode = GPIO_MODE_AF_OD;
    init.Pull = GPIO_PULLUP;
    init.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    init.Alternate = GPIO_AF4_I2C1;
    HAL_GPIO_Init(GPIOB, &init);

    __HAL_RCC_I2C1_CLK_ENABLE();
}
