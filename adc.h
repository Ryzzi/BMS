#ifndef ADC_H
#define ADC_H

#include "stm32f10x.h"

#define ADC_CHANNEL_CURRENT ADC_Channel_5
#define ADC_CHANNEL_TEMP1 ADC_Channel_6
#define ADC_CHANNEL_TEMP2 ADC_Channel_7

void ADC_Init(void);
uint16_t ADC_Read(uint8_t channel);
int16_t ADC_Read_Temperature(uint8_t channel);

#endif
