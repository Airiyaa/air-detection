#ifndef __ONENET_MQTT_H
#define __ONENET_MQTT_H

#include "stm32f10x.h"

typedef struct
{
  int32_t temperature1;
  int32_t humidity1;
  uint8_t alarm1;
  uint8_t alarmEnable1;
  int32_t temperature2;
  int32_t humidity2;
  uint8_t alarm2;
  uint8_t alarmEnable2;
  int32_t tempLimit;
  int32_t humiLimit;
  uint8_t alarmEnable;
} OneNET_PropertyData;

extern uint8_t g_alarm_enable;
extern uint8_t g_alarm_enable_1;
extern uint8_t g_alarm_enable_2;
extern int32_t g_temp_limit;
extern int32_t g_humi_limit;

uint8_t OneNET_ConnectWifi(void);
uint8_t OneNET_ConnectMqtt(void);
uint8_t OneNET_Subscribe(void);
uint8_t OneNET_PostAlarmEnables(uint8_t alarmEnable1, uint8_t alarmEnable2);
uint8_t OneNET_PostProperties(const OneNET_PropertyData *data);
uint8_t OneNET_ProcessSetMessage(const char *payload, OneNET_PropertyData *data, char *replyId, uint16_t replyIdSize);
uint8_t OneNET_ReplySetSuccess(const char *id);

#endif
