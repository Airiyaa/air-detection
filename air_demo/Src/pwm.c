#include "board.h"
#include "pwm.h"

volatile uchar pwmCnt = 0;
volatile uchar pwmDuty = 1;

void PWM_Timer3Init(void)
{
    T3CNT = 0x00;
    T3CCTL0 = 0x44;
    T3CC0 = 0x64;
    T3CTL = 0x00;
    T3CTL |= 0x80;
    T3CTL &= 0x9A;
    T3CTL |= 0x02;
    T3CTL |= 0x08;
    T3IE = 1;
    EA = 1;
    T3CTL |= 0x10;
}

void PWM_SetDuty(uchar duty)
{
    if(duty > 99)
    {
        duty = 99;
    }
    if(duty < 1)
    {
        duty = 1;
    }
    pwmDuty = duty;
}

#pragma vector=T3_VECTOR
__interrupt void T3_ISR(void)
{
    uchar cnt;
    uchar duty;

    T3IF = 0;
    pwmCnt++;
    if(pwmCnt >= 100)
    {
        pwmCnt = 0;
    }

    cnt = pwmCnt;
    duty = pwmDuty;
    LED_BREATH = (cnt < duty) ? 0 : 1;
}
