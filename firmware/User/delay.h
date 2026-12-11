#ifndef DELAY_H
#define DELAY_H
#include "stm32f1xx.h"
HAL_StatusTypeDef delay_init(void); // 初始化并启动TIM6，需在系统时钟配置之后调用。
uint16_t delay_get_us(void);        
// 获取当前16位微秒计数值。
void delay_us(uint16_t us);         
#endif