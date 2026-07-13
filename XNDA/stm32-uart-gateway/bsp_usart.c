#include "bsp_usart.h"

#define GATEWAY_RX_LINE_SIZE 64

static volatile char uart4Line[GATEWAY_RX_LINE_SIZE];
static volatile uint16_t uart4LineLen = 0;
static volatile uint8_t uart4LineReady = 0;

static uint8_t Gateway_IsNodeLine(const char *line)
{
  return ((line[0] == 'N') &&
          (line[1] == 'o') &&
          (line[2] == 'd') &&
          (line[3] == 'e') &&
          ((line[4] == '1') || (line[4] == '2')) &&
          (line[5] == ' '));
}

static uint8_t Gateway_IsAlarmLine(const char *line)
{
  return ((line[0] == 'A') &&
          (line[1] == 'l') &&
          (line[2] == 'a') &&
          (line[3] == 'r') &&
          (line[4] == 'm'));
}

static void Gateway_PrintNodeLineWithoutUnsupportedFields(const char *line)
{
  while (*line != '\0')
  {
    if ((line[0] == ' ') &&
        (((line[1] == 'C') && (line[2] == ':')) ||
         ((line[1] == 'P') && (line[2] == ':'))))
    {
      break;
    }

    USART_SendByte(USART1, (uint8_t)*line);
    line++;
  }

  USART_SendString(USART1, "\r\n");
}

static void Gateway_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO, ENABLE);

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(GPIOA, &GPIO_InitStructure);

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
  GPIO_Init(GPIOA, &GPIO_InitStructure);

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(GPIOC, &GPIO_InitStructure);

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
  GPIO_Init(GPIOC, &GPIO_InitStructure);
}

static void Gateway_NVIC_Init(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;

  NVIC_InitStructure.NVIC_IRQChannel = UART4_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
}

void Gateway_USART_Init(uint32_t baudrate)
{
  USART_InitTypeDef USART_InitStructure;

  Gateway_GPIO_Init();

  RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART4, ENABLE);

  USART_InitStructure.USART_BaudRate = baudrate;
  USART_InitStructure.USART_WordLength = USART_WordLength_8b;
  USART_InitStructure.USART_StopBits = USART_StopBits_1;
  USART_InitStructure.USART_Parity = USART_Parity_No;
  USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
  USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;

  USART_Init(USART1, &USART_InitStructure);
  USART_Init(UART4, &USART_InitStructure);

  USART_ITConfig(UART4, USART_IT_RXNE, ENABLE);
  Gateway_NVIC_Init();

  USART_Cmd(USART1, ENABLE);
  USART_Cmd(UART4, ENABLE);
}

void USART_SendByte(USART_TypeDef *USARTx, uint8_t data)
{
  USART_SendData(USARTx, data);
  while (USART_GetFlagStatus(USARTx, USART_FLAG_TXE) == RESET)
  {
  }
}

void USART_SendString(USART_TypeDef *USARTx, const char *str)
{
  while (*str != '\0')
  {
    USART_SendByte(USARTx, (uint8_t)*str++);
  }
}

void Gateway_SendAlarmMode(uint8_t alarmEnable)
{
  USART_SendString(UART4, alarmEnable ? "M:1\r\n" : "M:0\r\n");
  USART_SendString(UART4, alarmEnable ? "M:1\r\n" : "M:0\r\n");
  USART_SendString(UART4, alarmEnable ? "M:1\r\n" : "M:0\r\n");
  USART_SendString(USART1, alarmEnable ? "Send Zigbee: M:1\r\n" : "Send Zigbee: M:0\r\n");
}

