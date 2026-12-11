#include "btimer.h"
TIM_HandleTypeDef htim6;

void bash_time_init(uint32_t Prescaler, uint32_t Period)
{
	htim6.Instance = TIM6;
	htim6.Init.Prescaler = Prescaler - 1;
	htim6.Init.Period = Period - 1;
	htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
	htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
	HAL_TIM_Base_Init(&htim6);
	
	//启动定时器中断
	HAL_TIM_Base_Start_IT(&htim6);
	
	return;
}

void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{
	if(htim->Instance == TIM6)
	{
		//使能时钟
		__HAL_RCC_TIM6_CLK_ENABLE();
		HAL_NVIC_SetPriority(TIM6_IRQn, 5, 0);
		//使能中断
		HAL_NVIC_EnableIRQ(TIM6_IRQn);
	}
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if(htim->Instance == TIM6)
	{
		//翻转LED0
		HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_5);
	}
}