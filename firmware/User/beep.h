#ifndef __BEEP_H__
#define __BEEP_H__
#include "stm32f1xx.h"

extern uint32_t isBEEP;
extern void beep_init(void);
extern void beep_on(void);
extern void beep_off(void);

#endif
