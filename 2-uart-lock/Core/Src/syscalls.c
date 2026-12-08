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
#include <sys/stat.h>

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
