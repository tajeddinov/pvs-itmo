/**
 * @file    serial.h
 * @brief   Драйвер UART (USART6) с двумя режимами работы.
 *
 * Режим прерываний: приём и передача идут в фоне через прерывания USART6,
 *   данные буферизуются в очередях FIFO, все функции возвращают управление
 *   сразу.
 * Режим опроса: прерывания USART6 запрещены, приём проверяет флаг готовности
 *   данных и сразу возвращает управление, передача ждёт отправки байта.
 */
#ifndef SERIAL_H
#define SERIAL_H

#include <stdbool.h>

void serial_init(void);                 /* запуск в режиме прерываний */
void serial_set_interrupts(bool on);    /* переключение режима */
bool serial_interrupts_enabled(void);

bool serial_getc(char *c);              /* false - принятых данных нет */
void serial_putc(char c);
void serial_puts(const char *s);

#endif /* SERIAL_H */
