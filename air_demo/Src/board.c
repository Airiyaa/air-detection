#include "board.h"

void DelayUS(uint us)
{
    volatile uint i;
    while(us--)
    {
        for(i = 0; i < 2; i++);
    }
}

void DelayMS(uint ms)
{
    volatile uint i;
    while(ms--)
    {
        for(i = 0; i < 535; i++);
    }
}

void Board_Init(void)
{
    P0SEL &= ~0x02; // P0_1 GPIO
    P0DIR |= 0x02;  // P0_1 output
    P0DIR &= ~0x01; // P0_0 input, ADC AIN0

    P1SEL &= ~0xFF; // P1 GPIO
    P1DIR |= 0x9F;  // P1_0, P1_1, P1_2, P1_3, P1_4, P1_7 output
    P1DIR &= ~0x60; // P1_5, P1_6 input
    P1INP &= ~0x60;

    P2SEL &= ~0x01; // P2_0 GPIO for DHT11
    P2DIR |= 0x01;

    BEEP = 0;
    LED_BREATH = 1;
    LED2 = 1;
    LED3 = 1;
    LED4 = 1;
    DHT11_IO = 1;
    OLED_SCL = 1;
    OLED_SDA = 1;
}
