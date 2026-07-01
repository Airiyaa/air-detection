#ifndef UART0_H
#define UART0_H

#include "types.h"

/*
 * UART0 module for USART0 position 1:
 *   RX0 -> P0.2
 *   TX0 -> P0.3
 *
 * This module owns UART0 registers and the receive interrupt.
 */
void UART0_Init(void);
void UART0_SendChar(char ch);
void UART0_SendString(const char *str);
uchar UART0_FetchCommand(char *buffer, uchar bufferSize);
uchar UART0_FetchByteCommand(uchar *command);

#endif
