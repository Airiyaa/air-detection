#include "board.h"
#include "dht11.h"

volatile uchar dhtStatus = 0;
volatile uchar dhtLineDriveLow = 0;
volatile uchar dhtLineAfterRelease = 1;

#define DHT_RESPONSE_TIMEOUT_US  240U
#define DHT_BIT_LOW_TIMEOUT_US   120U
#define DHT_BIT_HIGH_TIMEOUT_US  120U
#define DHT_THRESHOLD_MIN_US      35U
#define DHT_THRESHOLD_MAX_US      60U
#define DHT_TIMER_GUARD          60000U

static uchar dhtPulseWidth[40];
static uchar dhtRawData[5];

static uchar oldT3CTL;
static uchar oldT3CCTL0;
static uchar oldT3CC0;
static uchar oldT3IE;

static uchar DHT11_Timer3Elapsed(uchar start)
{
    return (uchar)(T3CNT - start);
}

static void DHT11_DelayUs(uchar us)
{
    uchar start;
    uint guard;

    start = T3CNT;
    guard = DHT_TIMER_GUARD;
    while((DHT11_Timer3Elapsed(start) < us) && (guard > 0))
    {
        guard--;
    }
}

static uchar DHT11_Timer3Running(void)
{
    uchar start;
    uint guard;

    start = T3CNT;
    guard = DHT_TIMER_GUARD;

    while((T3CNT == start) && (guard > 0))
    {
        guard--;
    }

    return (T3CNT != start) ? 1 : 0;
}

static void DHT11_Timer3UseForDht(void)
{
    oldT3CTL = T3CTL;
    oldT3CCTL0 = T3CCTL0;
    oldT3CC0 = T3CC0;
    oldT3IE = T3IE;

    T3IE = 0;
    T3CTL = 0x00;

    /* TICKSPD/32 = 1MHz after Board_SetClock32MHz(), so T3CNT is 1us/tick. */
    T3CTL = 0xA4;
    T3CTL = 0xB0;
}

static void DHT11_Timer3Restore(void)
{
    T3IE = 0;
    T3CTL = 0x00;
    T3CCTL0 = oldT3CCTL0;
    T3CC0 = oldT3CC0;
    T3CTL = oldT3CTL;
    T3IF = 0;
    T3IE = oldT3IE;
}

static void DHT11_ReleaseBus(void)
{
    P2SEL &= (uchar)~0x01;
    P2INP &= (uchar)~0x81;
    DHT11_IO = 1;
    P2DIR &= (uchar)~0x01;
}

static void DHT11_DriveLow(void)
{
    P2SEL &= (uchar)~0x01;
    P2INP &= (uchar)~0x81;
    P2DIR |= 0x01;
    DHT11_IO = 0;
}

static uchar DHT11_WaitForLevel(uchar level, uchar timeoutUs)
{
    uchar start;
    uint guard;

    start = T3CNT;
    guard = DHT_TIMER_GUARD;
    while((DHT11_IO != level) && (guard > 0))
    {
        if(DHT11_Timer3Elapsed(start) >= timeoutUs)
        {
            return 0;
        }

        guard--;
    }

    if(guard == 0)
    {
        return 0;
    }

    return 1;
}

static uchar DHT11_MeasureHighPulse(uchar *widthUs)
{
    uchar start;
    uint guard;

    start = T3CNT;
    guard = DHT_TIMER_GUARD;
    while((DHT11_IO != 0) && (guard > 0))
    {
        if(DHT11_Timer3Elapsed(start) >= DHT_BIT_HIGH_TIMEOUT_US)
        {
            return 0;
        }

        guard--;
    }

    if(guard == 0)
    {
        return 0;
    }

    *widthUs = DHT11_Timer3Elapsed(start);
    return 1;
}

static void DHT11_DecodePulses(uchar thresholdUs, uchar dataBuf[5])
{
    uchar i;
    uchar byteIndex;

    for(i = 0; i < 5; i++)
    {
        dataBuf[i] = 0;
    }

    for(i = 0; i < 40; i++)
    {
        byteIndex = (uchar)(i >> 3);
        dataBuf[byteIndex] <<= 1;

        if(dhtPulseWidth[i] > thresholdUs)
        {
            dataBuf[byteIndex] |= 0x01;
        }
    }
}

static uchar DHT11_ChecksumOk(const uchar dataBuf[5])
{
    uchar checksum;

    checksum = (uchar)(dataBuf[0] + dataBuf[1] + dataBuf[2] + dataBuf[3]);
    return (checksum == dataBuf[4]) ? 1 : 0;
}

