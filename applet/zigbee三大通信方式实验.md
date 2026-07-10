# ZigBee 三大通信方式实验

本次任务已按“完成一个保留一个”的要求拆成三份 Z-Stack 工程，均基于已经能用串口的 `ZStack-2.5.1a`。

## 工程路径

| 通信方式 | 工程路径 | 需要烧录的配置 |
|---|---|---|
| 广播 | `C:\ZStack_CC2530_broadcast\Projects\zstack\Samples\SampleApp\CC2530DB\SampleApp.eww` | `CoordinatorEB`、`EndDeviceEB` |
| 组播 | `C:\ZStack_CC2530_groupcast\Projects\zstack\Samples\SampleApp\CC2530DB\SampleApp.eww` | `CoordinatorEB`、`EndDeviceEB`，有三块板时再烧第二个 `EndDeviceEB` |
| 点播 | `C:\ZStack_CC2530_unicast\Projects\zstack\Samples\SampleApp\CC2530DB\SampleApp.eww` | `CoordinatorEB`、`RouterEB`、`EndDeviceEB` |

三份工程都固定了：

```text
PAN ID: 0x2023
Channel: 11
串口: 9600 8N1
测试字符串: 00002023
```

这样做是为了减少收到其他组广播数据的概率。如果老师要求换成自己的编号，只改 `SampleApp.c` 里的 `00002023` 即可；如果同教室还有同 PAN ID 的组，再改 `f8wConfig.cfg` 里的 `-DZDAPP_CONFIG_PAN_ID=0x2023`。

## 1. 广播

工程：`C:\ZStack_CC2530_broadcast`

核心参数：

```c
SampleApp_Periodic_DstAddr.addrMode = AddrBroadcast;
SampleApp_Periodic_DstAddr.addr.shortAddr = 0xFFFF;
```

现象：

| 节点 | 串口现象 | LED |
|---|---|---|
| 协调器 | 收到终端广播后显示 `BCAST Rx:00002023` | 可作为接收观察 |
| 终端 | 周期发送后显示 `BCAST Tx:00002023` | 无线入网后开始周期发送 |

特点：

- 发送方不指定具体接收者，`0xFFFF` 表示发给网络内所有节点。
- 好处是简单，适合“通知所有设备”“发现设备”。
- 缺点是容易被同 PAN/同信道的其他节点收到，也可能收到其他组数据，所以要用 PAN ID、信道、数据编号区分。

## 2. 组播

工程：`C:\ZStack_CC2530_groupcast`

核心参数：

```c
SampleApp_Flash_DstAddr.addrMode = afAddrGroup;
SampleApp_Flash_DstAddr.addr.shortAddr = SAMPLEAPP_FLASH_GROUP; // 0x0001
aps_AddGroup(SAMPLEAPP_ENDPOINT, &SampleApp_Group);
```

现象：

| 节点 | 操作/串口现象 | LED |
|---|---|---|
| 终端 | 按 S1 后显示 `GROUP Tx:0` 或 `GROUP Tx:1` | 本机 LED2 改变 |
| 协调器 | 收到组播后显示 `GROUP Rx:0` 或 `GROUP Rx:1` | LED2 跟着改变 |
| 不同组编号的终端 | 按 S1 后协调器不响应 | 协调器 LED2 不改变 |

说明：

- 组播不是发给所有人，而是发给“加入同一个组 ID 的节点”。
- 本工程默认组号是 `SAMPLEAPP_FLASH_GROUP 0x0001`。
- 如果要验证“不在同一组收不到”，改其中一个终端 `SampleApp.h` 里的 `SAMPLEAPP_FLASH_GROUP`，例如改成 `0x0002`，重新编译下载该终端。
- 蓝色板 LED2 是 `P0.1`，TI 默认 `HAL_KEY_SW_6` 也占 `P0.1`，会冲突。所以本工程用 `P1.5` 轮询作为 S1 触发。如果按键无反应，优先核对开发板原理图里 S1 是否确实接在 `P1.5`。

特点：

- 发送方只管发给某个组号，不需要知道组里有几个设备。
- 适合同一类设备控制，例如“一组灯一起开关”。
- 缺点是节点必须先加入同一组，组号配置错就收不到。

## 3. 点播

工程：`C:\ZStack_CC2530_unicast`

核心参数：

```c
SampleApp_P2P_DstAddr.addrMode = Addr16Bit;
SampleApp_P2P_DstAddr.addr.shortAddr = 0x0000; // 协调器短地址
```

现象：

| 节点 | 串口现象 | 说明 |
|---|---|---|
| 协调器 | 收到数据后显示 `P2P Rx:00002023` | 只接收 |
| 终端 | 周期发送后显示 `P2P Tx:00002023` | 发给协调器 `0x0000` |
| 路由器 | 周期发送后显示 `P2P Tx:00002023` | 也发给协调器 `0x0000` |

