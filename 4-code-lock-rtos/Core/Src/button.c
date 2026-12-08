/**
 * @file    button.c
 * @brief   Драйвер кнопки стенда SDK-1.1M.
 */
#include "button.h"
#include <stdbool.h>
#include "main.h"

static bool pressed;          /* состояние после подавления дребезга */
static bool raw_prev;         /* предыдущее прочитанное состояние */
static uint32_t raw_changed;  /* когда сырое состояние менялось последний раз */
static uint32_t pressed_at;   /* когда началось нажатие */
static bool long_sent;        /* длинное нажатие уже выдано */
static button_event_t event;

/* Кнопка подключена к nBTN: нажата - на входе 0. */
static bool read_pin(void)
{
    return HAL_GPIO_ReadPin(BTN_GPIO_Port, BTN_Pin) == GPIO_PIN_RESET;
}

void button_init(void)
{
    pressed = raw_prev = read_pin();
    raw_changed = HAL_GetTick();
    long_sent = pressed; /* нажатие, начатое до старта, не учитывается */
    event = BUTTON_NONE;
}

void button_process(void)
{
    uint32_t now = HAL_GetTick();
    bool raw = read_pin();

    if (raw != raw_prev) {
        raw_prev = raw;
        raw_changed = now;
    } else if (raw != pressed && now - raw_changed >= BUTTON_DEBOUNCE_MS) {
        pressed = raw;
        if (pressed) {
            pressed_at = now;
            long_sent = false;
        } else if (!long_sent) {
            event = BUTTON_SHORT;
        }
    }

    if (pressed && !long_sent && now - pressed_at >= BUTTON_LONG_MS) {
        long_sent = true;
        event = BUTTON_LONG;
    }
}

button_event_t button_get_event(void)
{
    button_event_t e = event;
    event = BUTTON_NONE;
    return e;
}
