XNDA 项目整理版

目录说明：

1. stm32-uart-gateway
   STM32 网关工程。
   Keil 工程路径：
   R:\PROJECT BIG\XNDA\stm32-uart-gateway\MDK-ARM\Project.uvprojx

   功能：
   - UART4 接收 CC2530 协调器传来的 Node1/Node2 数据
   - USART2 连接 AI-WB2 WiFi 模块
   - 通过 TCP Socket 手动 MQTT 连接 OneNET
   - 上传 9 个物模型
   - 接收 temp_limit、humi_limit、alarm_enable 下发并回复 set_reply

2. cc2530-zigbee
   CC2530 ZigBee 工程。
   IAR 工程路径：
   R:\PROJECT BIG\XNDA\cc2530-zigbee\SampleApp\CC2530DB\SampleApp.eww

   功能：
   - 蓝色板子作为 EndDevice
   - Node1/Node2 通过 SAMPLEAPP_NODE_CLUSTERID 区分
   - DHT11 数据线使用 P2.0，也就是原理图里的 P20
   - 发送格式仍为：Node1 T:xx H:xx C:000 P:00

3. Components / Tools / ZMain / Libraries
   CC2530 IAR 工程需要的 Z-Stack 公共依赖，已放在 XNDA 内。
   SampleApp.ewp 已改成使用 XNDA 内部相对路径。

4. docs
   说明文档和调试记录。

烧录顺序建议：

1. 先烧 STM32：
   R:\PROJECT BIG\XNDA\stm32-uart-gateway\MDK-ARM\Project.uvprojx

2. 再烧两块蓝色 CC2530：
   打开 R:\PROJECT BIG\XNDA\cc2530-zigbee\SampleApp\CC2530DB\SampleApp.eww
   选择 SampleApp - EndDeviceEB。

   Node1：
   在 cc2530-zigbee\SampleApp\Source\SampleApp.h 中设置：
   #define SAMPLEAPP_NODE_CLUSTERID     SAMPLEAPP_NODE1_CLUSTERID

   Node2：
   改成：
   #define SAMPLEAPP_NODE_CLUSTERID     SAMPLEAPP_NODE2_CLUSTERID

3. 验证：
   串口应看到：
   Node1 T:xx H:xx C:000 P:00
   Node2 T:xx H:xx C:000 P:00
   OneNET post reply: {"id":"1","code":200,"msg":"success"}

注意：

- 如果看到 T:00 H:00，优先检查 DHT11 数据线是否接 P20/P2.0、供电和 GND。
- 如果只烧一份程序到两块蓝色板子，它们会都是同一个 Node 编号；需要分别改 Node1/Node2 后各烧一次。
