#ifndef __BTIMER_H__
#define __BTIMER_H__
#include "stm32f1xx.h"
extern TIM_HandleTypeDef htim6;

extern void bash_time_init(uint32_t Prescaler, uint32_t Period);

#endif
