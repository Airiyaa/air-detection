# 下午串口任务提交说明

## 公共模块

两个任务都使用项目里的公共模块：

- `Src/board.c` / `Inc/board.h`：时钟、LED、蜂鸣器、基础 IO 初始化。
- `Src/uart0.c` / `Inc/uart0.h`：UART0 初始化、发送、接收中断、命令缓存。
- `Src/key.c` / `Inc/key.h`：S5/S6 按键初始化、按键中断、消抖和按下事件。

`main.c` 只负责调用模块，不直接堆寄存器配置，符合本项目后续开发规范。蜂鸣器在初始化和主循环中都保持关闭。

## 任务 1：串口命令控制 LED

提交文件：

```text
air_demo/Tasks/task4_uart_led_command.c
```

功能：

| 发送指令 | 功能 | 返回 |
| --- | --- | --- |
| `L1#` | 切换 LED1 | `L1` |
| `L2#` | 切换 LED2 | `L2` |
| `A1#` | LED1、LED2 全亮 | `LEDs 1,2 are all on.` |
| `A2#` | LED1、LED2 全灭 | `LEDs 1,2 are all off.` |

使用方法：把 `task4_uart_led_command.c` 的内容替换到 `Src/main.c`，然后重新编译下载。

## 任务 2：按键中断 + 串口中断

提交文件：

```text
air_demo/Tasks/task5_key_uart_interrupt.c
```

当前工程的 `Src/main.c` 已经是这个任务版本。

功能：

| 操作 | 结果 |
| --- | --- |
| 按下 S5 | 串口发送 `OK` |
| 电脑发送十六进制 `01` | LED1 亮，返回 `LED1 ON` |
| 电脑发送十六进制 `02` | LED1 灭，返回 `LED1 OFF` |

串口助手设置：

- 波特率：`9600`
- 数据位：`8`
- 校验位：无
- 停止位：`1`
- 发送 `01` / `02` 时必须勾选十六进制发送。

## 最终工程状态

现在 `Src/main.c` 对应任务 2，可以直接编译生成：

```text
air_demo/Debug/Exe/led.hex
```
