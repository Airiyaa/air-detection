# 微信小程序双终端 OneNET 远程监测与控制改进方案

## 1. 改进目标

微信小程序主要作为本项目的远程监测与控制端，用于连接 OneNET 云平台，读取设备 `Test222` 的物模型数据，并向 OneNET 下发报警参数设置命令。

小程序不直接与 CC2530 或 STM32 通信。完整数据链路为：

```text
CC2530 终端1 / 终端2
→ STM32 网关汇总与上传
→ OneNET 云平台设备 Test222
→ 微信小程序远程监测与控制
```

本次后续开发的核心目标是将当前页面从单节点环境展示，改为“双终端数据监测 + 报警阈值远程设置 + 设备状态展示”的小程序控制端。

## 2. OneNET 物模型字段

### 2.1 终端1数据

| 显示项 | OneNET 物模型标识符 | 类型建议 | 页面说明 |
| --- | --- | --- | --- |
| 温度 | `temperature_1` | Number | 显示为 `xx ℃` |
| 湿度 | `humidity_1` | Number | 显示为 `xx %` |
| 报警状态 | `alarm_1` | Boolean / Number | 显示“正常”或“报警” |

### 2.2 终端2数据

| 显示项 | OneNET 物模型标识符 | 类型建议 | 页面说明 |
| --- | --- | --- | --- |
| 温度 | `temperature_2` | Number | 显示为 `xx ℃` |
| 湿度 | `humidity_2` | Number | 显示为 `xx %` |
| 报警状态 | `alarm_2` | Boolean / Number | 显示“正常”或“报警” |

### 2.3 报警参数

| 设置项 | OneNET 物模型标识符 | 类型建议 | 页面说明 |
| --- | --- | --- | --- |
| 温度报警阈值 | `temp_limit` | Number | 用户可修改 |
| 湿度报警阈值 | `humi_limit` | Number | 用户可修改 |
| 报警总开关 | `alarm_enable` | Boolean | 用户可开关 |

## 3. 页面结构设计

首页建议拆分为五个区域：

```text
1. 顶部设备状态区
2. 终端1数据卡片
3. 终端2数据卡片
4. 报警参数设置区
5. 操作提示区
```

### 3.1 顶部设备状态区

需要展示：

- 设备名称：`Test222`
- 设备在线状态：在线 / 离线 / 等待
- 最近一次数据更新时间
- 手动刷新按钮
- 当前刷新状态，例如“刷新中”“刚刚更新”“数据异常”

推荐显示形式：

```text
Test222
设备在线 / 等待数据 / 设备离线
最近更新：HH:mm:ss
[刷新]
```

### 3.2 终端1数据卡片

需要展示：

- 标题：终端1
- 温度：`temperature_1`
- 湿度：`humidity_1`
- 报警状态：由 `alarm_1` 与阈值综合判断

正常状态：

```text
终端1
温度 28 ℃
湿度 42 %
状态 正常
```

报警状态：

```text
终端1
温度 38 ℃
湿度 78 %
状态 报警
```

视觉要求：

- 正常：绿色标签、柔和背景、正常图标。
- 报警：红色或橙红色标签、警报图标、明显高亮。
- 超过温度阈值时，应突出温度读数。
- 超过湿度阈值时，应突出湿度读数。

### 3.3 终端2数据卡片

结构与终端1一致，但绑定字段改为：

- `temperature_2`
- `humidity_2`
- `alarm_2`

### 3.4 报警参数设置区

需要展示并允许修改：

- 温度报警阈值：`temp_limit`
- 湿度报警阈值：`humi_limit`
- 报警总开关：`alarm_enable`

推荐控件：

- 温度阈值：数字输入框或步进器。
- 湿度阈值：数字输入框或步进器。
- 报警总开关：switch。
- 保存按钮：点击后下发到 OneNET。

保存流程：

```text
用户修改阈值或报警总开关
→ 点击保存
→ 校验输入值
→ 调用 OneNET 物模型属性设置接口
→ OneNET 下发给设备 Test222
→ STM32 网关接收并执行
→ 小程序提示“设置成功”或“设置失败”
```

### 3.5 操作提示区

需要用于显示：

- 数据刷新成功
- 数据刷新失败
- 设置成功
- 设置失败
- 设备离线
- OneNET 配置异常

建议优先使用：

- `wx.showToast`
- 顶部状态提示
- 卡片内轻提示

避免在页面底部长期显示大面积红色错误框，以免影响整体观感。

## 4. 报警状态判断规则

报警状态应由云端字段和本地阈值共同决定。

任一条件满足时，该终端显示“报警”：

```text
alarm_n == true
temperature_n > temp_limit
humidity_n > humi_limit
```

其中 `n` 为终端编号：

```text
n = 1 或 2
```

如果 `alarm_enable` 为关闭状态：

- 页面仍可显示数据是否超过阈值。
- 但整体报警状态应提示“报警已关闭”。
- 报警颜色应弱化，避免误导用户以为硬件正在报警。

推荐状态优先级：

```text
设备离线 > 报警总开关关闭 > 终端报警 > 正常
```

## 5. 刷新机制

小程序需要支持两种刷新方式：

### 5.1 手动刷新

用户点击刷新按钮后，立即请求 OneNET 最新物模型数据。

刷新成功后更新：

- 终端1温度、湿度、报警状态
- 终端2温度、湿度、报警状态
- 报警阈值
- 报警总开关
- 设备在线状态
- 最近更新时间

### 5.2 定时刷新

页面加载后自动开启定时刷新。

