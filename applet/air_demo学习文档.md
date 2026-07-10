# air_demo 学习文档：怎么读懂代码，以及为什么这样设计

## 1. 先理解这个工程在做什么

`air_demo` 是在昨天 LED 小实验基础上整理出来的正式演示工程。

昨天的重点是：

```c
P1SEL &= ~0x10;
P1DIR |= 0x10;
P1_4 = 0;
```

也就是：把某个引脚设置成普通 GPIO，再设置成输出，然后输出高低电平。

今天的重点是：在 GPIO 的基础上继续使用外设功能，包括：

- 定时器 `T3` 做 PWM 呼吸灯
- 多个 GPIO 做流水灯
- 按键输入检测上升沿/下降沿
- OLED 显示字符和数字变量
- DHT11 读取温湿度
- ADC 读取光敏传感器

所以今天不是只控制一个引脚，而是把多个模块组合成一个小系统。

## 2. 工程文件怎么分工

入口文件：

```text
air_demo/Src/main.c
```

硬件初始化：

```text
air_demo/Src/board.c
air_demo/Inc/board.h
```

功能模块：

```text
air_demo/Src/oled.c        OLED 显示
air_demo/Src/pwm.c         Timer3 + PWM 呼吸灯
air_demo/Src/led_flow.c    流水灯
air_demo/Src/key.c         按键边沿检测
air_demo/Src/dht11.c       DHT11 温湿度
air_demo/Src/adc_light.c   光敏 ADC
```

头文件 `.h` 负责声明“别人可以调用什么”，源文件 `.c` 负责实现“具体怎么做”。

比如 `pwm.h` 里有：

```c
void PWM_Timer3Init(void);
void PWM_SetDuty(uchar duty);
```

意思是：别的文件不用知道 PWM 里面怎么写，只需要调用这两个函数。

## 3. 读代码的正确顺序

不要从 `oled.c` 或 `dht11.c` 这种细节文件开始读。应该按这个顺序：

1. 先读 `main.c`
2. 再读 `board.h`
3. 再读 `board.c`
4. 再按功能读各个模块

`main.c` 是总流程，它告诉你程序启动后做了什么。

当前主流程大概是：

```c
Board_Init();
Key_InitState();
OLED_Init();
PWM_Timer3Init();
```

这几句就是上电初始化：

- 初始化板子引脚
- 记录按键初始状态
- 初始化 OLED
- 初始化 Timer3，用来做 PWM

然后进入：

```c
while(1)
{
    ...
}
```

`while(1)` 就是单片机一直循环执行的主任务。

## 4. GPIO：`PxSEL`、`PxDIR`、`PxINP` 怎么看

### 4.1 `PxSEL`

`SEL` 是选择引脚功能。

```text
0：普通 GPIO
1：外设功能
```

例如：

```c
P1SEL &= ~0xFF;
```

意思是把 P1 口的 8 个引脚都设成普通 GPIO。

再比如：

```c
P0SEL &= ~0x02;
```

`0x02 = 0000 0010`，对应 `P0_1`。

这句表示：`P0_1` 作为普通 GPIO。

### 4.2 `PxDIR`

`DIR` 是方向。

```text
0：输入
1：输出
```

例如：

```c
P1DIR |= 0x9F;
```

表示把 `P1_0`、`P1_1`、`P1_2`、`P1_3`、`P1_4`、`P1_7` 设置成输出。

再看：

```c
P1DIR &= ~0x60;
```

`0x60 = 0110 0000`，对应 `P1_5` 和 `P1_6`。

这句表示：把 `P1_5`、`P1_6` 设置成输入，用来读按键。

### 4.3 `PxINP`

`INP` 是输入模式配置。

它只在引脚作为输入时有意义，比如按键。

当前代码：

```c
P1INP &= ~0x60;
```

表示配置 `P1_5`、`P1_6` 的输入模式。你可以理解为：让按键输入状态更稳定，方便检测高低电平变化。

## 5. 为什么要有 `board.c`

如果所有引脚配置都写在 `main.c`，代码会很乱。

