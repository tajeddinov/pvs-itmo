/**
 * @file    code_lock.c
 * @brief   Кодовый замок с вводом по UART (ЛР2, вариант 5).
 *
 * Код - до 8 латинских букв (без учёта регистра) и цифр, вводится через UART.
 * Конечный автомат:
 *   INPUT    - ввод кода: верный символ - вспышка жёлтого, неверный - вспышка
 *              красного и ввод сначала; код не введён за INPUT_TIMEOUT_MS -
 *              ввод сначала; символ '+' - смена кода;
 *   OPEN     - код введён: зелёный горит SHOW_MS, затем INPUT;
 *   ALARM    - после MAX_ERRORS ошибок красный мигает SHOW_MS, затем INPUT;
 *   NEW_CODE - ввод нового кода, завершается Enter или восьмым символом;
 *   CONFIRM  - ожидание подтверждения нового кода символом 'y'.
 * Каждый принятый символ отправляется обратно (эхо). Кнопка стенда включает
 * и выключает прерывания UART.
 */
#include "code_lock.h"
#include <ctype.h>
#include <string.h>
#include "button.h"
#include "led.h"
#include "serial.h"
#include "stm32f4xx_hal.h" /* HAL_GetTick() */

#define SHOW_MS          5000u
#define INPUT_TIMEOUT_MS 15000u
#define MAX_ERRORS       3u
#define CODE_MAX         8u
#define DEFAULT_CODE     "ITMO2026"

static enum { INPUT, OPEN, ALARM, NEW_CODE, CONFIRM } state;
static char code[CODE_MAX + 1];
static char new_code[CODE_MAX + 1];
static uint32_t new_length;
static uint32_t position; /* сколько символов кода введено верно */
static uint32_t errors;   /* ошибки с момента последнего открытия или тревоги */
static uint32_t timer;    /* начало ввода кода / открытия / тревоги */
static bool line_start = true; /* курсор терминала в начале строки */

/* Сообщение стенда - всегда с новой строки. */
static void say(const char *msg)
{
    if (!line_start) {
        serial_puts("\r\n");
    }
    serial_puts(msg);
    serial_puts("\r\n");
    line_start = true;
}

/* Эхо принятого символа. Enter (CR или LF) - перевод строки. */
static void echo(char c)
{
    if (c == '\r' || c == '\n') {
        serial_puts("\r\n");
        line_start = true;
        return;
    }
    serial_putc(c);
    line_start = false;
}

static void say_mode(void)
{
    say(serial_interrupts_enabled() ? "Mode: interrupts (I)" : "Mode: polling (P)");
}

static void ask_confirm(void)
{
    new_code[new_length] = '\0';
    state = CONFIRM;
    say("Make this code active? Press y to confirm:");
    say(new_code);
}

static void handle_input(char c, uint32_t now)
{
    if (c == '+') {
        state = NEW_CODE;
        position = 0;
        new_length = 0;
        say("Enter new code (1-8 letters/digits), finish with Enter:");
        return;
    }
    if (c == '\r' || c == '\n') {
        return;
    }
    if (!isalnum((unsigned char)c)) {
        say("Unsupported symbol: use letters, digits or +");
        return;
    }
    if (position == 0) {
        timer = now;
    }
    if (toupper((unsigned char)c) == code[position]) {
        led_blink(LED_YELLOW, 1, 150);
        position++;
        if (code[position] == '\0') {
            state = OPEN;
            timer = now;
            position = 0;
            errors = 0;
            led_set(LED_GREEN, true);
            say("Code accepted: lock is OPEN");
        }
        return;
    }
    position = 0;
    errors++;
    if (errors == MAX_ERRORS) {
        state = ALARM;
        timer = now;
        errors = 0;
        led_blink(LED_RED, LED_FOREVER, 100);
        say("Wrong code 3 times: ALARM");
    } else {
        led_blink(LED_RED, 1, 400);
        say("Wrong symbol, enter code again");
    }
}

static void handle_new_code(char c)
{
    if (c == '\r' || c == '\n') {
        if (new_length > 0) {
            ask_confirm();
        } else {
            say("New code is empty: enter 1-8 letters/digits");
        }
        return;
    }
    if (!isalnum((unsigned char)c)) {
        say("Unsupported symbol: use letters and digits");
        return;
    }
    new_code[new_length++] = (char)toupper((unsigned char)c);
    if (new_length == CODE_MAX) {
        ask_confirm();
    }
}

static void handle_confirm(char c)
{
    if (c == '\r' || c == '\n') {
        return;
    }
    if (c == 'y' || c == 'Y') {
        strcpy(code, new_code);
        say("OK, new code is active");
    } else {
        say("Canceled, code not changed");
    }
    state = INPUT;
}

void code_lock_init(void)
{
    strcpy(code, DEFAULT_CODE);
    state = INPUT;
    position = 0;
    errors = 0;
    for (int i = 0; i < LED_COUNT; i++) {
        led_blink((led_t)i, 1, 300);
    }
    say("SDK-1.1M code lock (lab 2, variant 5)");
    say("Button: interrupts on/off. '+': change code.");
    say_mode();
    say("Enter code:");
}

void code_lock_process(void)
{
    uint32_t now = HAL_GetTick();

    if (button_get_event() != BUTTON_NONE) {
        serial_set_interrupts(!serial_interrupts_enabled());
        say_mode();
    }

    if (state == INPUT && position > 0 && now - timer >= INPUT_TIMEOUT_MS) {
        position = 0;
        say("Timeout, enter code again");
    }
    if (state == OPEN && now - timer >= SHOW_MS) {
        led_set(LED_GREEN, false);
        state = INPUT;
        say("Lock closed. Enter code:");
    }
    if (state == ALARM && now - timer >= SHOW_MS) {
        led_set(LED_RED, false);
        state = INPUT;
        say("Alarm finished. Enter code:");
    }

    static char prev;
    char c;
    if (!serial_getc(&c)) {
        return;
    }
    bool second_half_of_crlf = (c == '\n' && prev == '\r');
    prev = c;
    if (second_half_of_crlf) {
        return; /* терминал прислал Enter как пару CR LF - учитываем один раз */
    }
    echo(c);
    switch (state) {
    case INPUT:    handle_input(c, now); break;
    case NEW_CODE: handle_new_code(c);   break;
    case CONFIRM:  handle_confirm(c);    break;
    case OPEN:
    case ALARM:    break; /* во время открытия и тревоги ввод не обрабатывается */
    }
}
