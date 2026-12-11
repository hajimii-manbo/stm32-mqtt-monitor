/**
  ******************************************************************************
  * @file    Templates/Src/stm32f1xx.c
  * @author  MCD Application Team
  * @brief   Main Interrupt Service Routines.
  *          This file provides template for all exceptions handler and 
  *          peripherals interrupt service routine.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2016 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f1xx_it.h"
#include "uart.h"
#include "string.h"
#include "btimer.h"
   
/** @addtogroup STM32F1xx_HAL_Examples
  * @{
  */

/** @addtogroup Templates
  * @{
  */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/******************************************************************************/
/*            Cortex-M3 Processor Exceptions Handlers                         */
/******************************************************************************/

/**
  * @brief   This function handles NMI exception.
  * @param  None
  * @retval None
  */
void NMI_Handler(void)
{
}

/**
  * @brief  This function handles Hard Fault exception.
  * @param  None
  * @retval None
  */
void HardFault_Handler(void)
{
  /* Go to infinite loop when Hard Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Memory Manage exception.
  * @param  None
  * @retval None
  */
void MemManage_Handler(void)
{
  /* Go to infinite loop when Memory Manage exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Bus Fault exception.
  * @param  None
  * @retval None
  */
void BusFault_Handler(void)
{
  /* Go to infinite loop when Bus Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Usage Fault exception.
  * @param  None
  * @retval None
  */
void UsageFault_Handler(void)
{
  /* Go to infinite loop when Usage Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles SVCall exception.
  * @param  None
  * @retval None
  */
void SVC_Handler(void)
{
}

/**
  * @brief  This function handles Debug Monitor exception.
  * @param  None
  * @retval None
  */
void DebugMon_Handler(void)
{
}

/**
  * @brief  This function handles PendSVC exception.
  * @param  None
  * @retval None
  */
void PendSV_Handler(void)
{
}

/**
  * @brief  This function handles SysTick Handler.
  * @param  None
  * @retval None
  */
void SysTick_Handler(void)
{
  HAL_IncTick();
}

/******************************************************************************/
/*                 STM32F1xx Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the  */
/*  available peripheral interrupt handler's name please refer to the startup */
/*  file (startup_stm32f1xx.s).                                               */
/******************************************************************************/

/**
  * @brief  This function handles PPP interrupt request.
  * @param  None
  * @retval None
  */
/*void PPP_IRQHandler(void)
{
}*/

//KEY PE4的按键中断入口函数
//按键按下自动调用EXTI4_IRQHandler()---->HAL_GPIO_EXTI_IRQHandler---->HAL_GPIO_EXTI_Callback(用户实现)
void EXTI4_IRQHandler(void)
{
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4);
}

//KEY PE3的按键中断入口函数
void EXTI3_IRQHandler(void)
{
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3);
}

//串口1的中断服务函数
void USART1_IRQHandler(void)
{
	//判断空闲中断标志位是否触发
	if(__HAL_UART_GET_FLAG(&huart1, UART_FLAG_IDLE) != RESET)
	{
		//清空空闲中断标志位
		__HAL_UART_CLEAR_FEFLAG(&huart1);
		
		//关闭DMA
		HAL_UART_DMAStop(&huart1);
		
		//DMA搬运字节数
		uart1_recv_len = RX_BUF_LEN - __HAL_DMA_GET_COUNTER(&hdma_uart1_rx);
		
		if(uart1_recv_len > 0)
		{
			memcpy(RxBuff1, uart1_dma_buf, RX_BUF_LEN);
			uart1_recv_flag = 1;
			memset(uart1_dma_buf, 0, RX_BUF_LEN);
			uart1_recv_len = 0;
		}
		//启动DMA接收
		HAL_UART_Receive_DMA(&huart1, uart1_dma_buf, RX_BUF_LEN);
	}
	
	HAL_UART_IRQHandler(&huart1);
}

//串口2的中断服务函数
void USART2_IRQHandler(void)
{
	//判断空闲中断标志位是否触发
	if(__HAL_UART_GET_FLAG(&huart2, UART_FLAG_IDLE) != RESET)
	{
		//清空空闲中断标志位
		__HAL_UART_CLEAR_FEFLAG(&huart2);
		
		//关闭DMA
		HAL_UART_DMAStop(&huart2);
		
		//DMA搬运字节数
		uart2_recv_len = RX_BUF_LEN - __HAL_DMA_GET_COUNTER(&hdma_uart2_rx);
		
		if(uart2_recv_len > 0)
		{
			memcpy(RxBuff2, uart2_dma_buf, RX_BUF_LEN);
			uart2_recv_flag = 1;
			memset(uart2_dma_buf, 0, RX_BUF_LEN);
			uart2_recv_len = 0;
		}
		//启动DMA接收
		HAL_UART_Receive_DMA(&huart2, uart2_dma_buf, RX_BUF_LEN);
	}
	
	HAL_UART_IRQHandler(&huart2);
}

//基本定时器6的中断回调函数
void TIM6_IRQHandler(void)
{
	//HAL_TIM_IRQHandler(&htim6);
}

/**
  * @}
  */ 

/**
  * @}
  */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