所以我们把“板子硬件连接关系”放在：

```text
board.h
board.c
```

比如 `board.h` 里写：

```c
#define LED_BREATH P1_4
#define LED2       P0_1
#define KEY1       P1_5
#define DHT11_IO   P2_0
```

这样以后你看到：

```c
LED_BREATH = 0;
```

就知道是在控制呼吸灯，而不用每次都想 `P1_4` 是什么。

这是嵌入式项目常见设计思路：

```text
board.h 负责说明硬件接线
board.c 负责初始化硬件状态
```

## 6. 流水灯怎么设计

流水灯对应：

```text
led_flow.c
led_flow.h
```

核心思想是：先全部熄灭，再根据 `step` 点亮其中一个。

```c
LED2 = 1;
LED3 = 1;
LED4 = 1;

if(step == 0)
{
    LED2 = 0;
}
else if(step == 1)
{
    LED3 = 0;
}
else
{
    LED4 = 0;
}
```

注意：这个开发板上的 LED 是低电平亮。

```text
0：亮
1：灭
```

所以代码里点亮 LED 用的是 `0`。

主函数里用：

```c
flowStep++;
if(flowStep >= 3)
{
    flowStep = 0;
}
```

让 `step` 在 `0 -> 1 -> 2 -> 0` 之间循环，于是形成流水灯。

## 7. 呼吸灯和 PWM 怎么理解

呼吸灯对应：

```text
pwm.c
pwm.h
```

PWM 的意思是“可变占空比方波”。

可以这样理解：

```text
一个周期内亮 10%，灭 90%：看起来比较暗
一个周期内亮 80%，灭 20%：看起来比较亮
```

代码里用两个变量：

```c
volatile uchar pwmCnt = 0;
volatile uchar pwmDuty = 1;
```

- `pwmCnt`：当前走到一个 PWM 周期里的第几份
- `pwmDuty`：亮的比例，也就是占空比

定时器中断里做判断：

```c
if(cnt < duty)
{
    LED_BREATH = 0;
}
else
{
    LED_BREATH = 1;
}
```

因为 LED 低电平亮，所以：

- `cnt < duty` 时点亮
- 其他时间熄灭

`pwmDuty` 越大，亮的时间越长，LED 看起来越亮。

主循环里不断改变 `pwmDuty`：

```c
PWM_SetDuty(pwmDuty + 1);
```

达到最大后再减小，于是形成渐亮、渐暗的呼吸灯。

## 8. Timer3 寄存器怎么读

你今天学的这些寄存器都在 `pwm.c`：

```c
T3CNT = 0x00;
T3CCTL0 = 0x44;
T3CC0 = 0x64;
T3CTL = 0x00;
```

可以这样理解：

```text
T3CNT     当前计数值
T3CTL     定时器3控制寄存器，用来启动、设置模式和分频
T3CCTL0   定时器3通道0控制，用来设置比较模式和中断
T3CC0     通道0比较值，到这个值就触发比较事件
```

这几句：

```c
T3IE = 1;
EA = 1;
T3CTL |= 0x10;
```

意思是：

- 开 Timer3 中断
- 开总中断
- 启动 Timer3

中断函数是：

```c
#pragma vector=T3_VECTOR
__interrupt void T3_ISR(void)
```

定时器到时间后，单片机会自动跳进这个函数执行。

## 9. 按键为什么要判断上升沿/下降沿

按键对应：

```text
key.c
key.h
```

如果只写：

```c
if(KEY1 == 0)
```

那么按住按键的一段时间里，这个条件会被执行很多次。

所以我们要判断“从没按到按下”的瞬间，也就是下降沿：

```c
if((key1Last == 1) && (k1 == 0))
```

含义：

```text
上一次是 1
这一次是 0
说明发生了一次下降沿
```

KEY2 用的是上升沿：

```c
if((key2Last == 0) && (k2 == 1))
```

含义：

```text
上一次是 0
这一次是 1
说明按键松开了
```

这样就不会因为长按而重复触发很多次。

## 10. OLED 显示怎么读

OLED 对应：

