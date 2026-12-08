/**
 * @file    stm32f4xx_it.c
 * @brief   Обработчики прерываний: SysTick (счётчик HAL_GetTick() каждую
 *          миллисекунду) и USART6 (приём и передача по прерыванию). Остальные
 *          обработчики по умолчанию определены в startup_stm32f427xx.s.
 */
#include "main.h"
#include "usart.h"

void SysTick_Handler(void)
{
    HAL_IncTick();
}

void USART6_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart6);
}
