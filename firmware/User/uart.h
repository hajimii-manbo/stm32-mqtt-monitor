#ifndef __UART_H__
#define __UART_H__
#include "stm32f1xx.h"
//中断添加的内容
/*---------------------串口1--------------------*/
#define RX_BUF_LEN 64
extern uint8_t RxBuff1[RX_BUF_LEN];
extern uint8_t uart1_recv_flag;
extern UART_HandleTypeDef huart1;
extern void uart1_init(uint32_t BaudRate);
extern DMA_HandleTypeDef hdma_uart1_rx;
extern uint8_t uart1_dma_buf[RX_BUF_LEN];
extern uint8_t uart1_recv_len;
/*---------------------串口2--------------------*/
extern uint8_t RxBuff2[RX_BUF_LEN];
extern uint8_t uart2_recv_flag;
extern UART_HandleTypeDef huart2;
extern void uart2_init(uint32_t BaudRate);
extern DMA_HandleTypeDef hdma_uart2_rx;
extern uint8_t uart2_dma_buf[RX_BUF_LEN];
extern uint8_t uart2_recv_len;
#endif
