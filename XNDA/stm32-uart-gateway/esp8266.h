#ifndef __ESP8266_H
#define __ESP8266_H

#include "stm32f10x.h"

#define ESP8266_RX_BUFFER_SIZE 1024

void ESP8266_Init(uint32_t baudrate);
void ESP8266_IRQHandler(void);
void ESP8266_ClearBuffer(void);
void ESP8266_SendString(const char *str);
void ESP8266_SendBytes(const uint8_t *data, uint16_t len);
void ESP8266_WaitInputIdle(uint16_t idleMs, uint16_t timeoutMs);
uint8_t ESP8266_SendCommandWait(const char *cmd, const char *expect, uint32_t timeoutMs);
uint8_t ESP8266_WaitFor(const char *expect, uint32_t timeoutMs);
uint8_t ESP8266_BufferContains(const char *text);
void ESP8266_PrintBuffer(void);
uint8_t ESP8266_ReadMqttMessage(char *topic, uint16_t topicSize, char *payload, uint16_t payloadSize);

#endif
