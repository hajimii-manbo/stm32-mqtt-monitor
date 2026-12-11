#include "key.h"

uint32_t key0_pressed_flag = 0U;

void key0_init(void)
{
	//1.使能时钟
	__HAL_RCC_GPIOE_CLK_ENABLE();
	
	//2.按键初始化
	GPIO_InitTypeDef GPIO_Init;
	GPIO_Init.Mode = GPIO_MODE_IT_FALLING;//中断下降沿触发
	GPIO_Init.Pin = GPIO_PIN_4;
	GPIO_Init.Pull = GPIO_PULLUP;
	GPIO_Init.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOE, &GPIO_Init);
	
	//设置中断优先级
	HAL_NVIC_SetPriority(EXTI4_IRQn, 5U, 0U);
	
	//使能中断
	HAL_NVIC_EnableIRQ(EXTI4_IRQn);
}
/*
//用户中断入口函数
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	key0_pressed_flag = !key0_pressed_flag;
}
*/
uint32_t key1_pressed_flag = 0U;

void key1_init(void)
{
	//1.使能时钟
	__HAL_RCC_GPIOE_CLK_ENABLE();
	
	//2.按键初始化
	GPIO_InitTypeDef GPIO_Init;
	GPIO_Init.Mode = GPIO_MODE_IT_RISING_FALLING;//中断双边沿触发
	GPIO_Init.Pin = GPIO_PIN_3;
	GPIO_Init.Pull = GPIO_PULLUP;
	GPIO_Init.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOE, &GPIO_Init);
	
	//设置中断优先级
	HAL_NVIC_SetPriority(EXTI3_IRQn, 5U, 0U);
	
	//使能中断
	HAL_NVIC_EnableIRQ(EXTI3_IRQn);
}

//用户中断入口函数
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if(GPIO_Pin == GPIO_PIN_4)
		key0_pressed_flag = !key0_pressed_flag;
	if(GPIO_Pin == GPIO_PIN_3)
		key1_pressed_flag = !key1_pressed_flag;
}
