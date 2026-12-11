#include "uart.h"
#include "uart_4G.h"

/* 两个串口分别使用独立的循环接收缓冲区。 */
#define BRIDGE_BUF_SIZE 256U

static uint8_t uart1_rx[BRIDGE_BUF_SIZE];
static uint8_t uart2_rx[BRIDGE_BUF_SIZE];

static uint16_t uart1_read = 0;
static uint16_t uart2_read = 0;

/* 将已有串口的 DMA 接收改为循环模式。 */
static HAL_StatusTypeDef bridge_rx_init(UART_HandleTypeDef *uart,
                                        IRQn_Type irq,
                                        uint8_t *buffer)
{
    /* 本功能使用主循环查询，不再进入原来的串口中断。 */
    HAL_NVIC_DisableIRQ(irq);
    __HAL_UART_DISABLE_IT(uart, UART_IT_IDLE);

    if (HAL_UART_DMAStop(uart) != HAL_OK)
        return HAL_ERROR;

    uart->hdmarx->Init.Mode = DMA_CIRCULAR;

    if (HAL_DMA_Init(uart->hdmarx) != HAL_OK)
        return HAL_ERROR;

    /* 清除接收状态，开始新的循环接收。 */
    __HAL_UART_CLEAR_IDLEFLAG(uart);

    if (HAL_UART_Receive_DMA(uart, buffer, BRIDGE_BUF_SIZE) != HAL_OK)
        return HAL_ERROR;

    /* 接收进度由主循环查询，不使用 DMA 中断。 */
    __HAL_DMA_DISABLE_IT(uart->hdmarx,
                        DMA_IT_HT | DMA_IT_TC | DMA_IT_TE);

    return HAL_OK;
}

/* 在 uart1_init()、uart2_init() 之后调用一次。 */
HAL_StatusTypeDef UART_Bridge_Init(void)
{
    uart1_read = 0;
    uart2_read = 0;

    if (bridge_rx_init(&huart1, USART1_IRQn, uart1_rx) != HAL_OK)
        return HAL_ERROR;

    if (bridge_rx_init(&huart2, USART2_IRQn, uart2_rx) != HAL_OK)
        return HAL_ERROR;

    return HAL_OK;
}

/* 将源串口收到的数据逐字节发给目标串口，不阻塞等待。 */
static void bridge_forward(UART_HandleTypeDef *source,
                           UART_HandleTypeDef *destination,
                           uint8_t *buffer,
                           uint16_t *read_pos)
{
    uint16_t write_pos;

    /* DMA 剩余计数用于计算当前写入位置。 */
    write_pos = (uint16_t)(
        (BRIDGE_BUF_SIZE - __HAL_DMA_GET_COUNTER(source->hdmarx))
        % BRIDGE_BUF_SIZE);

    if (*read_pos == write_pos)
        return;                         /* 暂时没有新数据。 */

    if (__HAL_UART_GET_FLAG(destination, UART_FLAG_TXE) == RESET)
        return;                         /* 发送寄存器尚未空闲。 */

    destination->Instance->DR = buffer[*read_pos];
    *read_pos = (uint16_t)((*read_pos + 1U) % BRIDGE_BUF_SIZE);
}

/* 在主循环中不断调用。 */
void UART_Bridge_Poll(void)
{
    /* 电脑 → USART1 → USART2 → 4G 模块。 */
    bridge_forward(&huart1, &huart2, uart1_rx, &uart1_read);

    /* 4G 模块 → USART2 → USART1 → 电脑。 */
    bridge_forward(&huart2, &huart1, uart2_rx, &uart2_read);
}