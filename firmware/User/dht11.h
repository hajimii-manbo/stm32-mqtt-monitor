#ifndef __DHT11_H__
#define __DHT11_H__
#include "stm32f1xx.h"
extern uint8_t DHT11_init(void);
extern uint8_t DHT11_read_data(uint8_t *hum, uint8_t *temp);

#endif
