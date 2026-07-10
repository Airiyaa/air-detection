# ZigBee 组网与串口实验代码要点

当前工程已经展开并修改在：

```text
C:\Users\hz\Desktop\cooperation net\ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a
```

工程文件：

```text
ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\Projects\zstack\Samples\SampleApp\CC2530DB\SampleApp.eww
```

当前只保留这一份导入的 Z-Stack 工程；之前临时使用的 `ZStack-src` 已删除。

本次只用两块蓝色 CC2530 底板：

- 协调器：`CoordinatorEB`
- 终端：`EndDeviceEB`
- 不使用路由节点：不用 `RouterEB`

> 当前 ZStack-CC2530-2.5.1a 工程配置名是 `CoordinatorEB` / `EndDeviceEB`，不是 PDF 里旧版本写的 `CoordinatorEB-Pro` / `EndDeviceEB-Pro`。

## 已修改内容

### 1. 蓝色 CC2530 底板 LED 接口

文件：

```text
ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\Components\hal\target\CC2530EB\hal_board_cfg.h
```

已按 `CC2530开发板.pdf` 原理图修改为：

| LED | 引脚 | 电平 |
|---|---|---|
| LED1 | P1.4 | 低电平亮 |
| LED2 | P0.1 | 低电平亮 |
| LED3 | P1.0 | 低电平亮 |
| LED4 | P1.1 | 低电平亮 |

同时：

```c
#define HAL_NUM_LEDS 4
#define HAL_KEY FALSE
```

说明：原协议栈默认把 `P0.1` 当按键用，但蓝色底板上 `P0.1` 是 LED2。为避免冲突，本实验关闭了 HAL 按键模块；本次组网和串口实验不依赖按键。

### 2. 串口参数

文件：

```text
ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\Components\mt\MT_UART.h
```

已按串口实验 PDF 修改：

```c
#define MT_UART_DEFAULT_OVERFLOW       FALSE
#define MT_UART_DEFAULT_BAUDRATE       HAL_UART_BR_9600
```

串口助手设置：

```text
9600 8N1
关闭流控
```

### 3. SampleApp 串口初始化

文件：

```text
ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\Projects\zstack\Samples\SampleApp\Source\SampleApp.c
```

已加入头文件：

```c
#include "hal_uart.h"
#include "MT_UART.h"
```

已在 `SampleApp_Init()` 中加入：

```c
MT_UartInit();
MT_UartRegisterTaskID(task_id);
HalUARTWrite(0, (uint8 *)"UartInit OK\n", sizeof("UartInit OK\n") - 1);
```

上电运行后，串口助手应能看到：

```text
UartInit OK
```

### 4. 小型网络逻辑

在 `SampleApp_ProcessEvent()` 的 `ZDO_STATE_CHANGE` 中，已改成只有终端入网后周期发送：

```c
if ( SampleApp_NwkState == DEV_END_DEVICE )
{
  osal_start_timerEx(SampleApp_TaskID,
                     SAMPLEAPP_SEND_PERIODIC_MSG_EVT,
                     SAMPLEAPP_SEND_PERIODIC_MSG_TIMEOUT);
}
```

这样协调器主要负责接收，终端负责周期发送，符合“两块板小型网络、不用路由节点”的要求。

### 5. 无线发送 `"D1"`

`SampleApp_SendPeriodicMessage()` 已改成发送两个字节：

```c
byte SendData[3] = "D1";

AF_DataRequest(&SampleApp_Periodic_DstAddr,
               &SampleApp_epDesc,
               SAMPLEAPP_PERIODIC_CLUSTERID,
               2,
               SendData,
               &SampleApp_TransID,
               AF_DISCV_ROUTE,
               AF_DEFAULT_RADIUS);
```

### 6. 无线接收控制 LED

`SampleApp_MessageMSGCB()` 已改成收到 `"D1"` 后闪烁 LED1：

```c
uint8 receiveData[3] = {0};

osal_memcpy(receiveData, pkt->cmd.Data, 2);
if (receiveData[0] == 'D' && receiveData[1] == '1')
{
  HalLedBlink(HAL_LED_1, 4, 50, 250);

  if (SampleApp_NwkState == DEV_ZB_COORD)
  {
    SampleApp_SendPeriodicMessage();
  }
}
```

