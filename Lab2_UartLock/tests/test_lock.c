/*
 * Проверка логики ЛР2 на компьютере (без стенда): кодовый замок с вводом по
 * UART, драйверы светодиодов и кнопки, очередь FIFO. UART заменён заглушкой:
 * тест «печатает» символы как терминал и читает ответы стенда.
 *
 *   make test
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "main.h"
#include "led.h"
#include "button.h"
#include "fifo.h"
#include "serial.h"
#include "code_lock.h"

GPIO_TypeDef mock_gpioc, mock_gpiod;
uint32_t mock_tick;

static int failures;
#define CHECK(cond, msg) do { \
    if (cond) { printf("  ok   %s\n", msg); } \
    else { printf("  FAIL %s (line %d)\n", msg, __LINE__); failures++; } \
} while (0)

/* ---- заглушка драйвера serial ---- */
static char rx[256];
static size_t rx_head, rx_tail;
static char out[8192];
static size_t out_len;
static bool irq_on;

void serial_init(void) { irq_on = true; }
void serial_set_interrupts(bool on) { irq_on = on; }
bool serial_interrupts_enabled(void) { return irq_on; }
bool serial_getc(char *c)
{
    if (rx_tail == rx_head) return false;
    *c = rx[rx_tail++];
    return true;
}
void serial_putc(char c) { if (out_len < sizeof(out) - 1) out[out_len++] = c; out[out_len] = 0; }
void serial_puts(const char *s) { while (*s) serial_putc(*s++); }

static int rises[LED_COUNT], prev_on[LED_COUNT];

static void step(uint32_t ms)
{
    while (ms--) {
        mock_tick++;
        button_process();
        code_lock_process();
        led_process();
        for (int i = 0; i < LED_COUNT; i++) {
            int on = led_is_on((led_t)i);
            if (on && !prev_on[i]) rises[i]++;
            prev_on[i] = on;
        }
    }
}

static void reset_counters(void) { memset(rises, 0, sizeof(rises)); }
static void clear_out(void) { out_len = 0; out[0] = 0; }

/* Терминал отправляет символы с интервалом 300 мс (как при наборе вручную). */
static void type(const char *s)
{
    while (*s) {
        rx[rx_head++] = *s++;
        step(300);
    }
}

static void btn_press(void)
{
    mock_gpioc.IDR &= ~(uint32_t)BTN_Pin;
    step(100);
    mock_gpioc.IDR |= BTN_Pin;
    step(100);
}

static void boot(void)
{
    mock_tick = 0;
    mock_gpiod.ODR = 0;
    mock_gpioc.IDR = BTN_Pin; /* кнопка отпущена */
    rx_head = rx_tail = 0;
    clear_out();
    serial_init();
    led_init();
    button_init();
    code_lock_init();
    step(1000);
    reset_counters();
}

