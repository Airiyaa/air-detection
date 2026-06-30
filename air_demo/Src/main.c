#include "board.h"
#include "oled.h"
#include "pwm.h"
#include "led_flow.h"
#include "key.h"
#include "dht11.h"
#include "adc_light.h"



void main(void)
{
    uchar flowStep = 0;
    uchar breathUp = 1;
    uchar loopCnt = 0;
    uchar temperature = 0;
    uchar humidity = 0;
    uchar dhtOk = 0;
    uint lightValue = 0;

    Board_Init();
    Key_InitState();
    OLED_Init();
    PWM_Timer3Init();

    OLED_ShowString(0, 0, "AIR DETECTION");

    OLED_ShowString(0, 2, "T:");
    OLED_ShowString(36, 2, "H:");
    OLED_ShowString(0, 4, "L:");
    OLED_ShowString(54, 4, "PWM:");
    OLED_ShowString(0, 6, "KEY:");

    while(1)
    {
        BEEP = 0;
        Key_Update();

        if(flowRun)
        {
            FlowLed_Show(flowStep);
        }
        else
        {
            FlowLed_AllOff();
        }

        if(breathUp)
        {
            PWM_SetDuty(pwmDuty + 1);
            if(pwmDuty >= 99)
            {
                breathUp = 0;
            }
        }
        else
        {
            PWM_SetDuty(pwmDuty - 1);
            if(pwmDuty <= 1)
            {
                breathUp = 1;
            }
        }

        loopCnt++;
        if(loopCnt >= 10)
        {
            loopCnt = 0;

            if(flowRun)
            {
                flowStep++;
                if(flowStep >= 3)
                {
                    flowStep = 0;
                }
            }

            lightValue = Light_ReadADC();
            dhtOk = DHT11_Read(&temperature, &humidity);

            OLED_ShowNum(12, 2, dhtOk ? temperature : 0, 2);
            OLED_ShowNum(48, 2, dhtOk ? humidity : 0, 2);
            OLED_ShowNum(12, 4, lightValue, 4);
            OLED_ShowNum(78, 4, pwmDuty, 2);
            OLED_ShowNum(24, 6, keyCount, 3);
            OLED_ShowNum(54, 6, flowRun, 1);
            OLED_ShowNum(72, 6, speedFast, 1);
        }

        DelayMS(speedFast ? 40 : 80);
    }
}