```text
oled.c
oled.h
```

它主要做三件事：

1. 用软件 IIC 模拟通信
2. 初始化 OLED
3. 显示字符和数字

OLED 引脚在 `board.h`：

```c
#define OLED_SCL   P1_2
#define OLED_SDA   P1_3
```

IIC 通信里有：

```c
IIC_Start();
IIC_WriteByte(0x78);
IIC_WriteByte(0x00); // command
IIC_WriteByte(dat);
IIC_Stop();
```

你可以先不用完全背 IIC 时序，只要知道：

```text
0x78 是 OLED 地址
0x00 表示后面发命令
0x40 表示后面发显示数据
```

显示字符串：

```c
OLED_ShowString(0, 0, "AIR DETECT");
```

显示数字：

```c
OLED_ShowNum(78, 4, pwmDuty, 2);
```

## 11. DHT11 怎么理解

DHT11 对应：

```text
dht11.c
dht11.h
```

它不是普通高低电平读取，而是有固定通信时序。

大概过程：

1. 单片机把数据线拉低 20ms，告诉 DHT11 开始通信
2. 单片机释放数据线
3. DHT11 回应一段低电平和高电平
4. DHT11 连续发送 40 位数据
5. 单片机校验数据是否正确

代码里：

```c
DHT11_IO = 0;
DelayMS(20);
DHT11_IO = 1;
DelayUS(30);
```

就是起始信号。

读取成功后：

```c
*humidity = dataBuf[0];
*temperature = dataBuf[2];
```

主函数中显示：

```c
OLED_ShowNum(12, 2, dhtOk ? temperature : 0, 2);
OLED_ShowNum(48, 2, dhtOk ? humidity : 0, 2);
```

如果读取失败，就显示 `0`。

## 12. 光敏传感器和 ADC 怎么理解

光敏对应：

```text
adc_light.c
adc_light.h
```

光敏传感器输出的是模拟电压，不是简单的 0/1。

所以要用 ADC，把模拟电压转换成数字。

当前按 `P0_0 / AIN0` 读取：

```c
APCFG |= LIGHT_ADC_BIT;
ADCCON3 = 0xB0 | LIGHT_ADC_CH;
```

然后等待转换完成：

```c
while((ADCCON1 & 0x80) == 0);
```

最后从 `ADCL`、`ADCH` 组合成结果：

```c
value = ((uint)adch << 8) | adcl;
value >>= 4;
```

主函数里显示：

```c
OLED_ShowNum(12, 4, lightValue, 4);
```

## 13. main.c 是怎么把所有模块串起来的

`main.c` 的作用不是写所有细节，而是组织流程。

初始化阶段：

```c
Board_Init();
Key_InitState();
OLED_Init();
PWM_Timer3Init();
```

循环阶段：

```c
Key_Update();
FlowLed_Show(flowStep);
PWM_SetDuty(...);
Light_ReadADC();
DHT11_Read(...);
OLED_ShowNum(...);
```

这就是一个典型嵌入式主循环：

```text
初始化硬件
进入 while(1)
循环读取输入
更新状态
控制输出
刷新显示
```

## 14. 你以后读单片机代码的方法

建议按这个顺序：

1. 找 `main()`
2. 看初始化函数有哪些
3. 找 `while(1)` 里面反复做什么
4. 找中断函数，比如 `T3_ISR`
5. 找 `.h` 里的宏定义，看每个名字对应哪个引脚
6. 回到 `.c` 看每个模块内部怎么实现

不要一上来钻进 OLED 字库或 DHT11 时序，否则会很容易迷路。

## 15. 这次为什么要拆成多个模块

因为今天的内容已经不只是点灯了。

如果全部写在一个 `main.c` 里，会出现这些问题：

- 代码太长，不好找
- OLED、DHT11、PWM 混在一起，不好调试
- 某个功能坏了，不知道去哪改
- 以后写报告时不好说明结构

拆成模块以后，每个文件只做一件事：

