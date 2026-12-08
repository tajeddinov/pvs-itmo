/**
 * @file    led.h
 * @brief   Драйвер светодиодов стенда SDK-1.1M (неблокирующий).
 *
 * Мигание выполняет led_process(), которую нужно вызывать из главного цикла.
 */
#ifndef LED_H
#define LED_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { LED_GREEN, LED_YELLOW, LED_RED, LED_COUNT } led_t;

#define LED_FOREVER (-1)

void led_init(void);                      /* погасить все, остановить мигание */
void led_set(led_t led, bool on);         /* включить/выключить (отменяет мигание) */
bool led_is_on(led_t led);

/* Мигнуть times раз (LED_FOREVER - бесконечно): half_ms горит, half_ms не горит. */
void led_blink(led_t led, int32_t times, uint32_t half_ms);

void led_process(void);

#endif /* LED_H */
