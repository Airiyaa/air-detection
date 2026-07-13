#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f10x.h"

/*
 * Change these three macros if the DHT11 DATA pin on your board is different.
 * STM32 board schematic: DHT11 DATA -> PB9.
 */
#define DHT11_GPIO_PORT GPIOB
#define DHT11_GPIO_CLK  RCC_APB2Periph_GPIOB
#define DHT11_GPIO_PIN  GPIO_Pin_9

#define DHT11_OK             0
#define DHT11_ERROR_TIMEOUT  1
#define DHT11_ERROR_CHECKSUM 2

void DHT11_Init(void);
uint8_t DHT11_ReadData(uint8_t *temperature, uint8_t *humidity);
void DHT11_DelayMs(uint32_t ms);
void DHT11_DelayUs(uint32_t us);

#endif
