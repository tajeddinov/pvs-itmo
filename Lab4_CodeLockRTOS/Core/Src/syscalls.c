/**
 * @file    syscalls.c
 * @brief   Минимальные системные вызовы для стандартной библиотеки newlib
 *          (аналог файла, который создаёт STM32CubeIDE).
 *
 * Программа не использует файловый ввод-вывод, поэтому функции возвращают
 * ошибку. Они нужны только для того, чтобы компоновщик не ссылался на
 * нереализованные заглушки библиотеки.
 */
#include <errno.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "stm32f4xx_hal.h"

extern char _end;    /* конец статических данных из linker script */
extern char _estack; /* верх RAM */
static char *heap_end;

void *_sbrk(ptrdiff_t increment)
{
    if (heap_end == 0) {
        heap_end = &_end;
    }
    char *old = heap_end;
    uintptr_t next = (uintptr_t)heap_end + increment;
    uintptr_t stack = (uintptr_t)__get_MSP();
    if (increment < 0 || next > stack || next > (uintptr_t)&_estack) {
        errno = ENOMEM;
        return (void *)-1;
    }
    heap_end = (char *)next;
    return old;
}

int _close(int file)
{
    (void)file;
    return -1;
}

int _lseek(int file, int ptr, int dir)
{
    (void)file;
    (void)ptr;
    (void)dir;
    return 0;
}

int _read(int file, char *ptr, int len)
{
    (void)file;
    (void)ptr;
    (void)len;
    return 0;
}

int _write(int file, char *ptr, int len)
{
    (void)file;
    (void)ptr;
    return len;
}

int _fstat(int file, struct stat *st)
{
    (void)file;
    st->st_mode = S_IFCHR;
    return 0;
}

int _isatty(int file)
{
    (void)file;
    return 1;
}
