/**
 * @file    main.h
 * @brief   Общие определения проекта ЛР1 (SDK-1.1MC.427, STM32F427VIT6).
 *
 * Назначение выводов взято из учебного пособия (раздел 1.2) и принципиальной
 * схемы стенда SDK-1.1M:
 *   PC15 - кнопка на боковой панели (сигнал nBTN, активный уровень - 0,
 *          внешняя подтяжка 3 кОм к +3.3 В);
 *   PD13 - зелёный светодиод;
 *   PD14, PD15 - двухцветный светодиод (жёлтый / красный).
 */
#ifndef MAIN_H
#define MAIN_H

#include "stm32f4xx_hal.h"

#define BTN_Pin              GPIO_PIN_15
#define BTN_GPIO_Port        GPIOC

#define LED_GREEN_Pin        GPIO_PIN_13
#define LED_GREEN_GPIO_Port  GPIOD

/* Если на стенде цвета двухцветного светодиода окажутся перепутаны,
 * достаточно поменять местами номера выводов в двух строках ниже. */
#define LED_YELLOW_Pin       GPIO_PIN_14
#define LED_YELLOW_GPIO_Port GPIOD
#define LED_RED_Pin          GPIO_PIN_15
#define LED_RED_GPIO_Port    GPIOD

void Error_Handler(void);

#endif /* MAIN_H */
