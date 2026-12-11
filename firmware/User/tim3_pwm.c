#include "tim3_pwm.h"
TIM_HandleTypeDef htim3;
void tim3_ch2_init(void)
{
	//tim的pwm初始化
	htim3.Instance = TIM3;
	htim3.Init.Prescaler = 72 - 1;
	htim3.Init.Period = 500 - 1;
	htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
	HAL_TIM_PWM_Init(&htim3);
	
	//设置PWM通道
	TIM_OC_InitTypeDef sConfig = {0};
	sConfig.OCMode = TIM_OCMODE_PWM1;
	sConfig.Pulse = 0; //初始占空比为0
	sConfig.OCPolarity = TIM_OCPOLARITY_HIGH; //高电平有效
	sConfig.OCFastMode = TIM_OCFAST_DISABLE; //关闭快速响应配置
	HAL_TIM_PWM_ConfigChannel(&htim3, &sConfig, TIM_CHANNEL_2);
	
	//启动PWM
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
}

void HAL_TIM_PWM_MspInit(TIM_HandleTypeDef *htim)
{
	if(htim->Instance == TIM3)
	{
		//初始化时钟
		__HAL_RCC_TIM3_CLK_ENABLE();
		__HAL_RCC_GPIOB_CLK_ENABLE();
		__HAL_RCC_AFIO_CLK_ENABLE();
		__HAL_AFIO_REMAP_TIM3_PARTIAL(); //将TIM3_CH2从PA7部分重映射到PB5
		
		//普通GPIO配置
		GPIO_InitTypeDef GPIO_Init = {0};
		GPIO_Init.Mode = GPIO_MODE_AF_PP;
		GPIO_Init.Pin = GPIO_PIN_5;
		GPIO_Init.Pull = GPIO_NOPULL;
		GPIO_Init.Speed = GPIO_SPEED_FREQ_LOW;
		HAL_GPIO_Init(GPIOB, &GPIO_Init);
	}
}
