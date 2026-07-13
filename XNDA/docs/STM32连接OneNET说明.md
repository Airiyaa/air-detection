# STM32 连接 OneNET 开发说明

## 1. 本次新增内容

在现有 STM32F103 网关工程中增加 AI-WB2-01S WiFi 模块和 OneNET MQTT 功能，不修改 CC2530 程序，也不重新开发 ZigBee 通信。

现有链路保持：

```text
CC2530 终端1/终端2 -> ZigBee -> STM32 网关
```

本次新增链路：

```text
STM32 网关 -> USART2 -> AI-WB2-01S -> Wi-Fi -> OneNET
```

## 2. 串口分配

```text
USART1：电脑串口助手/调试输出
UART4 ：接收 CC2530 发送到 STM32 的 Node1/Node2 数据
USART2：连接 AI-WB2-01S，发送 Combo-AT 指令和 MQTT 数据
```

AI-WB2-01S 默认使用：

```text
PA2  -> AI-WB2-01S RX
PA3  -> AI-WB2-01S TX
GND  -> GND
3.3V -> VCC
```

注意 WiFi 模块电流较大，建议使用稳定 3.3V 供电。

## 3. 必须填写的配置

配置文件：

```text
R:\PROJECT BIG\2026-07-08\zigbee-stm32-temperature-gateway\stm32-uart-gateway\onenet_config.h
```

需要填写：

```c
#define WIFI_SSID      "填写WiFi名称"
#define WIFI_PASSWORD  "填写WiFi密码"
#define ONENET_PASSWORD     "填写已经生成好的Token"
```

OneNET 固定参数已经写入：

```text
服务器：lwQGJU9c70.mqtts.acc.cmcconenet.cn
端口：1883
Client ID：Test222
Username：lwQGJU9c70
Keep Alive：60
SSL/TLS：关闭
```

## 4. 上传主题

属性上报主题：

```text
$sys/lwQGJU9c70/Test222/thing/property/post
```

属性上报结果订阅：

```text
$sys/lwQGJU9c70/Test222/thing/property/post/reply
```

平台设置订阅：

```text
$sys/lwQGJU9c70/Test222/thing/property/set
```

平台设置回复：

```text
$sys/lwQGJU9c70/Test222/thing/property/set_reply
```

## 5. 上传属性

程序每 5 秒上传一次 9 个物模型属性：

```text
temperature_1
humidity_1
alarm_1
temperature_2
humidity_2
alarm_2
temp_limit
humi_limit
alarm_enable
```

温度、湿度、阈值使用整数；报警状态和报警总开关使用 `true/false`。

启动后先使用默认固定数据：

```text
temperature_1 = 26
humidity_1    = 60
temperature_2 = 28
humidity_2    = 65
temp_limit    = 30
humi_limit    = 70
alarm_enable  = true
```

当 STM32 收到 CC2530 的真实数据后，会自动替换成 Node1/Node2 当前温湿度。

## 6. 接收平台设置

程序只解析以下 3 个平台下发属性：

```text
temp_limit
humi_limit
alarm_enable
```

收到平台下发后，STM32 会立即发布 `set_reply`，回复中的 `id` 与平台本次下发的 `id` 保持一致：

```json
{"id":"2","code":200,"msg":"success"}
```

## 7. 调试输出

串口助手连接 USART1，波特率 `115200`。

正常启动过程会看到类似输出：

```text
STM32 Zigbee Gateway Ready
AI-WB2 AT test
AI-WB2 set station mode
AI-WB2 connect WiFi
AI-WB2 get IP
AI-WB2 WiFi OK
OneNET MQTT config
OneNET MQTT connect
OneNET MQTT OK
OneNET subscribe OK
OneNET post OK
```

收到平台上报回复时：

```text
OneNET post reply: {"id":"1","code":200,"msg":"success"}
```

收到平台设置并回复成功时：

```text
OneNET set_reply OK
```

## 8. 验收清单

1. AI-WB2-01S AT 测试成功。
2. AI-WB2-01S 成功连接 Wi-Fi。
3. STM32 成功登录 OneNET MQTT。
4. OneNET 上 `Test222` 设备显示在线。
5. STM32 每 5 秒上传 9 个属性。
6. OneNET 返回 `code:200`。
7. 平台能显示两组温湿度和报警状态。
8. 平台修改 `temp_limit`、`humi_limit`、`alarm_enable` 时，STM32 能收到。
9. STM32 自动回复 `set_reply`。
10. Keil 编译 0 Error。

## 9. 关键文件

```text
stm32-uart-gateway\onenet_config.h
stm32-uart-gateway\esp8266.c
stm32-uart-gateway\esp8266.h
stm32-uart-gateway\onenet_mqtt.c
stm32-uart-gateway\onenet_mqtt.h
stm32-uart-gateway\main.c
stm32-uart-gateway\stm32f10x_it.c
stm32-uart-gateway\MDK-ARM\Project.uvprojx
```
