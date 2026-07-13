# 我的分工：Zigbee 数据汇聚模块

## 1. 模块目标

本模块负责把两块蓝色传感节点采集到的空气环境数据，通过 Zigbee 无线网络发送到绿色网关板。绿色网关板接收数据后，通过串口转发给电脑、Java 后台或后续的微信小程序数据服务。

整体链路：

```text
蓝色节点1(CC2530 EndDevice) --Zigbee-->
                                      绿色网关(CC2530 Coordinator + STM32) --串口/网络--> 后台平台
蓝色节点2(CC2530 EndDevice) --Zigbee-->
```

## 2. 我负责的内容

1. 配置 CC2530 和 Z-Stack 工程，实现 Zigbee 终端节点入网。
2. 让两个蓝色节点周期性发送空气数据。
3. 让绿色网关上的 CC2530 协调器接收两个节点的数据。
4. 通过串口把接收到的数据转发给 STM32。
5. STM32 再通过 USART1 打印到电脑串口助手，作为 Java 后台和微信小程序的上游数据来源。

## 3. 数据格式

两个蓝色节点发送的数据格式统一为：

```text
T:25 H:60
```

字段含义：

```text
T = 空气温度，单位摄氏度
H = 空气湿度，单位百分比
```

绿色网关收到后会加上节点编号：

```text
Node1 T:25 H:60
Node2 T:26 H:58
```

详细的数据协议、Java 后台解析建议、报警帧格式见：

```text
R:\PROJECT BIG\2026-07-08\zigbee-stm32-temperature-gateway\docs\网关数据协议说明.md
```

## 4. 工程位置

CC2530 Zigbee 工程：

```text
R:\PROJECT BIG\2026-07-08\zigbee-stm32-temperature-gateway\cc2530-zigbee\SampleApp\CC2530DB\SampleApp.eww
```

关键代码：

```text
R:\PROJECT BIG\2026-07-08\zigbee-stm32-temperature-gateway\cc2530-zigbee\SampleApp\Source\SampleApp.c
R:\PROJECT BIG\2026-07-08\zigbee-stm32-temperature-gateway\cc2530-zigbee\SampleApp\Source\SampleApp.h
```

STM32 网关工程代码：

```text
R:\PROJECT BIG\2026-07-08\zigbee-stm32-temperature-gateway\stm32-uart-gateway\main.c
R:\PROJECT BIG\2026-07-08\zigbee-stm32-temperature-gateway\stm32-uart-gateway\bsp_usart.c
```

## 5. 烧录方法

### 绿色板 CC2530

1. 用 IAR 打开 `SampleApp.eww`。
2. 选择 `CoordinatorEB` 配置。
3. 编译并烧录到绿色网关板上的 CC2530。

### 蓝色节点1

1. 打开 `SampleApp.h`。
2. 保持默认配置：

```c
#define SAMPLEAPP_NODE_CLUSTERID     SAMPLEAPP_NODE1_CLUSTERID
```

3. 选择 `EndDeviceEB` 配置。
4. 编译并烧录到第一块蓝色板。

### 蓝色节点2

1. 打开 `SampleApp.h`。
2. 把节点宏改成：

```c
#define SAMPLEAPP_NODE_CLUSTERID     SAMPLEAPP_NODE2_CLUSTERID
```

3. 选择 `EndDeviceEB` 配置。
4. 编译并烧录到第二块蓝色板。
5. 如果后面还要重新烧节点1，再把宏改回 `SAMPLEAPP_NODE1_CLUSTERID`。

## 6. 测试现象

串口参数：

```text
115200, 8N1
```

打开电脑串口助手，连接 STM32 的 USART1，正常情况下可以看到：

```text
STM32 Zigbee Gateway Ready
Node1 T:25 H:60
Node2 T:26 H:58
Node1 T:26 H:61
Node2 T:27 H:59
```

出现以上内容，说明两个蓝色节点的数据已经成功传输到绿色网关板。

## 7. 关键函数说明

CC2530 终端节点发送函数：

```text
SampleApp_Send_P2P_Message()
```

CC2530 构造空气数据函数：

```text
SampleApp_BuildAirPayload()
```

CC2530 协调器接收处理函数：

```text
SampleApp_MessageMSGCB()
```

STM32 串口接收与转发函数：

```text
Gateway_FetchLine()
Gateway_PrintLine()
UART4_IRQHandler()
```

STM32 网关报警判断函数：

```text
Gateway_PrintAlarm()
```

当前预留的报警阈值：

```text
```

报警输出示例：

```text
```

## 8. 答辩说明


本模块还设计了统一的数据帧格式和简单报警判断，Java 后台可以按 `Node` 开头的数据帧解析实时数据，也可以按 `ALARM` 开头的数据帧保存报警记录。这样实现了无线传感节点到网关的数据汇聚，为后续 Java 后台动态显示、历史曲线分析和微信小程序远程查看提供数据基础。
