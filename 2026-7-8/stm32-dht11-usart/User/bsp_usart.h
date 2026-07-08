#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

void Gateway_USART_Init(uint32_t baudrate);
void USART_SendByte(USART_TypeDef *USARTx, uint8_t data);
void USART_SendString(USART_TypeDef *USARTx, const char *str);
uint8_t Gateway_FetchLine(char *buf, uint16_t size);
void Gateway_PrintLine(const char *line);
void Gateway_UART4_IRQHandler(void);

#endif
