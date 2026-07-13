#ifndef UART_H
#define UART_H

#include "stm32f10x.h"

void UART_Init(void);
void UART_SendChar(uint8_t ch);
void UART_SendString(char* str);
uint8_t UART_ReceiveChar(void);

#endif