static uchar DHT11_DataReasonable(const uchar dataBuf[5])
{
    uint rawHumidity;
    uint rawTemperature;

    if((dataBuf[0] <= 100) &&
       (dataBuf[1] <= 9) &&
       (dataBuf[2] <= 80) &&
       (dataBuf[3] <= 9))
    {
        return 1;
    }

    rawHumidity = ((uint)dataBuf[0] << 8) | dataBuf[1];
    rawTemperature = ((uint)(dataBuf[2] & 0x7F) << 8) | dataBuf[3];

    if(((dataBuf[2] & 0x80) == 0) &&
       (rawHumidity <= 1000) &&
       (rawTemperature <= 800))
    {
        return 1;
    }

    return 0;
}

static uchar DHT11_FindValidThreshold(uchar dataBuf[5])
{
    uchar threshold;

    for(threshold = DHT_THRESHOLD_MIN_US;
        threshold <= DHT_THRESHOLD_MAX_US;
        threshold++)
    {
        DHT11_DecodePulses(threshold, dataBuf);

        if(DHT11_ChecksumOk(dataBuf) && DHT11_DataReasonable(dataBuf))
        {
            return 1;
        }
    }

    DHT11_DecodePulses(50, dataBuf);
    return 0;
}

uchar DHT11_RawPin(void)
{
    uchar pin;
    uchar oldEA;

    oldEA = EA;
    EA = 0;

    DHT11_ReleaseBus();
    DelayUS(5);
    pin = DHT11_IO;

    DHT11_ReleaseBus();
    EA = oldEA;

    return pin;
}

uchar DHT11_Read(uchar *temperature, uchar *humidity)
{
    uchar i;
    uchar pulseWidth;
    uchar oldEA;
    uchar ok;
    uint rawHumidity;
    uint rawTemperature;

    dhtStatus = 0;
    ok = 0;

    oldEA = EA;
    EA = 0;
    DHT11_Timer3UseForDht();

    if(!DHT11_Timer3Running())
    {
        dhtStatus = 7;
        goto DHT11_EXIT;
    }

    DHT11_ReleaseBus();
    DHT11_DelayUs(80);
    dhtLineAfterRelease = DHT11_IO;

    if(DHT11_IO == 0)
    {
        dhtStatus = 8;
        goto DHT11_EXIT;
    }

    DHT11_DriveLow();
    DelayMS(20);
    dhtLineDriveLow = DHT11_IO;

    DHT11_ReleaseBus();
    dhtLineAfterRelease = DHT11_IO;
    DHT11_DelayUs(20);

    if(!DHT11_WaitForLevel(0, DHT_RESPONSE_TIMEOUT_US))
    {
        dhtStatus = 1;
        goto DHT11_EXIT;
    }

    if(!DHT11_WaitForLevel(1, DHT_RESPONSE_TIMEOUT_US))
    {
        dhtStatus = 2;
        goto DHT11_EXIT;
    }

    if(!DHT11_WaitForLevel(0, DHT_RESPONSE_TIMEOUT_US))
    {
        dhtStatus = 3;
        goto DHT11_EXIT;
    }

    for(i = 0; i < 40; i++)
    {
        if(!DHT11_WaitForLevel(1, DHT_BIT_LOW_TIMEOUT_US))
        {
            dhtStatus = 4;
            goto DHT11_EXIT;
        }

        if(!DHT11_MeasureHighPulse(&pulseWidth))
        {
            dhtStatus = 5;
            goto DHT11_EXIT;
        }

        dhtPulseWidth[i] = pulseWidth;
    }

    if(!DHT11_FindValidThreshold(dhtRawData))
    {
        dhtStatus = 6;
        goto DHT11_EXIT;
    }

    if((dhtRawData[0] <= 100) &&
       (dhtRawData[1] <= 9) &&
       (dhtRawData[2] <= 80) &&
       (dhtRawData[3] <= 9))
    {
        *humidity = dhtRawData[0];
        *temperature = dhtRawData[2];
    }
    else
    {
        rawHumidity = ((uint)dhtRawData[0] << 8) | dhtRawData[1];
        rawTemperature = ((uint)(dhtRawData[2] & 0x7F) << 8) | dhtRawData[3];

        if(((dhtRawData[2] & 0x80) != 0) ||
           (rawHumidity > 1000) ||
           (rawTemperature > 800))
        {
            dhtStatus = 7;
            goto DHT11_EXIT;
        }

        *humidity = (uchar)(rawHumidity / 10);
        *temperature = (uchar)(rawTemperature / 10);
    }

    dhtStatus = 9;
    ok = 1;

DHT11_EXIT:
    DHT11_ReleaseBus();
    DHT11_Timer3Restore();
    EA = oldEA;

    return ok;
}
