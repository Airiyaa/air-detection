#include "stm32f10x.h"
#include "bsp_usart.h"
#include "dht11.h"
#include "esp8266.h"
#include "onenet_config.h"
#include "onenet_mqtt.h"

#define GATEWAY_LINE_SIZE 80
#define MQTT_TOPIC_SIZE 128
#define MQTT_PAYLOAD_SIZE 256
#define ALARM_RESEND_TICKS 200U

uint8_t g_alarm_enable = 1U;
uint8_t g_alarm_enable_1 = 1U;
uint8_t g_alarm_enable_2 = 1U;
int32_t g_temp_limit = 30;
int32_t g_humi_limit = 70;

static OneNET_PropertyData sensorData =
{
  26,
  60,
  0,
  1,
  28,
  65,
  0,
  1,
  30,
  70,
  1
};

static uint8_t zigbeeAlarmState = 0xFFU;
static uint8_t zigbeeAlarmModeState = 0xFFU;

static uint8_t StringContains(const char *text, const char *pattern)
{
  uint16_t i;
  uint16_t j;

  for (i = 0; text[i] != '\0'; i++)
  {
    for (j = 0; pattern[j] != '\0'; j++)
    {
      if (text[i + j] != pattern[j])
      {
        break;
      }
    }

    if (pattern[j] == '\0')
    {
      return 1;
    }
  }

  return 0;
}

static uint8_t ReadLineValue(const char *line, const char *tag, int32_t *value)
{
  int32_t result = 0;

  while (*line != '\0')
  {
    if ((line[0] == tag[0]) && (line[1] == tag[1]))
    {
      line += 2;
      if ((*line < '0') || (*line > '9'))
      {
        return 0;
      }

      while ((*line >= '0') && (*line <= '9'))
      {
        result = (result * 10) + (int32_t)(*line - '0');
        line++;
      }

      *value = result;
      return 1;
    }

    line++;
  }

  return 0;
}

