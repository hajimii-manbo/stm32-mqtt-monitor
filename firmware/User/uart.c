#include "uart.h"
#include "stdio.h"
/*-------串口1定义-----------*/
UART_HandleTypeDef huart1;
DMA_HandleTypeDef hdma_uart1_rx;
uint8_t uart1_dma_buf[RX_BUF_LEN];
uint8_t uart1_recv_len = 0;
uint8_t RxBuff1[RX_BUF_LEN];
uint8_t uart1_recv_flag=0;
/*-------串口2定义-----------*/
UART_HandleTypeDef huart2;
DMA_HandleTypeDef hdma_uart2_rx;
uint8_t uart2_dma_buf[RX_BUF_LEN];
uint8_t uart2_recv_len = 0;
uint8_t RxBuff2[RX_BUF_LEN];
uint8_t uart2_recv_flag=0;

void uart1_init(uint32_t BaudRate)
{
    //初始化串口1
    huart1.Instance = USART1;
    huart1.Init.BaudRate = BaudRate;//波特率
    huart1.Init.WordLength = UART_WORDLENGTH_8B;//8位数据位
    huart1.Init.StopBits = UART_STOPBITS_1;//1位停止位
    huart1.Init.Parity = UART_PARITY_NONE;//无校验位
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;//无流控
    huart1.Init.Mode = UART_MODE_TX_RX;//支持读写
    HAL_UART_Init(&huart1);//自动调用HAL_UART_MspInit
	
	//开启空闲中断
	__HAL_UART_ENABLE_IT(&huart1, UART_IT_IDLE);
    
    //启动中断DMA接收串口数据
    HAL_UART_Receive_DMA(&huart1, uart1_dma_buf, RX_BUF_LEN - 1);
}

void uart2_init(uint32_t BaudRate)
{
    //初始化串口2
    huart2.Instance = USART2;
    huart2.Init.BaudRate = BaudRate;//波特率
    huart2.Init.WordLength = UART_WORDLENGTH_8B;//8位数据位
    huart2.Init.StopBits = UART_STOPBITS_1;//1位停止位
    huart2.Init.Parity = UART_PARITY_NONE;//无校验位
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;//无流控
    huart2.Init.Mode = UART_MODE_TX_RX;//支持读写
    HAL_UART_Init(&huart2);//自动调用HAL_UART_MspInit
    
   //开启空闲中断
	__HAL_UART_ENABLE_IT(&huart2, UART_IT_IDLE);
    
    //启动中断DMA接收串口数据
    HAL_UART_Receive_DMA(&huart2, uart2_dma_buf, RX_BUF_LEN - 1);
}

