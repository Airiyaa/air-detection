#include "board.h"
#include "key.h"

uchar keyCount = 0;
volatile uchar keyPendingMask = 0;
volatile uchar keyWaitRelease = 0;
static volatile uchar keyPressedEvent = 0;
static volatile uchar keyPressLatch = 0;

void Key_InitState(void)
{
    P1SEL &= (uchar)~0x60;
    P1DIR &= (uchar)~0x60;
    P1INP &= (uchar)~0x60;
    P2INP &= (uchar)~0x40;

    P1IFG &= ~0x60;
    P1IEN |= 0x60;
    PICTL |= 0x04;
    IEN2 |= 0x10;
    P1IF = 0;
    EA = 1;
}

void Key_Update(void)
{
    static uchar s5Reported = 0;
    static uchar s6Reported = 0;

    /*
     * Debounced polling path.
     * The P1 interrupt is still enabled, but this makes key detection reliable
     * even if a short press misses the edge interrupt on this board.
     */
    if(KEY1 == 0)
    {
        DelayMS(20);
        if((KEY1 == 0) && (s5Reported == 0))
        {
            keyPressedEvent |= 0x01;
            s5Reported = 1;
        }
    }
    else if(s5Reported)
    {
        DelayMS(20);
        if(KEY1 == 1)
        {
            s5Reported = 0;
            keyPressLatch &= (uchar)~0x01;
        }
    }

    if(KEY2 == 0)
    {
        DelayMS(20);
        if((KEY2 == 0) && (s6Reported == 0))
        {
            keyPressedEvent |= 0x02;
            s6Reported = 1;
        }
    }
    else if(s6Reported)
    {
        DelayMS(20);
        if(KEY2 == 1)
        {
            s6Reported = 0;
            keyPressLatch &= (uchar)~0x02;
        }
    }
}

uchar Key_ReadRawMask(void)
{
    uchar mask;

    mask = 0;
    if(KEY1 == 0)
    {
        mask |= 0x01;
    }
    if(KEY2 == 0)
    {
        mask |= 0x02;
    }

    return mask;
}

uchar Key_GetReleasedEvent(void)
{
    uchar event;

    if(keyWaitRelease && (KEY1 == 1) && (KEY2 == 1))
    {
        DelayMS(20);
        if((KEY1 == 1) && (KEY2 == 1))
        {
            event = keyPendingMask;
            keyPendingMask = 0;
            keyWaitRelease = 0;
            return event;
        }
    }

    return 0;
}

uchar Key_FetchPressedEvent(void)
{
    uchar oldEA;
    uchar event;

    oldEA = EA;
    EA = 0;

    event = keyPressedEvent;
    keyPressedEvent = 0;

    EA = oldEA;

    return event;
}

#pragma vector=P1INT_VECTOR
__interrupt void P1_ISR(void)
{
    uchar flags = P1IFG & 0x60;

    if((flags & 0x20) && (KEY1 == 0))
    {
        keyPendingMask |= 0x01;
        if((keyPressLatch & 0x01) == 0)
        {
            keyPressedEvent |= 0x01;
            keyPressLatch |= 0x01;
        }
    }

    if((flags & 0x40) && (KEY2 == 0))
    {
        keyPendingMask |= 0x02;
        if((keyPressLatch & 0x02) == 0)
        {
            keyPressedEvent |= 0x02;
            keyPressLatch |= 0x02;
        }
    }

    if(flags)
    {
        keyWaitRelease = 1;
        keyCount++;
    }

    P1IFG &= ~0x60;
    P1IF = 0;
}
