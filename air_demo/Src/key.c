#include "board.h"
#include "key.h"

uchar key1Last = 1;
uchar key2Last = 1;
uchar keyCount = 0;
uchar flowRun = 1;
uchar speedFast = 0;

void Key_InitState(void)
{
    key1Last = KEY1;
    key2Last = KEY2;
}

void Key_Update(void)
{
    uchar k1 = KEY1;
    uchar k2 = KEY2;

    // KEY1 falling edge: start/pause flow LED.
    if((key1Last == 1) && (k1 == 0))
    {
        flowRun = !flowRun;
        keyCount++;
    }

    // KEY2 rising edge: switch slow/fast speed.
    if((key2Last == 0) && (k2 == 1))
    {
        speedFast = !speedFast;
        keyCount++;
    }

    key1Last = k1;
    key2Last = k2;
}
