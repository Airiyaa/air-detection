#include "onenet_mqtt.h"
#include "onenet_config.h"
#include "esp8266.h"
#include "bsp_usart.h"
#include "dht11.h"

#define ONENET_CMD_SIZE 256
#define ONENET_JSON_SIZE 512
#define ONENET_PACKET_SIZE 768
#define ONENET_SOCKET_ID 1
#define ONENET_NOINLINE __attribute__((noinline))

static char onenetCmd[ONENET_CMD_SIZE];
static char onenetJson[ONENET_JSON_SIZE];
static uint8_t onenetPacket[ONENET_PACKET_SIZE];
static uint16_t onenetPacketId = 1U;
static uint16_t onenetPostId = 1001U;

static uint16_t OneNET_StrLen(const char *str)
{
  uint16_t len = 0;

  while (str[len] != '\0')
  {
    len++;
  }

  return len;
}

static uint8_t OneNET_StrContains(const char *buf, const char *text)
{
  uint16_t i;
  uint16_t j;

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

ONENET_NOINLINE static void OneNET_Copy(char *dst, const char *src, uint16_t size)
{
  uint16_t i;

  if (size == 0U)
  {
    return;
  }

  for (i = 0; (i < (uint16_t)(size - 1U)) && (src[i] != '\0'); i++)
  {
    dst[i] = src[i];
  }

  dst[i] = '\0';
}

ONENET_NOINLINE static void OneNET_Append(char *dst, const char *src, uint16_t size)
{
  uint16_t len = OneNET_StrLen(dst);
  uint16_t i = 0;

  while ((len < (uint16_t)(size - 1U)) && (src[i] != '\0'))
  {
    dst[len++] = src[i++];
  }

  dst[len] = '\0';
}

ONENET_NOINLINE static void OneNET_AppendInt(char *dst, int32_t value, uint16_t size)
{
  char buf[12];
  uint8_t i = 0;
  uint8_t j;
  uint32_t v;

  if (value < 0)
  {
    OneNET_Append(dst, "-", size);
    v = (uint32_t)(0 - value);
  }
  else
  {
    v = (uint32_t)value;
  }

  do
  {
    buf[i++] = (char)('0' + (v % 10U));
    v /= 10U;
  } while (v != 0U);

  for (j = 0; j < i; j++)
  {
    char one[2];
    one[0] = buf[i - 1U - j];
    one[1] = '\0';
    OneNET_Append(dst, one, size);
  }
}

static void OneNET_PutU16(uint8_t *buf, uint16_t *pos, uint16_t value)
{
  buf[(*pos)++] = (uint8_t)(value >> 8);
  buf[(*pos)++] = (uint8_t)(value & 0xFFU);
}

static void OneNET_PutString(uint8_t *buf, uint16_t *pos, const char *str)
{
  uint16_t i;
  uint16_t len = OneNET_StrLen(str);

  OneNET_PutU16(buf, pos, len);
  for (i = 0; i < len; i++)
  {
    buf[(*pos)++] = (uint8_t)str[i];
  }
}

static uint16_t OneNET_EncodeRemainLength(uint8_t *buf, uint32_t length)
{
  uint16_t pos = 0;

  do
  {
    uint8_t encoded = (uint8_t)(length % 128U);
    length /= 128U;
    if (length > 0U)
    {
      encoded |= 0x80U;
    }
    buf[pos++] = encoded;
  } while (length > 0U);

  return pos;
}

static void OneNET_RecoverSocket(void)
{
  USART_SendString(USART1, "OneNET socket recover\r\n");

  ESP8266_ClearBuffer();
  ESP8266_SendString("\r\n");
  DHT11_DelayMs(300U);
  ESP8266_ClearBuffer();

  ESP8266_SendCommandWait("AT", "OK", 1000U);
  ESP8266_SendCommandWait("AT+SOCKETDEL=1", "OK", 3000U);
  ESP8266_ClearBuffer();
}

static uint8_t OneNET_SocketSendPacket(const uint8_t *packet, uint16_t len)
{
  ESP8266_WaitInputIdle(200U, 1000U);

  OneNET_Copy(onenetCmd, "AT+SOCKETSEND=", sizeof(onenetCmd));
  OneNET_AppendInt(onenetCmd, ONENET_SOCKET_ID, sizeof(onenetCmd));
  OneNET_Append(onenetCmd, ",", sizeof(onenetCmd));
  OneNET_AppendInt(onenetCmd, len, sizeof(onenetCmd));

  if (ESP8266_SendCommandWait(onenetCmd, ">", 5000U) == 0)
  {
    USART_SendString(USART1, "OneNET socket send prompt failed\r\n");
    ESP8266_PrintBuffer();
    OneNET_RecoverSocket();
    return 0;
  }

  ESP8266_ClearBuffer();
  ESP8266_SendBytes(packet, len);

  if (ESP8266_WaitFor("OK", 10000U) == 0)
  {
    USART_SendString(USART1, "OneNET socket send failed\r\n");
    ESP8266_PrintBuffer();
    OneNET_RecoverSocket();
    return 0;
  }

  ESP8266_WaitInputIdle(50U, 500U);
  return 1;
}

static uint16_t OneNET_BuildConnectPacket(uint8_t *packet)
{
  uint8_t rem[4];
  uint16_t remLen;
  uint16_t bodyStart = 5U;
  uint16_t bodyPos = bodyStart;
  uint16_t bodyLen;
  uint16_t headerLen;
  uint16_t i;

  OneNET_PutString(packet, &bodyPos, "MQTT");
  packet[bodyPos++] = 4U;
  packet[bodyPos++] = 0xC2U;
  OneNET_PutU16(packet, &bodyPos, ONENET_KEEPALIVE);
  OneNET_PutString(packet, &bodyPos, ONENET_CLIENT_ID);
  OneNET_PutString(packet, &bodyPos, ONENET_USERNAME);
  OneNET_PutString(packet, &bodyPos, ONENET_PASSWORD);

  bodyLen = (uint16_t)(bodyPos - bodyStart);
  remLen = OneNET_EncodeRemainLength(rem, bodyLen);
  headerLen = (uint16_t)(1U + remLen);

  for (i = 0; i < bodyLen; i++)
  {
    packet[headerLen + i] = packet[bodyStart + i];
  }

  packet[0] = 0x10U;
  for (i = 0; i < remLen; i++)
  {
    packet[1U + i] = rem[i];
  }

  return (uint16_t)(headerLen + bodyLen);
}

static uint16_t OneNET_BuildSubscribePacket(uint8_t *packet, const char *topic)
{
  uint8_t rem[4];
  uint16_t remLen;
  uint16_t bodyStart = 5U;
  uint16_t bodyPos = bodyStart;
  uint16_t bodyLen;
  uint16_t headerLen;
  uint16_t i;

  OneNET_PutU16(packet, &bodyPos, onenetPacketId++);
  OneNET_PutString(packet, &bodyPos, topic);
  packet[bodyPos++] = 0U;

  bodyLen = (uint16_t)(bodyPos - bodyStart);
  remLen = OneNET_EncodeRemainLength(rem, bodyLen);
  headerLen = (uint16_t)(1U + remLen);

  for (i = 0; i < bodyLen; i++)
  {
    packet[headerLen + i] = packet[bodyStart + i];
  }

  packet[0] = 0x82U;
  for (i = 0; i < remLen; i++)
  {
    packet[1U + i] = rem[i];
  }

  return (uint16_t)(headerLen + bodyLen);
}

static uint16_t OneNET_BuildPublishPacket(uint8_t *packet, const char *topic, const char *payload)
{
  uint8_t rem[4];
  uint16_t remLen;
  uint16_t bodyStart = 5U;
  uint16_t bodyPos = bodyStart;
  uint16_t bodyLen;
  uint16_t headerLen;
  uint16_t i;

  OneNET_PutString(packet, &bodyPos, topic);
  for (i = 0; payload[i] != '\0'; i++)
  {
    packet[bodyPos++] = (uint8_t)payload[i];
  }

  bodyLen = (uint16_t)(bodyPos - bodyStart);
  remLen = OneNET_EncodeRemainLength(rem, bodyLen);
  headerLen = (uint16_t)(1U + remLen);

  for (i = 0; i < bodyLen; i++)
  {
    packet[headerLen + i] = packet[bodyStart + i];
  }

  packet[0] = 0x30U;
  for (i = 0; i < remLen; i++)
  {
    packet[1U + i] = rem[i];
  }

  return (uint16_t)(headerLen + bodyLen);
}

static uint8_t OneNET_MqttRawPublish(const char *topic, const char *payload)
{
  uint16_t len = OneNET_BuildPublishPacket(onenetPacket, topic, payload);
  return OneNET_SocketSendPacket(onenetPacket, len);
}

static void OneNET_BuildAlarmEnableJson(uint8_t alarmEnable1, uint8_t alarmEnable2)
{
  OneNET_Copy(onenetJson, "{\"id\":\"", sizeof(onenetJson));
  OneNET_AppendInt(onenetJson, onenetPostId++, sizeof(onenetJson));
  OneNET_Append(onenetJson, "\",\"version\":\"1.0\",\"params\":{", sizeof(onenetJson));
  OneNET_Append(onenetJson, "\"alarm_enable_1\":{\"value\":", sizeof(onenetJson));
  OneNET_Append(onenetJson, alarmEnable1 ? "true" : "false", sizeof(onenetJson));
  OneNET_Append(onenetJson, "},\"alarm_enable_2\":{\"value\":", sizeof(onenetJson));
  OneNET_Append(onenetJson, alarmEnable2 ? "true" : "false", sizeof(onenetJson));
  OneNET_Append(onenetJson, "}}}", sizeof(onenetJson));
}

static void OneNET_BuildPostJson(const OneNET_PropertyData *data)
{
  OneNET_Copy(onenetJson, "{\"id\":\"", sizeof(onenetJson));
  OneNET_AppendInt(onenetJson, onenetPostId++, sizeof(onenetJson));
  OneNET_Append(onenetJson, "\",\"version\":\"1.0\",\"params\":{", sizeof(onenetJson));

  OneNET_Append(onenetJson, "\"temperature_1\":{\"value\":", sizeof(onenetJson));
  OneNET_AppendInt(onenetJson, data->temperature1, sizeof(onenetJson));
  OneNET_Append(onenetJson, "},\"humidity_1\":{\"value\":", sizeof(onenetJson));
  OneNET_AppendInt(onenetJson, data->humidity1, sizeof(onenetJson));
  OneNET_Append(onenetJson, "},\"alarm_1\":{\"value\":", sizeof(onenetJson));
  OneNET_Append(onenetJson, data->alarm1 ? "true" : "false", sizeof(onenetJson));
  OneNET_Append(onenetJson, "},\"alarm_enable_1\":{\"value\":", sizeof(onenetJson));
  OneNET_Append(onenetJson, data->alarmEnable1 ? "true" : "false", sizeof(onenetJson));

  OneNET_Append(onenetJson, "},\"temperature_2\":{\"value\":", sizeof(onenetJson));
  OneNET_AppendInt(onenetJson, data->temperature2, sizeof(onenetJson));
  OneNET_Append(onenetJson, "},\"humidity_2\":{\"value\":", sizeof(onenetJson));
  OneNET_AppendInt(onenetJson, data->humidity2, sizeof(onenetJson));
  OneNET_Append(onenetJson, "},\"alarm_2\":{\"value\":", sizeof(onenetJson));
  OneNET_Append(onenetJson, data->alarm2 ? "true" : "false", sizeof(onenetJson));
  OneNET_Append(onenetJson, "},\"alarm_enable_2\":{\"value\":", sizeof(onenetJson));
  OneNET_Append(onenetJson, data->alarmEnable2 ? "true" : "false", sizeof(onenetJson));

  OneNET_Append(onenetJson, "},\"temp_limit\":{\"value\":", sizeof(onenetJson));
  OneNET_AppendInt(onenetJson, data->tempLimit, sizeof(onenetJson));
  OneNET_Append(onenetJson, "},\"humi_limit\":{\"value\":", sizeof(onenetJson));
  OneNET_AppendInt(onenetJson, data->humiLimit, sizeof(onenetJson));
  OneNET_Append(onenetJson, "},\"alarm_enable\":{\"value\":", sizeof(onenetJson));
  OneNET_Append(onenetJson, data->alarmEnable ? "true" : "false", sizeof(onenetJson));
  OneNET_Append(onenetJson, "}}}", sizeof(onenetJson));
}

static const char *OneNET_FindJsonValue(const char *json, const char *key)
{
  const char *p = json;

  while (*p != '\0')
  {
    if (*p == '\"')
    {
      const char *k = key;
      const char *t = p + 1;

      while ((*k != '\0') && (*t == *k))
      {
        k++;
        t++;
      }

      if ((*k == '\0') && (*t == '\"'))
      {
        t++;
        while ((*t != '\0') && (*t != ':'))
        {
          t++;
        }

        if (*t == ':')
        {
          return t + 1;
        }
      }
    }

    p++;
  }

  return 0;
}

static uint8_t OneNET_ReadJsonInt(const char *json, const char *key, int32_t *value)
{
  const char *p = OneNET_FindJsonValue(json, key);
  int32_t result = 0;
  int8_t sign = 1;

  if (p == 0)
  {
    return 0U;
  }

  while ((*p != '\0') && ((*p < '0') || (*p > '9')) && (*p != '-'))
  {
    p++;
  }

  if (*p == '-')
  {
    sign = -1;
    p++;
  }

  if ((*p < '0') || (*p > '9'))
  {
    return 0;
  }

  while ((*p >= '0') && (*p <= '9'))
  {
    result = (result * 10) + (int32_t)(*p - '0');
    p++;
  }

  *value = result * sign;
  return 1;
}

static uint8_t OneNET_ReadJsonBool(const char *json, const char *key, uint8_t *value)
{
  const char *p = OneNET_FindJsonValue(json, key);

  if (p == 0)
  {
    return 0U;
  }

  while ((*p == ' ') || (*p == '\t') || (*p == '\"'))
  {
    p++;
  }

  if ((p[0] == 't') && (p[1] == 'r') && (p[2] == 'u') && (p[3] == 'e'))
  {
    *value = 1U;
    return 1U;
  }

  if ((p[0] == 'f') && (p[1] == 'a') && (p[2] == 'l') && (p[3] == 's') && (p[4] == 'e'))
  {
    *value = 0U;
    return 1U;
  }

  return 0U;
}

static void OneNET_ReadJsonId(const char *json, char *id, uint16_t size)
{
  const char *p = json;
  uint16_t i = 0;

  OneNET_Copy(id, "0", size);

  while (*p != '\0')
  {
    if ((p[0] == '\"') && (p[1] == 'i') && (p[2] == 'd') && (p[3] == '\"'))
    {
      p += 4;
      while ((*p != '\0') && (*p != ':'))
      {
        p++;
      }
      if (*p == ':')
      {
        p++;
      }
      while ((*p != '\0') && ((*p == ' ') || (*p == '\"')))
      {
        p++;
      }
      while ((*p != '\0') && (*p != '\"') && (*p != ',') && (i < (uint16_t)(size - 1U)))
      {
        id[i++] = *p++;
      }
      id[i] = '\0';
      return;
    }

    p++;
  }
}

uint8_t OneNET_ReplySetSuccess(const char *id)
{
  OneNET_Copy(onenetJson, "{\"id\":\"", sizeof(onenetJson));
  OneNET_Append(onenetJson, id, sizeof(onenetJson));
  OneNET_Append(onenetJson, "\",\"code\":200,\"msg\":\"success\"}", sizeof(onenetJson));

  return OneNET_MqttRawPublish(ONENET_TOPIC_SET_REPLY, onenetJson);
}

static uint8_t OneNET_WaitAtReady(void)
{
  uint8_t tryCount;

  for (tryCount = 0U; tryCount < 5U; tryCount++)
  {
    ESP8266_SendString("\r\n");
    ESP8266_WaitInputIdle(200U, 2000U);
    ESP8266_ClearBuffer();

    USART_SendString(USART1, "AI-WB2 AT test\r\n");
    if (ESP8266_SendCommandWait("AT", "OK", 2000U) != 0)
    {
      return 1U;
    }

    USART_SendString(USART1, "AI-WB2 AT busy retry\r\n");
    ESP8266_PrintBuffer();
    DHT11_DelayMs(1000U);
  }

  USART_SendString(USART1, "AI-WB2 AT failed\r\n");
  return 0U;
}

uint8_t OneNET_ConnectWifi(void)
{
  uint8_t joinTry;
  uint8_t modeTry;

  ESP8266_Init(115200);
  DHT11_DelayMs(1000U);

  if (OneNET_WaitAtReady() == 0U)
  {
    return 0U;
  }

  if (ESP8266_SendCommandWait("ATE0", "OK", 2000U) == 0)
  {
    USART_SendString(USART1, "AI-WB2 ATE0 skipped\r\n");
  }

  USART_SendString(USART1, "AI-WB2 firmware info\r\n");
  ESP8266_SendCommandWait("AT+GMR", "OK", 3000U);
  ESP8266_PrintBuffer();

  USART_SendString(USART1, "AI-WB2 scan WiFi skipped\r\n");

  USART_SendString(USART1, "AI-WB2 set station mode\r\n");
  for (modeTry = 0U; modeTry < 3U; modeTry++)
  {
    if (ESP8266_SendCommandWait("AT+WMODE=1,1", "OK", 5000U) != 0)
    {
      break;
    }

    USART_SendString(USART1, "AI-WB2 WMODE retry\r\n");
    ESP8266_PrintBuffer();
    DHT11_DelayMs(1000U);
  }

  if (modeTry >= 3U)
  {
    USART_SendString(USART1, "AI-WB2 WMODE failed\r\n");
    ESP8266_PrintBuffer();
    return 0;
  }

  ESP8266_SendCommandWait("AT+WDISCONNECT", "OK", 3000U);

  OneNET_Copy(onenetCmd, "AT+WJAP=", sizeof(onenetCmd));
  OneNET_Append(onenetCmd, WIFI_SSID, sizeof(onenetCmd));
  OneNET_Append(onenetCmd, ",", sizeof(onenetCmd));
  OneNET_Append(onenetCmd, WIFI_PASSWORD, sizeof(onenetCmd));

  USART_SendString(USART1, "AI-WB2 connect WiFi\r\n");
  for (joinTry = 0U; joinTry < 3U; joinTry++)
  {
    if (ESP8266_SendCommandWait(onenetCmd, "+EVENT:WIFI_GOT_IP", 60000U) != 0)
    {
      break;
    }

    if (ESP8266_BufferContains("+EVENT:WIFI_CONNECT") != 0)
    {
      if (ESP8266_WaitFor("+EVENT:WIFI_GOT_IP", 20000U) != 0)
      {
        break;
      }
    }

    USART_SendString(USART1, "AI-WB2 WJAP retry\r\n");
    ESP8266_PrintBuffer();
    DHT11_DelayMs(2000U);
  }

  if (joinTry >= 3U)
  {
    USART_SendString(USART1, "AI-WB2 WJAP failed\r\n");
    return 0;
  }

  USART_SendString(USART1, "AI-WB2 get IP\r\n");
  if (ESP8266_SendCommandWait("AT+WJAP?", "+WJAP:3", 5000U) == 0)
  {
    USART_SendString(USART1, "AI-WB2 WJAP query skipped\r\n");
    ESP8266_PrintBuffer();
  }
  ESP8266_ClearBuffer();

  return 1;
}

uint8_t OneNET_ConnectMqtt(void)
{
  uint16_t len;

  USART_SendString(USART1, "OneNET MQTT config\r\n");

  ESP8266_SendCommandWait("AT+SOCKETDEL=1", "OK", 3000U);
  ESP8266_SendCommandWait("AT+SOCKETRECVCFG=1", "OK", 3000U);

  OneNET_Copy(onenetCmd, "AT+SOCKET=4,", sizeof(onenetCmd));
  OneNET_Append(onenetCmd, ONENET_SERVER, sizeof(onenetCmd));
  OneNET_Append(onenetCmd, ",", sizeof(onenetCmd));
  OneNET_AppendInt(onenetCmd, ONENET_PORT, sizeof(onenetCmd));
  OneNET_Append(onenetCmd, ",0,1", sizeof(onenetCmd));

  USART_SendString(USART1, "OneNET TCP connect\r\n");
  if (ESP8266_SendCommandWait(onenetCmd, "connect success", 30000U) == 0)
  {
    USART_SendString(USART1, "OneNET TCP connect failed\r\n");
    ESP8266_PrintBuffer();
    OneNET_RecoverSocket();
    return 0;
  }

  len = OneNET_BuildConnectPacket(onenetPacket);

  USART_SendString(USART1, "OneNET MQTT connect\r\n");
  if (OneNET_SocketSendPacket(onenetPacket, len) == 0)
  {
    return 0;
  }

  if (ESP8266_WaitFor("+EVENT:SocketDown", 10000U) == 0)
  {
    USART_SendString(USART1, "OneNET MQTT CONNACK timeout\r\n");
    ESP8266_PrintBuffer();
    OneNET_RecoverSocket();
    return 0;
  }

  ESP8266_ClearBuffer();
  USART_SendString(USART1, "MQTT CONNECTED\r\n");

  return 1;
}

uint8_t OneNET_Subscribe(void)
{
  uint16_t len;

  len = OneNET_BuildSubscribePacket(onenetPacket, ONENET_TOPIC_POST_REPLY);
  if (OneNET_SocketSendPacket(onenetPacket, len) == 0)
  {
    return 0;
  }

  ESP8266_WaitFor("+EVENT:SocketDown", 5000U);
  ESP8266_ClearBuffer();

  len = OneNET_BuildSubscribePacket(onenetPacket, ONENET_TOPIC_SET);
  if (OneNET_SocketSendPacket(onenetPacket, len) == 0)
  {
    return 0;
  }

  ESP8266_WaitFor("+EVENT:SocketDown", 5000U);
  ESP8266_ClearBuffer();
  USART_SendString(USART1, "SUB PROPERTY SET OK\r\n");

  return 1;
}

uint8_t OneNET_PostAlarmEnables(uint8_t alarmEnable1, uint8_t alarmEnable2)
{
  OneNET_BuildAlarmEnableJson(alarmEnable1, alarmEnable2);
  return OneNET_MqttRawPublish(ONENET_TOPIC_POST, onenetJson);
}

uint8_t OneNET_PostProperties(const OneNET_PropertyData *data)
{
  OneNET_BuildPostJson(data);
  return OneNET_MqttRawPublish(ONENET_TOPIC_POST, onenetJson);
}

static void OneNET_PrintSetBool(const char *name, uint8_t value)
{
  USART_SendString(USART1, "SET ");
  USART_SendString(USART1, name);
  USART_SendString(USART1, "=");
  USART_SendString(USART1, value ? "1" : "0");
  USART_SendString(USART1, "\r\n");
}

uint8_t OneNET_ProcessSetMessage(const char *payload, OneNET_PropertyData *data, char *replyId, uint16_t replyIdSize)
{
  int32_t value;
  uint8_t boolValue;
  uint8_t handled = 0U;

  if ((payload == 0) || (data == 0) || (replyId == 0))
  {
    return 0U;
  }

  if ((OneNET_StrContains(payload, "temp_limit") == 0) &&
      (OneNET_StrContains(payload, "humi_limit") == 0) &&
      (OneNET_StrContains(payload, "alarm_enable") == 0) &&
      (OneNET_StrContains(payload, "alarm_enable_1") == 0) &&
      (OneNET_StrContains(payload, "alarm_enable_2") == 0))
  {
    return 0U;
  }

  if (OneNET_ReadJsonInt(payload, "temp_limit", &value) != 0)
  {
    g_temp_limit = value;
    data->tempLimit = value;
    handled = 1U;
  }

  if (OneNET_ReadJsonInt(payload, "humi_limit", &value) != 0)
  {
    g_humi_limit = value;
    data->humiLimit = value;
    handled = 1U;
  }

  if (OneNET_ReadJsonBool(payload, "alarm_enable", &boolValue) != 0)
  {
    g_alarm_enable = boolValue;
    data->alarmEnable = boolValue;
    OneNET_PrintSetBool("alarm_enable", boolValue);
    handled = 1U;
  }

  if (OneNET_ReadJsonBool(payload, "alarm_enable_1", &boolValue) != 0)
  {
    g_alarm_enable_1 = boolValue;
    data->alarmEnable1 = boolValue;
    OneNET_PrintSetBool("alarm_enable_1", boolValue);
    handled = 1U;
  }

  if (OneNET_ReadJsonBool(payload, "alarm_enable_2", &boolValue) != 0)
  {
    g_alarm_enable_2 = boolValue;
    data->alarmEnable2 = boolValue;
    OneNET_PrintSetBool("alarm_enable_2", boolValue);
    handled = 1U;
  }

  if (handled == 0U)
  {
    return 0U;
  }

  OneNET_ReadJsonId(payload, replyId, replyIdSize);
  return 1U;
}