void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
    //判断到底初始化的哪个串口
    if(huart->Instance == USART1)//完成串口1 的引脚、时钟、中断
    {
        //PA9-->TX   PA10-->RX
        //使能GPIO时钟、串口1的时钟
        __HAL_RCC_GPIOA_CLK_ENABLE();
        __HAL_RCC_USART1_CLK_ENABLE();
		__HAL_RCC_DMA1_CLK_ENABLE();
        
        //配置GPIO:PA9-->TX
        GPIO_InitTypeDef GPIO_Init;
        GPIO_Init.Pin = GPIO_PIN_9;
        GPIO_Init.Mode = GPIO_MODE_AF_PP;//复用功能
        GPIO_Init.Pull = GPIO_NOPULL;
        GPIO_Init.Speed = GPIO_SPEED_FREQ_LOW;
        HAL_GPIO_Init(GPIOA, &GPIO_Init);
        
        //配置GPIO:PA10-->RX
        GPIO_Init.Pin = GPIO_PIN_10;
        GPIO_Init.Mode = GPIO_MODE_AF_INPUT ;//复用功能
        GPIO_Init.Pull = GPIO_NOPULL;
        GPIO_Init.Speed = GPIO_SPEED_FREQ_LOW;
        HAL_GPIO_Init(GPIOA, &GPIO_Init);
		
		//DMA初始化
		hdma_uart1_rx.Instance = DMA1_Channel5;
		hdma_uart1_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
		hdma_uart1_rx.Init.MemInc = DMA_MINC_ENABLE;
		hdma_uart1_rx.Init.PeriphInc = DMA_PINC_DISABLE;
		hdma_uart1_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
		hdma_uart1_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
		hdma_uart1_rx.Init.Mode = DMA_NORMAL;
		hdma_uart1_rx.Init.Priority = DMA_PRIORITY_MEDIUM;
		HAL_DMA_Init(&hdma_uart1_rx);
		
		//关联串口1和DMA句柄
		__HAL_LINKDMA(huart, hdmarx, hdma_uart1_rx);
		
        
        //设置中断优先级(接收中断添加的代码)
        HAL_NVIC_SetPriority(USART1_IRQn,5,0);
        //使用串口中断(接收中断添加的代码)
        HAL_NVIC_EnableIRQ(USART1_IRQn);
    }
    else if(huart->Instance == USART2)//完成串口2 的引脚、时钟、中断
    {
        //PA2-->TX   PA3-->RX
        //使能GPIO时钟、串口1的时钟
        __HAL_RCC_GPIOA_CLK_ENABLE();
        __HAL_RCC_USART2_CLK_ENABLE();
        
        //配置GPIO:PA2-->TX
        GPIO_InitTypeDef GPIO_Init;
        GPIO_Init.Pin = GPIO_PIN_2;
        GPIO_Init.Mode = GPIO_MODE_AF_PP;//复用功能
        GPIO_Init.Pull = GPIO_NOPULL;
        GPIO_Init.Speed = GPIO_SPEED_FREQ_LOW;
        HAL_GPIO_Init(GPIOA, &GPIO_Init);
		
        //配置GPIO:PA3-->RX
        GPIO_Init.Pin = GPIO_PIN_3;
        GPIO_Init.Mode = GPIO_MODE_AF_INPUT ;//复用功能
        GPIO_Init.Pull = GPIO_NOPULL;
        GPIO_Init.Speed = GPIO_SPEED_FREQ_LOW;
        HAL_GPIO_Init(GPIOA, &GPIO_Init);
		
		//DMA初始化
		hdma_uart2_rx.Instance = DMA1_Channel6;
		hdma_uart2_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
		hdma_uart2_rx.Init.MemInc = DMA_MINC_ENABLE;
		hdma_uart2_rx.Init.PeriphInc = DMA_PINC_DISABLE;
		hdma_uart2_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
		hdma_uart2_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
		hdma_uart2_rx.Init.Mode = DMA_NORMAL;
		hdma_uart2_rx.Init.Priority = DMA_PRIORITY_MEDIUM;
		HAL_DMA_Init(&hdma_uart2_rx);
		
		//关联串口2和DMA句柄
		__HAL_LINKDMA(huart, hdmarx, hdma_uart2_rx);
        
        //设置中断优先级(接收中断添加的代码)
        HAL_NVIC_SetPriority(USART2_IRQn,5,0);
        //使用串口中断(接收中断添加的代码)
        HAL_NVIC_EnableIRQ(USART2_IRQn);
    }
}

/*
//实现串口中断回调函数
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    static uint8_t i1=0;
    static uint8_t i2=0;
    
    
    //判断是哪个串口接收回调了(以\n结尾)
    if(huart->Instance == USART1)
    {
        if(RxBuff1[i1] == '\n')//获取到完整的字符串
        {
            RxBuff1[i1]='\0';//去掉\n
            i1=0;//下次的字符串从0开始存储
            uart1_recv_flag=1;//通知main接收到完整的字符串
        }
        else
            i1++;
        
        HAL_UART_Receive_IT(&huart1,RxBuff1+i1,1);
    }
    else if(huart->Instance == USART2)
    {
        if(RxBuff2[i2] == '\n')//获取到完整的字符串
        {
            RxBuff2[i2]='\0';//去掉\n
            i2=0;//下次的字符串从0开始存储
            uart2_recv_flag=1;//通知main接收到完整的字符串
        }
        else
            i2++;
        
        HAL_UART_Receive_IT(&huart2,RxBuff2+i2,1);
    }
}
*/

//重定向printf到uast1 重写fputc
int fputc(int ch, FILE *f)
{
    //重定向动作
    HAL_UART_Transmit(&huart1,(uint8_t *)&ch,1,HAL_MAX_DELAY);
    return ch;
}