```text
board.c      只管引脚初始化
pwm.c        只管呼吸灯
led_flow.c   只管流水灯
key.c        只管按键
oled.c       只管显示
dht11.c      只管温湿度
adc_light.c  只管光敏
main.c       只管组织流程
```

这就是项目化设计。

## 16. 和昨天相比，你今天真正学会了什么

昨天你学的是：

```text
我能不能控制一个引脚？
```

今天你学的是：

```text
我能不能用多个外设组合出一个系统？
```

昨天是：

```text
GPIO 输出高低电平
```

今天是：

```text
GPIO + Timer + PWM + ADC + OLED + DHT11 + Key
```

这已经从“实验代码”开始变成“空气检测系统”的雏形了。

## 17. 下一步怎么学

建议按这个顺序验证：

1. 只看 LED：确认流水灯和呼吸灯正常
2. 看 OLED：确认字符、数字能显示
3. 按 KEY1：确认流水灯暂停/恢复
4. 按 KEY2：确认速度切换
5. 看 `L:` 数值：用手遮住光敏，看数值是否变化
6. 看 `T/H` 数值：确认 DHT11 是否读到温湿度

如果某一步不正常，就只查对应模块，不要把所有代码一起怀疑。

例如：

- 流水灯不对：查 `led_flow.c` 和 `board.c`
- 呼吸灯不对：查 `pwm.c`
- 按键不对：查 `key.c`
- OLED 不显示：查 `oled.c` 和 `board.h`
- DHT11 为 0：查 `dht11.c` 和 `P2_0`
- 光敏不变：查 `adc_light.c` 和实际接线是否是 `P0_0`

## 18. 项目和资料整合入口：为后续小程序设计服务

后续如果要设计手机小程序、上位机界面或数据看板，不要直接从所有文件里乱找。先按下面这条主线理解：

```text
CC2530 采集传感器数据
        ↓
CC2530 串口打印，或通过 ZigBee 发给协调器
        ↓
STM32 网关或电脑串口助手接收
        ↓
小程序/上位机读取数据、显示状态、下发控制命令
```

### 18.1 现在可用的工程入口

| 用途 | 优先使用路径 | 打开方式 | 主要负责 |
|---|---|---|---|
| CC2530 单板外设小系统 | `C:\Users\hz\Desktop\cc2530资料\workday task\air_demo` | IAR 打开 `air_demo.eww` | OLED、DHT11、光敏 ADC、按键、LED、PWM、UART0 |
| CC2530 单板副本 | `C:\Users\hz\Desktop\air detecection\air_demo` | IAR 打开 `air_demo.eww` | 与上面类似，可作备份或对照 |
| ZigBee 协议栈工程 | `C:\Users\hz\Desktop\CC2530_ZigBee_P2P_OK_2.5.1a\Projects\zstack\Samples\SampleApp\CC2530DB` | IAR 打开 `SampleApp.eww` | 协调器、终端、广播、组播、点播、串口输出 |
| STM32 网关工程 | `C:\Users\hz\Desktop\stem32 dev\ZigBeeGateway_UART4_USART1` | Keil 打开 `CAR.uvprojx` | UART4 接 CC2530，USART1 打印到电脑 |

建议把 `C:\Users\hz\Desktop\cc2530资料\workday task\air_demo` 当作 CC2530 外设功能的主要参考，因为它带有 `Tasks` 和 `Practice` 目录，适合拆小功能练习。

### 18.2 资料入口怎么用

| 资料 | 什么时候看 | 重点 |
|---|---|---|
| `CC2530开发板.pdf` | 不确定 LED、按键、OLED、DHT11、光敏接到哪里时 | 板子接口、跳线、外设连接 |
| `06-CC2530中文数据手册完全版.pdf` | 要改寄存器、定时器、ADC、串口时 | `PxSEL`、`PxDIR`、`ADC`、`Timer3`、`UART0` |
| `7.温湿度传感器DHT11.pdf` | 温湿度读不到或数据异常时 | DHT11 单总线时序、数据格式、校验 |
| `2.协议栈中串口基础实验.pdf` | 要把 ZigBee 收到的数据打印到电脑时 | `HalUARTWrite()`、串口初始化 |
| `3.广播组网-无线数据传输.pdf` | 要做一对多发送时 | 广播地址、周期发送、接收回调 |
| `4.组播组网-多终端控制协调器LED.pdf` | 要做同组设备控制时 | 组号、组地址、按键触发 |
| `zigbee三大通信方式实验.md` | 复习广播、组播、点播实验现象时 | 三种通信方式对比、发送接收函数 |
| `zigbee组网与串口实验代码要点.md` | 复习协议栈和串口基础时 | `SampleApp_Init()`、事件处理、串口输出 |
| `后续开发规范.md` | 后续继续改代码前 | 哪些资源不能随便改、怎么保留变更记录 |

