/**
 * @file    gpio.c
 * @brief   Начальная настройка выводов GPIO.
 *
 * PD13-PD15 - двухтактные выходы для светодиодов (изначально погашены).
 * PC15      - вход кнопки; подтяжка к питанию есть на плате, поэтому
 *             внутренняя подтяжка не включается.
 *
 * Вывод PB4 (SYS_JTRST) намеренно не настраивается - см. «Частые вопросы»
 * в учебном пособии: его использование блокирует интерфейс JTAG.
 */
#include "gpio.h"
#include "main.h"

void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef init = {0};

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE(); /* выводы кварцевого резонатора HSE */

    HAL_GPIO_WritePin(GPIOD, LED_GREEN_Pin | LED_YELLOW_Pin | LED_RED_Pin, GPIO_PIN_RESET);

    init.Pin = LED_GREEN_Pin | LED_YELLOW_Pin | LED_RED_Pin;
    init.Mode = GPIO_MODE_OUTPUT_PP;
    init.Pull = GPIO_NOPULL;
    init.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOD, &init);

    init.Pin = BTN_Pin;
    init.Mode = GPIO_MODE_INPUT;
    init.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(BTN_GPIO_Port, &init);
}
