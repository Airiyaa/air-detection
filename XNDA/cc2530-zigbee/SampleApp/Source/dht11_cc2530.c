#include "ioCC2530.h"
#include "dht11_cc2530.h"

#define DHT11_OK 1
#define DHT11_FAIL 0

static void DHT11_DelayUs(uint16 us)
{
  while (us--)
  {
    asm("NOP");
    asm("NOP");
    asm("NOP");
    asm("NOP");
    asm("NOP");
    asm("NOP");
    asm("NOP");
    asm("NOP");
  }
}

static void DHT11_DelayMs(uint16 ms)
{
  while (ms--)
  {
    DHT11_DelayUs(1000);
  }
}

static void DHT11_SetOutput(void)
{
  DHT11_PORT_SEL &= ~(1 << DHT11_PIN_BIT);
  DHT11_PORT_DIR |= (1 << DHT11_PIN_BIT);
}

static void DHT11_SetInput(void)
{
  DHT11_PORT_SEL &= ~(1 << DHT11_PIN_BIT);
  DHT11_PORT_DIR &= ~(1 << DHT11_PIN_BIT);
  DHT11_PORT_INP &= ~(1 << DHT11_PIN_BIT);
}

static uint8 DHT11_WaitLevel(uint8 level, uint16 timeoutUs)
{
  while ((DHT11_PIN != level) && (timeoutUs != 0))
  {
    DHT11_DelayUs(1);
    timeoutUs--;
  }

  return (timeoutUs != 0) ? DHT11_OK : DHT11_FAIL;
}

uint8 DHT11_Read(uint8 *temperature, uint8 *humidity)
{
  uint8 data[5] = {0, 0, 0, 0, 0};
  uint8 i;
  uint8 j;

  if ((temperature == 0) || (humidity == 0))
  {
    return DHT11_FAIL;
  }

  DHT11_SetOutput();
  DHT11_PIN = 0;
  DHT11_DelayMs(20);
  DHT11_PIN = 1;
  DHT11_DelayUs(30);
  DHT11_SetInput();

  if (DHT11_WaitLevel(0, 100) == DHT11_FAIL)
  {
    return DHT11_FAIL;
  }

  if (DHT11_WaitLevel(1, 100) == DHT11_FAIL)
  {
    return DHT11_FAIL;
  }

  if (DHT11_WaitLevel(0, 100) == DHT11_FAIL)
  {
    return DHT11_FAIL;
  }

  for (i = 0; i < 5; i++)
  {
    for (j = 0; j < 8; j++)
    {
      if (DHT11_WaitLevel(1, 80) == DHT11_FAIL)
      {
        return DHT11_FAIL;
      }

      DHT11_DelayUs(40);

      data[i] <<= 1;
      if (DHT11_PIN != 0)
      {
        data[i] |= 1;
      }

      if (DHT11_WaitLevel(0, 100) == DHT11_FAIL)
      {
        return DHT11_FAIL;
      }
    }
  }

  if ((uint8)(data[0] + data[1] + data[2] + data[3]) != data[4])
  {
    return DHT11_FAIL;
  }

  *humidity = data[0];
  *temperature = data[2];
  return DHT11_OK;
}
