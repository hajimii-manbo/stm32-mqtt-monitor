#include "sg90.h"
static TIM_HandleTypeDef htim3;
uint32_t isSG90 = 0;
void sg90_init(void)
{
	//pwm初始化
	htim3.Instance = TIM3;
	htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
	htim3.Init.Prescaler = 720 - 1;
	htim3.Init.Period = 2000 - 1;
	HAL_TIM_PWM_Init(&htim3);
	
	//PWM通道配置
	TIM_OC_InitTypeDef sConfig = {0};
	sConfig.OCMode = TIM_OCMODE_PWM1;
	sConfig.OCPolarity = TIM_OCPOLARITY_HIGH;
	sConfig.Pulse = 150; //暂停的占空比
	HAL_TIM_PWM_ConfigChannel(&htim3, &sConfig, TIM_CHANNEL_3);
}

void HAL_TIM_PWM_MspInit(TIM_HandleTypeDef *htim)
{
	if(htim->Instance == TIM3)
	{
		//使能时钟
		__HAL_RCC_TIM3_CLK_ENABLE();
		__HAL_RCC_GPIOB_CLK_ENABLE();
		__HAL_RCC_AFIO_CLK_ENABLE();
		
		//gpio初始化
		GPIO_InitTypeDef GPIO_Init = {0};
		GPIO_Init.Mode = GPIO_MODE_AF_PP;
		GPIO_Init.Pin = GPIO_PIN_0;
		GPIO_Init.Pull = GPIO_NOPULL;
		GPIO_Init.Speed = GPIO_SPEED_FREQ_LOW;
		HAL_GPIO_Init(GPIOB, &GPIO_Init);
	}
}

void sg90_start(uint32_t pulse)
{
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, pulse);
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
	isSG90 = 1;
}

void sg90_stop(void)
{
	HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_3);
	isSG90 = 0;
}
