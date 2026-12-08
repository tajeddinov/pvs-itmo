/**
 * @file    stm32f4xx_it.c
 * @brief   Обработчики прерываний. Используется только SysTick: он каждую
 *          миллисекунду увеличивает счётчик HAL_GetTick(). Остальные
 *          обработчики по умолчанию определены в startup_stm32f427xx.s.
 */
#include "main.h"

void SysTick_Handler(void)
{
    HAL_IncTick();
}
