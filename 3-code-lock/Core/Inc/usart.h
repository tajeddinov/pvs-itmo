/**
 * @file    usart.h
 * @brief   Настройка USART6 (аналог файла, создаваемого STM32CubeMX).
 */
#ifndef USART_H
#define USART_H

#include "main.h"

extern UART_HandleTypeDef huart6;

void MX_USART6_UART_Init(void);

#endif /* USART_H */
