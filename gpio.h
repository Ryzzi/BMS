#ifndef GPIO_H
#define GPIO_H

#include "stm32f10x.h"

void GPIO_Init(void);
void LED_Control(uint8_t state);
void Relay_Control(uint8_t state);
void Charge_Relay_Control(uint8_t state);
void Discharge_Relay_Control(uint8_t state);
void Limiter_Relay_Control(uint8_t state);
void Alarm_LED_Control(uint8_t state);

#endif
