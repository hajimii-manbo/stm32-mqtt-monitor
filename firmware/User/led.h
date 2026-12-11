#ifndef __LED_H__
#define __LED_H__
#include "stm32f1xx.h"

extern uint32_t isLED_0;
extern uint32_t isLED_1;

extern void led0_init(void);
extern void led0_on(void);
extern void led0_off(void);

extern void led1_init(void);
extern void led1_on(void);
extern void led1_off(void);

#endif
