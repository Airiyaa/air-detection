#ifndef BOARD_H
#define BOARD_H

#include <ioCC2530.h>
#include "types.h"

#define LED1       P1_4
#define LED_BREATH P1_4
#define LED2       P0_1
#define LED3       P1_0
#define LED4       P1_1
#define BEEP       P1_7

#define OLED_SCL   P1_2
#define OLED_SDA   P1_3

#define KEY1       P1_5
#define KEY2       P1_6

#define DHT11_IO   P2_0

#define LIGHT_ADC_CH   0
#define LIGHT_ADC_BIT  0x01

void Board_Init(void);
void Board_SetClock32MHz(void);
void DelayUS(uint us);
void DelayMS(uint ms);
void Buzzer_Off(void);
void Board_SetLed1(uchar on);
void Board_SetLed2(uchar on);
void Board_ToggleLed1(void);
void Board_ToggleLed2(void);
void Board_SetLed12(uchar on);

#endif
