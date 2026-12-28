#include "main.h"

void HAL_MspInit(void)
{
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();
}

void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
    GPIO_InitTypeDef gpio = {0};

    if (huart->Instance == DEBUG_UART_INSTANCE)
    {
        __HAL_RCC_USART1_CLK_ENABLE();
        __HAL_RCC_GPIOB_CLK_ENABLE();

        gpio.Pin       = DEBUG_UART_TX_PIN | DEBUG_UART_RX_PIN;
        gpio.Mode      = GPIO_MODE_AF_PP;
        gpio.Pull      = GPIO_NOPULL;
        gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
        gpio.Alternate = DEBUG_UART_AF;
        HAL_GPIO_Init(DEBUG_UART_TX_PORT, &gpio);

        HAL_NVIC_SetPriority(USART1_IRQn, 6U, 0U);
        HAL_NVIC_EnableIRQ(USART1_IRQn);
    }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef *huart)
{
    if (huart->Instance == DEBUG_UART_INSTANCE)
    {
        HAL_NVIC_DisableIRQ(USART1_IRQn);
        __HAL_RCC_USART1_CLK_DISABLE();
        HAL_GPIO_DeInit(DEBUG_UART_TX_PORT, DEBUG_UART_TX_PIN | DEBUG_UART_RX_PIN);
    }
}
