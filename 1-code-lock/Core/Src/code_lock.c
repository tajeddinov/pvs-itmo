/**
 * @file    code_lock.c
 * @brief   Кодовый замок (ЛР1, вариант 5).
 *
 * Конечный автомат из трёх состояний:
 *   INPUT - ввод кода: верный элемент - вспышка жёлтого, неверный - вспышка
 *           красного и ввод сначала; если код не введён за INPUT_TIMEOUT_MS -
 *           ввод сначала;
 *   OPEN  - код введён: зелёный горит SHOW_MS, затем INPUT;
 *   ALARM - после MAX_ERRORS ошибок красный мигает SHOW_MS, затем INPUT.
 *   В состояниях OPEN и ALARM нажатия кнопки игнорируются.
 */
#include "code_lock.h"
#include "button.h"
#include "led.h"
#include "stm32f4xx_hal.h" /* HAL_GetTick() */

#define SHOW_MS          5000u
#define INPUT_TIMEOUT_MS 15000u
#define MAX_ERRORS       3u

#define S BUTTON_SHORT
#define L BUTTON_LONG
static const button_event_t code[] = {S, S, L, S, L, L, S, L};
#define CODE_LENGTH (sizeof(code) / sizeof(code[0]))

static enum { INPUT, OPEN, ALARM } state;
static uint32_t timer;    /* начало ввода кода / открытия / тревоги */
static uint32_t position; /* сколько элементов введено верно */
static uint32_t errors;   /* ошибки с момента последнего открытия или тревоги */

void code_lock_init(void)
{
    state = INPUT;
    position = 0;
    errors = 0;
    /* Вспышка всех светодиодов - программа запущена. */
    for (int i = 0; i < LED_COUNT; i++) {
        led_blink((led_t)i, 1, 300);
    }
}

void code_lock_process(void)
{
    uint32_t now = HAL_GetTick();
    button_event_t ev = button_get_event();

    switch (state) {
    case INPUT:
        if (position > 0 && now - timer >= INPUT_TIMEOUT_MS) {
            position = 0;
        }
        if (ev == BUTTON_NONE) {
            break;
        }
        if (position == 0) {
            timer = now;
        }
        if (ev == code[position]) {
            led_blink(LED_YELLOW, 1, 150);
            position++;
            if (position == CODE_LENGTH) {
                state = OPEN;
                timer = now;
                position = 0;
                errors = 0;
                led_set(LED_GREEN, true);
            }
        } else {
            position = 0;
            errors++;
            if (errors == MAX_ERRORS) {
                state = ALARM;
                timer = now;
                errors = 0;
                led_blink(LED_RED, LED_FOREVER, 100);
            } else {
                led_blink(LED_RED, 1, 400);
            }
        }
        break;

    case OPEN:
        if (now - timer >= SHOW_MS) {
            led_set(LED_GREEN, false);
            state = INPUT;
        }
        break;

    case ALARM:
        if (now - timer >= SHOW_MS) {
            led_set(LED_RED, false);
            state = INPUT;
        }
        break;
    }
}
