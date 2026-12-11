#ifndef __KEY_H__
#define __KEY_H__
#include "stm32f1xx.h"

extern void key0_init(void);
extern uint32_t key0_pressed_flag;
extern void key1_init(void);
extern uint32_t key1_pressed_flag;

#endif
