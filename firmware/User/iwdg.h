#ifndef __IWDG_H__
#define __IWDG_H__
#include "stm32f1xx.h"

extern IWDG_HandleTypeDef hiwdg;
extern void iwdg_init(uint32_t Prescaler, uint32_t Reload);

#endif