含义：

- 终端入网后周期发送 `"D1"`
- 协调器收到 `"D1"` 后 LED1 闪烁，并回发 `"D1"`
- 终端收到协调器回发后 LED1 也闪烁

### 7. IAR 工程宏

文件：

```text
ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\Projects\zstack\Samples\SampleApp\CC2530DB\SampleApp.ewp
```

已保留：

```text
ZTOOL_P1
```

已改成：

```text
xMT_TASK
xMT_SYS_FUNC
xMT_ZDO_FUNC
xLCD_SUPPORTED
```

说明：

- `ZTOOL_P1` 让串口 0 可用。
- `xMT_TASK` 等宏避免 MT 层主动输出 `FE` 开头的协议帧，方便看普通字符串。
- `xLCD_SUPPORTED` 避免 LCD 调试输出依赖 `debug_str`，否则链接会报 `Undefined external "debug_str"`。

## 编译验证

已用 IAR 命令行工具顺序构建：

```text
C:\Program Files (x86)\IAR Systems\Embedded Workbench 6.0 Evaluation\common\bin\IarBuild.exe
```

验证结果：

```text
CoordinatorEB: 0 errors, 0 warnings
EndDeviceEB:  0 errors, 0 warnings
```

第二个要求“协议栈串口的使用”也已完成并复验：

- `MT_UART.h` 中串口波特率为 `HAL_UART_BR_9600`。
- `MT_UART.h` 中流控为 `FALSE`。
- 工程宏保留 `ZTOOL_P1`，并使用 `xMT_TASK` / `xMT_SYS_FUNC` / `xMT_ZDO_FUNC` 避免 MT 协议帧干扰普通字符串。
- `SampleApp_Init()` 中调用 `MT_UartInit()`、`MT_UartRegisterTaskID(task_id)`。
- 上电运行后会通过串口 0 输出 `UartInit OK`。

串口助手验收设置：

```text
9600
8N1
关闭硬件流控
```

生成文件：

```text
ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\Projects\zstack\Samples\SampleApp\CC2530DB\CoordinatorEB\Exe\SampleApp.d51
ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\Projects\zstack\Samples\SampleApp\CC2530DB\EndDeviceEB\Exe\SampleApp.d51
```

## 下载运行步骤

1. 打开 IAR Embedded Workbench for 8051。
2. 打开工程：

```text
C:\Users\hz\Desktop\cooperation net\ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\ZStack-CC2530-2.5.1a\Projects\zstack\Samples\SampleApp\CC2530DB\SampleApp.eww
```

3. 选择 `CoordinatorEB`，下载到开发板 A。
4. 选择 `EndDeviceEB`，下载到开发板 B。
5. 串口助手设置 `9600 8N1`。
6. 两块板上电后观察：

```text
串口输出 UartInit OK
组网成功后 LED1 闪烁
```

## IAR 下载报错处理

如果 Log 里出现：

```text
Failed to initialize communication. Check connections and hardware
Failed to load debuggee ...\DemoEB\Exe\SampleApp.d51
```

先看路径里的配置名。当前实验不要选 `DemoEB`，应在 IAR 顶部配置下拉框中选择：

- 给协调器板下载：`CoordinatorEB`
- 给终端板下载：`EndDeviceEB`

正确输出文件是：

```text
...\CC2530DB\CoordinatorEB\Exe\SampleApp.d51
...\CC2530DB\EndDeviceEB\Exe\SampleApp.d51
```

如果已经选对配置但仍提示 `Failed to initialize communication`，这通常是下载器和硬件连接问题，不是代码编译问题。检查：

- CC Debugger / SmartRF04EB 是否插好 USB。
- 开发板是否独立供电或由调试器正确供电。
- 10 针下载线方向是否正确，复位线和 GND 是否接好。
- CC Debugger 指示灯是否为绿色；红色时按一下 Reset/重新插 USB。
- 关闭占用调试器的其它 IAR/SmartRF 程序后再 Download and Debug。
