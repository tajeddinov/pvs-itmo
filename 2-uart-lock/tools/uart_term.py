#!/usr/bin/env python3
"""Простой терминал для UART стенда SDK-1.1M (115200 8N1), без сторонних библиотек.

Запуск:  python3 tools/uart_term.py [порт]
         по умолчанию порт /dev/cu.usbserial-11201
Выход:   Ctrl-]
"""
import os
import select
import sys
import termios
import tty

PORT = sys.argv[1] if len(sys.argv) > 1 else "/dev/cu.usbserial-11201"
EXIT_KEY = b"\x1d"  # Ctrl-]


def open_port(path):
    fd = os.open(path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    attr = termios.tcgetattr(fd)
    attr[0] = 0                                            # iflag
    attr[1] = 0                                            # oflag
    attr[2] = termios.CS8 | termios.CREAD | termios.CLOCAL # 8N1
    attr[3] = 0                                            # lflag: «сырой» режим
    attr[4] = attr[5] = termios.B115200
    termios.tcsetattr(fd, termios.TCSANOW, attr)
    termios.tcflush(fd, termios.TCIOFLUSH)
    return fd


def main():
    try:
        port = open_port(PORT)
    except OSError as e:
        sys.exit(f"Не удалось открыть {PORT}: {e.strerror}. "
                 "Порт занят другой программой или стенд не подключён.")

    stdin = sys.stdin.fileno()
    saved = termios.tcgetattr(stdin)
    print(f"Подключено к {PORT} (115200 8N1). Выход: Ctrl-]\r")
    try:
        tty.setraw(stdin)
        while True:
            ready, _, _ = select.select([stdin, port], [], [])
            if port in ready:
                try:
                    data = os.read(port, 1024)
                except BlockingIOError:
                    data = b""
                os.write(sys.stdout.fileno(), data)
            if stdin in ready:
                key = os.read(stdin, 1)
                if key == EXIT_KEY:
                    break
                os.write(port, key)
    finally:
        termios.tcsetattr(stdin, termios.TCSADRAIN, saved)
        os.close(port)
        print("\nОтключено.")


if __name__ == "__main__":
    main()