建议刷新周期：

```text
5 秒到 10 秒
```

页面卸载时必须关闭定时器，避免重复请求。

## 6. OneNET 接口改造要求

### 6.1 配置文件

需要在 `miniprogram/utils/config.js` 中明确配置：

- OneNET 产品 ID
- 设备名称：`Test222`
- Authorization
- 请求域名
- 刷新周期
- 需要读取的物模型字段列表

建议新增字段列表：

```js
properties: [
  "temperature_1",
  "humidity_1",
  "alarm_1",
  "temperature_2",
  "humidity_2",
  "alarm_2",
  "temp_limit",
  "humi_limit",
  "alarm_enable"
]
```

### 6.2 API 文件

需要在 `miniprogram/utils/api.js` 中支持：

- 读取设备 `Test222` 的物模型属性。
- 解析 OneNET 返回结果为页面需要的数据结构。
- 设置 `temp_limit`、`humi_limit`、`alarm_enable`。
- 请求失败时返回明确错误信息。

建议保留两个核心方法：

```js
getDeviceSnapshot()
setAlarmConfig(config)
```

## 7. 页面数据结构建议

`index.js` 中建议使用如下结构：

```js
data: {
  device: {
    name: "Test222",
    online: false,
    statusText: "等待",
    lastUpdate: "--:--:--"
  },
  terminals: [
    {
      id: 1,
      name: "终端1",
      temperature: "--",
      humidity: "--",
      alarm: false,
      statusText: "等待",
      statusClass: "is-waiting"
    },
    {
      id: 2,
      name: "终端2",
      temperature: "--",
      humidity: "--",
      alarm: false,
      statusText: "等待",
      statusClass: "is-waiting"
    }
  ],
  alarmConfig: {
    tempLimit: 35,
    humiLimit: 80,
    alarmEnable: true
  },
  loading: false,
  saving: false,
  message: ""
}
```

## 8. 文件改造清单

后续开发按以下顺序推进。

### 8.1 第一阶段：配置与 API

改造文件：

- `miniprogram/utils/config.js`
- `miniprogram/utils/api.js`

目标：

- 明确设备 `Test222`。
- 明确 9 个物模型字段。
- 完成读取和设置接口封装。

### 8.2 第二阶段：页面逻辑

改造文件：

- `miniprogram/pages/index/index.js`

目标：

- 建立双终端数据结构。
- 实现数据刷新。
- 实现报警状态判断。
- 实现阈值和总开关设置。
- 实现成功/失败提示。

### 8.3 第三阶段：页面结构

改造文件：

- `miniprogram/pages/index/index.wxml`

目标：

- 重构为顶部设备状态区、终端1卡片、终端2卡片、报警参数设置区、操作提示区。
- 删除与当前需求不匹配的单节点展示结构。
- 保留必要的技术链路说明时，应降级为辅助信息。

### 8.4 第四阶段：视觉样式

改造文件：

- `miniprogram/pages/index/index.wxss`

目标：

- 双终端卡片视觉统一。
- 报警状态突出。
- 设置区域清晰易操作。
- 适配微信小程序移动端屏幕。

### 8.5 第五阶段：验证与记录

改造文件：

- `CHANGELOG.md`
- 必要时更新 `README.md`

目标：

- 记录改动文件、原因、验证方式。
- 明确未完成的硬件验证和 OneNET 联调项。

## 9. 验证要求

### 9.1 软件验证

每次改动后至少验证：

```text
1. JS 语法检查通过
2. JSON 配置解析通过
3. 页面字段绑定存在
4. OneNET 请求失败时有提示
5. 设置成功或失败时有提示
```

### 9.2 OneNET 联调验证

需要验证：

```text
1. 小程序能读取 Test222 的 9 个物模型字段
2. 终端1数据显示正确
3. 终端2数据显示正确
4. temp_limit 修改后 OneNET 数据变化
5. humi_limit 修改后 OneNET 数据变化
6. alarm_enable 修改后 OneNET 数据变化
7. STM32 网关能接收到设置命令并执行
```

### 9.3 预期硬件现象

当终端温湿度超过阈值且 `alarm_enable` 开启时：

```text
小程序显示“报警”
OneNET 对应 alarm 字段更新
STM32 网关接收报警参数
实际报警器或指示灯按硬件逻辑动作
```

当修改阈值或报警总开关后：

```text
小程序提示“设置成功”
OneNET 物模型属性更新
STM32 网关接收到新配置
后续报警判断按新配置执行
```

## 10. 当前风险与待确认项

需要后续确认：

- OneNET 产品 ID、设备名称、Authorization 是否已填写完整。
- 设备 `Test222` 的物模型标识符是否与本文完全一致。
- `alarm_1`、`alarm_2` 的返回类型是 Boolean、Number 还是字符串。
- `alarm_enable` 的下发格式是否为 Boolean。
- STM32 网关是否已经实现接收 `temp_limit`、`humi_limit`、`alarm_enable` 的逻辑。
- 是否需要保留原来的演示数据模式。
- 是否继续保留天气 App 风格背景，或改为更偏工业控制面板风格。

## 11. 后续实施原则

- 小程序只负责云端数据显示和控制指令下发。
- 不在小程序中直接设计 CC2530 或 STM32 的串口通信细节。
- 不把硬件未验证的内容标记为已完成。
- 每次修改代码、配置、资源或文档，都必须更新 `CHANGELOG.md`。
- 涉及 STM32、CC2530、OneNET 联调时，最终需要硬件现象和串口输出验证。
