/**
 * @file    serial.c
 * @brief   Драйвер UART (USART6) с двумя режимами работы.
 */
#include "serial.h"
#include "fifo.h"
#include "usart.h"

#define TX_TIMEOUT_MS 10u

static fifo_t rx_fifo;
static fifo_t tx_fifo;
static volatile bool irq_mode;
static volatile bool tx_busy;  /* идёт передача байта по прерыванию */
static uint8_t rx_byte;        /* буфер приёма одного байта для HAL */
static uint8_t tx_byte;        /* буфер передачи одного байта для HAL */

/* Запустить передачу следующего байта из очереди. Вызывается из прерывания
 * или при запрещённых прерываниях. */
static void start_tx(void)
{
    if (!tx_busy && fifo_get(&tx_fifo, &tx_byte)) {
        tx_busy = true;
        HAL_UART_Transmit_IT(&huart6, &tx_byte, 1);
    }
}

void serial_init(void)
{
    fifo_clear(&rx_fifo);
    fifo_clear(&tx_fifo);
    irq_mode = false;
    serial_set_interrupts(true);
}

void serial_set_interrupts(bool on)
{
    if (on == irq_mode) {
        return;
    }
    if (on) {
        tx_busy = false;
        irq_mode = true;
        HAL_NVIC_SetPriority(USART6_IRQn, 0, 0);
        HAL_NVIC_EnableIRQ(USART6_IRQn);
        HAL_UART_Receive_IT(&huart6, &rx_byte, 1);
        return;
    }

    HAL_NVIC_DisableIRQ(USART6_IRQn);
    /* Байт, переданный в HAL, но ещё не записанный в регистр данных. */
    bool unsent = tx_busy && huart6.TxXferCount > 0;
    HAL_UART_Abort(&huart6); /* снимает разрешения прерываний в самом USART6 */
    irq_mode = false;
    tx_busy = false;

    /* Отправить то, что ждало в очереди, уже в режиме опроса. */
    if (unsent) {
        HAL_UART_Transmit(&huart6, &tx_byte, 1, TX_TIMEOUT_MS);
    }
    uint8_t b;
    while (fifo_get(&tx_fifo, &b)) {
        HAL_UART_Transmit(&huart6, &b, 1, TX_TIMEOUT_MS);
    }
}

bool serial_interrupts_enabled(void)
{
    return irq_mode;
}

bool serial_getc(char *c)
{
    uint8_t b;
    if (fifo_get(&rx_fifo, &b)) {
        *c = (char)b;
        return true;
    }
    if (!irq_mode && __HAL_UART_GET_FLAG(&huart6, UART_FLAG_RXNE)) {
        *c = (char)(huart6.Instance->DR & 0xFFu);
        return true;
    }
    return false;
}

void serial_putc(char c)
{
    if (!irq_mode) {
        HAL_UART_Transmit(&huart6, (uint8_t *)&c, 1, TX_TIMEOUT_MS);
        return;
    }
    fifo_put(&tx_fifo, (uint8_t)c);
    uint32_t pmask = __get_PRIMASK();
    __disable_irq();
    start_tx();
    __set_PRIMASK(pmask);
}

void serial_puts(const char *s)
{
    while (*s) {
        serial_putc(*s++);
    }
}

/* ---- Обработчики событий HAL (вызываются из прерывания USART6) ---- */

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart == &huart6) {
        fifo_put(&rx_fifo, rx_byte);
        HAL_UART_Receive_IT(&huart6, &rx_byte, 1);
    }
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart == &huart6) {
        tx_busy = false;
        start_tx();
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    /* Ошибка приёма (например, переполнение) останавливает приём - запустить заново. */
    if (huart == &huart6 && irq_mode) {
        HAL_UART_Receive_IT(&huart6, &rx_byte, 1);
    }
}
