#ifndef __MQ2_H__
#define __MQ2_H__
#include "stm32f1xx.h"
extern ADC_HandleTypeDef adc1;
extern void MX_MQ2_Init(void);
extern uint32_t Get_mq2_value(void);

#endif