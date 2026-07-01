#include <ioCC2530.h>

typedef unsigned char uchar;
typedef unsigned int  uint;

#define BIT(n) ((uchar)(1U << (n)))

#define LED1 P1_4
#define LED2 P0_1
#define LED3 P1_0
#define LED4 P1_1

#define LED_ON  0
#define LED_OFF 1

#define BUZZER_IO       P1_7
#define BUZZER_PIN_MASK BIT(7)

#define KEY_ADC_CH      6U
#define KEY_ADC_PIN     BIT(6)
#define ADC_REF_AVDD    0x80
#define ADC_DEC_512     0x30

void SystemClock32MHz(void);
void DelayUs(uint us);
void DelayMs(uint ms);
void Buzzer_Off(void);
void LED_Init(void);
void LED_AllOff(void);
void LED_ShowKey(uchar key);
void UART0_Init(void);
void UART0_SendChar(char ch);
void UART0_SendString(const char *str);
void UART0_SendUint(uint value);
void ADC_KeyInit(void);
uint ADC_ReadKeyRaw(void);
uchar Key_FromAdc(uint adc);

void SystemClock32MHz(void)
{
    CLKCONCMD &= (uchar)~0x40;
    while(CLKCONSTA & 0x40)
    {
    }

    CLKCONCMD &= (uchar)~0x3F;
    while((CLKCONSTA & 0x3F) != 0)
    {
    }
}

void DelayUs(uint us)
{
    volatile uchar i;

    while(us--)
    {
        for(i = 0; i < 6; i++)
        {
        }
    }
}

void DelayMs(uint ms)
{
    while(ms--)
    {
        DelayUs(1000);
    }
}

void Buzzer_Off(void)
{
    P1SEL &= (uchar)~BUZZER_PIN_MASK;
    P1DIR |= BUZZER_PIN_MASK;
    BUZZER_IO = 0;
}

void LED_Init(void)
{
    P1SEL &= (uchar)~(BIT(0) | BIT(1) | BIT(4));
    P1DIR |= BIT(0) | BIT(1) | BIT(4);

    P0SEL &= (uchar)~BIT(1);
    P0DIR |= BIT(1);

    LED_AllOff();
}

void LED_AllOff(void)
{
    LED1 = LED_OFF;
    LED2 = LED_OFF;
    LED3 = LED_OFF;
    LED4 = LED_OFF;
}

void LED_ShowKey(uchar key)
{
    LED_AllOff();

    if(key == 0)
    {
        return;
    }

    switch((uchar)((key - 1U) & 0x03U))
    {
    case 0:
        LED1 = LED_ON;
        break;
    case 1:
        LED2 = LED_ON;
        break;
    case 2:
        LED3 = LED_ON;
        break;
    default:
        LED4 = LED_ON;
        break;
    }
}

void UART0_Init(void)
{
    PERCFG &= (uchar)~0x01;

    P0SEL |= BIT(2) | BIT(3);
    P2DIR &= (uchar)~0xC0;

    U0CSR |= 0x80;
    U0GCR = (uchar)((U0GCR & (uchar)~0x1F) | 8);
    U0BAUD = 59;
    UTX0IF = 0;
}

void UART0_SendChar(char ch)
{
    U0DBUF = (uchar)ch;
    while(UTX0IF == 0)
    {
    }
    UTX0IF = 0;
}

void UART0_SendString(const char *str)
{
    while(*str != 0)
    {
        UART0_SendChar(*str);
        str++;
    }
}

void UART0_SendUint(uint value)
{
    char buf[6];
    uchar i;

    i = 0;
    if(value == 0)
    {
        UART0_SendChar('0');
        return;
    }

    while((value > 0) && (i < sizeof(buf)))
    {
        buf[i] = (char)('0' + (value % 10));
        value /= 10;
        i++;
    }

    while(i > 0)
    {
        i--;
        UART0_SendChar(buf[i]);
    }
}

void ADC_KeyInit(void)
{
    P0DIR &= (uchar)~KEY_ADC_PIN;
    P0INP |= KEY_ADC_PIN;
    APCFG |= KEY_ADC_PIN;
}

uint ADC_ReadKeyRaw(void)
{
    uchar adcl;
    uchar adch;
    uint value;

    ADCCON1 &= (uchar)~0x80;
    ADCCON3 = (uchar)(ADC_REF_AVDD | ADC_DEC_512 | KEY_ADC_CH);

    while((ADCCON1 & 0x80) == 0)
    {
    }

    adcl = ADCL;
    adch = ADCH;

    value = ((uint)adch << 8) | adcl;
    value >>= 4;

    return value;
}

uchar Key_FromAdc(uint adc)
{
    /*
     * First-pass 16-key resistor-ladder mapping for P0.6/AIN6.
     * Use the printed KEY_ADC values to fine tune these thresholds.
     */
    if(adc > 1950U)
    {
        return 0;
    }

    if(adc < 120U)  return 1;
    if(adc < 240U)  return 2;
    if(adc < 360U)  return 3;
    if(adc < 480U)  return 4;
    if(adc < 600U)  return 5;
    if(adc < 720U)  return 6;
    if(adc < 840U)  return 7;
    if(adc < 960U)  return 8;
    if(adc < 1080U) return 9;
    if(adc < 1200U) return 10;
    if(adc < 1320U) return 11;
    if(adc < 1440U) return 12;
    if(adc < 1560U) return 13;
    if(adc < 1680U) return 14;
    if(adc < 1800U) return 15;
    return 16;
}

void main(void)
{
    uint adc;
    uchar key;
    uchar lastKey;

    SystemClock32MHz();
    Buzzer_Off();
    LED_Init();
    UART0_Init();
    ADC_KeyInit();

    lastKey = 0xFF;

    UART0_SendString("\r\nCC2530 P0.6 ADC keyboard test\r\n");
    UART0_SendString("UART0: 9600 8N1\r\n");
    UART0_SendString("No key should be near high ADC value. Press keys and record KEY_ADC.\r\n\r\n");

    while(1)
    {
        adc = ADC_ReadKeyRaw();
        key = Key_FromAdc(adc);

        LED_ShowKey(key);

        UART0_SendString("KEY_ADC=");
        UART0_SendUint(adc);
        UART0_SendString("  KEY=");
        UART0_SendUint(key);

        if(key != lastKey)
        {
            UART0_SendString("  CHANGE");
            lastKey = key;
        }

        UART0_SendString("\r\n");

        DelayMs(250);
    }
}
