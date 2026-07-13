#include "dht11.h"

static void DHT11_SetOutput(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  GPIO_InitStructure.GPIO_Pin = DHT11_GPIO_PIN;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

static void DHT11_SetInput(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  GPIO_InitStructure.GPIO_Pin = DHT11_GPIO_PIN;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
  GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

static uint8_t DHT11_ReadPin(void)
{
  return GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
}

static uint8_t DHT11_WaitLevel(uint8_t level, uint16_t timeoutUs)
{
  while (DHT11_ReadPin() != level)
  {
    if (timeoutUs == 0)
    {
      return DHT11_ERROR_TIMEOUT;
    }
    timeoutUs--;
    DHT11_DelayUs(1);
  }

  return DHT11_OK;
}

void DHT11_DelayUs(uint32_t us)
{
  uint32_t ticks;

  while (us != 0)
  {
    ticks = SystemCoreClock / 1000000U;
    SysTick->LOAD = ticks - 1U;
    SysTick->VAL = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U)
    {
    }

    SysTick->CTRL = 0U;
    us--;
  }
}

void DHT11_DelayMs(uint32_t ms)
{
  while (ms != 0)
  {
    DHT11_DelayUs(1000U);
    ms--;
  }
}

void DHT11_Init(void)
{
  RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);

  DHT11_SetOutput();
  GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
}

uint8_t DHT11_ReadData(uint8_t *temperature, uint8_t *humidity)
{
  uint8_t data[5] = {0, 0, 0, 0, 0};
  uint8_t i;
  uint8_t j;

  if ((temperature == 0) || (humidity == 0))
  {
    return DHT11_ERROR_TIMEOUT;
  }

  DHT11_SetOutput();
  GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
  DHT11_DelayMs(20U);
  GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
  DHT11_DelayUs(30U);
  DHT11_SetInput();

  if (DHT11_WaitLevel(0U, 100U) != DHT11_OK)
  {
    return DHT11_ERROR_TIMEOUT;
  }
  if (DHT11_WaitLevel(1U, 100U) != DHT11_OK)
  {
    return DHT11_ERROR_TIMEOUT;
  }
  if (DHT11_WaitLevel(0U, 100U) != DHT11_OK)
  {
    return DHT11_ERROR_TIMEOUT;
  }

  for (i = 0; i < 5U; i++)
  {
    for (j = 0; j < 8U; j++)
    {
      if (DHT11_WaitLevel(1U, 70U) != DHT11_OK)
      {
        return DHT11_ERROR_TIMEOUT;
      }

      data[i] <<= 1;
      DHT11_DelayUs(40U);
      if (DHT11_ReadPin() == 1U)
      {
        data[i] |= 1U;
      }

      if (DHT11_WaitLevel(0U, 100U) != DHT11_OK)
      {
        return DHT11_ERROR_TIMEOUT;
      }
    }
  }

  if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4])
  {
    return DHT11_ERROR_CHECKSUM;
  }

  *humidity = data[0];
  *temperature = data[2];

  return DHT11_OK;
}
