#include "board.h"

void DelayUS(uint us)
{
    volatile uint i;
    while(us--)
    {
        for(i = 0; i < 4; i++);
    }
}

void DelayMS(uint ms)
{
    volatile uint i;
    while(ms--)
    {
        /* 32MHz: ~6 cycles/iter × 31.25ns = 187.5ns, 5334 iter ≈ 1ms */
        for(i = 0; i < 5334; i++);
    }
}

void Board_SetClock32MHz(void)
{
    CLKCONCMD &= ~0x40;
    while(CLKCONSTA & 0x40);

    CLKCONCMD &= ~0x3F;
    while((CLKCONSTA & 0x3F) != 0);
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
    P2INP &= ~0x81; // P2_0 pull-up input mode when reading DHT11
    P2DIR &= ~0x01;

    Buzzer_Off();
    LED1 = 1;
    LED2 = 1;
    LED3 = 1;
    LED4 = 1;
    DHT11_IO = 1;
    OLED_SCL = 1;
    OLED_SDA = 1;
}

/*
 * Keep the buzzer disabled by default in every project version.
 * The buzzer is connected to P1.7 on this board.
 */
void Buzzer_Off(void)
{
    P1SEL &= (uchar)~0x80;
    P1DIR |= 0x80;
    BEEP = 0;
}

/* LED pins are active-low: on=1 means drive the pin low. */
void Board_SetLed1(uchar on)
{
    LED1 = on ? 0 : 1;
}

void Board_SetLed2(uchar on)
{
    LED2 = on ? 0 : 1;
}

void Board_ToggleLed1(void)
{
    LED1 = LED1 ? 0 : 1;
}

void Board_ToggleLed2(void)
{
    LED2 = LED2 ? 0 : 1;
}

void Board_SetLed12(uchar on)
{
    Board_SetLed1(on);
    Board_SetLed2(on);
}
