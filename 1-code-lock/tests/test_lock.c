/*
 * Проверка драйверов и логики кодового замка на компьютере (без стенда).
 * Время и кнопка моделируются; главный цикл вызывается каждую миллисекунду.
 *
 *   make test
 */
#include <stdio.h>
#include <stdlib.h>
#include "main.h"
#include "led.h"
#include "button.h"
#include "code_lock.h"

GPIO_TypeDef mock_gpioc, mock_gpiod;
uint32_t mock_tick;

static int failures;
static int app_enabled = 1; /* 0 - проверяется только драйвер кнопки */

#define CHECK(cond, msg) do { \
    if (cond) { printf("  ok   %s\n", msg); } \
    else { printf("  FAIL %s (line %d)\n", msg, __LINE__); failures++; } \
} while (0)

/* Счётчики включений светодиодов (фронты 0 -> 1) */
static int rises[LED_COUNT];
static int prev_on[LED_COUNT];

static void step(uint32_t ms)
{
    while (ms--) {
        mock_tick++;
        button_process();
        if (app_enabled) code_lock_process();
        led_process();
        for (int i = 0; i < LED_COUNT; i++) {
            int on = led_is_on((led_t)i);
            if (on && !prev_on[i]) rises[i]++;
            prev_on[i] = on;
        }
    }
}

static void reset_counters(void)
{
    for (int i = 0; i < LED_COUNT; i++) rises[i] = 0;
}

/* Кнопка активна низким уровнем: нажата - бит IDR сброшен. */
static void btn_set(int pressed)
{
    if (pressed) mock_gpioc.IDR &= ~(uint32_t)BTN_Pin;
    else mock_gpioc.IDR |= BTN_Pin;
}

static void press(uint32_t hold_ms)
{
    btn_set(1);
    step(hold_ms);
    btn_set(0);
    step(250);
}

static void press_short(void) { press(120); }
static void press_long(void)  { press(800); }

static const char secret[] = "SSLSLLSL"; /* должен совпадать с code_lock.c */

static void enter(const char *seq)
{
    for (const char *c = seq; *c; c++) {
        if (*c == 'S') press_short(); else press_long();
    }
}

static void boot(void)
{
    mock_tick = 0;
    mock_gpioc.IDR = 0; mock_gpiod.ODR = 0;
    btn_set(0);
    led_init();
    button_init();
    code_lock_init();
    step(1000);
    reset_counters();
}

int main(void)
{
    printf("Драйвер кнопки:\n");
    boot();
    app_enabled = 0;
    btn_set(1); step(5); btn_set(0); step(5); btn_set(1); step(3); btn_set(0); step(100);
    CHECK(button_get_event() == BUTTON_NONE, "дребезг короче 30 мс не даёт нажатий");

    (void)button_get_event();
    btn_set(1); step(2); btn_set(0); step(2); btn_set(1); step(150);
    btn_set(0); step(3); btn_set(1); step(2); btn_set(0); step(100);
    CHECK(button_get_event() == BUTTON_SHORT, "нажатие с дребезгом = одно короткое");
    CHECK(button_get_event() == BUTTON_NONE, "повторных событий нет");

    btn_set(1); step(499);
    CHECK(button_get_event() == BUTTON_NONE, "до 500 мс длинное ещё не зафиксировано");
    step(40);
    CHECK(button_get_event() == BUTTON_LONG, "длинное фиксируется во время удержания");
    step(2000); btn_set(0); step(100);
    CHECK(button_get_event() == BUTTON_NONE, "после отпускания длинного короткого нет");

    app_enabled = 1;
    printf("Верный код:\n");
    boot();
    enter("SSLSLLS");
    CHECK(rises[LED_YELLOW] == 7 && rises[LED_RED] == 0, "7 верных элементов - 7 вспышек жёлтого");
    btn_set(1); step(800);
    CHECK(led_is_on(LED_GREEN) && rises[LED_YELLOW] == 8, "8-й элемент: жёлтый мигнул, зелёный горит (замок открыт)");
    btn_set(0);
    step(4500);
    CHECK(led_is_on(LED_GREEN), "зелёный ещё горит через 4.8 с");
    step(400);
    CHECK(!led_is_on(LED_GREEN), "зелёный погас через 5 с");
    reset_counters();
    enter(secret);
    CHECK(led_is_on(LED_GREEN), "после возврата в режим ввода замок снова открывается");

    printf("Ошибка ввода:\n");
    boot();
    enter("SSL");
    press_long(); /* ожидалось S */
    CHECK(rises[LED_RED] == 1, "неверный элемент - вспышка красного");
    reset_counters();
    enter(secret);
    CHECK(led_is_on(LED_GREEN), "после ошибки ввод начат сначала, верный код открывает");

    printf("Тревога после трёх ошибок:\n");
    boot();
    press_long(); press_long();
    CHECK(rises[LED_RED] == 2, "две ошибки - две вспышки красного");
    btn_set(1); step(800); btn_set(0); step(500);
    CHECK(rises[LED_RED] > 3, "третья ошибка - красный мигает (тревога)");
    reset_counters();
    enter("SS");
    CHECK(rises[LED_YELLOW] == 0, "во время тревоги нажатия игнорируются");
    step(4000);
    CHECK(!led_is_on(LED_RED), "через 5 с тревога закончилась, красный погас");
    step(500); reset_counters();
    enter(secret);
    CHECK(led_is_on(LED_GREEN), "после тревоги замок снова принимает код");

    printf("Тайм-аут ввода:\n");
    boot();
    enter("SSLS");
    step(16000);
    reset_counters();
    enter("LSL"); /* продолжение старого ввода - уже недействительно */
    CHECK(!led_is_on(LED_GREEN) && rises[LED_RED] >= 1, "через 15 с ввод сброшен в начало");
    boot();
    enter(secret);
    CHECK(led_is_on(LED_GREEN), "полный код за отведённое время открывает замок");

    printf("\n%s: %d ошибок\n", failures ? "ПРОВАЛ" : "ВСЕ ПРОВЕРКИ ПРОЙДЕНЫ", failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
