#include <ioCC2530.h>

typedef unsigned char uchar;
typedef unsigned int  uint;
typedef signed int    int16;

#define ADC_CH_TEMP        0x0E
#define ADC_REF_INTERNAL   0x00
#define ADC_DEC_512        0x30
#define BUZZER_IO          P1_7
#define BUZZER_PIN_MASK    0x80

void SystemClock32MHz(void);
void DelayUs(uint us);
void DelayMs(uint ms);
void Buzzer_Off(void);
void UART0_Init(void);
void UART0_SendChar(char ch);
void UART0_SendString(const char *str);
void UART0_SendUint(uint value);
void UART0_SendInt(int16 value);
void ADC_TempSensorInit(void);
uint ADC_ReadInternalTempRaw(void);
int16 TempRawToApproxC(uint raw);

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

void UART0_Init(void)
{
    PERCFG &= (uchar)~0x01;

    P0SEL |= 0x3C;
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

void UART0_SendInt(int16 value)
{
    if(value < 0)
    {
        UART0_SendChar('-');
        value = (int16)(0 - value);
    }

    UART0_SendUint((uint)value);
}

void ADC_TempSensorInit(void)
{
    /* Connect the on-chip temperature sensor to the ADC input mux. */
    TR0 |= 0x01;
    ATEST = 0x01;
}

uint ADC_ReadInternalTempRaw(void)
{
    uchar adcl;
    uchar adch;
    uint value;

    ADCCON1 &= (uchar)~0x80;
    ADCCON3 = ADC_REF_INTERNAL | ADC_DEC_512 | ADC_CH_TEMP;

    while((ADCCON1 & 0x80) == 0)
    {
    }

    adcl = ADCL;
    adch = ADCH;

    value = ((uint)adch << 8) | adcl;
    value >>= 4;

    return value;
}

int16 TempRawToApproxC(uint raw)
{
    /*
     * Approximate display only. The on-chip temperature sensor needs calibration
     * for accurate Celsius values, so the raw ADC value is printed too.
     */
    return (int16)((int16)raw - 1367) / 4 + 25;
}

void main(void)
{
    uint raw;
    int16 tempC;

    SystemClock32MHz();
    Buzzer_Off();
    UART0_Init();
    ADC_TempSensorInit();

    UART0_SendString("\r\nCC2530 internal temperature ADC test\r\n");
    UART0_SendString("UART0: 9600 8N1\r\n\r\n");

    while(1)
    {
        raw = ADC_ReadInternalTempRaw();
        tempC = TempRawToApproxC(raw);

        UART0_SendString("TEMP_RAW=");
        UART0_SendUint(raw);
        UART0_SendString("  TEMP_APPROX_C=");
        UART0_SendInt(tempC);
        UART0_SendString("\r\n");

        DelayMs(1000);
    }
}
