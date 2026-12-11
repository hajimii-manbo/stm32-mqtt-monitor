#include "led.h"
uint32_t isLED_0 = 0;
uint32_t isLED_1 = 0;

void led0_init(void)
{
	//1.初始化时钟
	__HAL_RCC_GPIOB_CLK_ENABLE();
	
	//2.GPIO初始化
	GPIO_InitTypeDef GPIO_Init;
	GPIO_Init.Pin = GPIO_PIN_5;
	GPIO_Init.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_Init.Pull = GPIO_NOPULL;
	GPIO_Init.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOB, &GPIO_Init);
	
	//3.默认电平（灯灭 置1）
	HAL_GPIO_WritePin(GPIOB,GPIO_PIN_5,GPIO_PIN_SET);
}

void led0_on()
{
	HAL_GPIO_WritePin(GPIOB,GPIO_PIN_5,GPIO_PIN_RESET);
	isLED_0 = 1;
}

void led0_off()
{
	HAL_GPIO_WritePin(GPIOB,GPIO_PIN_5,GPIO_PIN_SET);
	isLED_0 = 0;
}

void led1_init(void)
{
	//1.初始化时钟
	__HAL_RCC_GPIOE_CLK_ENABLE();
	
	//2.GPIO初始化
	GPIO_InitTypeDef GPIO_Init1;
	GPIO_Init1.Pin = GPIO_PIN_5;
	GPIO_Init1.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_Init1.Pull = GPIO_NOPULL;
	GPIO_Init1.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOE, &GPIO_Init1);
	
	//3.默认电平（灯灭 置1）
	HAL_GPIO_WritePin(GPIOE,GPIO_PIN_5,GPIO_PIN_SET);
}

void led1_on()
{
	HAL_GPIO_WritePin(GPIOE,GPIO_PIN_5,GPIO_PIN_RESET);
	isLED_1 = 1;
}

void led1_off()
{
	HAL_GPIO_WritePin(GPIOE,GPIO_PIN_5,GPIO_PIN_SET);
	isLED_1 = 0;
}
