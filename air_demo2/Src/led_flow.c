#include "board.h"
#include "led_flow.h"

void FlowLed_AllOff(void)
{
    LED2 = 1;
    LED3 = 1;
    LED4 = 1;
}

void FlowLed_Show(uchar step)
{
    FlowLed_AllOff();

    if(step == 0)
    {
        LED2 = 0;
    }
    else if(step == 1)
    {
        LED3 = 0;
    }
    else
    {
        LED4 = 0;
    }
}