掉电观察：

- 如果只有协调器和终端，终端通常直接找协调器通信。
- 如果三节点里终端需要经路由器转发，路由器掉电后，终端到协调器的链路可能中断或重新找路由，协调器串口接收会停止或短暂中断。
- 路由器本身掉电后，协调器自然不再收到路由器自己的 `P2P Tx` 数据。

特点：

- 发送方指定一个确定短地址，`0x0000` 是协调器。
- 好处是目标明确，适合传感器上报、命令下发、一对一控制。
- 缺点是不适合同时通知很多节点，目标地址变化时要维护地址。

## 函数理解

### SampleApp_Init

这个函数决定“本应用怎么加入 ZigBee 应用层通信”：

- `SampleApp_TaskID = task_id`：保存 OSAL 给本任务分配的编号，后面定时器和消息都靠它找回来。
- `MT_UartInit()`、`MT_UartRegisterTaskID(task_id)`：初始化协议栈串口，串口调试助手才能看到文本。
- `SampleApp_*_DstAddr`：设置目标地址类型。广播、组播、点播真正的区别主要就在这里。
- `SampleApp_epDesc`：注册端点，告诉 AF 层“我的 endpoint、cluster、task 是谁”。
- `afRegister(&SampleApp_epDesc)`：把应用端点交给协议栈，之后收到无线数据才会进入 `AF_INCOMING_MSG_CMD`。
- `aps_AddGroup()`：组播实验里加入组号，只有同组节点会响应组播。

### SampleApp_ProcessEvent

这个函数是协议栈事件处理中心：

- `SYS_EVENT_MSG`：处理协议栈投递的消息。
- `ZDO_STATE_CHANGE`：网络状态变化。入网成功后才启动发送或按键轮询。
- `AF_INCOMING_MSG_CMD`：无线数据到达本 endpoint，转给 `SampleApp_MessageMSGCB()`。
- `SAMPLEAPP_SEND_PERIODIC_MSG_EVT`：定时事件，到时间后发送一次数据，再重新启动下一次定时。

为什么“改这里就能通信”：

协议栈底层负责组网、寻址、路由。应用层只需要在正确的网络状态下启动发送事件，并用正确的目标地址调用 `AF_DataRequest()`。

### 数据发送函数

广播：

```c
AF_DataRequest(&SampleApp_Periodic_DstAddr, ..., SAMPLEAPP_PERIODIC_CLUSTERID, 8, SendData, ...);
```

点播：

```c
AF_DataRequest(&SampleApp_P2P_DstAddr, ..., SAMPLEAPP_PERIODIC_CLUSTERID, 8, SendData, ...);
```

组播：

```c
AF_DataRequest(&SampleApp_Flash_DstAddr, ..., SAMPLEAPP_FLASH_CLUSTERID, 1, &LedState, ...);
```

`AF_DataRequest()` 关键参数：

| 参数 | 含义 |
|---|---|
| `dstAddr` | 目的地址。广播、组播、点播的差异主要由它决定 |
| `epDesc` | 本应用端点描述 |
| `clusterId` | 数据类型编号，接收端靠它进入不同 case |
| `len` | 数据长度 |
| `buf` | 要发送的数据 |
| `transId` | 事务序号，每发一次会变化 |
| `options` | 发送选项，这里用 `AF_DISCV_ROUTE` 自动找路由 |
| `radius` | 最大转发半径 |

### 数据接收函数

`SampleApp_MessageMSGCB()` 根据 `pkt->clusterId` 判断收到的是哪类数据：

- `SAMPLEAPP_PERIODIC_CLUSTERID`：广播/点播字符串数据。
- `SAMPLEAPP_FLASH_CLUSTERID`：组播 LED 控制数据。
- `pkt->cmd.Data`：真正收到的数据。
- `pkt->cmd.DataLength`：收到的数据长度。

所以串口打印本质就是：

```c
HalUARTWrite(0, pkt->cmd.Data, pkt->cmd.DataLength);
```

## 编译验证结果

已用 IAR 命令行工具验证：

```text
C:\Program Files (x86)\IAR Systems\Embedded Workbench 6.0 Evaluation\common\bin\IarBuild.exe
```

结果：

```text
broadcast  CoordinatorEB  0 errors, 0 warnings
broadcast  EndDeviceEB    0 errors, 0 warnings
groupcast  CoordinatorEB  0 errors, 0 warnings
groupcast  EndDeviceEB    0 errors, 0 warnings
unicast    CoordinatorEB  0 errors, 0 warnings
unicast    RouterEB       0 errors, 0 warnings
unicast    EndDeviceEB    0 errors, 0 warnings
```
