#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32l4xx_hal.h"
#include "app_config.h"

extern UART_HandleTypeDef huart1;

void Error_Handler(void);
void app_uart_rx_irq_handler(void);

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
