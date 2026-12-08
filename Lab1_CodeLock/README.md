# ЛР1. Интерфейсы ввода-вывода общего назначения (GPIO). Вариант 5 — «кодовый замок»

Стенд SDK-1.1MC.427 (STM32F427VIT6), macOS (Apple Silicon):
проект STM32CubeIDE 2.2 (также собирается из терминала: Arm GNU Toolchain + Makefile + OpenOCD).

## Как пользоваться замком

| Действие | Реакция |
|---|---|
| Запуск программы | короткая вспышка всех трёх светодиодов |
| Короткое нажатие (< 0,5 с) | элемент кода «точка» (S) |
| Длинное нажатие (≥ 0,5 с) | элемент кода «тире» (L); фиксируется сразу, без отпускания |
| Верный элемент | вспышка **жёлтого** |
| Неверный элемент | вспышка **красного**, ввод начинается сначала |
| Введён весь код | **зелёный** горит 5 с («замок открыт»), затем снова режим ввода |
| 3 неверных элемента | **красный мигает** 5 с («тревога»), нажатия игнорируются, затем снова режим ввода |
| Код не введён за 15 с с первого элемента | ввод сбрасывается в начало |

Код по умолчанию (8 элементов): **S S L S L L S L** — меняется в `Core/Src/code_lock.c`
(массив `code`), там же времена и число ошибок.

## Структура программы

```
main.c          инициализация и главный цикл: button_process → code_lock_process → led_process
syscalls.c      заглушки системных вызовов newlib (как в проектах CubeIDE)
gpio.c/.h       настройка выводов (PC15 — кнопка, PD13–PD15 — светодиоды)
led.c/.h        драйвер светодиодов: вкл/выкл, неблокирующее мигание
button.c/.h     драйвер кнопки: подавление дребезга, короткие/длинные нажатия
code_lock.c/.h  прикладная логика: конечный автомат INPUT → OPEN / ALARM → INPUT
```

Драйверы не содержат логики варианта и не используют `HAL_Delay()` и циклы ожидания —
все интервалы отсчитываются по `HAL_GetTick()`.

Если на стенде перепутаны красный и жёлтый — поменяйте номера выводов `LED_YELLOW_Pin` /
`LED_RED_Pin` в `Core/Inc/main.h`.

## Работа в STM32CubeIDE

Каталог `~/Projects/itmo-sdk-lab1` — рабочее пространство (workspace), `Lab1_CodeLock` — проект.

1. **Импорт (один раз):** File → Import… → General → Existing Projects into Workspace → Next →
   Select root directory: `~/Projects/itmo-sdk-lab1/Lab1_CodeLock` → флажок «Copy projects into
   workspace» **не ставить** → Finish.
2. **Сборка:** выделить проект в Project Explorer → Project → Build Project (значок молотка).
   Результат: `Debug/Lab1_CodeLock.elf`, 0 errors, 0 warnings.
3. **Настройка отладчика (один раз, по учебному пособию, раздел 4.4, шаг 13):**
   Run → Debug Configurations… → двойной щелчок по «STM32 C/C++ Application» →
   вкладка Debugger:
   - Debug probe: **ST-LINK (OpenOCD)**;
   - Configuration Script: **User Defined**, Script File → Browse… →
     `Lab1_CodeLock/SDK1_1_M FTDBG.cfg` (предупреждение IDE о разборе файла игнорировать);
   - Apply.
4. **Запуск:** Run → Run (прошить и запустить) или Run → Debug (пошаговая отладка).

Файл `.ioc` в проекте отсутствует: в STM32CubeIDE 2.x конфигуратор CubeMX встроен не был,
настройка выводов и тактирования написана вручную в `gpio.c` и `main.c` (`SystemClock_Config`)
в том же виде, в каком её генерирует CubeMX.

## Сборка из терминала (альтернатива)

```bash
brew install openocd   # один раз
make                   # собрать build-make/lab1.elf
make test              # проверить логику драйверов и замка на компьютере, без стенда
make flash             # прошить стенд и запустить программу
```

Компилятор — Arm GNU Toolchain 14.3 в `~/opt/` (переменная `TOOLCHAIN` в `Makefile`).

## Подключение стенда

Кабель — в разъём **DBG USB**, на лицевой панели должен загореться индикатор **VTGT**.
После подключения в системе появляются порты `/dev/cu.usbserial-*` (проверка:
`ls /dev/cu.usbserial*`). Драйверы для macOS не нужны.

Если прошивка пишет `LIBUSB_ERROR_ACCESS` / `unable to open ftdi device` при видимых портах —
системный драйвер FTDI занял канал JTAG; запустить OpenOCD с правами администратора:

```bash
sudo openocd -s . -f "SDK1_1_M FTDBG.cfg" -c "program build-make/lab1.elf verify reset exit"
```

## Источники

- Учебное пособие: Ключев А.О. и др. Стенд-конструктор SDK-1.1M. Организация и программирование
  микроконтроллеров. — СПб: Университет ИТМО, 2022.
- RM0090 — Reference manual STM32F42x, раздел General-purpose I/O (GPIO).
- UM1725 — Description of STM32F4 HAL and low-layer drivers.
- Схема и примеры стенда: https://github.com/lmtspbru/SDK-1.1M
