#ifndef DHT11_H
#define DHT11_H

#include "types.h"

extern volatile uchar dhtStatus;
extern volatile uchar dhtLineDriveLow;
extern volatile uchar dhtLineAfterRelease;

uchar DHT11_Read(uchar *temperature, uchar *humidity);
uchar DHT11_RawPin(void);

#endif
