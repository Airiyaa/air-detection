#ifndef PWM_H
#define PWM_H

#include "types.h"

extern volatile uchar pwmDuty;

void PWM_Timer3Init(void);
void PWM_SetDuty(uchar duty);

#endif
