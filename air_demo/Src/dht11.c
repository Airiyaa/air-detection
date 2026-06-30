#include "board.h"
#include "dht11.h"

static uchar DHT11_WaitLevel(uchar level, uint timeout)
{
    while(DHT11_IO == level)
    {
        if(timeout == 0)
        {
            return 0;
        }
        timeout--;
        DelayUS(1);
    }
    return 1;
}

uchar DHT11_Read(uchar *temperature, uchar *humidity)
{
    uchar i;
    uchar j;
    uchar dataBuf[5] = {0, 0, 0, 0, 0};

    EA = 0;
    P2DIR |= 0x01;
    DHT11_IO = 0;
    DelayMS(20);
    DHT11_IO = 1;
    DelayUS(30);
    P2DIR &= ~0x01;

    if(!DHT11_WaitLevel(1, 200)) { P2DIR |= 0x01; DHT11_IO = 1; EA = 1; return 0; }
    if(!DHT11_WaitLevel(0, 200)) { P2DIR |= 0x01; DHT11_IO = 1; EA = 1; return 0; }
    if(!DHT11_WaitLevel(1, 200)) { P2DIR |= 0x01; DHT11_IO = 1; EA = 1; return 0; }

    for(i = 0; i < 5; i++)
    {
        for(j = 0; j < 8; j++)
        {
            if(!DHT11_WaitLevel(0, 120)) { P2DIR |= 0x01; DHT11_IO = 1; EA = 1; return 0; }
            DelayUS(35);
            if(DHT11_IO)
            {
                dataBuf[i] |= (1 << (7 - j));
                if(!DHT11_WaitLevel(1, 120)) { P2DIR |= 0x01; DHT11_IO = 1; EA = 1; return 0; }
            }
        }
    }

    P2DIR |= 0x01;
    DHT11_IO = 1;
    EA = 1;

    if((uchar)(dataBuf[0] + dataBuf[1] + dataBuf[2] + dataBuf[3]) != dataBuf[4])
    {
        return 0;
    }

    *humidity = dataBuf[0];
    *temperature = dataBuf[2];
    return 1;
}
