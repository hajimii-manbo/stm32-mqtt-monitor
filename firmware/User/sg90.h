#ifndef __SG90_H__
#define __SG90_H__
#include "stm32f1xx.h"
extern uint32_t isSG90;
extern void sg90_init(void);
void sg90_start(uint32_t pulse);
extern void sg90_stop(void);
#endif 