int main(void)
{
    printf("Очередь FIFO:\n");
    fifo_t f;
    fifo_clear(&f);
    uint8_t b;
    CHECK(!fifo_get(&f, &b), "пустая очередь не отдаёт данные");
    int ok = 1;
    for (int round = 0; round < 3; round++) {
        for (int i = 0; i < 200; i++) ok &= fifo_put(&f, (uint8_t)(i + round));
        for (int i = 0; i < 200; i++) ok &= fifo_get(&f, &b) && b == (uint8_t)(i + round);
    }
    CHECK(ok, "данные выходят в порядке поступления, в том числе через границу массива");
    for (unsigned i = 0; i < FIFO_SIZE; i++) fifo_put(&f, 1);
    CHECK(!fifo_put(&f, 2), "в заполненную очередь запись не проходит");

    printf("Запуск и эхо:\n");
    boot();
    CHECK(strstr(out, "Enter code:") != NULL, "стенд выводит приглашение");
    clear_out();
    type("it");
    CHECK(strcmp(out, "it") == 0, "каждый принятый символ отправляется обратно (эхо)");

    printf("Верный код:\n");
    boot();
    type("itMO202");
    CHECK(rises[LED_YELLOW] == 7 && rises[LED_RED] == 0, "7 верных символов (без учёта регистра) - 7 вспышек жёлтого");
    clear_out();
    type("6");
    CHECK(led_is_on(LED_GREEN) && strstr(out, "\r\nCode accepted: lock is OPEN\r\n"), "8-й символ: зелёный горит, сообщение с новой строки");
    step(4000);
    CHECK(led_is_on(LED_GREEN), "зелёный ещё горит через 4 с");
    type("x");
    CHECK(rises[LED_RED] == 0, "во время открытия ввод не обрабатывается");
    step(1000);
    CHECK(!led_is_on(LED_GREEN) && strstr(out, "Lock closed"), "через 5 с замок закрылся, режим ввода");

    printf("Ошибки и тревога:\n");
    boot();
    type("iX");
    CHECK(rises[LED_RED] == 1 && strstr(out, "Wrong symbol"), "неверный символ - вспышка красного и сообщение");
    reset_counters();
    type("ITMO2026");
    CHECK(led_is_on(LED_GREEN), "после ошибки код вводится с начала и открывает замок");
    boot();
    type("a");
    type("b");
    reset_counters();
    clear_out();
    type("c");
    step(1000);
    CHECK(rises[LED_RED] > 2 && strstr(out, "ALARM"), "третья ошибка - красный мигает, сообщение ALARM");
    step(5000);
    CHECK(!led_is_on(LED_RED) && strstr(out, "Alarm finished"), "через 5 с тревога закончилась");

    printf("Тайм-аут:\n");
    boot();
    type("ITM");
    clear_out();
    step(16000);
    CHECK(strstr(out, "Timeout") != NULL, "код не введён за 15 с - сброс и сообщение");
    type("O2026");
    CHECK(!led_is_on(LED_GREEN), "продолжение старого ввода уже не открывает замок");

    printf("Неподдерживаемые символы:\n");
    boot();
    clear_out();
    type("?");
    CHECK(strstr(out, "Unsupported symbol") != NULL && rises[LED_RED] == 0, "на неподдерживаемый символ - сообщение, это не ошибка кода");

    printf("Смена кода:\n");
    boot();
    clear_out();
    type("+");
    CHECK(strstr(out, "Enter new code") != NULL, "'+' - приглашение ввести новый код");
    clear_out();
    type("ab1\r");
    CHECK(strstr(out, "Press y") && strstr(out, "AB1"), "Enter завершает ввод, стенд спрашивает подтверждение");
    clear_out();
    type("y");
    CHECK(strstr(out, "OK, new code is active") != NULL, "'y' - новый код активен");
    reset_counters();
    type("ab1");
    CHECK(led_is_on(LED_GREEN), "новый код AB1 открывает замок");
    boot();
    type("+12345678");
    CHECK(strstr(out, "Press y") != NULL, "ввод нового кода завершается после 8 символов");
    type("n");
    CHECK(strstr(out, "Canceled") != NULL, "не 'y' - код не изменён");
    type("ITMO2026");
    CHECK(led_is_on(LED_GREEN), "старый код по-прежнему открывает замок");

    printf("Enter и разные терминалы:\n");
    boot();
    clear_out();
    type("\r");
    CHECK(strcmp(out, "\r\n") == 0, "Enter возвращается эхом как перевод строки");
    clear_out();
    type("+ab\r\n");
    CHECK(strstr(out, "Press y") != NULL && strstr(out, "empty") == NULL, "пара CR LF засчитывается как один Enter");
    type("y");
    CHECK(strstr(out, "OK, new code is active") != NULL, "после CR LF подтверждение работает");
    boot();
    type("+cd\n");
    CHECK(strstr(out, "Press y") != NULL, "терминал, который шлёт только LF, тоже завершает ввод");
    boot();
    clear_out();
    type("+\r");
    CHECK(strstr(out, "New code is empty") != NULL, "Enter без символов нового кода - сообщение об этом");

    printf("Переключение режима кнопкой:\n");
    boot();
    clear_out();
    btn_press();
    CHECK(!serial_interrupts_enabled() && strstr(out, "polling (P)"), "нажатие кнопки выключает прерывания, сообщение о режиме");
    clear_out();
    btn_press();
    CHECK(serial_interrupts_enabled() && strstr(out, "interrupts (I)"), "повторное нажатие включает прерывания");

    printf("\n%s: %d ошибок\n", failures ? "ПРОВАЛ" : "ВСЕ ПРОВЕРКИ ПРОЙДЕНЫ", failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
