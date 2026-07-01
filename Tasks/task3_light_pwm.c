#include <ioCC2530.h>

typedef unsigned char uchar;
typedef unsigned int  uint;

#define BIT(n) ((uchar)(1U << (n)))

#define LED1 P1_4
#define LED_ON  0
#define LED_OFF 1

#define BUZZER_IO       P1_7
#define BUZZER_PIN_MASK BIT(7)

#define LIGHT_ADC_CH    7U
#define LIGHT_ADC_PIN   BIT(7)
#define ADC_REF_AVDD    0x80
#define ADC_DEC_512     0x30

#define PWM_STEPS       20U
#define PWM_MIN_DUTY    1U
#define PWM_MAX_DUTY    19U

#define LIGHT_ADC_DARK   100U
#define LIGHT_ADC_BRIGHT 700U

#define TIMER1_COMPARE  124U

volatile uchar g_pwmTick = 0;
volatile uchar g_ledDuty = 50;

void SystemClock32MHz(void);
void DelayUs(uint us);
void DelayMs(uint ms);
void Buzzer_Off(void);
void LED1_Init(void);
void UART0_Init(void);
void UART0_SendChar(char ch);
void UART0_SendString(const char *str);
void UART0_SendUint(uint value);
void ADC_LightInit(void);
uint ADC_ReadLightRaw(void);
uchar LightAdcToDuty(uint adc);
void Timer1_PWM_Init(void);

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

void LED1_Init(void)
{
    P1SEL &= (uchar)~BIT(4);
    P1DIR |= BIT(4);
    LED1 = LED_OFF;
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

void ADC_LightInit(void)
{
    P0DIR &= (uchar)~LIGHT_ADC_PIN;
    P0INP |= LIGHT_ADC_PIN;
    APCFG |= LIGHT_ADC_PIN;
}

uint ADC_ReadLightRaw(void)
{
    uchar adcl;
    uchar adch;
    uint value;

    ADCCON1 &= (uchar)~0x80;
    ADCCON3 = (uchar)(ADC_REF_AVDD | ADC_DEC_512 | LIGHT_ADC_CH);

    while((ADCCON1 & 0x80) == 0)
    {
    }

    adcl = ADCL;
    adch = ADCH;

    value = ((uint)adch << 8) | adcl;
    value >>= 4;

    return value;
}

uchar LightAdcToDuty(uint adc)
{
    uint duty;
    uint span;
    uint scaled;

    if(adc <= LIGHT_ADC_DARK)
    {
        return PWM_MIN_DUTY;
    }

    if(adc >= LIGHT_ADC_BRIGHT)
    {
        return PWM_MAX_DUTY;
    }

    /*
     * On this board, covering the light sensor makes ADC higher.
     * ADC high -> LED bright, ADC low -> LED dark.
     */
    span = LIGHT_ADC_BRIGHT - LIGHT_ADC_DARK;
    scaled = adc - LIGHT_ADC_DARK;
    duty = PWM_MIN_DUTY + ((scaled * (PWM_MAX_DUTY - PWM_MIN_DUTY)) / span);

    if(duty < PWM_MIN_DUTY)
    {
        duty = PWM_MIN_DUTY;
    }
    if(duty > PWM_MAX_DUTY)
    {
        duty = PWM_MAX_DUTY;
    }

    return (uchar)duty;
}

void Timer1_PWM_Init(void)
{
    T1CTL = 0x00;

    T1CC0L = (uchar)(TIMER1_COMPARE & 0xFFU);
    T1CC0H = (uchar)((TIMER1_COMPARE >> 8) & 0xFFU);
    T1CCTL0 = 0x44;

    T1STAT = 0x00;
    IRCON &= (uchar)~0x02;
    IEN1 |= 0x02;

    T1CTL = 0x0E;
    EA = 1;
}

#pragma vector = T1_VECTOR
__interrupt void Timer1_ISR(void)
{
    uchar tick;
    uchar duty;

    T1STAT &= (uchar)~0x01;
    IRCON &= (uchar)~0x02;

    tick = (uchar)(g_pwmTick + 1U);
    if(tick >= PWM_STEPS)
    {
        tick = 0;
    }
    g_pwmTick = tick;

    duty = g_ledDuty;
    LED1 = (tick < duty) ? LED_ON : LED_OFF;
}

void main(void)
{
    uint adc;
    uchar duty;

    SystemClock32MHz();
    Buzzer_Off();
    LED1_Init();
    UART0_Init();
    ADC_LightInit();
    Timer1_PWM_Init();

    UART0_SendString("\r\nCC2530 P0.7 light sensor PWM test\r\n");
    UART0_SendString("UART0: 9600 8N1\r\n");
    UART0_SendString("Cover sensor -> LED1 bright, strong light -> LED1 dark.\r\n\r\n");

    while(1)
    {
        adc = ADC_ReadLightRaw();
        duty = LightAdcToDuty(adc);
        g_ledDuty = duty;

        UART0_SendString("LIGHT_ADC=");
        UART0_SendUint(adc);
        UART0_SendString("  DUTY=");
        UART0_SendUint(duty);
        UART0_SendString("\r\n");

        DelayMs(300);
    }
}
