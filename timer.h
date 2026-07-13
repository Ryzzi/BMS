#ifndef TIMER_H
#define TIMER_H

#include "stm32f10x.h"

void Timer_Init(void);
uint32_t Get_Tick(void);
void Delay_ms(uint32_t ms);

#endif