如果只想快速做出小程序数据展示，优先看 `air_demo` 的 `Src/main.c`、`Src/dht11.c`、`Src/adc_light.c`、`Src/uart0.c`，再看 ZigBee 工程的 `SampleApp.c`。

### 18.3 小程序端建议显示哪些数据

小程序页面可以先设计成“空气检测面板”，核心数据来自 CC2530：

| 小程序显示项 | CC2530 来源模块 | 建议字段 |
|---|---|---|
| 温度 | `dht11.c` | `T` |
| 湿度 | `dht11.c` | `H` |
| 光照强度 | `adc_light.c` | `L` |
| 节点编号 | ZigBee `SampleApp.c` 或单板固定 ID | `ID` |
| 设备在线状态 | 串口是否持续收到数据 | `online` |
| LED/模式状态 | `led_flow.c`、`pwm.c`、`key.c` | `LED`、`MODE` |
| 最近更新时间 | 小程序或上位机本地生成 | `time` |

最小可用页面可以先做 4 个卡片：

```text
温度：28 ℃
湿度：42 %
光照：xxx
节点：0001 / 0002
```

等数据稳定后，再加曲线、报警、历史记录和远程控制。

### 18.4 推荐统一串口数据格式

为了让小程序或上位机好解析，后续尽量让 CC2530 或 STM32 打印这种一行一条的数据：

```text
ID=0001,T=28,H=42,L=520,MODE=RUN
ID=0002,T=29,H=40,L=488,MODE=RUN
```

规则：

- 每条数据以换行结束，方便串口程序按行读取。
- 每个字段用英文逗号隔开。
- 左边是字段名，右边是值，方便小程序解析成对象。
- 两个终端用 `ID=0001`、`ID=0002` 区分。
- 暂时没有的数据可以先不发，例如没有光敏就先只发 `ID=0001,T=28,H=42`。

小程序或上位机收到一行后，可以按这个逻辑解析：

```text
按逗号分割
每一段再按等号分割
得到 ID、T、H、L、MODE
更新对应节点的界面
```

### 18.5 后续设计小程序时的开发顺序

建议按这个顺序做，不容易乱：

1. 先用 `air_demo` 单板串口输出温湿度和光照。
2. 用串口调试助手确认数据格式稳定。
3. 再把同样的数据格式搬到 ZigBee 点播或网关工程。
4. 绿色 STM32 网关负责把 CC2530 数据转发到电脑或后续网络模块。
5. 小程序先做静态页面，再接真实数据。
6. 最后再做远程控制，例如按钮发送 `LED=ON`、`LED=OFF`、`MODE=RUN`。

核心原则：先保证数据从硬件稳定出来，再设计漂亮页面。页面设计可以改很多次，但底层数据格式一旦稳定，小程序就好做了。

### 18.6 不要混用的目录

这些目录只作参考或备份，不建议作为主要开发入口：

- `backup_before_*`：以前修改前的备份。
- `Debug`、`Obj`、`Exe`、`List`：IAR 编译输出。
- `logs`：以前的编译或串口日志。
- `firmware`：以前生成的固件文件。

真正要改代码时，优先改：

```text
air_demo/Src/*.c
air_demo/Inc/*.h
Projects/zstack/Samples/SampleApp/Source/SampleApp.c
Projects/zstack/Samples/SampleApp/Source/SampleApp.h
```
