/**
 * @file    led.c
 * @brief   Драйвер светодиодов стенда SDK-1.1M (неблокирующий).
 */
#include "led.h"
#include "main.h"

static GPIO_TypeDef *const port[LED_COUNT] = {LED_GREEN_GPIO_Port, LED_YELLOW_GPIO_Port, LED_RED_GPIO_Port};
static const uint16_t pin[LED_COUNT] = {LED_GREEN_Pin, LED_YELLOW_Pin, LED_RED_Pin};

static int32_t toggles_left[LED_COUNT]; /* сколько переключений осталось: 0 - не мигает, <0 - всегда */
static uint32_t half_period[LED_COUNT];
static uint32_t last_toggle[LED_COUNT];

void led_init(void)
{
    for (int i = 0; i < LED_COUNT; i++) {
        led_set((led_t)i, false);
    }
}

void led_set(led_t led, bool on)
{
    toggles_left[led] = 0;
    HAL_GPIO_WritePin(port[led], pin[led], on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool led_is_on(led_t led)
{
    return HAL_GPIO_ReadPin(port[led], pin[led]) == GPIO_PIN_SET;
}

void led_blink(led_t led, int32_t times, uint32_t half_ms)
{
    HAL_GPIO_WritePin(port[led], pin[led], GPIO_PIN_SET);
    toggles_left[led] = (times == LED_FOREVER) ? -1 : times * 2 - 1;
    half_period[led] = half_ms;
    last_toggle[led] = HAL_GetTick();
}

void led_process(void)
{
    uint32_t now = HAL_GetTick();

    for (int i = 0; i < LED_COUNT; i++) {
        if (toggles_left[i] == 0 || now - last_toggle[i] < half_period[i]) {
            continue;
        }
        HAL_GPIO_TogglePin(port[i], pin[i]);
        last_toggle[i] = now;
        if (toggles_left[i] > 0) {
            toggles_left[i]--;
        }
    }
}
