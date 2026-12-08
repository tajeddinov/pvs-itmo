/**
 * @file    code_lock.h
 * @brief   Кодовый замок (ЛР1, вариант 5).
 */
#ifndef CODE_LOCK_H
#define CODE_LOCK_H

void code_lock_init(void);
void code_lock_process(void); /* прикладная задача FreeRTOS */
void code_lock_display(unsigned frame_number); /* задача OLED, 00-99 */

#endif /* CODE_LOCK_H */
