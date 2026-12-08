/* Заглушка HAL для проверки логики драйверов и замка на компьютере. */
#ifndef MOCK_STM32F4XX_HAL_H
#define MOCK_STM32F4XX_HAL_H

#include <stdint.h>

typedef struct {
    volatile uint32_t ODR;
    volatile uint32_t IDR;
} GPIO_TypeDef;

typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET } GPIO_PinState;

#define GPIO_PIN_13 ((uint16_t)0x2000)
#define GPIO_PIN_14 ((uint16_t)0x4000)
#define GPIO_PIN_15 ((uint16_t)0x8000)

extern GPIO_TypeDef mock_gpioc, mock_gpiod;
#define GPIOC (&mock_gpioc)
#define GPIOD (&mock_gpiod)

extern uint32_t mock_tick;

static inline uint32_t HAL_GetTick(void) { return mock_tick; }

static inline void HAL_GPIO_WritePin(GPIO_TypeDef *p, uint16_t pin, GPIO_PinState s)
{
    if (s == GPIO_PIN_SET) p->ODR |= pin; else p->ODR &= ~(uint32_t)pin;
}

static inline void HAL_GPIO_TogglePin(GPIO_TypeDef *p, uint16_t pin) { p->ODR ^= pin; }

static inline GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *p, uint16_t pin)
{
    /* Для выходов вход повторяет записанное значение, как в реальном порту. */
    return ((p->IDR | p->ODR) & pin) ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

static inline uint32_t __get_PRIMASK(void) { return 0; }
static inline void __disable_irq(void) {}
static inline void __set_PRIMASK(uint32_t m) { (void)m; }

#endif
