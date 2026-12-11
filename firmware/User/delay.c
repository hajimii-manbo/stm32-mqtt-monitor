#include "delay.h"
static TIM_HandleTypeDef htim6_delay; // 只在本文件使用，初始状态自动清零。
HAL_StatusTypeDef delay_init(void)
{
	htim6_delay.Instance = TIM6;                         
	htim6_delay.Init.Prescaler = 72U - 1U;               
	// 选择基本定时器TIM6。
	// 72 MHz分频为1 MHz。
	htim6_delay.Init.CounterMode = TIM_COUNTERMODE_UP;   // CNT向上计数。
	htim6_delay.Init.Period = 65535U;                    
	// 计满65536次后回到0。
	htim6_delay.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1; // TIM6忽略此成员。
	htim6_delay.Init.RepetitionCounter = 0U;             
	// TIM6没有重复计数器。
	htim6_delay.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE; // ARR固定不变。
	if (HAL_TIM_Base_Init(&htim6_delay) != HAL_OK)
	{
		return HAL_ERROR; // 初始化失败，不继续启动计数。
	}
	return HAL_TIM_Base_Start(&htim6_delay); // 连续计数，不开启更新中断。
}
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM6)
	{
		__HAL_RCC_TIM6_CLK_ENABLE(); // 先打开时钟，HAL才可配置TIM6寄存器。
	}
}
uint16_t delay_get_us(void)
{
	return (uint16_t)__HAL_TIM_GET_COUNTER(&htim6_delay);
}
void delay_us(uint16_t us)
{
	uint16_t start = delay_get_us(); // 记录起点，不清零共用的计数器。
	while ((uint16_t)(delay_get_us() - start) < us)
	{
	// CNT由硬件继续增加，CPU只检查已经经过的时间。
	}
}