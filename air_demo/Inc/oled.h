#ifndef OLED_H
#define OLED_H

#include "types.h"

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowString(uchar x, uchar y, char *str);
void OLED_ShowNum(uchar x, uchar y, uint num, uchar len);
void OLED_Show16x16(uchar x, uchar y, const uchar font[32]);

#endif