void Gateway_SendNodeAlarmState(uint8_t nodeId, uint8_t alarmOn)
{
  if (nodeId == 1U)
  {
    USART_SendString(UART4, alarmOn ? "A1:1\r\n" : "A1:0\r\n");
    USART_SendString(UART4, alarmOn ? "A1:1\r\n" : "A1:0\r\n");
    USART_SendString(UART4, alarmOn ? "A1:1\r\n" : "A1:0\r\n");
    USART_SendString(USART1, alarmOn ? "Send Zigbee: A1:1\r\n" : "Send Zigbee: A1:0\r\n");
  }
  else if (nodeId == 2U)
  {
    USART_SendString(UART4, alarmOn ? "A2:1\r\n" : "A2:0\r\n");
    USART_SendString(UART4, alarmOn ? "A2:1\r\n" : "A2:0\r\n");
    USART_SendString(UART4, alarmOn ? "A2:1\r\n" : "A2:0\r\n");
    USART_SendString(USART1, alarmOn ? "Send Zigbee: A2:1\r\n" : "Send Zigbee: A2:0\r\n");
  }
}

void Gateway_SendNodeAlarmEnable(uint8_t nodeId, uint8_t alarmEnable)
{
  if (nodeId == 1U)
  {
    USART_SendString(UART4, alarmEnable ? "E1:1\r\n" : "E1:0\r\n");
    USART_SendString(UART4, alarmEnable ? "E1:1\r\n" : "E1:0\r\n");
    USART_SendString(UART4, alarmEnable ? "E1:1\r\n" : "E1:0\r\n");
    USART_SendString(USART1, alarmEnable ? "Send Zigbee: E1:1\r\n" : "Send Zigbee: E1:0\r\n");
  }
  else if (nodeId == 2U)
  {
    USART_SendString(UART4, alarmEnable ? "E2:1\r\n" : "E2:0\r\n");
    USART_SendString(UART4, alarmEnable ? "E2:1\r\n" : "E2:0\r\n");
    USART_SendString(UART4, alarmEnable ? "E2:1\r\n" : "E2:0\r\n");
    USART_SendString(USART1, alarmEnable ? "Send Zigbee: E2:1\r\n" : "Send Zigbee: E2:0\r\n");
  }
}

uint8_t Gateway_FetchLine(char *buf, uint16_t size)
{
  uint16_t i;

  if ((buf == 0) || (size == 0))
  {
    return 0;
  }

  NVIC_DisableIRQ(UART4_IRQn);
  if (uart4LineReady == 0)
  {
    NVIC_EnableIRQ(UART4_IRQn);
    return 0;
  }

  for (i = 0; (i < uart4LineLen) && (i < (uint16_t)(size - 1)); i++)
  {
    buf[i] = (char)uart4Line[i];
  }
  buf[i] = '\0';

  uart4LineLen = 0;
  uart4LineReady = 0;
  NVIC_EnableIRQ(UART4_IRQn);

  return 1;
}

void Gateway_PrintLine(const char *line)
{
  if (Gateway_IsNodeLine(line) != 0)
  {
    Gateway_PrintNodeLineWithoutUnsupportedFields(line);
  }
  else if (Gateway_IsAlarmLine(line) != 0)
  {
    USART_SendString(USART1, line);
    USART_SendString(USART1, "\r\n");
  }
}

void Gateway_UART4_IRQHandler(void)
{
  uint8_t ch;

  if (USART_GetITStatus(UART4, USART_IT_RXNE) != RESET)
  {
    ch = (uint8_t)USART_ReceiveData(UART4);

    if (ch == '\r')
    {
      return;
    }

    if (ch == '\n')
    {
      if (uart4LineLen > 0)
      {
        uart4LineReady = 1;
      }
      return;
    }

    if ((ch < 0x20) || (ch > 0x7E))
    {
      uart4LineLen = 0;
      return;
    }

    if (uart4LineReady != 0)
    {
      return;
    }

    if (uart4LineLen < (GATEWAY_RX_LINE_SIZE - 1))
    {
      uart4Line[uart4LineLen++] = (char)ch;
    }
    else
    {
      uart4LineReady = 1;
    }
  }
}
