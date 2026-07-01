#ifndef PWM_H
#define PWM_H

#include "types.h"

#define PWM_MODE_IDLE        0
#define PWM_MODE_LED1_BREATH 1
#define PWM_MODE_LED2_BREATH 2
#define PWM_MODE_FLOW        3

extern volatile uchar pwmDuty;
extern volatile uchar pwmMode;

void PWM_Timer3Init(void);
void PWM_SetDuty(uchar duty);
void PWM_SetMode(uchar mode);

#endif
