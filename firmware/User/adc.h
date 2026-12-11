#ifndef __ADC_H__
#define __ADC_H__
#include "stm32f1xx.h"
#include "stm32f1xx_hal_gpio.h"
extern ADC_HandleTypeDef hadc3;
extern void MX_ADC3_Init(void);
extern uint32_t Get_ADC3_Light(void);
extern uint32_t Get_ADC3_Thermistor(void);

#endif