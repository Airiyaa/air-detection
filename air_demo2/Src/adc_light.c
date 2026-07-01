#include "board.h"
#include "adc_light.h"

uint Light_ReadADC(void)
{
    uchar adcl;
    uchar adch;
    uint value;

    APCFG |= LIGHT_ADC_BIT;
    ADCCON1 &= ~0x80;
    ADCCON3 = 0xB0 | LIGHT_ADC_CH;
    while((ADCCON1 & 0x80) == 0);

    adcl = ADCL;
    adch = ADCH;
    value = ((uint)adch << 8) | adcl;
    value >>= 4;
    return value;
}
