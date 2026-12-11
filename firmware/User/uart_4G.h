#ifndef __UART_4G_H__
#define __UART_4G_H__

#include "stm32f1xx_hal.h"

/* 初始化双向转发，在两个串口初始化完成后调用一次。 */
HAL_StatusTypeDef UART_Bridge_Init(void);

/* 处理双向数据转发，在主循环中持续调用。 */
void UART_Bridge_Poll(void);

#endif