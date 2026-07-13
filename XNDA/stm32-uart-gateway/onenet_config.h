#ifndef __ONENET_CONFIG_H
#define __ONENET_CONFIG_H

#define WIFI_SSID      "XNDA"
#define WIFI_PASSWORD  "12345678"

#define ONENET_SERVER       "lwQGJU9c70.mqtts.acc.cmcconenet.cn"
#define ONENET_PORT         1883
#define ONENET_CLIENT_ID    "Test222"
#define ONENET_USERNAME     "lwQGJU9c70"
#define ONENET_PASSWORD     "version=2018-10-31&res=products%2FlwQGJU9c70%2Fdevices%2FTest222&et=4102415999&method=md5&sign=2rXeu8O%2BQJa254RGmhHaWw%3D%3D"
#define ONENET_KEEPALIVE    60

#define ONENET_TOPIC_POST        "$sys/lwQGJU9c70/Test222/thing/property/post"
#define ONENET_TOPIC_POST_REPLY  "$sys/lwQGJU9c70/Test222/thing/property/post/reply"
#define ONENET_TOPIC_SET         "$sys/lwQGJU9c70/Test222/thing/property/set"
#define ONENET_TOPIC_SET_REPLY   "$sys/lwQGJU9c70/Test222/thing/property/set_reply"

#endif
