#include "esp8266.h"
#include "dht11.h"
#include "bsp_usart.h"

static volatile char espRxBuffer[ESP8266_RX_BUFFER_SIZE];
static volatile uint16_t espRxLen = 0;

static uint8_t ESP8266_StrContains(const char *buf, const char *text)
{
  uint16_t i;
  uint16_t j;

  if ((buf == 0) || (text == 0) || (text[0] == '\0'))
  {
    return 0;
  }

  for (i = 0; buf[i] != '\0'; i++)
  {
    for (j = 0; text[j] != '\0'; j++)
    {
      if (buf[i + j] != text[j])
      {
        break;
      }
    }

    if (text[j] == '\0')
    {
      return 1;
    }
  }

  return 0;
}

static void ESP8266_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(GPIOA, &GPIO_InitStructure);

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
  GPIO_Init(GPIOA, &GPIO_InitStructure);
}

static void ESP8266_NVIC_Init(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;

  NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
}

void ESP8266_Init(uint32_t baudrate)
{
  USART_InitTypeDef USART_InitStructure;

  ESP8266_GPIO_Init();

  RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

  USART_InitStructure.USART_BaudRate = baudrate;
  USART_InitStructure.USART_WordLength = USART_WordLength_8b;
  USART_InitStructure.USART_StopBits = USART_StopBits_1;
  USART_InitStructure.USART_Parity = USART_Parity_No;
  USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
  USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;

  USART_Init(USART2, &USART_InitStructure);
  USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);
  ESP8266_NVIC_Init();
  USART_Cmd(USART2, ENABLE);
}

void ESP8266_IRQHandler(void)
{
  uint8_t ch;

  if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)
  {
    ch = (uint8_t)USART_ReceiveData(USART2);

    if (espRxLen < (ESP8266_RX_BUFFER_SIZE - 1U))
    {
      espRxBuffer[espRxLen++] = (char)ch;
      espRxBuffer[espRxLen] = '\0';
    }
    else
    {
      espRxLen = 0;
      espRxBuffer[espRxLen] = '\0';
    }
  }
}

void ESP8266_ClearBuffer(void)
{
  NVIC_DisableIRQ(USART2_IRQn);
  espRxLen = 0;
  espRxBuffer[0] = '\0';
  NVIC_EnableIRQ(USART2_IRQn);
}

void ESP8266_SendString(const char *str)
{
  while (*str != '\0')
  {
    USART_SendByte(USART2, (uint8_t)*str++);
  }
}

void ESP8266_SendBytes(const uint8_t *data, uint16_t len)
{
  uint16_t i;

  for (i = 0; i < len; i++)
  {
    USART_SendByte(USART2, data[i]);
  }
}

uint8_t ESP8266_BufferContains(const char *text)
{
  return ESP8266_StrContains((const char *)espRxBuffer, text);
}

void ESP8266_PrintBuffer(void)
{
  USART_SendString(USART1, "ESP8266 response:\r\n");
  USART_SendString(USART1, (const char *)espRxBuffer);
  USART_SendString(USART1, "\r\n");
}

void ESP8266_WaitInputIdle(uint16_t idleMs, uint16_t timeoutMs)
{
  uint16_t lastLen;
  uint16_t stableMs = 0U;

  lastLen = espRxLen;
  while ((timeoutMs != 0U) && (stableMs < idleMs))
  {
    DHT11_DelayMs(1U);
    timeoutMs--;

    if (espRxLen == lastLen)
    {
      stableMs++;
    }
    else
    {
      lastLen = espRxLen;
      stableMs = 0U;
    }
  }
}

uint8_t ESP8266_WaitFor(const char *expect, uint32_t timeoutMs)
{
  while (timeoutMs != 0U)
  {
    if (ESP8266_BufferContains(expect) != 0)
    {
      return 1;
    }

    DHT11_DelayMs(1U);
    timeoutMs--;
  }

  return 0;
}

uint8_t ESP8266_SendCommandWait(const char *cmd, const char *expect, uint32_t timeoutMs)
{
  ESP8266_WaitInputIdle(50U, 500U);
  ESP8266_ClearBuffer();
  ESP8266_SendString(cmd);
  ESP8266_SendString("\r\n");
  return ESP8266_WaitFor(expect, timeoutMs);
}

