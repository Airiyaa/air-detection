#include "stm32f10x.h"
#include "bsp_usart.h"
#include "dht11.h"

static void USART_SendUint8(USART_TypeDef *USARTx, uint8_t value)
{
  if (value >= 100U)
  {
    USART_SendByte(USARTx, (uint8_t)('0' + (value / 100U)));
    value %= 100U;
    USART_SendByte(USARTx, (uint8_t)('0' + (value / 10U)));
    USART_SendByte(USARTx, (uint8_t)('0' + (value % 10U)));
  }
  else if (value >= 10U)
  {
    USART_SendByte(USARTx, (uint8_t)('0' + (value / 10U)));
    USART_SendByte(USARTx, (uint8_t)('0' + (value % 10U)));
  }
  else
  {
    USART_SendByte(USARTx, (uint8_t)('0' + value));
  }
}

int main(void)
{
  uint8_t temperature;
  uint8_t humidity;
  uint8_t status;

  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
  Gateway_USART_Init(115200);
  DHT11_Init();

  USART_SendString(USART1, "STM32 DHT11 Ready\r\n");

  while (1)
  {
    status = DHT11_ReadData(&temperature, &humidity);
    if (status == DHT11_OK)
    {
      USART_SendString(USART1, "DHT11 T:");
      USART_SendUint8(USART1, temperature);
      USART_SendString(USART1, "C H:");
      USART_SendUint8(USART1, humidity);
      USART_SendString(USART1, "%\r\n");
    }
    else if (status == DHT11_ERROR_CHECKSUM)
    {
      USART_SendString(USART1, "DHT11 checksum error\r\n");
    }
    else
    {
      USART_SendString(USART1, "DHT11 timeout error\r\n");
    }

    DHT11_DelayMs(2000U);
  }
}