static void PrintInt32(int32_t value)
{
  char buf[12];
  uint8_t i = 0U;
  uint8_t j;
  uint32_t v;

  if (value < 0)
  {
    USART_SendString(USART1, "-");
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

  for (j = 0U; j < i; j++)
  {
    USART_SendByte(USART1, (uint8_t)buf[i - 1U - j]);
  }
}

static uint8_t IsSensorAlarmActive(int32_t temperature, int32_t humidity)
{
  return (uint8_t)((g_alarm_enable != 0U) &&
                  ((temperature >= g_temp_limit) || (humidity >= g_humi_limit)));
}

static void SyncSensorDataFromGlobals(void)
{
  sensorData.tempLimit = g_temp_limit;
  sensorData.humiLimit = g_humi_limit;
  sensorData.alarmEnable = g_alarm_enable;
  sensorData.alarmEnable1 = g_alarm_enable_1;
  sensorData.alarmEnable2 = g_alarm_enable_2;
}

static void RefreshSensorAlarms(void)
{
  SyncSensorDataFromGlobals();
  sensorData.alarm1 = (uint8_t)((g_alarm_enable_1 != 0U) &&
                                (IsSensorAlarmActive(sensorData.temperature1, sensorData.humidity1) != 0U));
  sensorData.alarm2 = (uint8_t)((g_alarm_enable_2 != 0U) &&
                                (IsSensorAlarmActive(sensorData.temperature2, sensorData.humidity2) != 0U));
}

static void SyncAlarmToZigbee(uint8_t forceSend)
{
  uint8_t alarmMask = 0U;
  uint8_t alarmMode = (uint8_t)(sensorData.alarmEnable != 0U);

  if (sensorData.alarm1 != 0U)
  {
    alarmMask |= 0x01U;
  }

  if (sensorData.alarm2 != 0U)
  {
    alarmMask |= 0x02U;
  }

  if ((forceSend != 0U) || (alarmMode != zigbeeAlarmModeState))
  {
    zigbeeAlarmModeState = alarmMode;
    Gateway_SendAlarmMode(alarmMode);
    USART_SendString(USART1, "Zigbee mode:");
    USART_SendString(USART1, alarmMode ? "ALARM" : "SILENT");
    USART_SendString(USART1, "\r\n");
  }

  if ((forceSend != 0U) || (alarmMask != zigbeeAlarmState))
  {
    zigbeeAlarmState = alarmMask;
    Gateway_SendNodeAlarmState(1U, sensorData.alarm1);
    Gateway_SendNodeAlarmState(2U, sensorData.alarm2);
    USART_SendString(USART1, "Zigbee alarm N1:");
    USART_SendString(USART1, sensorData.alarm1 ? "ON" : "OFF");
    USART_SendString(USART1, " N2:");
    USART_SendString(USART1, sensorData.alarm2 ? "ON" : "OFF");
    USART_SendString(USART1, "\r\n");
  }
}

static void SyncAlarmEnableToZigbee(uint8_t forceSend)
{
  static uint8_t node1EnableState = 0xFFU;
  static uint8_t node2EnableState = 0xFFU;

  if ((forceSend != 0U) || (node1EnableState != g_alarm_enable_1))
  {
    node1EnableState = g_alarm_enable_1;
    Gateway_SendNodeAlarmEnable(1U, g_alarm_enable_1);
  }

  if ((forceSend != 0U) || (node2EnableState != g_alarm_enable_2))
  {
    node2EnableState = g_alarm_enable_2;
    Gateway_SendNodeAlarmEnable(2U, g_alarm_enable_2);
  }
}

static void PrintAlarmConfig(void)
{
  USART_SendString(USART1, "Alarm cfg Tlim:");
  PrintInt32(sensorData.tempLimit);
  USART_SendString(USART1, " Hlim:");
  PrintInt32(sensorData.humiLimit);
  USART_SendString(USART1, " Enable:");
  USART_SendString(USART1, sensorData.alarmEnable ? "true" : "false");
  USART_SendString(USART1, " E1:");
  USART_SendString(USART1, sensorData.alarmEnable1 ? "true" : "false");
  USART_SendString(USART1, " E2:");
  USART_SendString(USART1, sensorData.alarmEnable2 ? "true" : "false");
  USART_SendString(USART1, " A1:");
  USART_SendString(USART1, sensorData.alarm1 ? "true" : "false");
  USART_SendString(USART1, " A2:");
  USART_SendString(USART1, sensorData.alarm2 ? "true" : "false");
  USART_SendString(USART1, "\r\n");
}

static void PrintReportAlarmEnables(void)
{
  USART_SendString(USART1, "REPORT alarm_enable_1=");
  USART_SendString(USART1, g_alarm_enable_1 ? "1" : "0");
  USART_SendString(USART1, " alarm_enable_2=");
  USART_SendString(USART1, g_alarm_enable_2 ? "1" : "0");
  USART_SendString(USART1, "\r\n");
}

static void PrintSetReplyOk(const char *id)
{
  USART_SendString(USART1, "SET REPLY ID=");
  USART_SendString(USART1, id);
  USART_SendString(USART1, " CODE=200\r\n");
}

static void PrintNodeAlarmDebug(void)
{
  USART_SendString(USART1, "NODE1 ENABLE=");
  USART_SendString(USART1, g_alarm_enable_1 ? "1" : "0");
  USART_SendString(USART1, " ALARM=");
  USART_SendString(USART1, sensorData.alarm1 ? "1" : "0");
  USART_SendString(USART1, "\r\n");
  USART_SendString(USART1, "NODE2 ENABLE=");
  USART_SendString(USART1, g_alarm_enable_2 ? "1" : "0");
  USART_SendString(USART1, " ALARM=");
  USART_SendString(USART1, sensorData.alarm2 ? "1" : "0");
  USART_SendString(USART1, "\r\n");
}

static uint8_t ReportAlarmEnables(void)
{
  if (OneNET_PostAlarmEnables(g_alarm_enable_1, g_alarm_enable_2) != 0)
  {
    PrintReportAlarmEnables();
    return 1U;
  }

  USART_SendString(USART1, "OneNET alarm_enable post failed\r\n");
  return 0U;
}

static uint8_t ReportAllProperties(void)
{
  RefreshSensorAlarms();
  if (OneNET_PostProperties(&sensorData) != 0)
  {
    PrintReportAlarmEnables();
    USART_SendString(USART1, "OneNET post OK\r\n");
    return 1U;
  }

  USART_SendString(USART1, "OneNET post failed\r\n");
  return 0U;
}

static uint8_t UpdateSensorDataFromLine(const char *line)
{
  int32_t temperature;
  int32_t humidity;
  int32_t enable;
  uint8_t hasTemperature;
  uint8_t hasHumidity;
  uint8_t hasEnable;
  uint8_t enableChanged = 0U;

  if ((StringContains(line, "Node1") == 0) &&
      (StringContains(line, "Node2") == 0))
  {
    return 0U;
  }

  hasTemperature = ReadLineValue(line, "T:", &temperature);
  hasHumidity = ReadLineValue(line, "H:", &humidity);
  hasEnable = ReadLineValue(line, "E:", &enable);

  if (StringContains(line, "Node1") != 0)
  {
    if ((hasTemperature != 0U) && (hasHumidity != 0U))
    {
      sensorData.temperature1 = temperature;
      sensorData.humidity1 = humidity;
    }

    if (hasEnable != 0U)
    {
      enable = (enable != 0) ? 1 : 0;
      if (g_alarm_enable_1 != (uint8_t)enable)
      {
        enableChanged = 1U;
      }
      g_alarm_enable_1 = (uint8_t)enable;
    }
  }
  else if (StringContains(line, "Node2") != 0)
  {
    if ((hasTemperature != 0U) && (hasHumidity != 0U))
    {
      sensorData.temperature2 = temperature;
      sensorData.humidity2 = humidity;
    }

    if (hasEnable != 0U)
    {
      enable = (enable != 0) ? 1 : 0;
      if (g_alarm_enable_2 != (uint8_t)enable)
      {
        enableChanged = 1U;
      }
      g_alarm_enable_2 = (uint8_t)enable;
    }
  }

  RefreshSensorAlarms();
  SyncAlarmToZigbee(0U);
  return enableChanged;
}

static uint8_t OneNET_Start(void)
{
  if (OneNET_ConnectWifi() == 0)
  {
    USART_SendString(USART1, "AI-WB2 WiFi failed\r\n");
    return 0;
  }

  USART_SendString(USART1, "AI-WB2 WiFi OK\r\n");

  if (OneNET_ConnectMqtt() == 0)
  {
    USART_SendString(USART1, "OneNET MQTT failed\r\n");
    return 0;
  }

  USART_SendString(USART1, "OneNET MQTT OK\r\n");

  if (OneNET_Subscribe() == 0)
  {
    USART_SendString(USART1, "OneNET subscribe failed\r\n");
    return 0;
  }

  USART_SendString(USART1, "OneNET subscribe OK\r\n");
  return 1;
}

int main(void)
{
  char line[GATEWAY_LINE_SIZE];
  char topic[MQTT_TOPIC_SIZE];
  char payload[MQTT_PAYLOAD_SIZE];
  char setReplyId[16];
  uint16_t uploadTick = 0;
  uint16_t reconnectTick = 0;
  uint16_t alarmResendTick = 0;
  uint8_t bootPrint;
  uint8_t onenetReady;

  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
  Gateway_USART_Init(115200);

  for (bootPrint = 0U; bootPrint < 5U; bootPrint++)
  {
    USART_SendString(USART1, "STM32 Zigbee Gateway Ready\r\n");
    DHT11_DelayMs(300U);
  }

  onenetReady = OneNET_Start();
  RefreshSensorAlarms();
  SyncAlarmEnableToZigbee(1U);
  SyncAlarmToZigbee(1U);
  if (onenetReady != 0U)
  {
    if (ReportAlarmEnables() == 0U)
    {
      onenetReady = 0U;
    }
  }

  while (1)
  {
    if (Gateway_FetchLine(line, sizeof(line)) != 0)
    {
      Gateway_PrintLine(line);
      if (UpdateSensorDataFromLine(line) != 0U)
      {
        PrintReportAlarmEnables();
        PrintNodeAlarmDebug();
        if ((onenetReady != 0U) && (ReportAllProperties() == 0U))
        {
          onenetReady = 0U;
        }
      }
    }

    if (ESP8266_ReadMqttMessage(topic, sizeof(topic), payload, sizeof(payload)) != 0)
    {
      if (StringContains(topic, ONENET_TOPIC_SET) != 0)
      {
        if (OneNET_ProcessSetMessage(payload, &sensorData, setReplyId, sizeof(setReplyId)) != 0)
        {
          RefreshSensorAlarms();
          SyncAlarmEnableToZigbee(1U);
          SyncAlarmToZigbee(1U);
          PrintAlarmConfig();
          PrintNodeAlarmDebug();
          if (OneNET_ReplySetSuccess(setReplyId) != 0)
          {
            PrintSetReplyOk(setReplyId);
          }
          else
          {
            USART_SendString(USART1, "OneNET set_reply failed\r\n");
            onenetReady = 0U;
          }

          if (ReportAllProperties() == 0U)
          {
            onenetReady = 0U;
          }
        }
      }
      else if (StringContains(topic, ONENET_TOPIC_POST_REPLY) != 0)
      {
        USART_SendString(USART1, "OneNET post reply: ");
        USART_SendString(USART1, payload);
        USART_SendString(USART1, "\r\n");
      }
    }

    if (onenetReady != 0U)
    {
      alarmResendTick++;
      if (alarmResendTick >= ALARM_RESEND_TICKS)
      {
        alarmResendTick = 0;
        RefreshSensorAlarms();
        if ((sensorData.alarm1 != 0U) || (sensorData.alarm2 != 0U))
        {
          SyncAlarmToZigbee(1U);
        }
      }

      uploadTick++;
      if (uploadTick >= 500U)
      {
        uploadTick = 0;
        if (ReportAllProperties() == 0U)
        {
          onenetReady = 0U;
        }
      }
    }
    else
    {
      reconnectTick++;
      if (reconnectTick >= 500U)
      {
        reconnectTick = 0;
        onenetReady = OneNET_Start();
        if (onenetReady != 0U)
        {
          uploadTick = 0;
          RefreshSensorAlarms();
          SyncAlarmEnableToZigbee(1U);
          SyncAlarmToZigbee(1U);
          if (ReportAlarmEnables() == 0U)
          {
            onenetReady = 0U;
          }
        }
      }
    }

    DHT11_DelayMs(10U);
  }
}
