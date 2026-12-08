/**
 * @file    fifo.h
 * @brief   Кольцевой буфер (очередь FIFO) байтов.
 *
 * Буфер устроен как в учебном пособии: массив, указатель записи и счётчик.
 * Изменение указателя и счётчика выполняется в критической секции, поэтому
 * буфер можно одновременно использовать из главного цикла и из прерывания.
 */
#ifndef FIFO_H
#define FIFO_H

#include <stdbool.h>
#include <stdint.h>

#define FIFO_SIZE 256u

typedef struct {
    uint8_t data[FIFO_SIZE];
    volatile uint16_t head;  /* куда записывается следующий байт */
    volatile uint16_t count; /* сколько байтов в очереди */
} fifo_t;

void fifo_clear(fifo_t *f);
bool fifo_put(fifo_t *f, uint8_t byte); /* false - очередь заполнена */
bool fifo_get(fifo_t *f, uint8_t *byte); /* false - очередь пуста */

#endif /* FIFO_H */