uint8_t ESP8266_ReadMqttMessage(char *topic, uint16_t topicSize, char *payload, uint16_t payloadSize)
{
  char *rx = (char *)espRxBuffer;
  char *start;
  char *comma;
  char *payloadStart;
  uint16_t pos;
  uint16_t i = 0;
  uint16_t topicLen;
  uint16_t payloadLen;
  uint16_t declaredLen = 0;

  if ((topic == 0) || (payload == 0) || (topicSize == 0U) || (payloadSize == 0U))
  {
    return 0;
  }

  for (pos = 0; pos < espRxLen; pos++)
  {
    uint16_t idx = (uint16_t)(pos + 1U);
    uint32_t remainingLen = 0U;
    uint32_t multiplier = 1U;
    uint8_t encoded;
    uint16_t packetEnd;
    uint16_t rawTopicLen;

    if (((uint8_t)espRxBuffer[pos] & 0xF0U) != 0x30U)
    {
      continue;
    }

    do
    {
      if (idx >= espRxLen)
      {
        return 0;
      }
      encoded = (uint8_t)espRxBuffer[idx++];
      remainingLen += (uint32_t)(encoded & 0x7FU) * multiplier;
      multiplier *= 128U;
    } while ((encoded & 0x80U) != 0U);

    if ((remainingLen < 3U) || (((uint32_t)idx + remainingLen) > espRxLen))
    {
      continue;
    }

    packetEnd = (uint16_t)((uint32_t)idx + remainingLen);
    rawTopicLen = (uint16_t)(((uint16_t)(uint8_t)espRxBuffer[idx] << 8) | (uint16_t)(uint8_t)espRxBuffer[idx + 1U]);
    idx = (uint16_t)(idx + 2U);

    if ((rawTopicLen == 0U) || ((uint16_t)(idx + rawTopicLen) > packetEnd))
    {
      continue;
    }

    if ((espRxBuffer[idx] != '$') && (espRxBuffer[idx] != '/'))
    {
      continue;
    }

    topicLen = rawTopicLen;
    if (topicLen >= topicSize)
    {
      topicLen = (uint16_t)(topicSize - 1U);
    }

    for (i = 0; i < topicLen; i++)
    {
      topic[i] = espRxBuffer[idx + i];
    }
    topic[i] = '\0';

    idx = (uint16_t)(idx + rawTopicLen);
    payloadLen = (uint16_t)(packetEnd - idx);
    if (payloadLen >= payloadSize)
    {
      payloadLen = (uint16_t)(payloadSize - 1U);
    }

    for (i = 0; i < payloadLen; i++)
    {
      payload[i] = espRxBuffer[idx + i];
    }
    payload[i] = '\0';

    ESP8266_ClearBuffer();
    return 1;
  }

  start = rx;
  while (*start != '\0')
  {
    if ((start[0] == '+') && (start[1] == 'E') && (start[2] == 'V') && (start[3] == 'E') &&
        (start[4] == 'N') && (start[5] == 'T') && (start[6] == ':') && (start[7] == 'M') &&
        (start[8] == 'Q') && (start[9] == 'T') && (start[10] == 'T') && (start[11] == '_') &&
        (start[12] == 'S') && (start[13] == 'U') && (start[14] == 'B') && (start[15] == ','))
    {
      start += 16;
      break;
    }

    if ((start[0] == '+') && (start[1] == 'M') && (start[2] == 'Q') && (start[3] == 'T') &&
        (start[4] == 'T') && (start[5] == 'S') && (start[6] == 'U') && (start[7] == 'B') &&
        (start[8] == 'R') && (start[9] == 'E') && (start[10] == 'C') && (start[11] == 'V') &&
        (start[12] == ':'))
    {
      start += 13;
      break;
    }
    start++;
  }

  if (*start == '\0')
  {
    return 0;
  }

  while (*start == ' ')
  {
    start++;
  }

  if ((*start >= '0') && (*start <= '9'))
  {
    while ((*start != '\0') && (*start != ','))
    {
      start++;
    }
    if (*start != ',')
    {
      return 0;
    }
    start++;
  }

  if (*start == '\"')
  {
    start++;
    comma = start;
    while ((*comma != '\0') && (*comma != '\"'))
    {
      comma++;
    }
  }
  else
  {
    comma = start;
    while ((*comma != '\0') && (*comma != ','))
    {
      comma++;
    }
  }

  if ((*comma != ',') && (*comma != '\"'))
  {
    return 0;
  }

  topicLen = (uint16_t)(comma - start);
  if (topicLen >= topicSize)
  {
    topicLen = (uint16_t)(topicSize - 1U);
  }

  for (i = 0; i < topicLen; i++)
  {
    topic[i] = start[i];
  }
  topic[i] = '\0';

  payloadStart = comma + 1;
  if (*(payloadStart - 1) == '\"')
  {
    if (*payloadStart != ',')
    {
      return 0;
    }
    payloadStart++;
  }

  while ((*payloadStart >= '0') && (*payloadStart <= '9'))
  {
    declaredLen = (uint16_t)((declaredLen * 10U) + (uint16_t)(*payloadStart - '0'));
    payloadStart++;
  }

  if (*payloadStart == ',')
  {
    payloadStart++;
  }

  if (declaredLen != 0U)
  {
    payloadLen = declaredLen;
  }
  else
  {
    char *payloadEnd = payloadStart;
    while ((*payloadEnd != '\0') && (*payloadEnd != '\r') && (*payloadEnd != '\n'))
    {
      payloadEnd++;
    }
    payloadLen = (uint16_t)(payloadEnd - payloadStart);
  }

  if (payloadLen >= payloadSize)
  {
    payloadLen = (uint16_t)(payloadSize - 1U);
  }

  for (i = 0; i < payloadLen; i++)
  {
    payload[i] = payloadStart[i];
  }
  payload[i] = '\0';

  ESP8266_ClearBuffer();
  return 1;
}
