/**
 * @file    main.c
 * @brief   ЛР2 «Последовательный интерфейс UART», вариант 5.
 *          Стенд SDK-1.1MC.427 (STM32F427VIT6).
 *
 * Главный цикл по очереди вызывает обработчики драйверов и прикладной
 * программы. Ни один из них не блокирует выполнение, поэтому опрос кнопки,
 * мигание светодиодов, обмен по UART и логика замка работают одновременно.
 */
#include "main.h"
#include "gpio.h"
#include "usart.h"
#include "serial.h"
#include "led.h"
#include "button.h"
#include "code_lock.h"
#include "i2c.h"

static void SystemClock_Config(void);

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART6_UART_Init();
    MX_I2C1_Init();

    serial_init();
    led_init();
    button_init();
    code_lock_init();

    while (1) {
        button_process();
        code_lock_process();
        led_process();
    }
}

/**
 * Тактирование: кварцевый резонатор HSE 25 МГц -> PLL -> SYSCLK 180 МГц.
 *   PLL: 25 МГц / M(25) * N(360) / P(2) = 180 МГц
 *   AHB = 180 МГц, APB1 = 45 МГц, APB2 = 90 МГц.
 * Для частоты выше 168 МГц у STM32F427 требуется режим Over-Drive.
 */
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM = 25;
    osc.PLL.PLLN = 360;
    osc.PLL.PLLP = RCC_PLLP_DIV2;
    osc.PLL.PLLQ = 8;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
        Error_Handler();
    }

    if (HAL_PWREx_EnableOverDrive() != HAL_OK) {
        Error_Handler();
    }

    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                  | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV4;
    clk.APB2CLKDivider = RCC_HCLK_DIV2;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) != HAL_OK) {
        Error_Handler();
    }
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {
    }
}
