/**
 * @file    button.h
 * @brief   Драйвер кнопки стенда SDK-1.1M: подавление дребезга,
 *          короткие и длинные нажатия (неблокирующий).
 *
 * button_process() нужно вызывать из главного цикла. Длинное нажатие
 * фиксируется сразу по истечении BUTTON_LONG_MS удержания, короткое -
 * при отпускании.
 */
#ifndef BUTTON_H
#define BUTTON_H

typedef enum { BUTTON_NONE, BUTTON_SHORT, BUTTON_LONG } button_event_t;

#define BUTTON_DEBOUNCE_MS 30u
#define BUTTON_LONG_MS     500u

void button_init(void);
void button_process(void);
button_event_t button_get_event(void); /* возвращает событие и сбрасывает его */

#endif /* BUTTON_H */
