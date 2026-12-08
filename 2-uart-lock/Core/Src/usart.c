/**
 * @file    usart.c
 * @brief   Настройка USART6 (аналог файла, создаваемого STM32CubeMX).
 *
 * USART6 подключён к отладочному разъёму стенда: PC6 - TX, PC7 - RX.
 * Встроенный отладчик передаёт его на компьютер как второй виртуальный
 * COM-порт. Параметры: 115200 бит/с, 8 бит данных, без чётности, 1 стоп-бит.
 * Прерывание USART6 включает и выключает драйвер serial.
 */
#include "usart.h"

UART_HandleTypeDef huart6;

void MX_USART6_UART_Init(void)
{
    huart6.Instance = USART6;
    huart6.Init.BaudRate = 115200;
    huart6.Init.WordLength = UART_WORDLENGTH_8B;
    huart6.Init.StopBits = UART_STOPBITS_1;
    huart6.Init.Parity = UART_PARITY_NONE;
    huart6.Init.Mode = UART_MODE_TX_RX;
    huart6.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart6.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart6) != HAL_OK) {
        Error_Handler();
    }
}

void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
    GPIO_InitTypeDef init = {0};

    if (huart->Instance != USART6) {
        return;
    }
    __HAL_RCC_USART6_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    init.Pin = GPIO_PIN_6 | GPIO_PIN_7;
    init.Mode = GPIO_MODE_AF_PP;
    init.Pull = GPIO_PULLUP;
    init.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    init.Alternate = GPIO_AF8_USART6;
    HAL_GPIO_Init(GPIOC, &init);
}
