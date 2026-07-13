#ifndef DHT11_CC2530_H
#define DHT11_CC2530_H

#include "hal_types.h"

/* Change these macros if the DHT11 data line is wired to another CC2530 pin. */
#define DHT11_PORT_DIR   P2DIR
#define DHT11_PORT_SEL   P2SEL
#define DHT11_PORT_INP   P2INP
#define DHT11_PIN_BIT    0
#define DHT11_PIN        P2_0

uint8 DHT11_Read(uint8 *temperature, uint8 *humidity);

#endif
