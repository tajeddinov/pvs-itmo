/**
 * @file    fifo.c
 * @brief   Кольцевой буфер (очередь FIFO) байтов.
 */
#include "fifo.h"
#include "main.h" /* __get_PRIMASK(), __disable_irq(), __set_PRIMASK() */

void fifo_clear(fifo_t *f)
{
    uint32_t pmask = __get_PRIMASK();
    __disable_irq();
    f->head = 0;
    f->count = 0;
    __set_PRIMASK(pmask);
}

bool fifo_put(fifo_t *f, uint8_t byte)
{
    bool ok = false;
    uint32_t pmask = __get_PRIMASK();
    __disable_irq();
    if (f->count < FIFO_SIZE) {
        f->data[f->head] = byte;
        f->head = (uint16_t)((f->head + 1u) % FIFO_SIZE);
        f->count++;
        ok = true;
    }
    __set_PRIMASK(pmask);
    return ok;
}

bool fifo_get(fifo_t *f, uint8_t *byte)
{
    bool ok = false;
    uint32_t pmask = __get_PRIMASK();
    __disable_irq();
    if (f->count > 0) {
        /* Самый старый байт находится на count позиций позади указателя записи. */
        *byte = f->data[(f->head + FIFO_SIZE - f->count) % FIFO_SIZE];
        f->count--;
        ok = true;
    }
    __set_PRIMASK(pmask);
    return ok;
}
